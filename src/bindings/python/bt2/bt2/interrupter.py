# SPDX-License-Identifier: MIT
#
# Copyright (c) 2019 Philippe Proulx <pproulx@efficios.com>

from bt2 import error as bt2_error
from bt2 import object as bt2_object
from bt2 import native_bt


class Interrupter(bt2_object._SharedObject):
    @staticmethod
    def _get_ref(ptr):
        native_bt.interrupter_get_ref(ptr)

    @staticmethod
    def _put_ref(ptr):
        native_bt.interrupter_put_ref(ptr)

    def __init__(self):
        ptr = native_bt.interrupter_create()

        if ptr is None:
            raise bt2_error._MemoryError._create("cannot create interrupter object")

        self._init(ptr)

    @property
    def is_set(self) -> bool:
        return bool(native_bt.interrupter_is_set(self._ptr))

    def __bool__(self) -> bool:
        return self.is_set

    def set(self):
        native_bt.interrupter_set(self._ptr)

    def reset(self):
        native_bt.interrupter_reset(self._ptr)
