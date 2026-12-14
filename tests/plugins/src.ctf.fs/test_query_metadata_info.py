# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import pathlib
import tempfile

import bt2
import pytest
import normand
import bt_tests_utils as btu


def test_non_map_params(src_ctf_comp_cls: bt2.SourceComponentClassConst):
    with btu.raises_bt2_error_with_causes(
        "top-level is not a map value", first_only=True
    ):
        bt2.QueryExecutor(src_ctf_comp_cls, "metadata-info").query()


@pytest.mark.parametrize("trace_name", ["succeed1", "lf-metadata", "crlf-metadata"])
def test_query_metadata_info(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, trace_name: str
):
    result = bt2.QueryExecutor(
        src_ctf_comp_cls,
        "metadata-info",
        {"path": str(btu.CTF_TRACES_DIR / "1/succeed" / trace_name)},
    ).query()
    assert isinstance(result, bt2.MapValueConst)

    assert not result["is-packetized"]

    expect_file = btu.this_src_dir(__file__) / f"metadata-info-{trace_name}.expect"

    assert (
        str(result["text"]).replace("\r\n", "\n").strip()
        == expect_file.read_text(encoding="utf-8").strip()
    )


def test_non_existent_trace_dir(src_ctf_comp_cls: bt2.SourceComponentClassConst):
    with tempfile.TemporaryDirectory() as empty_dir, btu.raises_bt2_error_with_causes(
        "No such file or directory", first_only=True
    ):
        bt2.QueryExecutor(
            src_ctf_comp_cls, "metadata-info", {"path": empty_dir}
        ).query()


def test_empty_metadata(src_ctf_comp_cls: bt2.SourceComponentClassConst):
    with btu.raises_bt2_error_with_causes("Metadata stream is empty", first_only=True):
        bt2.QueryExecutor(
            src_ctf_comp_cls,
            "metadata-info",
            {"path": str(btu.CTF_TRACES_DIR / "1/fail/empty-metadata")},
        ).query()


def test_invalid_metadata_path_in_error(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, tmp_path: pathlib.Path
):
    metadata_path = tmp_path / "metadata"
    metadata_path.write_bytes(
        normand.parse("""
        !le
        <beg>
        [0x75d11d57 : 32]      # magic
        00 * 16                # UUID
        [0 : 32]               # checksum
        [(end - beg) * 8 : 32] # content size
        [(end - beg) * 8 : 32] # packet size
        00 00 00               # compression, encryption, and checksum schemes
        02 00                  # unsupported 2.0 version
        <end>
    """).data
    )

    with btu.raises_bt2_error_with_causes(
        f'Error reading metadata file: path="{metadata_path}"'
    ):
        bt2.QueryExecutor(
            src_ctf_comp_cls, "metadata-info", {"path": str(tmp_path)}
        ).query()
