# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import typing
import pathlib

import bt2
import bt_tests_utils as btu


# Message iterator which emits a single event in a single stream.
#
# The user data of the output port is the event class.
class _Iter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        ec = typing.cast(bt2.EventClass, port.user_data)
        sc = ec.stream_class
        self._msgs = self._gen_msgs(ec, sc.trace_class().create_stream(sc))

    def _gen_msgs(self, ec: bt2.EventClass, stream: bt2.Stream):
        yield self._create_stream_beginning_message(stream)
        yield self._create_event_message(ec, stream)
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


# Source component class which emits a single event having a payload
# field class with a single member named `member_name` (`obj`).
class _Src(bt2.UserSourceComponent, message_iterator_class=_Iter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        tc = self._create_trace_class()
        self._add_output_port(
            "out",
            tc.create_stream_class().create_event_class(
                name="ev",
                payload_field_class=tc.create_structure_field_class(
                    members=((typing.cast(str, obj), tc.create_bool_field_class()),)
                ),
            ),
        )


# Tests that a `sink.ctf.fs` component writing CTF 1.8 reports, as error
# causes, why it can't translate an event class having a payload member
# name which isn't a TSDL identifier.
def test_member_name_ctf_1_8_error(
    sink_ctf_comp_cls: bt2.SinkComponentClassConst, tmp_path: pathlib.Path
):
    with btu.raises_bt2_error_with_causes(
        "Unsupported non-TSDL structure field class member or variant field "
        'class option name: name="_bad-name"',
        'Cannot translate structure field class member: name="bad-name"',
        "Cannot translate scope structure field class: scope=EventPayload",
        "Failed to translate event class to CTF IR.",
    ):
        btu.convert(
            bt2.ComponentSpec(_Src, obj="bad-name"),
            btu.SinkComponentSpec(
                sink_ctf_comp_cls,
                {"path": str(tmp_path / "trace"), "quiet": True, "ctf-version": "1"},
            ),
            mip_version=0,
        )
