#!/bin/bash
#
# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2023 EfficiOS, Inc.

exit_code=0

set -x

ruff format --diff . || exit_code=1
ruff check . || exit_code=1

exit $exit_code
