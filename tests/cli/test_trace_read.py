# SPDX-FileCopyrightText: 2013 Christian Babeux <christian.babeux@efficios.com>
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import pathlib

import pytest
import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


@pytest.mark.parametrize(
    "fail_trace",
    [
        pytest.param(trace_path, id=trace_path.name)
        for trace_path in sorted((btu.CTF_TRACES_DIR / "1/fail").iterdir())
    ],
)
def test_fail_trace(fail_trace: pathlib.Path):
    assert btu_cli.run_cli([str(fail_trace)]).returncode != 0
