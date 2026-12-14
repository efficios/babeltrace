# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import bt2
import pytest
import bt_tests_utils as btu

# Test the deterministic behavior of the `src.ctf.fs` component versus
# the ordering of the given input paths.
#
# In presence of multiple copies of the same packet, we want it to pick
# the copy of the packet to read in a deterministic fashion.
#
# This test is written assuming the specific implementation of the
# `src.ctf.fs` component class, which sorts its input paths
# lexicographically.
#
# There are three traces (`a-corrupted`, `b-not-corrupted`, and
# `c-corrupted`) with the same UUID and the same packet, except that
# this packet is corrupted in `a-corrupted` and `c-corrupted`. In these
# cases, there is an event with an invalid id.  When reading these
# corrupted packets, we expect babeltrace to emit an error.
#
# When reading `a-corrupted` and `b-not-corrupted` together, the copy of
# the packet from `a-corrupted` is read, and `babeltrace2` exits with an
# error.
#
# When reading `b-not-corrupted` and `c-corrupted` together, the copy of
# the packet from `b-not-corrupted` is read, and `babeltrace2` executes
# successfully.


_TRACES_DIR = btu.CTF_TRACES_DIR / "1/deterministic-ordering"
_TRACE_B_NOT_CORRUPTED = _TRACES_DIR / "b-not-corrupted"
_TRACE_C_CORRUPTED = _TRACES_DIR / "c-corrupted"


# Trace with corrupted packet comes first lexicographically: expect
# a failure.
@pytest.mark.parametrize("order", ["ab", "ba"])
def test_expect_failure(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
    order: str,
):
    trace_a_corrupted = _TRACES_DIR / "a-corrupted"

    if order == "ab":
        inputs = [str(trace_a_corrupted), str(_TRACE_B_NOT_CORRUPTED)]
    else:
        inputs = [str(_TRACE_B_NOT_CORRUPTED), str(trace_a_corrupted)]

    with btu.raises_bt2_error_with_causes(
        "At 48 bits: no event record class exists with ID 255 within the data stream",
        first_only=True,
    ):
        btu.convert(
            bt2.ComponentSpec(src_ctf_comp_cls, params={"inputs": inputs}),
            btu.SinkComponentSpec(dummy_comp_cls),
        )


# Trace with non-corrupted packet comes first lexicographically: expect
# a success.
@pytest.mark.parametrize("order", ["bc", "cb"])
def test_expect_success(src_ctf_comp_cls: bt2.SourceComponentClassConst, order: str):
    if order == "bc":
        inputs = [str(_TRACE_B_NOT_CORRUPTED), str(_TRACE_C_CORRUPTED)]
    else:
        inputs = [str(_TRACE_C_CORRUPTED), str(_TRACE_B_NOT_CORRUPTED)]

    btu.convert_sink_text_details_test(
        bt2.ComponentSpec(src_ctf_comp_cls, params={"inputs": inputs}),
        _TRACES_DIR / "b-c.expect",
        details_params={
            "with-trace-name": False,
            "with-stream-name": False,
            "with-metadata": False,
            "compact": True,
        },
    )
