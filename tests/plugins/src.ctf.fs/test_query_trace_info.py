# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing

import bt2
import pytest
import bt_tests_utils as btu

_QUERY_OBJECT = "babeltrace.trace-infos"


# Runs the `babeltrace.trace-infos` query on `src_ctf_comp_cls` with the
# parameters `params`, asserts that the result contains a single trace
# info, and returns it.
def _query_single_trace_info(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, params: bt2.ComponentParams
):
    res = bt2.QueryExecutor(src_ctf_comp_cls, _QUERY_OBJECT, params).query()
    assert isinstance(res, bt2.ArrayValueConst)
    assert len(res) == 1
    trace_info = res[0]
    assert isinstance(trace_info, bt2.MapValueConst)
    return trace_info


# Returns the stream infos of the trace info `trace_info`.
def _stream_infos(trace_info: bt2.MapValueConst):
    stream_infos = trace_info["stream-infos"]
    assert isinstance(stream_infos, bt2.ArrayValueConst)
    maps: typing.List[bt2.MapValueConst] = []

    for stream_info in stream_infos:
        assert isinstance(stream_info, bt2.MapValueConst)
        maps.append(stream_info)

    return maps


# Returns the stream infos of the trace info `trace_info`, sorted by
# port name.
def _sorted_stream_infos(trace_info: bt2.MapValueConst):
    return sorted(_stream_infos(trace_info), key=lambda s: str(s["port-name"]))


# Returns the beginning and end timestamps of the `range-ns` entry of
# the stream info `stream_info`.
def _range_ns(stream_info: bt2.MapValueConst):
    range_ns = stream_info["range-ns"]
    assert isinstance(range_ns, bt2.MapValueConst)
    begin = range_ns["begin"]
    end = range_ns["end"]
    assert isinstance(begin, bt2.IntegerValueConst)
    assert isinstance(end, bt2.IntegerValueConst)
    return int(begin), int(end)


def test_non_map_params(src_ctf_comp_cls: bt2.SourceComponentClassConst):
    with btu.raises_bt2_error_with_causes(
        "top-level is not a map value", first_only=True
    ):
        bt2.QueryExecutor(src_ctf_comp_cls, _QUERY_OBJECT).query()


_CTF_VERSIONS = [pytest.param(1, id="ctf-1.8"), pytest.param(2, id="ctf-2")]


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
@pytest.mark.parametrize(
    ["offset_s", "offset_ns", "expected_offset"],
    [
        pytest.param(None, None, 0, id="no-offset"),
        pytest.param(2, None, 2000000000, id="offset-s"),
        pytest.param(None, 2, 2, id="offset-ns"),
        pytest.param(-2, -2, -2000000002, id="both-negative"),
    ],
)
def test_clock_class_offset(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    ctf_version: int,
    offset_s: typing.Optional[int],
    offset_ns: typing.Optional[int],
    expected_offset: int,
):
    params: typing.Dict[str, bt2.ConvertibleToValue] = {
        "inputs": [
            str(btu.CTF_TRACES_DIR / str(ctf_version) / "intersection/3eventsintersect")
        ]
    }

    if offset_s is not None:
        params["clock-class-offset-s"] = offset_s

    if offset_ns is not None:
        params["clock-class-offset-ns"] = offset_ns

    streams = _sorted_stream_infos(_query_single_trace_info(src_ctf_comp_cls, params))
    assert _range_ns(streams[0]) == (
        13515309000000000 + expected_offset,
        13515309000000100 + expected_offset,
    )
    assert _range_ns(streams[1]) == (
        13515309000000070 + expected_offset,
        13515309000000120 + expected_offset,
    )


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
@pytest.mark.parametrize(
    ["offset_s", "offset_ns"],
    [
        pytest.param(2**63 - 1, None, id="offset-s-max"),
        pytest.param(-(2**63), -1, id="offset-s-min-offset-ns-neg"),
    ],
)
def test_clock_class_offset_overflow(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    ctf_version: int,
    offset_s: int,
    offset_ns: typing.Optional[int],
):
    params = {
        "inputs": [
            str(btu.CTF_TRACES_DIR / str(ctf_version) / "intersection/3eventsintersect")
        ],
        "clock-class-offset-s": offset_s,
    }

    if offset_ns is not None:
        params["clock-class-offset-ns"] = offset_ns

    with btu.raises_bt2_error_with_causes(
        "Offset from origin of clock class doesn't fit: ",
        "doesn't fit a 64-bit signed integer",
    ):
        bt2.QueryExecutor(src_ctf_comp_cls, _QUERY_OBJECT, params).query()


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
@pytest.mark.parametrize(
    ["param_name", "param_value"],
    [
        pytest.param("clock-class-offset-s", "2", id="offset-s-string"),
        pytest.param("clock-class-offset-s", None, id="offset-s-none"),
        pytest.param("clock-class-offset-ns", "2", id="offset-ns-string"),
        pytest.param("clock-class-offset-ns", None, id="offset-ns-none"),
    ],
)
def test_clock_class_offset_wrong_type(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    ctf_version: int,
    param_name: str,
    param_value: typing.Optional[str],
):
    with btu.raises_bt2_error_with_causes(
        f"Error validating parameter `{param_name}`: unexpected type"
    ):
        bt2.QueryExecutor(
            src_ctf_comp_cls,
            _QUERY_OBJECT,
            {
                "inputs": [
                    str(
                        btu.CTF_TRACES_DIR
                        / str(ctf_version)
                        / "intersection/3eventsintersect"
                    )
                ],
                param_name: param_value,
            },
        ).query()


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
def test_port_name_trace_uuid_stream_class_id_no_stream_id(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, ctf_version: int
):
    trace_dir = btu.CTF_TRACES_DIR / str(ctf_version) / "intersection/3eventsintersect"
    streams = _sorted_stream_infos(
        _query_single_trace_info(src_ctf_comp_cls, {"inputs": [str(trace_dir)]})
    )
    assert len(streams) == 2

    for i, stream in enumerate(streams):
        expected = (
            "{name: ``, uid: `7afe8fbe-79b8-4f6a-bbc7-d0c782e7ddaf`} | 0 | "
            + btu.posix_path_str(trace_dir / f"test_stream_{i}")
        )
        assert btu.posix_path_str(str(stream["port-name"])) == expected


# This test only applies to CTF 1.8.
def test_port_name_trace_uuid_no_stream_class_id_no_stream_id(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
):
    trace_dir = btu.CTF_TRACES_DIR / "1/succeed/succeed1"
    streams = _sorted_stream_infos(
        _query_single_trace_info(src_ctf_comp_cls, {"inputs": [str(trace_dir)]})
    )
    assert len(streams) == 1
    expected = (
        "{name: ``, uid: `2a6422d0-6cee-11e0-8c08-cb07d7b3a564`} | 0 | "
        + btu.posix_path_str(trace_dir / "dummystream")
    )
    assert btu.posix_path_str(str(streams[0]["port-name"])) == expected


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
def test_trace_no_range(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, ctf_version: int
):
    # This trace has no `timestamp_begin` and `timestamp_end` in its
    # packet context. The `babeltrace.trace-infos` query should omit
    # the `range-ns` fields in the `trace` and `stream` data
    # structures.
    trace = _query_single_trace_info(
        src_ctf_comp_cls,
        {"inputs": [str(btu.CTF_TRACES_DIR / str(ctf_version) / "succeed/succeed1")]},
    )
    stream_infos = _stream_infos(trace)
    assert len(stream_infos) == 1
    assert "range-ns" not in trace
    assert "range-ns" not in stream_infos[0]


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
def test_trace_with_tracefile_rotation(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, ctf_version: int
):
    streams = _stream_infos(
        _query_single_trace_info(
            src_ctf_comp_cls,
            {
                "inputs": [
                    str(
                        btu.CTF_TRACES_DIR
                        / str(ctf_version)
                        / "succeed/lttng-tracefile-rotation/kernel"
                    )
                ]
            },
        )
    )
    assert len(streams) == 4

    # NOTE: the end timestamps are not the end timestamps found in the
    # index files, because fix_index_lttng_event_after_packet_bug()
    # changes them based on the time of the last event record in the
    # data stream.
    assert _range_ns(streams[0]) == (1571261795455986789, 1571261797582611840)
    assert _range_ns(streams[1]) == (1571261795456368232, 1571261797577754111)
    assert _range_ns(streams[2]) == (1571261795456748255, 1571261797577727795)
    assert _range_ns(streams[3]) == (1571261795457285142, 1571261797582522088)


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
@pytest.mark.parametrize(
    ["trace_name", "expected_begin", "expected_end"],
    [
        pytest.param(
            "lttng-event-after-packet",
            1565957300948091100,
            1565957302180016069,
            id="event-after-packet",
        ),
        pytest.param(
            "lttng-crash",
            1565891729288866738,
            1565891729293526525,
            id="lttng-crash",
        ),
    ],
)
def test_lttng_quirks(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    ctf_version: int,
    trace_name: str,
    expected_begin: int,
    expected_end: int,
):
    streams = _stream_infos(
        _query_single_trace_info(
            src_ctf_comp_cls,
            {
                "inputs": [
                    str(btu.CTF_TRACES_DIR / str(ctf_version) / "succeed" / trace_name)
                ]
            },
        )
    )
    assert len(streams) == 1
    assert _range_ns(streams[0]) == (expected_begin, expected_end)
