..
   SPDX-FileCopyrightText: 2026 EfficiOS Inc.
   SPDX-License-Identifier: CC-BY-SA-4.0

.. include:: common.rst

.. _classes:

Instantiable classes
====================
Most classes of the :mod:`bt2` package wrap libbabeltrace2 objects
which only the library creates. You get such an object from another
object or as an argument, but never by "calling" its class yourself.
Calling such a class raises :exc:`TypeError`.

You can still use the name of such a class to check the type of an
object or in a type annotation:

.. code-block:: python

    if type(msg) is bt2.EventMessageConst:
        # ...

.. code-block:: python

    def print_int_field(field: bt2.IntegerFieldConst):
        # ...

You may instantiate the following classes:

Trace processing graph and query
    * :class:`bt2.Graph`
    * :class:`bt2.QueryExecutor`
    * :class:`bt2.Interrupter`
    * :class:`bt2.ComponentDescriptor`

Trace collection message iterator
    * :class:`bt2.TraceCollectionMessageIterator`
    * :class:`bt2.ComponentSpec`
    * :class:`bt2.AutoSourceComponentSpec`

Values
    * :class:`bt2.BoolValue`
    * :class:`bt2.UnsignedIntegerValue`
    * :class:`bt2.SignedIntegerValue`
    * :class:`bt2.RealValue`
    * :class:`bt2.StringValue`
    * :class:`bt2.ArrayValue`
    * :class:`bt2.MapValue`

Integer ranges
    * :class:`bt2.UnsignedIntegerRange`
    * :class:`bt2.SignedIntegerRange`
    * :class:`bt2.UnsignedIntegerRangeSet`
    * :class:`bt2.SignedIntegerRangeSet`

Clock class properties
    * :class:`bt2.ClockOffset`
    * :class:`bt2.ClockOrigin`

Exceptions which your component classes and message iterators may raise
    * :exc:`bt2.Stop`
    * :exc:`bt2.TryAgain`
    * :exc:`bt2.UnknownObject`

You may only *catch* the following exceptions, not instantiate them:

* :exc:`bt2.Error`, as well as its :exc:`bt2.MemoryError` and
  :exc:`bt2.OverflowError` subclasses
* :exc:`bt2.IncompleteUserClass`

To write your own component classes and message iterators, subclass the
following classes, but don't instantiate them directly:

* :class:`bt2.UserSourceComponent`
* :class:`bt2.UserFilterComponent`
* :class:`bt2.UserSinkComponent`
* :class:`bt2.UserMessageIterator`

The user component classes above share the :class:`bt2.UserComponent`
base class which you can use to check or annotate any user component
class:

.. code-block:: python

    def add_my_component(cls: typing.Type[bt2.UserComponent]):
        assert issubclass(cls, bt2.UserComponent)
        # ...
