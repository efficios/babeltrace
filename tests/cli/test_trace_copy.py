# SPDX-FileCopyrightText: 2017 Julien Desfossez <jdesfossez@efficios.com>
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing
import pathlib

import pytest
import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli

# (CTF version, trace name) pairs of the succeed traces which contain
# no events: copying them leaves nothing to compare.
_EMPTY_TRACES = {
    (1, "event-header-ts-packet-context-no-ts"),
    (1, "meta-ctx-sequence"),
    (1, "succeed4"),
    (2, "meta-clk-cls-before-trace-cls"),
    (2, "meta-ctx-sequence"),
}

# (CTF version, trace name) pairs of the succeed traces which make
# `sink.ctf.fs` abort.
_ABORTING_TRACES = {
    # `sink.ctf.fs` aborts when destroying a BLOB field class.
    (2, "dyn-blob-field-empty.mctf"),
    (2, "dyn-blob-field-with-len.mctf"),
    (2, "static-blob-field.mctf"),
    (2, "static-blob-field-empty.mctf"),
    # `sink.ctf.fs` hits an assertion in jsonOptFcFromFs() when
    # translating an option field class with a boolean selector field.
    (2, "option-field-bool-sel-disabled.mctf"),
    (2, "option-field-bool-sel-enabled.mctf"),
}


# Checks if the trace output has duplicate timestamps.
#
# Timestamps are in the first column (for example, `[123:456]`).
#
# Returns `True` if there are duplicate timestamps.
def _has_duplicate_timestamps(output_lines: typing.List[str]):
    if not output_lines:
        return False

    # Only check if output starts with timestamp format
    if not output_lines[0].startswith("["):
        return False

    # Extract timestamps (first column)
    timestamps: typing.List[str] = []

    for line in output_lines:
        parts = line.split()

        if parts:
            timestamps.append(parts[0])

    # Check for duplicates by comparing unique count to total count
    return len(set(timestamps)) != len(timestamps)


# Tests that copying a trace with `sink.ctf.fs` produces an
# identical trace.
#
# For each CTF version and each non-empty success trace:
#
# 1. Read original trace with `--no-delta`, capture output, and make
#    sure it's not empty.
# 2. Check for duplicate timestamps; if found, sort output for comparison.
# 3. Copy trace using `sink.ctf.fs`.
# 4. Read copied trace with `--no-delta` and compare with original.
@pytest.mark.parametrize(
    ["ctf_version", "trace_path"],
    [
        pytest.param(
            ctf_version,
            trace_path,
            id=f"{trace_path.name}-ctf-{'1.8' if ctf_version == 1 else '2'}",
        )
        for ctf_version in (1, 2)
        for trace_path in sorted(
            (btu.CTF_TRACES_DIR / str(ctf_version) / "succeed").iterdir()
        )
        if (ctf_version, trace_path.name) not in _EMPTY_TRACES | _ABORTING_TRACES
    ],
)
def test_trace_copy(
    ctf_version: int,
    trace_path: pathlib.Path,
    tmp_path: pathlib.Path,
):
    # Read original trace with `--no-delta`
    orig_result = btu_cli.run_cli(
        ["--no-delta", trace_path],
        check=True,
    )

    orig_output = orig_result.stdout
    orig_lines = orig_output.strip().split("\n") if orig_output.strip() else []

    # An empty trace belongs to `_EMPTY_TRACES`
    assert orig_lines, f"`{trace_path.name}` is empty: add it to `_EMPTY_TRACES`"

    # Check for duplicate timestamps and sort if needed
    needs_sorting = _has_duplicate_timestamps(orig_lines)

    if needs_sorting:
        orig_lines = sorted(orig_lines)

    # Copy trace using `sink.ctf.fs`
    btu_cli.run_cli(
        [
            trace_path,
            "-c",
            "sink.ctf.fs",
            btu_cli.CliParams({"path": str(tmp_path), "ctf-version": str(ctf_version)}),
        ],
        check=True,
    )

    # Read copied trace with `--no-delta` and compare
    copied_result = btu_cli.run_cli(
        ["--no-delta", tmp_path],
        check=True,
    )
    copied_output = copied_result.stdout
    copied_lines = copied_output.strip().split("\n") if copied_output.strip() else []

    if needs_sorting:
        copied_lines = sorted(copied_lines)

    # Compare original and copied trace output
    assert orig_lines == copied_lines
