# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import pathlib

import bt2
import pytest
import bt_tests_utils as btu

pytestmark = pytest.mark.needs_lttng_utils_plugin

# Names of the common traces which test_compare_common_ctf()
# doesn't test.
#
# Not tested at all instead of expected failures because some of them
# make the process abort.
_COMMON_SKIPS = {
    # `flt.lttng-utils.debug-info` adds debug information to the events
    # of this trace: see `test_succeed_debug_info.py`.
    "debug-info",
    # `flt.lttng-utils.debug-info` drops the count of discarded events
    # and packets messages.
    "disc-events-clk-count-1.mctf",
    "disc-events-clk-count-many.mctf",
    "disc-events-metar.mctf",
    "disc-events-no-clk.mctf",
    "disc-events-no-uid.mctf",
    "disc-events-no-uuid.mctf",
    "disc-events-rfc-3339-utc.mctf",
    "disc-events-utc-date-time.mctf",
    "disc-events-utc-time.mctf",
    "disc-events-uuid.mctf",
    "disc-pkts-clk-count-1.mctf",
    "disc-pkts-clk-count-many.mctf",
    "disc-pkts-no-clk.mctf",
    "disc-pkts-no-uid.mctf",
    "disc-pkts-no-uuid.mctf",
    "disc-pkts-utc-date-time.mctf",
    "disc-pkts-utc-time.mctf",
    "disc-pkts-uuid.mctf",
    "ev-disc-no-ts-begin-end",
    "multi-domains",
    # `flt.lttng-utils.debug-info` gets the data of an empty BLOB field,
    # which breaks a precondition.
    "dyn-blob-field-empty.mctf",
    "static-blob-field-empty.mctf",
}


# Tests that a `sink.text.details` component prints the same thing for
# each common trace with and without a
# `flt.lttng-utils.debug-info` component between the source and itself.
@pytest.mark.parametrize(
    ["trace_path", "mip_version"],
    [
        pytest.param(trace_path, combo.mip_version, id=f"{trace_path.name}-{combo.id}")
        for combo in btu.CTF_MIP_COMBOS
        for trace_path in sorted(
            (btu.CTF_TRACES_DIR / str(combo.ctf_version) / "succeed").iterdir()
        )
        if trace_path.name not in _COMMON_SKIPS
    ],
)
def test_compare_common_ctf(
    trace_path: pathlib.Path,
    mip_version: int,
    debug_info_comp_cls: bt2._FilterComponentClassConst,
):
    details_params: "btu.DetailsParams" = {
        # The component doesn't copy trace identifiers
        "with-uuid": False,
        "with-uid": False,
    }

    assert btu.convert_sink_text_details(
        trace_path,
        bt2.ComponentSpec(debug_info_comp_cls),
        details_params,
        mip_version,
    ) == btu.convert_sink_text_details(
        trace_path, details_params=details_params, mip_version=mip_version
    )
