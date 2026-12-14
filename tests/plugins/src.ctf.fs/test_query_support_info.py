# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import pathlib

import bt2
import pytest
import bt_tests_utils as btu

_CTF_VERSIONS = [pytest.param(1, id="ctf-1.8"), pytest.param(2, id="ctf-2")]


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
def test_non_map_params(
    src_ctf_comp_cls: bt2.SourceComponentClassConst, ctf_version: int
):
    with btu.raises_bt2_error_with_causes(
        "top-level is not a map value", first_only=True
    ):
        bt2.QueryExecutor(src_ctf_comp_cls, "babeltrace.support-info").query()


@pytest.mark.parametrize("ctf_version", _CTF_VERSIONS)
@pytest.mark.parametrize(
    ["trace_subpath", "expected_group"],
    [
        pytest.param(
            "a/1/ust/pid/10352",
            "namespace: lttng.org,2009, name: , uid: 21cdfa5e-9a64-490a-832c-53aca6c101ba",
            id="10352-1",
        ),
        pytest.param(
            "a/2/ust/pid/10352",
            "namespace: lttng.org,2009, name: , uid: 21cdfa5e-9a64-490a-832c-53aca6c101ba",
            id="10352-2",
        ),
        pytest.param(
            "3/ust/pid/10352",
            "namespace: lttng.org,2009, name: , uid: 21cdfa5e-9a64-490a-832c-53aca6c101ba",
            id="10352-3",
        ),
        pytest.param(
            "a/1/ust/pid/10353",
            "namespace: lttng.org,2009, name: , uid: 83656eb1-b131-40e7-9666-c04ae279b58c",
            id="10353-1",
        ),
        pytest.param(
            "a/2/ust/pid/10353",
            "namespace: lttng.org,2009, name: , uid: 83656eb1-b131-40e7-9666-c04ae279b58c",
            id="10353-2",
        ),
        pytest.param(
            "3/ust/pid/10353",
            "namespace: lttng.org,2009, name: , uid: 83656eb1-b131-40e7-9666-c04ae279b58c",
            id="10353-3",
        ),
    ],
)
def test_with_uuid(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    ctf_version: int,
    trace_subpath: str,
    expected_group: str,
):
    # Test that the right group is reported for each trace
    result = bt2.QueryExecutor(
        src_ctf_comp_cls,
        "babeltrace.support-info",
        {
            "input": str(
                btu.CTF_TRACES_DIR
                / str(ctf_version)
                / "succeed/session-rotation"
                / trace_subpath
            ),
            "type": "directory",
        },
    ).query()
    assert isinstance(result, bt2.MapValueConst)
    assert str(result["group"]) == expected_group


def test_empty_metadata(src_ctf_comp_cls: bt2.SourceComponentClassConst):
    result = bt2.QueryExecutor(
        src_ctf_comp_cls,
        "babeltrace.support-info",
        {
            "input": str(btu.CTF_TRACES_DIR / "1/fail/empty-metadata"),
            "type": "directory",
        },
    ).query()

    assert isinstance(result, bt2.MapValueConst)
    assert result["weight"] == 0.0


@pytest.mark.parametrize(
    "metadata",
    [
        pytest.param(b"/* CTF 1.8 */\nthis is not TSDL;\n", id="ctf-1.8"),
        pytest.param(b"\x1e{\n  ,\n}\n", id="ctf-2"),
    ],
)
def test_invalid_metadata_path_in_error(
    src_ctf_comp_cls: bt2.SourceComponentClassConst,
    tmp_path: pathlib.Path,
    metadata: bytes,
):
    metadata_path = tmp_path / "metadata"
    metadata_path.write_bytes(metadata)

    with btu.raises_bt2_error_with_causes(
        f'Failed to parse metadata stream file: path="{metadata_path}"'
    ):
        bt2.QueryExecutor(
            src_ctf_comp_cls,
            "babeltrace.support-info",
            {"input": str(tmp_path), "type": "directory"},
        ).query()
