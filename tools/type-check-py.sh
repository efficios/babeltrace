#!/bin/bash
#
# SPDX-License-Identifier: GPL-2.0-only
#
# SPDX-FileCopyrightText: 2026 EfficiOS, Inc.

# Runs Pyright on all the Python files marked as strictly typed
# (`# pyright: strict`).
#
# Set the `PYRIGHT` environment variable to override the command to run,
# possibly with arguments (for example, `npx pyright@1.1.414`).
#
# Any argument is passed as is to Pyright.

set -eu -o pipefail

read -ra pyright <<< "${PYRIGHT:-pyright}"

cd "$(git rev-parse --show-toplevel)"
mapfile -d '' files < <(git grep -lz 'pyright: strict' -- '*.py')
exec "${pyright[@]}" "$@" "${files[@]}"
