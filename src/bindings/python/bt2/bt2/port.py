# SPDX-License-Identifier: MIT
#
# Copyright (c) 2017 Philippe Proulx <pproulx@efficios.com>

import abc
import typing

from bt2 import object as bt2_object
from bt2 import native_bt

if typing.TYPE_CHECKING:
    from bt2 import connection as bt2_connection


def _bt2_connection():
    from bt2 import connection as bt2_connection

    return bt2_connection


def _create_from_const_ptr_and_get_ref(ptr, port_type):
    cls = _PORT_TYPE_TO_PYCLS.get(port_type)

    if cls is None:
        raise TypeError(f"unknown port type: {port_type}")

    return cls._create_from_ptr_and_get_ref(ptr)


def _create_self_from_ptr_and_get_ref(ptr, port_type):
    cls = _PORT_TYPE_TO_USER_PYCLS.get(port_type)

    if cls is None:
        raise TypeError(f"unknown port type: {port_type}")

    return cls._create_from_ptr_and_get_ref(ptr)


class PortConst(bt2_object._SharedObject):
    @staticmethod
    @abc.abstractmethod
    def _as_port_ptr(ptr):
        raise NotImplementedError

    @classmethod
    def _get_ref(cls, ptr):
        return native_bt.port_get_ref(cls._as_port_ptr(ptr))

    @classmethod
    def _put_ref(cls, ptr):
        return native_bt.port_put_ref(cls._as_port_ptr(ptr))

    @property
    def name(self) -> str:
        return native_bt.port_get_name(self._as_port_ptr(self._ptr))

    @property
    def connection(self) -> typing.Optional["bt2_connection.ConnectionConst"]:
        conn_ptr = native_bt.port_borrow_connection_const(self._as_port_ptr(self._ptr))

        if conn_ptr is None:
            return

        return _bt2_connection().ConnectionConst._create_from_ptr_and_get_ref(conn_ptr)

    @property
    def is_connected(self) -> bool:
        return self.connection is not None


class InputPortConst(PortConst):
    _as_port_ptr = staticmethod(native_bt.port_input_as_port_const)


class OutputPortConst(PortConst):
    _as_port_ptr = staticmethod(native_bt.port_output_as_port_const)


class _UserComponentPort(PortConst):
    @classmethod
    def _as_port_ptr(cls, ptr):
        return native_bt.self_component_port_as_port(cls._as_self_port_ptr(ptr))

    @property
    def connection(self) -> typing.Optional["bt2_connection.ConnectionConst"]:
        conn_ptr = native_bt.port_borrow_connection_const(self._as_port_ptr(self._ptr))

        if conn_ptr is None:
            return

        return _bt2_connection().ConnectionConst._create_from_ptr_and_get_ref(conn_ptr)

    @property
    def user_data(self) -> object:
        return native_bt.self_component_port_get_data(self._as_self_port_ptr(self._ptr))


class UserComponentInputPort(_UserComponentPort, InputPortConst):
    _as_self_port_ptr = staticmethod(
        native_bt.self_component_port_input_as_self_component_port
    )


class UserComponentOutputPort(_UserComponentPort, OutputPortConst):
    _as_self_port_ptr = staticmethod(
        native_bt.self_component_port_output_as_self_component_port
    )


_PORT_TYPE_TO_PYCLS = {
    native_bt.PORT_TYPE_INPUT: InputPortConst,
    native_bt.PORT_TYPE_OUTPUT: OutputPortConst,
}


_PORT_TYPE_TO_USER_PYCLS = {
    native_bt.PORT_TYPE_INPUT: UserComponentInputPort,
    native_bt.PORT_TYPE_OUTPUT: UserComponentOutputPort,
}
