# SPDX-FileCopyrightText: 2019-2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import re
import textwrap
import subprocess

import pytest
import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


@pytest.fixture(scope="module")
def cli_run() -> "subprocess.CompletedProcess[str]":
    return btu_cli.run_cli(
        ["list-plugins"],
        plugin_paths=[btu.this_src_dir(__file__)],
        check=True,
    )


# Extract the section for a specific plugin from the `list-plugins`
# command output.
#
# Returns the plugin header line plus `num_lines_after` lines.
def _extract_plugin_section(stdout: str, plugin_name: str, num_lines_after: int = 12):
    lines = stdout.split("\n")

    for i, line in enumerate(lines):
        if re.match(rf"^{re.escape(plugin_name)}:$", line):
            # Return the plugin header line plus the following lines
            end_idx = min(i + num_lines_after + 1, len(lines))
            return "\n".join(lines[i:end_idx])


def test_plugin_entry_present(cli_run: "subprocess.CompletedProcess[str]"):
    assert _extract_plugin_section(cli_run.stdout, "this-is-a-plugin") is not None, (
        "Entry for `this-is-a-plugin` not found in output"
    )


def test_plugin_entry_content(cli_run: "subprocess.CompletedProcess[str]"):
    section = _extract_plugin_section(cli_run.stdout, "this-is-a-plugin")
    assert section is not None, "Entry for `this-is-a-plugin` not found in output"

    expected = textwrap.dedent(f"""
        this-is-a-plugin:
          Path: {btu.this_src_dir(__file__)}/bt_plugin_list_plugins.py
          Version: 1.2.3bob
          Description: A plugin
          Author: Jorge Mario Bergoglio
          License: The license
          Provider: python
          Source component classes:
            'source.this-is-a-plugin.ThisIsASource'
          Filter component classes:
            'filter.this-is-a-plugin.ThisIsAFilter'
          Sink component classes:
            'sink.this-is-a-plugin.ThisIsASink'
        """).strip()

    assert section == expected
