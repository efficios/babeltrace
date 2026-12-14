# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2026 EfficiOS Inc.
#

# pyright: strict

import typing

import bt2


# User data of the output port of a `TestSource` component.
class _PortData(typing.NamedTuple):
    # Stream class of the single stream
    sc: bt2.StreamClass


class TestIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        output_port: bt2.UserComponentOutputPort,
    ):
        sc = typing.cast(_PortData, output_port.user_data).sc
        tc = sc.trace_class
        s = tc().create_stream(sc)

        self._msgs = self._gen_msgs(s)

    def _gen_msgs(self, stream: bt2.Stream):
        yield self._create_stream_beginning_message(stream)
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


@bt2.plugin_component_class
class TestSource(bt2.UserSourceComponent, message_iterator_class=TestIter):
    """
    A source component that recognizes the arbitrary string
    input `radis`.
    """

    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        self._add_output_port(
            "out", _PortData(self._create_trace_class().create_stream_class())
        )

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
                if str(params["type"]) == "string" and str(params["input"]) == "radis"
                else 0.0
            )
        else:
            raise bt2.UnknownObject


bt2.register_plugin(module_name=__name__, name="test")
