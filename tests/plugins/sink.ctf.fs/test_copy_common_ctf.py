# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import pathlib
from typing import Set, Tuple, Union

import bt2
import pytest
import bt_tests_utils as btu

# (trace name, written CTF versions) pairs of the common traces which
# test_copy_common_ctf() doesn't test.
#
# The second item of a pair is either a single CTF version or a tuple of
# CTF versions.
#
# Not tested at all instead of expected failures because some of them
# make the process abort.
_COPY_SKIPS: Set[Tuple[str, Union[int, Tuple[int, ...]]]] = {
    # Without any message, a `sink.ctf.fs` component doesn't write a
    # trace which may be read back.
    ("meta-clk-cls-before-trace-cls", 2),
    ("meta-ctx-sequence", (1, 2)),
    ("succeed4", (1, 2)),
    # A `sink.ctf.fs` component writes CTF 1.8 traces with random UUIDs,
    # which the muxer uses to order the messages of traces having the
    # same name: the order may differ from that of the original ones.
    ("multi-domains", 1),
    ("session-rotation", 1),
    # `sink.ctf.fs` aborts when destroying a BLOB field class.
    ("dyn-blob-field-empty.mctf", 2),
    ("dyn-blob-field-with-len.mctf", 2),
    ("static-blob-field.mctf", 2),
    ("static-blob-field-empty.mctf", 2),
    # `sink.ctf.fs` hits an assertion in jsonOptFcFromFs() when
    # translating an option field class with a boolean selector field.
    ("option-field-bool-sel-disabled.mctf", 2),
    ("option-field-bool-sel-enabled.mctf", 2),
    # `sink.text.details` negates `INT64_MIN` when formatting it, which
    # is undefined behaviour (UBSan aborts).
    ("sint-field-dec-w64-neg-9223372036854775808.mctf", (1, 2)),
    # `sink.ctf.fs` writes the EMF URI of an event class as the
    # `emf-uri` attribute, which `src.ctf.fs` reads back as a
    # user attribute.
    ("event-info-emf-uri.mctf", 2),
}

# Names of the common traces of which test_copy_common_ctf() doesn't
# compare the metadata: they declare classes without any instance, which
# a `sink.ctf.fs` component doesn't write.
_NO_METADATA_COMPARISON = {
    "lttng-tracefile-rotation",
    "multi-domains",
    "session-rotation",
}

# (read CTF version, written CTF version) pairs which
# test_copy_common_ctf() tests.
#
# A CTF 2 trace requires MIP 1, with which a `sink.ctf.fs` component may
# only write CTF 2.
_IN_OUT_CTF_VERSIONS = [(1, 1), (1, 2), (2, 2)]


# Returns the CTF version string, for a test ID, of the major CTF
# version `major_version`.
def _ctf_version_str(major_version: int):
    return "1.8" if major_version == 1 else "2"


# Returns whether or not `_COPY_SKIPS` contains the trace named
# `trace_name` written as CTF `out_ctf_version`.
def _is_skipped(trace_name: str, out_ctf_version: int):
    for name, versions in _COPY_SKIPS:
        if not isinstance(versions, tuple):
            versions = (versions,)

        if name == trace_name and out_ctf_version in versions:
            return True

    return False


# Returns what a `sink.text.details` component writes when reading the
# trace `trace_path` (see btu.convert_sink_text_details()), without
# what a `sink.ctf.fs` component is known to change.
#
# `with_metadata` is the value of the `with-metadata` parameter of the
# component, and `with_uids` that of both its `with-uuid` and `with-uid`
# parameters.
def _details(trace_path: pathlib.Path, with_metadata: bool, with_uids: bool):
    output = btu.convert_sink_text_details(
        trace_path,
        details_params={
            "with-metadata": with_metadata,
            "with-uuid": with_uids,
            "with-uid": with_uids,
            "with-trace-name": False,
            "with-stream-name": False,
        },
    )

    # A `sink.ctf.fs` component always writes the packet context field
    # class member which makes a stream class support
    # discarded packets.
    return [
        line
        for line in output.splitlines()
        if not line.lstrip().startswith(
            (
                "Supports discarded packets:",
                "Discarded packets have default clock snapshots:",
            )
        )
    ]


# Tests that a `sink.ctf.fs` component writing a common trace as CTF
# `out_ctf_version` produces an equivalent trace.
@pytest.mark.parametrize(
    ["trace_path", "out_ctf_version"],
    [
        pytest.param(
            trace_path,
            out_ctf_version,
            id=f"{trace_path.name}-ctf-{_ctf_version_str(in_ctf_version)}-to-ctf-{_ctf_version_str(out_ctf_version)}",
        )
        for in_ctf_version, out_ctf_version in _IN_OUT_CTF_VERSIONS
        for trace_path in sorted(
            (btu.CTF_TRACES_DIR / str(in_ctf_version) / "succeed").iterdir()
        )
        if not _is_skipped(trace_path.name, out_ctf_version)
    ],
)
def test_copy_common_ctf(
    trace_path: pathlib.Path,
    out_ctf_version: int,
    tmp_path: pathlib.Path,
    sink_ctf_comp_cls: bt2._SinkComponentClassConst,
):
    out_trace_dir = tmp_path / "out-trace"
    btu.convert(
        trace_path,
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {
                "path": str(out_trace_dir),
                "quiet": True,
                "ctf-version": str(out_ctf_version),
            },
        ),
    )

    with_metadata = trace_path.name not in _NO_METADATA_COMPARISON

    # A `sink.ctf.fs` component only keeps the UIDs with CTF 2: it
    # writes CTF 1.8 traces with random UUIDs.
    with_uids = out_ctf_version == 2

    assert _details(out_trace_dir, with_metadata, with_uids) == _details(
        trace_path, with_metadata, with_uids
    )
