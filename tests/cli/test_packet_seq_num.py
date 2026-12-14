# SPDX-FileCopyrightText: 2015 Julien Desfossez <jdesfossez@efficios.com>
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import re
import typing

import pytest
import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


@pytest.mark.parametrize(
    "trace_name",
    ["no-lost", "no-lost-not-starting-at-0"],
)
def test_no_lost(trace_name: str):
    result = btu_cli.run_cli(
        [btu.CTF_TRACES_DIR / "1/packet-seq-num" / trace_name],
        check=True,
    )
    assert "WARNING: Tracer discarded" not in result.stderr


@pytest.mark.parametrize(
    ["trace_name", "expected_counts"],
    [
        ("2-lost-before-last", [2]),
        ("2-streams-lost-in-1", [2]),
        ("2-streams-lost-in-2", [2, 3, 1]),
    ],
)
def test_lost(trace_name: str, expected_counts: typing.List[int]):
    result = btu_cli.run_cli(
        [btu.CTF_TRACES_DIR / "1/packet-seq-num" / trace_name],
        check=True,
    )

    # Extract counts from warnings like:
    #
    #     WARNING: Tracer discarded 2 packets
    actual_counts = [
        int(m)
        for m in re.findall(r"WARNING: Tracer discarded (\d+) packet", result.stderr)
    ]

    assert actual_counts == expected_counts
