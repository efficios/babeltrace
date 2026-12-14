# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict

import typing

import bt2
import bt_tests_cli_utils as btu_cli


@bt2.plugin_component_class
class SourceWithQueryThatPrintsParams(
    bt2.UserSourceComponent, message_iterator_class=bt2.UserMessageIterator
):
    @classmethod
    def _user_query(
        cls,
        executor: bt2.PrivateQueryExecutor,
        obj: str,
        params: typing.Optional[bt2.ValueConst],
        method_obj: object,
    ):
        if obj == "please-fail":
            raise ValueError("catastrophic failure")

        return f"{obj}:{btu_cli.cli_params_from_obj(params)}"


bt2.register_plugin(__name__, "query")
