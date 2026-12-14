# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing
import functools

import bt2
import pytest
import bt_tests_utils as btu


# Tests that a `flt.utils.trimmer` component rejects a `begin` or `end`
# date/time (UTC) of which the number of nanoseconds from origin is
# negative or doesn't fit a signed 64-bit integer.
@pytest.mark.parametrize(
    ["param_name", "date_time"],
    [
        pytest.param("begin", "1969-12-31 23:00", id="before-epoch-begin"),
        pytest.param("end", "1969-12-31 23:00:59.5", id="before-epoch-end"),
        pytest.param("begin", "1900-01-01", id="before-epoch-date"),
        pytest.param("end", "2262-04-11 23:47:17", id="after-max"),
    ],
)
def test_out_of_range(
    trimmer_comp_cls: bt2.FilterComponentClassConst,
    param_name: str,
    date_time: str,
):
    expected_msg = (
        "Cannot convert date/time to nanoseconds from origin (date/time before "
        f'the Unix epoch or after 2262?): param="{date_time}"'
    )

    with btu.raises_bt2_error_with_causes(expected_msg):
        bt2.Graph().add_component(
            trimmer_comp_cls, "flt", params={"gmt": True, param_name: date_time}
        )


# Tests that a `flt.utils.trimmer` component rejects a `begin` or `end`
# `[-]SEC[.NANO]` time of which the absolute value of the number of
# nanoseconds from origin doesn't fit a signed 64-bit integer, even
# when the number of seconds itself doesn't fit an unsigned
# 64-bit integer.
@pytest.mark.parametrize(
    ["param_name", "time"],
    [
        pytest.param("begin", "9223372037", id="sec-begin"),
        pytest.param("end", "-9223372037", id="neg-sec-end"),
        pytest.param("begin", "9223372036.854775808", id="sec-nano-begin"),
        pytest.param("end", "-9223372036.854775808", id="neg-sec-nano-end"),
        pytest.param("begin", "123456789012345678901234567890", id="many-digits-begin"),
        pytest.param(
            "end", "-123456789012345678901234567890.5", id="neg-many-digits-end"
        ),
    ],
)
def test_sec_out_of_range(
    trimmer_comp_cls: bt2.FilterComponentClassConst,
    param_name: str,
    time: str,
):
    expected_msg = f'Time is out of range (nanoseconds from origin): param="{time}"'

    with btu.raises_bt2_error_with_causes(expected_msg):
        bt2.Graph().add_component(trimmer_comp_cls, "flt", params={param_name: time})


# Tests that a `flt.utils.trimmer` component accepts the largest number
# of seconds from origin of which the number of nanoseconds from origin
# fits a signed 64-bit integer.
def test_secs_max(trimmer_comp_cls: bt2.FilterComponentClassConst):
    bt2.Graph().add_component(
        trimmer_comp_cls, "flt", params={"end": "9223372036.854775807"}
    )


class _BeforeEpochMsgIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        ec = typing.cast(bt2.EventClass, port.user_data)
        sc = ec.stream_class

        # The default clock class has an offset of -3600 seconds from
        # the Unix epoch, therefore this event message is at
        # 1969-12-31 23:00:00 UTC.
        self._msgs = self._gen_msgs(sc.trace_class().create_stream(sc), ec)

    def _gen_msgs(self, stream: bt2.Stream, ec: bt2.EventClass):
        yield self._create_stream_beginning_message(stream)
        yield self._create_event_message(ec, stream, 0)
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


class _BeforeEpochSrc(
    bt2.UserSourceComponent, message_iterator_class=_BeforeEpochMsgIter
):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        self._add_output_port(
            "out",
            self._create_trace_class()
            .create_stream_class(
                default_clock_class=self._create_clock_class(
                    frequency=1, offset=bt2.ClockOffset(-3600)
                )
            )
            .create_event_class(name="ev"),
        )


# Tests that a `flt.utils.trimmer` message iterator fails when it can't
# convert a `begin` or `end` time without a date to a number of
# nanoseconds from origin because the date of the first message is
# before the Unix epoch.
@pytest.mark.parametrize("param_name", ["begin", "end"])
def test_iter_before_epoch(
    trimmer_comp_cls: bt2.FilterComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
    param_name: str,
):
    graph = bt2.Graph()
    src_comp = graph.add_component(_BeforeEpochSrc, "src")
    flt_comp = graph.add_component(
        trimmer_comp_cls, "flt", params={"gmt": True, param_name: "12:00"}
    )
    sink_comp = graph.add_component(dummy_comp_cls, "sink")
    graph.connect_ports(src_comp.output_ports["out"], flt_comp.input_ports["in"])
    graph.connect_ports(flt_comp.output_ports["out"], sink_comp.input_ports["in"])

    expected_msg = (
        "Cannot convert date/time to nanoseconds from origin (date/time before "
        "the Unix epoch or after 2262?): date-time=1969-12-31T12:00:00.000000000"
    )

    with btu.raises_bt2_error_with_causes(expected_msg):
        graph.run()


# Number of seconds from the Unix epoch of 2040-01-01 00:00:00 UTC,
# which doesn't fit a signed 32-bit integer.
_SEC_2040 = 2_208_988_800


class _After2038MsgIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        ec = typing.cast(bt2.EventClass, port.user_data)
        sc = ec.stream_class
        stream = sc.trace_class().create_stream(sc)

        # Returns a new generator of the messages, used again when
        # seeking to the beginning.
        self._new_msgs = functools.partial(self._gen_msgs, stream, ec)
        self._msgs = self._new_msgs()

        # The trimmer message iterator seeks its upstream message
        # iterator to the beginning time
        config.can_seek_forward = True

    # The default clock class has an offset of `_SEC_2040` seconds
    # from the Unix epoch, therefore those event messages are at
    # 2040-01-01 00:00:00 and 13:00:00 UTC.
    def _gen_msgs(self, stream: bt2.Stream, ec: bt2.EventClass):
        yield self._create_stream_beginning_message(stream)
        yield self._create_event_message(ec, stream, 0)
        yield self._create_event_message(ec, stream, 13 * 3600)
        yield self._create_stream_end_message(stream)

    def _user_seek_beginning(self):
        self._msgs = self._new_msgs()

    def __next__(self):
        return next(self._msgs)


class _After2038Src(bt2.UserSourceComponent, message_iterator_class=_After2038MsgIter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        self._add_output_port(
            "out",
            self._create_trace_class()
            .create_stream_class(
                default_clock_class=self._create_clock_class(
                    frequency=1, offset=bt2.ClockOffset(_SEC_2040)
                )
            )
            .create_event_class(name="ev"),
        )


# Tests that a `flt.utils.trimmer` message iterator converts a `begin`
# time without a date to a number of nanoseconds from origin on the
# date of the first message (after 2038).
def test_iter_after_2038(trimmer_comp_cls: bt2.FilterComponentClassConst):
    msg_it = bt2.TraceCollectionMessageIterator(
        [bt2.ComponentSpec(_After2038Src)],
        [bt2.ComponentSpec(trimmer_comp_cls, params={"gmt": True, "begin": "12:00"})],
        plugin_set=btu.plugin_set(),
    )

    # Only the 2040-01-01 13:00:00 UTC event message remains
    assert [
        msg.default_clock_snapshot.ns_from_origin
        for msg in msg_it
        if isinstance(msg, bt2.EventMessageConst)
    ] == [(_SEC_2040 + 13 * 3600) * 1_000_000_000]
