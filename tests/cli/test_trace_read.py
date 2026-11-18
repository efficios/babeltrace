# SPDX-FileCopyrightText: 2013 Christian Babeux <christian.babeux@efficios.com>
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


def pytest_generate_tests(metafunc):
    if "fail_trace" in metafunc.fixturenames:
        traces = sorted((btu.CTF_TRACES_DIR / "1/fail").iterdir())
        metafunc.parametrize("fail_trace", traces, ids=[t.name for t in traces])


def test_fail_trace(fail_trace):
    assert btu_cli.run_cli([str(fail_trace)]).returncode != 0
