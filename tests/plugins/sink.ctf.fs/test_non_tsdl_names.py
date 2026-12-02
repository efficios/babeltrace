# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing
import pathlib

import bt2
import bt_tests_utils as btu


# Data (`obj` parameter) of a `_Src` component.
class _SrcData(typing.NamedTuple):
    # Name of the single member of the payload field class of the
    # event class.
    member_name: str = "member"

    # Environment of the trace.
    env: typing.Optional[typing.Dict[str, str]] = None


# User data of the output port of a `_Src` component.
class _PortData(typing.NamedTuple):
    # Class of the event to emit.
    ec: bt2.EventClass

    # Environment of the trace.
    env: typing.Optional[typing.Dict[str, str]]


# Message iterator which emits a single event in a single stream.
#
# The user data of the output port is a `_PortData` object.
class _Iter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        data = typing.cast(_PortData, port.user_data)
        ec = data.ec
        sc = ec.stream_class
        self._msgs = self._gen_msgs(
            ec, sc.trace_class(environment=data.env).create_stream(sc)
        )

    def _gen_msgs(self, ec: bt2.EventClass, stream: bt2.Stream):
        yield self._create_stream_beginning_message(stream)
        msg = self._create_event_message(ec, stream)
        payload = msg.event.payload_field
        assert payload is not None
        typing.cast(bt2.BoolField, payload[next(iter(payload))]).value = True
        yield msg
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


# Source component class which emits a single event.
#
# `obj` is a `_SrcData` object.
class _Src(bt2.UserSourceComponent, message_iterator_class=_Iter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        src_data = typing.cast(_SrcData, obj)
        tc = self._create_trace_class()
        self._add_output_port(
            "out",
            _PortData(
                tc.create_stream_class().create_event_class(
                    name="ev",
                    payload_field_class=tc.create_structure_field_class(
                        members=((src_data.member_name, tc.create_bool_field_class()),)
                    ),
                ),
                src_data.env,
            ),
        )

    @staticmethod
    def _user_get_supported_mip_versions(
        params: bt2.MapValueConst, obj: object, log_level: bt2.LoggingLevel
    ):
        return [0, 1]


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
            bt2.ComponentSpec(_Src, obj=_SrcData(member_name="bad-name")),
            btu.SinkComponentSpec(
                sink_ctf_comp_cls,
                {"path": str(tmp_path / "trace"), "quiet": True, "ctf-version": "1"},
            ),
            mip_version=0,
        )


# Tests that a `sink.ctf.fs` component writing CTF 1.8 reports, as an
# error cause, that it can't translate a trace having an environment
# entry name which isn't a TSDL identifier.
def test_env_entry_name_ctf_1_8_error(
    sink_ctf_comp_cls: bt2.SinkComponentClassConst, tmp_path: pathlib.Path
):
    with btu.raises_bt2_error_with_causes(
        'Unsupported trace class\'s environment entry name: name="bad-name"'
    ):
        btu.convert(
            bt2.ComponentSpec(_Src, obj=_SrcData(env={"bad-name": "meow"})),
            btu.SinkComponentSpec(
                sink_ctf_comp_cls,
                {"path": str(tmp_path / "trace"), "quiet": True, "ctf-version": "1"},
            ),
            mip_version=0,
        )


# Tests that a `sink.ctf.fs` component writing CTF 2 accepts an
# environment entry name which isn't a TSDL identifier (only TSDL
# restricts it).
def test_env_entry_name_ctf_2(
    sink_ctf_comp_cls: bt2.SinkComponentClassConst, tmp_path: pathlib.Path
):
    trace_dir = tmp_path / "trace"
    btu.convert(
        bt2.ComponentSpec(_Src, obj=_SrcData(env={"bad-name": "meow"})),
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {
                "path": str(trace_dir),
                "assume-single-trace": True,
                "quiet": True,
                "ctf-version": "2",
            },
        ),
        mip_version=1,
    )
    assert btu.tcmi_events(trace_dir)[0].stream.trace.environment["bad-name"] == "meow"
