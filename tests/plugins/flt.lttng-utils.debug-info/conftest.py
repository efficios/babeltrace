# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import bt2
import pytest
import bt_tests_utils as btu


@pytest.fixture(scope="session")
def debug_info_comp_cls() -> bt2._FilterComponentClassConst:
    plugin = btu.plugin_by_name("lttng-utils")
    assert plugin is not None
    return plugin.filter_component_classes["debug-info"]
