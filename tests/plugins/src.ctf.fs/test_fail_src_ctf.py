# SPDX-FileCopyrightText: 2019-2025 Efficios, Inc.
# SPDX-License-Identifier: GPL-2.0-only

import bt2
import pytest
import bt_tests_utils as btu


def test_ctf_2_trace_with_mip_0(ctf_traces_dir, src_ctf_comp_cls, dummy_comp_cls):
    with btu.raises_bt2_error_with_causes(
        "CTF 2 traces are not supported with MIP version 0", first_only=True
    ):
        btu.convert(
            bt2.ComponentSpec(
                src_ctf_comp_cls,
                params={"inputs": [str(ctf_traces_dir / "2/succeed/succeed1")]},
            ),
            btu.SinkComponentSpec(dummy_comp_cls),
            mip_version=0,
        )


@pytest.mark.parametrize(
    "metadata",
    [
        pytest.param(b"/* CTF 1.8 */\nthis is not TSDL;\n", id="ctf-1.8"),
        pytest.param(b"\x1e{\n  ,\n}\n", id="ctf-2"),
    ],
)
def test_invalid_metadata_path_in_error(
    tmp_path, src_ctf_comp_cls, dummy_comp_cls, metadata
):
    metadata_path = tmp_path / "metadata"
    metadata_path.write_bytes(metadata)

    with btu.raises_bt2_error_with_causes(
        "Failed to parse metadata stream file"
    ) as exc_info:
        btu.convert(
            bt2.ComponentSpec(src_ctf_comp_cls, params={"inputs": [str(tmp_path)]}),
            btu.SinkComponentSpec(dummy_comp_cls),
        )

    assert any(
        f'path="{btu.posix_path_str(metadata_path)}"'
        in btu.posix_path_str(cause.message)
        for cause in exc_info.value
    )
