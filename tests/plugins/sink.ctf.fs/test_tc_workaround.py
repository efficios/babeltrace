# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing

import bt2
import pytest
import bt_tests_utils as btu


# User data of the output port of a `_Src` component.
class _PortData(typing.NamedTuple):
    # Class of the event to emit.
    ec: bt2.EventClass

    # Value of the `tracer_name` trace environment entry, or `None` to
    # omit it.
    tracer_name: typing.Optional[str]


class _Iter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        ec, tracer_name = typing.cast(_PortData, port.user_data)
        sc = ec.stream_class
        stream = sc.trace_class(
            environment=(
                {"tracer_name": tracer_name} if tracer_name is not None else None
            )
        ).create_stream(sc, name="the-stream")
        pkt = stream.create_packet()
        assert pkt.context_field is not None
        pkt.context_field["cpu_id"] = 0

        self._msgs = self._gen_msgs(ec, stream, pkt)

    def _gen_msgs(self, ec: bt2.EventClass, stream: bt2.Stream, pkt: bt2.Packet):
        yield self._create_stream_beginning_message(stream)
        yield self._create_packet_beginning_message(pkt)
        yield self._create_event_message(ec, pkt)
        yield self._create_packet_end_message(pkt)
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


# Test source component class.
#
# The message iterator emits a single packet, with a context field,
# containing one event. The packet context field has a single `cpu_id`
# member (unsigned integer field).
#
# The initialization object (`obj`) is a string or `None` controlling
# the value of the `tracer_name` trace environment entry (when not
# `None`).
#
# Used by the tests below to verify how a `sink.ctf.fs` component writes
# the `cpu_id` packet context member name in the resulting CTF 1.8
# metadata stream.
class _Src(bt2.UserSourceComponent, message_iterator_class=_Iter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        tc = self._create_trace_class()
        sc = tc.create_stream_class(
            supports_packets=True,
            packet_context_field_class=tc.create_structure_field_class(
                members=[("cpu_id", tc.create_unsigned_integer_field_class())]
            ),
        )
        self._add_output_port(
            "out",
            user_data=_PortData(
                sc.create_event_class(name="the-event"),
                typing.cast(typing.Optional[str], obj),
            ),
        )

    @staticmethod
    def _user_get_supported_mip_versions(
        params: bt2.MapValueConst, obj: object, log_level: bt2.LoggingLevel
    ):
        return [0, 1]


# Verifies how the `cpu_id` packet context member name appears in the
# metadata stream file under five configurations.
@pytest.mark.parametrize(
    ["ctf_version", "mode", "tracer_name", "expected_present", "expected_absent"],
    [
        # CTF 1.8 + `create-lttng-index=always`: the Trace Compass
        # workaround is active and the name is unescaped (`cpu_id`).
        pytest.param(
            "1.8",
            "always",
            None,
            b" cpu_id;",
            b"_cpu_id",
            id="ctf-1.8-always-unescaped",
        ),
        # CTF 1.8 + `create-lttng-index=never`: systematic TSDL member
        # name escaping (`_cpu_id`).
        pytest.param(
            "1.8",
            "never",
            None,
            b" _cpu_id;",
            b" cpu_id;",
            id="ctf-1.8-never-escaped",
        ),
        # CTF 1.8 + `create-lttng-index=auto` + LTTng trace: the Trace
        # Compass workaround is active and the name is
        # unescaped (`cpu_id`).
        pytest.param(
            "1.8",
            "auto",
            "lttng-ust",
            b" cpu_id;",
            b"_cpu_id",
            id="ctf-1.8-auto-lttng-unescaped",
        ),
        # CTF 1.8 + `create-lttng-index=auto` + non-LTTng trace:
        # systematic TSDL member name escaping (`_cpu_id`).
        pytest.param(
            "1.8",
            "auto",
            None,
            b" _cpu_id;",
            b" cpu_id;",
            id="ctf-1.8-auto-non-lttng-escaped",
        ),
        # CTF 2 + `create-lttng-index=always`: doesn't apply (no TSDL
        # escaping in CTF 2; the name is left as `cpu_id`).
        pytest.param(
            "2",
            "always",
            None,
            b'"cpu_id"',
            b"_cpu_id",
            id="ctf-2-no-escape",
        ),
    ],
)
def test_cpu_id_in_metadata(
    sink_ctf_comp_cls: bt2.SinkComponentClassConst,
    tmp_path_factory: pytest.TempPathFactory,
    ctf_version: str,
    mode: str,
    tracer_name: typing.Optional[str],
    expected_present: bytes,
    expected_absent: bytes,
):
    trace_dir = tmp_path_factory.mktemp("tc-workaround") / "the-trace"

    btu.convert(
        bt2.ComponentSpec(_Src, obj=tracer_name),
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {
                "path": str(trace_dir),
                "assume-single-trace": True,
                "quiet": True,
                "ctf-version": ctf_version,
                "create-lttng-index": mode,
            },
        ),
    )

    metadata = (trace_dir / "metadata").read_bytes()
    assert expected_present in metadata
    assert expected_absent not in metadata
