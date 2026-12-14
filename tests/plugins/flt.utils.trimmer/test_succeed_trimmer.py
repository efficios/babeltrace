# SPDX-FileCopyrightText: 2019 Simon Marchi <simon.marchi@efficios.com>
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing
import functools

import bt2
import pytest
import bt_tests_utils as btu


# User data of the output port of a `_Src` component.
class _PortData(typing.NamedTuple):
    # Event classes of the two event messages
    ec1: bt2.EventClass
    ec2: bt2.EventClass

    # Whether or not to create packet messages
    with_pkt_msgs: bool

    # Whether or not the stream beginning/end messages have default
    # clock snapshots
    with_stream_msgs_cs: bool


class _MsgIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        port_data = typing.cast(_PortData, port.user_data)
        sc = port_data.ec1.stream_class
        stream = sc.trace_class().create_stream(sc)
        pkt = stream.create_packet() if port_data.with_pkt_msgs else None

        # Returns a new generator of the messages, used again when
        # seeking to the beginning.
        self._new_msgs = functools.partial(
            self._gen_msgs,
            stream,
            pkt,
            port_data.ec1,
            port_data.ec2,
            port_data.with_stream_msgs_cs,
        )
        self._msgs = self._new_msgs()
        config.can_seek_forward = True

    def _gen_msgs(
        self,
        stream: bt2.Stream,
        pkt: typing.Optional[bt2.Packet],
        ec1: bt2.EventClass,
        ec2: bt2.EventClass,
        with_stream_msgs_cs: bool,
    ):
        if with_stream_msgs_cs:
            yield self._create_stream_beginning_message(stream, 100)
        else:
            yield self._create_stream_beginning_message(stream)

        if pkt is not None:
            yield self._create_packet_beginning_message(pkt, 200)

        parent = pkt if pkt is not None else stream
        yield self._create_event_message(ec1, parent, 300)
        yield self._create_event_message(ec2, parent, 400)

        if pkt is not None:
            yield self._create_packet_end_message(pkt, 900)

        if with_stream_msgs_cs:
            yield self._create_stream_end_message(stream, 1000)
        else:
            yield self._create_stream_end_message(stream)

    def _user_seek_beginning(self):
        self._msgs = self._new_msgs()

    def __next__(self):
        return next(self._msgs)


class _Src(bt2.UserSourceComponent, message_iterator_class=_MsgIter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        tc = self._create_trace_class()
        with_pkt_msgs = bool(params["with-pkt-msgs"])

        # Use a clock class with an offset, so we can test with
        # beginning or end times smaller than this offset (in other
        # words, a time that it's not possible to represent with this
        # clock class).
        sc = tc.create_stream_class(
            default_clock_class=self._create_clock_class(
                frequency=1, offset=bt2.ClockOffset(10000)
            ),
            supports_packets=with_pkt_msgs,
            packets_have_beginning_default_clock_snapshot=with_pkt_msgs,
            packets_have_end_default_clock_snapshot=with_pkt_msgs,
        )

        self._add_output_port(
            "out",
            _PortData(
                sc.create_event_class(name="event 1"),
                sc.create_event_class(name="event 2"),
                with_pkt_msgs,
                bool(params["with-stream-msgs-cs"]),
            ),
        )


# Configuration of a `_Src` component.
class _SrcConfig(typing.NamedTuple):
    # Value of the `with-stream-msgs-cs` parameter
    with_stream_msgs_cs: bool

    # Value of the `with-pkt-msgs` parameter
    with_pkt_msgs: bool


# Trimming time range of a `flt.utils.trimmer` component.
class _TimeRange(typing.NamedTuple):
    # Value of the `begin` parameter (`None` means not set)
    begin: typing.Optional[str]

    # Value of the `end` parameter (`None` means not set)
    end: typing.Optional[str]


# Expected `sink.text.details` outputs organized by `_Src`
# configuration, and then by `flt.utils.trimmer` time range.
_EXPECTED = {
    # With stream message clock snapshots, with packet messages
    _SrcConfig(True, True): {
        _TimeRange(None, None): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("50", None): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10050", None): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10150", None): """
            [150 10,150,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10250", None): """
            [250 10,250,000,000,000] {0 0 0} Stream beginning
            [250 10,250,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10350", None): """
            [350 10,350,000,000,000] {0 0 0} Stream beginning
            [350 10,350,000,000,000] {0 0 0} Packet beginning
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10850", None): """
            [850 10,850,000,000,000] {0 0 0} Stream beginning
            [850 10,850,000,000,000] {0 0 0} Packet beginning
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("11050", None): "",
        _TimeRange(None, "11050"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10950"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [950 10,950,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10450"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [450 10,450,000,000,000] {0 0 0} Packet end
            [450 10,450,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10350"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [350 10,350,000,000,000] {0 0 0} Packet end
            [350 10,350,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10250"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [250 10,250,000,000,000] {0 0 0} Packet end
            [250 10,250,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10150"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [150 10,150,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10050"): "",
        _TimeRange(None, "50"): "",
    },
    # Without stream message clock snapshots, with packet messages
    _SrcConfig(False, True): {
        _TimeRange(None, None): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("50", None): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10050", None): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10150", None): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10250", None): """
            [250 10,250,000,000,000] {0 0 0} Stream beginning
            [250 10,250,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10350", None): """
            [350 10,350,000,000,000] {0 0 0} Stream beginning
            [350 10,350,000,000,000] {0 0 0} Packet beginning
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10850", None): """
            [850 10,850,000,000,000] {0 0 0} Stream beginning
            [850 10,850,000,000,000] {0 0 0} Packet beginning
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("11050", None): "",
        _TimeRange(None, "11050"): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange(None, "10950"): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [900 10,900,000,000,000] {0 0 0} Packet end
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange(None, "10450"): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [450 10,450,000,000,000] {0 0 0} Packet end
            [450 10,450,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10350"): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [350 10,350,000,000,000] {0 0 0} Packet end
            [350 10,350,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10250"): """
            [Unknown] {0 0 0} Stream beginning
            [200 10,200,000,000,000] {0 0 0} Packet beginning
            [250 10,250,000,000,000] {0 0 0} Packet end
            [250 10,250,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10150"): """
            [Unknown] {0 0 0} Stream beginning
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange(None, "10050"): """
            [Unknown] {0 0 0} Stream beginning
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange(None, "50"): """
            [Unknown] {0 0 0} Stream beginning
            [Unknown] {0 0 0} Stream end
        """,
    },
    # With stream message clock snapshots, without packet messages
    _SrcConfig(True, False): {
        _TimeRange(None, None): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("50", None): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10050", None): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10250", None): """
            [250 10,250,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10350", None): """
            [350 10,350,000,000,000] {0 0 0} Stream beginning
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("10850", None): """
            [850 10,850,000,000,000] {0 0 0} Stream beginning
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange("11050", None): "",
        _TimeRange(None, "11050"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [1000 11,000,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10950"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [950 10,950,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10450"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [450 10,450,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10350"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [350 10,350,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10250"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [250 10,250,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10150"): """
            [100 10,100,000,000,000] {0 0 0} Stream beginning
            [150 10,150,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10050"): "",
        _TimeRange(None, "50"): "",
    },
    # Without stream message clock snapshots, without packet messages
    _SrcConfig(False, False): {
        _TimeRange(None, None): """
            [Unknown] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("50", None): """
            [Unknown] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10050", None): """
            [Unknown] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("10350", None): """
            [350 10,350,000,000,000] {0 0 0} Stream beginning
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange("11050", None): "",
        _TimeRange(None, "11050"): """
            [Unknown] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [400 10,400,000,000,000] {0 0 0} Event `event 2` (1)
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange(None, "10350"): """
            [Unknown] {0 0 0} Stream beginning
            [300 10,300,000,000,000] {0 0 0} Event `event 1` (0)
            [350 10,350,000,000,000] {0 0 0} Stream end
        """,
        _TimeRange(None, "10150"): """
            [Unknown] {0 0 0} Stream beginning
            [Unknown] {0 0 0} Stream end
        """,
        _TimeRange(None, "50"): """
            [Unknown] {0 0 0} Stream beginning
            [Unknown] {0 0 0} Stream end
        """,
    },
}


# Test ID parts of the `_Src` configurations
_SRC_CONFIG_IDS = {
    _SrcConfig(True, True): "with-stream-cs-with-packets",
    _SrcConfig(True, False): "with-stream-cs-without-packets",
    _SrcConfig(False, True): "without-stream-cs-with-packets",
    _SrcConfig(False, False): "without-stream-cs-without-packets",
}


@pytest.mark.parametrize(
    ["src_config", "time_range"],
    [
        pytest.param(
            src_config,
            time_range,
            id=f"{_SRC_CONFIG_IDS[src_config]}-{time_range.begin}-to-{time_range.end}",
        )
        for src_config, time_ranges in _EXPECTED.items()
        for time_range in time_ranges
    ],
)
def test_trimming(
    trimmer_comp_cls: bt2.FilterComponentClassConst,
    src_config: _SrcConfig,
    time_range: _TimeRange,
):
    # Filter component spec (trimmer) if begin or end time is set
    trimmer_params: typing.Dict[str, bt2.ConvertibleToValue] = {}

    if time_range.begin is not None:
        trimmer_params["begin"] = time_range.begin

    if time_range.end is not None:
        trimmer_params["end"] = time_range.end

    btu.convert_sink_text_details_test(
        bt2.ComponentSpec(
            _Src,
            params={
                "with-stream-msgs-cs": src_config.with_stream_msgs_cs,
                "with-pkt-msgs": src_config.with_pkt_msgs,
            },
        ),
        _EXPECTED[src_config][time_range],
        bt2.ComponentSpec(
            trimmer_comp_cls,
            params=trimmer_params,
        ),
        details_params={"compact": True, "with-metadata": False},
    )
