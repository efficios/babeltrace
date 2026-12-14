# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict

import os
import typing

import bt2
import bt_tests_cli_utils as btu_cli

# This file defines source component classes to help verify the parameters, log
# levels, and Python objects passed to components. The `what` parameter defines
# what to report (see below).
#
# Whatever we report, we print it on stdout, prefixed with our class name. The
# tests capture that output: the CLI tests capture the CLI's stdout, while the
# Python tests capture their own, through pytest's `capsys` fixture.


# Reports what the `what` parameter of `params` requests for the
# component `comp`, which received the parameters `params` and the
# Python object `obj`.
def _report(comp: bt2.UserSourceComponent, params: bt2.MapValueConst, obj: object):
    what_param = str(params["what"])

    if what_param == "test-params":
        # Report the received parameters, filtering out those that don't
        # start with `test-`.
        what = btu_cli.cli_params_from_obj(
            {k: v for k, v in params.items() if k.startswith("test-")}
        )
    elif what_param == "log-level":
        # Report the received log level.
        what = comp.logging_level
    elif what_param == "python-obj":
        # Report the identity of the Python object we received, so that a
        # test can check that we received the exact object it passed.
        what = id(obj) if obj is not None else None
    else:
        raise AssertionError(f"unexpected `what` parameter: `{what_param}`")

    print(f"{comp.__class__.__name__}: {what}")


@bt2.plugin_component_class
class TestSourceA(
    bt2.UserSourceComponent, message_iterator_class=bt2.UserMessageIterator
):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        _report(self, params, obj)

    @staticmethod
    def _user_query(
        priv_query_exec: bt2.PrivateQueryExecutor,
        obj: str,
        params: typing.Optional[bt2.ValueConst],
        method_obj: object,
    ):
        # Match files starting with 'aaa'.

        if obj == "babeltrace.support-info":
            assert isinstance(params, bt2.MapValueConst)

            if str(params["type"]) != "file":
                return 0

            name = os.path.basename(str(params["input"]))

            if name.startswith("aaa"):
                return {"weight": 1, "group": "aaa"}
            else:
                return 0
        else:
            raise bt2.UnknownObject


@bt2.plugin_component_class
class TestSourceB(
    bt2.UserSourceComponent, message_iterator_class=bt2.UserMessageIterator
):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        _report(self, params, obj)

    @staticmethod
    def _user_query(
        priv_query_exec: bt2.PrivateQueryExecutor,
        obj: str,
        params: typing.Optional[bt2.ValueConst],
        method_obj: object,
    ):
        # Match files starting with 'bbb'.

        if obj == "babeltrace.support-info":
            assert isinstance(params, bt2.MapValueConst)

            if str(params["type"]) != "file":
                return 0

            name = os.path.basename(str(params["input"]))

            if name.startswith("bbb"):
                return {"weight": 1, "group": "bbb"}
            else:
                return 0
        else:
            raise bt2.UnknownObject


bt2.register_plugin(module_name=__name__, name="test")
