#!/bin/bash
#
# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2023 EfficiOS, Inc.

exit_code=0

# Only check files tracked by Git to avoid linting stray Python files
# lying around in the working tree.
#
# Pass `--force-exclude` so that Ruff still honors the exclusions of
# `pyproject.toml` for explicitly passed paths.
mapfile -d '' -t files < <(git ls-files -z -- '*.py' '*.py.in')

ruff format --force-exclude --diff -- "${files[@]}" || exit_code=1
ruff check --force-exclude -- "${files[@]}" || exit_code=1

exit $exit_code
