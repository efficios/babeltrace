# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import enum
import pathlib
from typing import Any, Dict, Callable, Optional

import bt2
import pytest
import bt_tests_utils as btu


class _CompClsType(enum.Enum):
    SINK = "sink"
    FILTER = "filter"


_ParamsFunc = Callable[[pathlib.Path], Optional[Dict[str, Any]]]


def _no_params(tmp_path: pathlib.Path) -> None:
    return None


def _ctf_fs_sink_params(tmp_path: pathlib.Path) -> Dict[str, Any]:
    return {"path": str(tmp_path), "ctf-version": "1"}


# Returns a parameter set for test_unconnected_input_port() to test the
# component class named `comp_cls_name`, of type `comp_cls_type`, of
# the plugin named `plugin_name`.
#
# `params_func` creates the initialization parameters of the component
# from the temporary directory path of the test.
#
# The ID of the returned parameter set is the usual
# `TYPE.PLUGIN.COMP-CLS` notation, and the parameter set is skipped if
# the plugin isn't available.
def _param(
    plugin_name: str,
    comp_cls_type: _CompClsType,
    comp_cls_name: str,
    params_func: _ParamsFunc = _no_params,
):
    return pytest.param(
        plugin_name,
        comp_cls_type,
        comp_cls_name,
        params_func,
        id=f"{comp_cls_type.value}.{plugin_name}.{comp_cls_name}",
        marks=pytest.mark.skipif(
            not btu.plugin_is_available(plugin_name),
            reason=f"`{plugin_name}` plugin isn't available",
        ),
    )


# Tests that a component having a single input port returns an error,
# instead of failing a library precondition, when the graph runs while
# that input port isn't connected.
#
# A filter component creates its upstream message iterator when its own
# message iterator gets created, so connect its output port to a
# `sink.text.details` component to make this happen.
@pytest.mark.parametrize(
    ["plugin_name", "comp_cls_type", "comp_cls_name", "params_func"],
    [
        _param("text", _CompClsType.SINK, "pretty"),
        _param("text", _CompClsType.SINK, "details"),
        _param("utils", _CompClsType.SINK, "dummy"),
        _param("utils", _CompClsType.SINK, "counter"),
        _param("ctf", _CompClsType.SINK, "fs", _ctf_fs_sink_params),
        _param("utils", _CompClsType.FILTER, "trimmer"),
        _param("lttng-utils", _CompClsType.FILTER, "debug-info"),
    ],
)
def test_unconnected_input_port(
    plugin_name: str,
    comp_cls_type: _CompClsType,
    comp_cls_name: str,
    params_func: _ParamsFunc,
    tmp_path: pathlib.Path,
):
    plugin = btu.plugin_by_name(plugin_name)
    graph = bt2.Graph()

    if comp_cls_type == _CompClsType.SINK:
        graph.add_component(
            plugin.sink_component_classes[comp_cls_name],
            "comp",
            params=params_func(tmp_path),
        )
    else:
        assert comp_cls_type == _CompClsType.FILTER
        comp = graph.add_component(
            plugin.filter_component_classes[comp_cls_name],
            "comp",
            params=params_func(tmp_path),
        )
        sink = graph.add_component(
            btu.plugin_by_name("text").sink_component_classes["details"], "sink"
        )
        graph.connect_ports(comp.output_ports["out"], sink.input_ports["in"])

    with btu.raises_bt2_error_with_causes(
        'Single input port is not connected: port-name="in"', first_only=True
    ):
        graph.run()
