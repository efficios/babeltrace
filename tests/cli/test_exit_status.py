# SPDX-FileCopyrightText: 2019 EfficiOS Inc.
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import subprocess

import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


def _run_exit_status_test(case: str):
    return btu_cli.run_cli(
        ["-c", "src.test-exit-status.StatusSrc", btu_cli.CliParams({"case": case})],
        plugin_paths=[btu.this_src_dir(__file__)],
    )


class TestInterruptedGraph:
    @btu.class_fixture
    def cli_run(cls) -> "subprocess.CompletedProcess[str]":
        return _run_exit_status_test("INTERRUPTED")

    def test_exit_status(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.returncode == 2

    def test_stdout(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.stdout == ""


class TestErrorGraph:
    @btu.class_fixture
    def cli_run(cls) -> "subprocess.CompletedProcess[str]":
        return _run_exit_status_test("ERROR")

    def test_exit_status(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.returncode == 1

    def test_stdout(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.stdout == ""

    def test_stderr(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert "TypeError: Raising type error" in cli_run.stderr


class TestStopGraph:
    @btu.class_fixture
    def cli_run(cls) -> "subprocess.CompletedProcess[str]":
        return _run_exit_status_test("STOP")

    def test_exit_status(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.returncode == 0

    def test_stdout(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.stdout == ""

    def test_stderr(self, cli_run: "subprocess.CompletedProcess[str]"):
        assert cli_run.stderr == ""
