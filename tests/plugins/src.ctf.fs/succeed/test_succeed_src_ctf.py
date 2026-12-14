# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import pathlib
import tempfile

import bt2
import pytest
import bt_tests_utils as btu

_EXPECT_DIR = btu.this_src_dir(__file__)


def _find_expect_file(test_name: str, ctf_version: int, mip_version: int):
    # Try different naming patterns in order of specificity
    candidates = [
        (_EXPECT_DIR / f"trace-{test_name}-ctf{ctf_version}-mip{mip_version}.expect"),
        _EXPECT_DIR / f"trace-{test_name}-ctf{ctf_version}.expect",
        _EXPECT_DIR / f"trace-{test_name}-mip{mip_version}.expect",
        _EXPECT_DIR / f"trace-{test_name}.expect",
    ]

    for candidate in candidates:
        if candidate.exists():
            return candidate

    raise FileNotFoundError(
        f"Could not find expectation file for test `{test_name}`, CTF `{ctf_version}`, MIP `{mip_version}`"
    )


# Test for generated trace using the `gen-trace-simple` binary.
def test_generated_trace_simple(tmp_path: pathlib.Path):
    trace_dir = tmp_path / "trace"
    trace_dir.mkdir()

    # Generate trace using `gen-trace-simple.bin`
    btu.run(
        btu.this_build_dir(__file__) / "gen-trace-simple.bin",
        [str(trace_dir)],
        check=True,
    )

    # Validate contents
    btu.convert_sink_text_details_test(
        trace_dir,
        _EXPECT_DIR / "trace-simple.expect",
        details_params={
            "with-trace-name": False,
            "with-stream-name": False,
            "with-uuid": False,
            "with-uid": False,
        },
    )


# Traces which exist in both CTF 1.8 and CTF 2, tested with each valid
# CTF/MIP combination.
_MULTI_CTF_VERSION_TRACE_NAMES = [
    "smalltrace",
    "2packets",
    "barectf-event-before-packet",
    "session-rotation",
    "lttng-tracefile-rotation",
    "array-align-elem",
    "struct-array-align-elem",
    "meta-ctx-sequence",
]


@pytest.mark.parametrize(
    ["trace_name", "ctf_version", "mip_version"],
    [
        pytest.param(trace_name, *combo, id=f"{trace_name}-{combo.id}")
        for trace_name in _MULTI_CTF_VERSION_TRACE_NAMES
        for combo in btu.CTF_MIP_COMBOS
    ]
    + [
        # Traces which exist in a single CTF version
        pytest.param(
            "meta-clk-cls-before-trace-cls",
            2,
            1,
            id="meta-clk-cls-before-trace-cls-ctf-2-mip-1",
        ),
        pytest.param("def-clk-freq", 1, 0, id="def-clk-freq-ctf-1.8-mip-0"),
        pytest.param("def-clk-freq", 1, 1, id="def-clk-freq-ctf-1.8-mip-1"),
    ],
)
def test_trace(trace_name: str, ctf_version: int, mip_version: int):
    btu.convert_sink_text_details_test(
        btu.CTF_TRACES_DIR / str(ctf_version) / "succeed" / trace_name,
        _find_expect_file(trace_name, ctf_version, mip_version),
        details_params={"with-trace-name": False, "with-stream-name": False},
        mip_version=mip_version,
    )


# Test for packetized metadata with trailing byte.
def test_meta_trailing_byte(
    dummy_comp_cls: bt2.SinkComponentClassConst, capfd: "pytest.CaptureFixture[str]"
):
    btu.convert(
        bt2.AutoSourceComponentSpec(
            btu.CTF_TRACES_DIR / "1/succeed/meta-trailing-byte",
            logging_level=bt2.LoggingLevel.WARNING,
        ),
        btu.SinkComponentSpec(dummy_comp_cls),
    )

    assert (
        "Remaining buffer isn't large enough to hold a packet header"
        in capfd.readouterr().err
    )


# Test that packet end messages are correctly emitted for traces with
# event records occurring after the packet end timestamp.
@pytest.mark.parametrize(["ctf_version", "mip_version"], btu.CTF_MIP_PARAMS)
@pytest.mark.parametrize("trace_name", ["lttng-event-after-packet", "lttng-crash"])
def test_packet_end(
    details_comp_cls: bt2.SinkComponentClassConst,
    trace_name: str,
    ctf_version: int,
    mip_version: int,
):
    with tempfile.TemporaryDirectory(prefix="bt-test-packet-end-") as temp_dir:
        temp_path = pathlib.Path(temp_dir) / "output.txt"

        btu.convert(
            btu.CTF_TRACES_DIR / str(ctf_version) / "succeed" / trace_name,
            btu.SinkComponentSpec(
                details_comp_cls,
                {
                    "path": str(temp_path),
                    "with-trace-name": False,
                    "with-stream-name": False,
                    "with-metadata": False,
                    "compact": True,
                    "color": "never",
                },
            ),
            mip_version=mip_version,
        )

        # Filter only `Packet end` lines from output
        filtered_output = "\n".join(
            line
            for line in temp_path.read_text(encoding="utf-8").splitlines()
            if "Packet end" in line
        )

        expected = (
            _find_expect_file(trace_name, ctf_version, mip_version)
            .read_text(encoding="utf-8")
            .strip()
        )

        assert filtered_output.strip() == expected


# Test for clock offset going back in time (generated from
# `.mctf` files).
def test_clock_offset_goes_back_in_time():
    mctf_dir = _EXPECT_DIR / "clock-offset-goes-back-in-time"
    btu.convert_sink_text_details_test(
        [
            mctf_dir / "chunk1.mctf",
            mctf_dir / "chunk2.mctf",
        ],
        _EXPECT_DIR / "trace-clock-offset-goes-back-in-time.expect",
        details_params={"with-stream-name": False},
    )


# Test for packets of which the content length isn't a multiple of
# 8 bits, but the total length is.
@pytest.mark.parametrize(["ctf_version", "mip_version"], btu.CTF_MIP_PARAMS)
def test_pkt_content_len_not_multiple_of_8(ctf_version: int, mip_version: int):
    ctf_version_str = "1.8" if ctf_version == 1 else "2"

    btu.convert_sink_text_details_test(
        _EXPECT_DIR / f"ctf-{ctf_version_str}-pkt-content-len-not-multiple-of-8.mctf",
        _EXPECT_DIR / "trace-pkt-content-len-not-multiple-of-8.expect",
        details_params={"with-trace-name": False, "with-stream-name": False},
        mip_version=mip_version,
    )


# Test the `force-clock-class-origin-unix-epoch` parameter with
# two traces.
@pytest.mark.parametrize(["ctf_version", "mip_version"], btu.CTF_MIP_PARAMS)
def test_force_origin_unix_epoch(ctf_version: int, mip_version: int):
    btu.convert_sink_text_details_test(
        [
            bt2.AutoSourceComponentSpec(
                btu.CTF_TRACES_DIR / str(ctf_version) / "succeed/2packets",
                params={"force-clock-class-origin-unix-epoch": True},
            ),
            bt2.AutoSourceComponentSpec(
                str(
                    btu.CTF_TRACES_DIR
                    / str(ctf_version)
                    / "succeed/barectf-event-before-packet"
                ),
                params={"force-clock-class-origin-unix-epoch": True},
            ),
        ],
        _find_expect_file(
            "2packets-barectf-event-before-packet", ctf_version, mip_version
        ),
        details_params={
            "with-trace-name": False,
            "with-stream-name": False,
            "with-metadata": True,
            "compact": True,
        },
        mip_version=mip_version,
    )
