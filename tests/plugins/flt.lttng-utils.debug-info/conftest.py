# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import bt2
import pytest
import bt_tests_utils as btu


# Skips any test which uses this fixture if the `lttng-utils` plugin
# isn't available (the plugin is optional).
@pytest.fixture(scope="session")
def debug_info_comp_cls() -> bt2._FilterComponentClassConst:
    if not btu.plugin_is_available("lttng-utils"):
        pytest.skip("`lttng-utils` plugin isn't available")

    return btu.plugin_by_name("lttng-utils").filter_component_classes["debug-info"]
