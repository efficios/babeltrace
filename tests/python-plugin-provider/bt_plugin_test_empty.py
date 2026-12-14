# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2026 EfficiOS Inc.
#

# pyright: strict

import bt2

bt2.register_plugin(
    __name__,
    "empty",
)
