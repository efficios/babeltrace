# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

import tempfile

import bt2
import pytest
import normand
import bt_tests_utils as btu


@pytest.fixture(scope="module")
def ctf_fs_comp_cls():
    return btu.plugin_by_name("ctf").source_component_classes["fs"]


def test_non_map_params(ctf_fs_comp_cls):
    with btu.raises_bt2_error_with_causes(
        "top-level is not a map value", first_only=True
    ):
        bt2.QueryExecutor(ctf_fs_comp_cls, "metadata-info").query()


@pytest.mark.parametrize("trace_name", ["succeed1", "lf-metadata", "crlf-metadata"])
def test_query_metadata_info(ctf_fs_comp_cls, ctf_traces_dir, trace_name):
    result = bt2.QueryExecutor(
        ctf_fs_comp_cls,
        "metadata-info",
        {"path": str(ctf_traces_dir / "1/succeed" / trace_name)},
    ).query()

    assert not result["is-packetized"]

    expect_file = btu.this_src_dir(__file__) / f"metadata-info-{trace_name}.expect"

    assert (
        str(result["text"]).replace("\r\n", "\n").strip()
        == expect_file.read_text(encoding="utf-8").strip()
    )


def test_non_existent_trace_dir(ctf_fs_comp_cls):
    with tempfile.TemporaryDirectory() as empty_dir:
        with btu.raises_bt2_error_with_causes(
            "No such file or directory", first_only=True
        ):
            bt2.QueryExecutor(
                ctf_fs_comp_cls, "metadata-info", {"path": empty_dir}
            ).query()


def test_empty_metadata(ctf_fs_comp_cls, ctf_traces_dir):
    with btu.raises_bt2_error_with_causes("Metadata stream is empty", first_only=True):
        bt2.QueryExecutor(
            ctf_fs_comp_cls,
            "metadata-info",
            {"path": str(ctf_traces_dir / "1/fail/empty-metadata")},
        ).query()


def test_invalid_metadata_path_in_error(ctf_fs_comp_cls, tmp_path):
    metadata_path = tmp_path / "metadata"
    metadata_path.write_bytes(normand.parse("""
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
    """).data)

    with btu.raises_bt2_error_with_causes(
        f'Error reading metadata file: path="{metadata_path}"'
    ):
        bt2.QueryExecutor(
            ctf_fs_comp_cls, "metadata-info", {"path": str(tmp_path)}
        ).query()
