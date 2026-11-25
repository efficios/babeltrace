# SPDX-License-Identifier: MIT
#
# Copyright (c) 2017 Philippe Proulx <pproulx@efficios.com>

import typing

from bt2 import value as bt2_value
from bt2 import component as bt2_component
from bt2 import native_bt


def _is_source_comp_cls(comp_cls):
    if isinstance(comp_cls, bt2_component.SourceComponentClassConst):
        return True

    try:
        return issubclass(comp_cls, bt2_component.UserSourceComponent)
    except Exception:
        return False


def _is_filter_comp_cls(comp_cls):
    if isinstance(comp_cls, bt2_component.FilterComponentClassConst):
        return True

    try:
        return issubclass(comp_cls, bt2_component.UserFilterComponent)
    except Exception:
        return False


def _is_sink_comp_cls(comp_cls):
    if isinstance(comp_cls, bt2_component.SinkComponentClassConst):
        return True

    try:
        return issubclass(comp_cls, bt2_component.UserSinkComponent)
    except Exception:
        return False


class ComponentDescriptor:
    def __init__(
        self, component_class, params: bt2_component.ComponentParams = None, obj=None
    ):
        if (
            not _is_source_comp_cls(component_class)
            and not _is_filter_comp_cls(component_class)
            and not _is_sink_comp_cls(component_class)
        ):
            raise TypeError(
                f"'{component_class.__class__.__name__}' is not a component class"
            )

        base_cc_ptr = component_class._bt_component_class_ptr()

        if obj is not None and not native_bt.component_class_is_python(base_cc_ptr):
            raise ValueError("cannot pass a Python object to a non-Python component")

        self._comp_cls = component_class
        self._params = bt2_component._create_params_value(params)
        self._obj = obj

    @property
    def component_class(self):
        return self._comp_cls

    @property
    def params(self) -> typing.Optional[bt2_value.MapValue]:
        return self._params

    @property
    def obj(self):
        return self._obj
