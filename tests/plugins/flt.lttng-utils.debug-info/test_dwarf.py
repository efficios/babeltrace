# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import pytest
import bt_tests_utils as btu


def _run_dwarf_test(arch: str, test_name: str):
    binary = btu.exe_path(btu.this_build_dir(__file__) / "dwarf-test.bin")

    if not binary.exists():
        pytest.skip("`dwarf-test.bin` Catch2 binary doesn't exist")

    btu.run(
        binary,
        [test_name],
        extra_env={"DWARF_DATA_DIR": str(btu.this_src_dir(__file__) / "bins" / arch)},
        check=True,
    )


_ARCHS = [
    "i386-linux-gnu",
    "powerpc-linux-gnu",
    "powerpc64le-linux-gnu",
    "x86-64-linux-gnu",
]


@pytest.mark.parametrize("arch", _ARCHS)
def test_dwarf_elf_without_dwarf(arch: str):
    _run_dwarf_test(
        arch,
        "ELF file without DWARF",
    )


@pytest.mark.parametrize("arch", _ARCHS)
def test_dwarf_elf_with_dwarf(arch: str):
    _run_dwarf_test(
        arch,
        "ELF file with DWARF",
    )
