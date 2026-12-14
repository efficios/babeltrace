# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict, reportPrivateUsage=false

import os
import typing

import bt2

# Source component classes in this file recognize and group inputs in
# various ways.  One stream is created by each component, with a name
# derived from the component class and the inputs.  This is then checked
# using the `sink.text.details` sink.


# User data of the output port of a source component.
class _PortData(typing.NamedTuple):
    # Inputs of the component
    inputs: typing.List[str]

    # Stream class of the single stream
    sc: bt2.StreamClass


class TestIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        output_port: bt2.UserComponentOutputPort,
    ):
        port_data = typing.cast(_PortData, output_port.user_data)
        sc = port_data.sc
        tc = sc.trace_class
        t = tc()
        s = t.create_stream(sc, name=self._make_stream_name(port_data.inputs))

        self._msgs = self._gen_msgs(s)

    def _make_stream_name(self, inputs: typing.List[str]):
        comp_cls_name = self._component.__class__.__name__
        return f"{comp_cls_name}: {', '.join(sorted([os.path.basename(x) for x in inputs]))}"

    def _gen_msgs(self, stream: bt2.Stream):
        yield self._create_stream_beginning_message(stream)
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


# Adds the output port of the source component `comp`, initialized with
# the parameters `params`.
def _init_comp(comp: bt2.UserSourceComponent, params: bt2.MapValueConst):
    inputs = params["inputs"]
    assert isinstance(inputs, bt2.ArrayValueConst)
    comp._add_output_port(
        "out",
        _PortData(
            [str(x) for x in inputs],
            comp._create_trace_class().create_stream_class(),
        ),
    )


@bt2.plugin_component_class
class TestSourceExt(bt2.UserSourceComponent, message_iterator_class=TestIter):
    """
    Recognize files whose name start with 'aaa', 'bbb' or 'ccc'.

    'aaa' files are grouped together, 'bbb' files are grouped together, 'ccc'
    files are not grouped.
    """

    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        _init_comp(self, params)

    @staticmethod
    def _user_query(
        priv_query_exec: bt2.PrivateQueryExecutor,
        obj: str,
        params: typing.Optional[bt2.ValueConst],
        method_obj: object,
    ):
        if obj == "babeltrace.support-info":
            assert isinstance(params, bt2.MapValueConst)

            if str(params["type"]) == "file":
                name = os.path.basename(str(params["input"]))

                if name.startswith("aaa"):
                    return {"weight": 1, "group": "aaa"}
                elif name.startswith("bbb"):
                    return {"weight": 0.5, "group": "bbb"}
                elif name.startswith("ccc"):
                    # Try two different ways of returning 1 (an int and a float).
                    if name[3] == "1":
                        return 1
                    else:
                        return 1.0

            return 0
        else:
            raise bt2.UnknownObject


@bt2.plugin_component_class
class TestSourceSomeDir(bt2.UserSourceComponent, message_iterator_class=TestIter):
    """Recognizes directories named "some-dir".  The file "aaa10" in the
    directory "some-dir" won't be found by TestSourceExt, because we won't
    recurse in "some-dir"."""

    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        _init_comp(self, params)

    @staticmethod
    def _user_query(
        priv_query_exec: bt2.PrivateQueryExecutor,
        obj: str,
        params: typing.Optional[bt2.ValueConst],
        method_obj: object,
    ):
        if obj == "babeltrace.support-info":
            assert isinstance(params, bt2.MapValueConst)

            if str(params["type"]) == "directory":
                name = os.path.basename(str(params["input"]))
                return 1 if name == "some-dir" else 0
            else:
                return 0
        else:
            raise bt2.UnknownObject


@bt2.plugin_component_class
class TestSourceABCDE(bt2.UserSourceComponent, message_iterator_class=TestIter):
    """A source that recognizes the arbitrary string input "ABCDE"."""

    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        _init_comp(self, params)

    @staticmethod
    def _user_query(
        priv_query_exec: bt2.PrivateQueryExecutor,
        obj: str,
        params: typing.Optional[bt2.ValueConst],
        method_obj: object,
    ):
        if obj == "babeltrace.support-info":
            assert isinstance(params, bt2.MapValueConst)

            return (
                1.0
                if str(params["type"]) == "string" and str(params["input"]) == "ABCDE"
                else 0.0
            )
        else:
            raise bt2.UnknownObject


class TestSourceNoQuery(bt2.UserSourceComponent, message_iterator_class=TestIter):
    """A source that does not implement _query at all."""


bt2.register_plugin(module_name=__name__, name="test")
