# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import re
import pathlib

import bt2
import pytest
import bt_tests_utils as btu


# Tests that a `sink.ctf.fs` component writes the event of
# `src.trace-ir-test.AllFields` as a CTF trace which a `src.ctf.fs`
# component reads back.
#
# With MIP 0, the `sink.ctf.fs` component writes CTF 1.8, which only
# supports member names which are valid TSDL identifiers: the
# `src.trace-ir-test.AllFields` component uses `_` instead of `-` in its
# member names.
#
# With MIP 1, the `sink.ctf.fs` component writes CTF 2.
#
# The expectation file contains the `sink.text.details` output of the
# written trace, without its trace UUID, trace name, and stream name,
# and with `@UUID@` in place of the random UUID which, with CTF 2,
# prefixes the names of the members that the `sink.ctf.fs` component
# generates (for example, the length field of a dynamic array without a
# length field).
@pytest.mark.parametrize(
    "mip_version", [pytest.param(0, id="mip-0"), pytest.param(1, id="mip-1")]
)
def test_write_all_fields(
    sink_ctf_comp_cls: bt2.SinkComponentClassConst,
    all_fields_comp_cls: bt2.SourceComponentClassConst,
    mip_version: int,
    tmp_path: pathlib.Path,
):
    trace_dir = tmp_path / "trace"
    btu.convert(
        bt2.ComponentSpec(all_fields_comp_cls, {"underscore-names": mip_version == 0}),
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {
                "path": str(trace_dir),
                "assume-single-trace": True,
                "quiet": True,
                "ctf-version": "1" if mip_version == 0 else "2",
            },
        ),
        mip_version=mip_version,
    )
    btu.assert_output_matches(
        re.sub(
            r"[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}",
            "@UUID@",
            btu.convert_sink_text_details(
                trace_dir,
                details_params={
                    "with-uuid": False,
                    "with-trace-name": False,
                    "with-stream-name": False,
                },
                mip_version=mip_version,
            ),
        ),
        btu.this_src_dir(__file__) / f"all-fields-mip{mip_version}.expect",
    )
