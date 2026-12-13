# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict, reportMissingTypeStubs=false, reportPrivateUsage=false

import re
import typing

import bt2
import pytest

_RetT = typing.TypeVar("_RetT")
_MsgT = typing.TypeVar("_MsgT", bound=bt2.MessageConst)
_KeyT = typing.TypeVar("_KeyT")


# Run callable `func` in the context of the __init__() method of a component.
#
# The callable is passed the component being initialized.
#
# Returns the value returned by `func`.
def run_in_component_init(
    mip_version: int, func: typing.Callable[[bt2.UserSinkComponent], _RetT]
) -> _RetT:
    class MySink(bt2.UserSinkComponent):
        def __init__(
            self,
            config: bt2.UserSinkComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            results.append(func(self))

        def _user_consume(self):
            pass

    g = bt2.Graph(mip_version)
    results: typing.List[_RetT] = []
    g.add_component(MySink, "comp")

    # We deliberately pop the result out of `results` instead of only
    # reading it.
    #
    # The MySink.__init__() context stays alive until the end of the
    # program, so if `results` were to still contain our result, it
    # would contribute an unexpected reference to the reference count of
    # the result, from the point of view of the user of this function.
    # It would then affect destruction tests, for example, which want to
    # test what happens when the reference count of a Python object
    # reaches zero.
    assert len(results) == 1
    return results.pop()


# Creates and returns a fresh, default trace class with the MIP version
# `mip_version`.
def create_tc(mip_version: int) -> bt2.TraceClass:
    def f(comp_self: bt2.UserSinkComponent):
        return comp_self._create_trace_class()

    return run_in_component_init(mip_version, f)


# All the MIP versions, from 0 to the maximal one.
mip_versions = list(range(bt2.get_maximal_mip_version() + 1))


# Creates non-const and const messages of all the types, and returns a
# dictionary which maps each message type to its message.
def _get_all_msg_types():
    class MyIter(bt2.UserMessageIterator):
        def __init__(
            self,
            config: bt2.MessageIteratorConfiguration,
            self_output_port: bt2.UserComponentOutputPort,
        ):
            packet, event_class = typing.cast(
                typing.Tuple[bt2.Packet, bt2.EventClass], self_output_port.user_data
            )
            self._msgs = self._gen_msgs(packet, event_class)

        def _gen_msgs(self, packet: bt2.Packet, event_class: bt2.EventClass):
            stream = packet.stream
            yield self._create_stream_beginning_message(stream)
            yield self._create_packet_beginning_message(packet)

            msg = self._create_event_message(event_class, packet, 789)
            payload_field = msg.event.payload_field
            specific_context_field = msg.event.specific_context_field
            common_context_field = msg.event.common_context_field
            assert payload_field is not None
            assert specific_context_field is not None
            assert common_context_field is not None
            payload_field["giraffe"] = 1
            specific_context_field["ant"] = -1
            common_context_field["cpu_id"] = 1
            yield msg

            yield self._create_packet_end_message(packet)
            yield self._create_stream_end_message(stream)

        def __next__(self):
            msg = next(self._msgs)
            non_const_msgs.append(msg)
            return msg

    class MySrc(bt2.UserSourceComponent, message_iterator_class=MyIter):
        def __init__(
            self,
            config: bt2.UserSourceComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            tc = self._create_trace_class(
                user_attributes={"a-trace-class-attribute": 1}
            )

            sc = tc.create_stream_class(
                default_clock_class=self._create_clock_class(
                    frequency=1000, user_attributes={"a-clock-class-attribute": 1}
                ),
                event_common_context_field_class=tc.create_structure_field_class(
                    members=(("cpu_id", tc.create_signed_integer_field_class(8)),)
                ),
                packet_context_field_class=tc.create_structure_field_class(
                    members=(("something", tc.create_unsigned_integer_field_class(8)),)
                ),
                supports_packets=True,
                user_attributes={"a-stream-class-attribute": 1},
            )

            trace = tc(
                environment={"patate": 12}, user_attributes={"a-trace-attribute": 1}
            )

            stream = trace.create_stream(sc, user_attributes={"a-stream-attribute": 1})

            pkt = stream.create_packet()
            pkt_context_field = pkt.context_field
            assert pkt_context_field is not None
            pkt_context_field["something"] = 154

            self._add_output_port(
                "out",
                (
                    pkt,
                    sc.create_event_class(
                        name="garou",
                        specific_context_field_class=tc.create_structure_field_class(
                            members=(("ant", tc.create_signed_integer_field_class(16)),)
                        ),
                        payload_field_class=tc.create_structure_field_class(
                            members=(
                                ("giraffe", tc.create_signed_integer_field_class(32)),
                            )
                        ),
                        user_attributes={"an-event-class-attribute": 1},
                    ),
                ),
            )

    non_const_msgs: typing.List[bt2.Message] = []
    graph = bt2.Graph()
    msg_iter = TestOutputPortMessageIterator(
        graph, graph.add_component(MySrc, "my_source").output_ports["out"]
    )
    const_msgs = list(msg_iter)

    return {type(m): m for m in non_const_msgs + const_msgs}


# Returns the message of type `msg_type` which _get_all_msg_types()
# creates.
def _msg_of_type(msg_type: typing.Type[_MsgT]) -> _MsgT:
    msg = _get_all_msg_types()[msg_type]
    assert isinstance(msg, msg_type)
    return msg


def stream_beginning_msg() -> bt2.StreamBeginningMessage:
    return _msg_of_type(bt2.StreamBeginningMessage)


def const_stream_beginning_msg() -> bt2.StreamBeginningMessageConst:
    return _msg_of_type(bt2.StreamBeginningMessageConst)


def stream_end_msg() -> bt2.StreamEndMessage:
    return _msg_of_type(bt2.StreamEndMessage)


def pkt_beginning_msg() -> bt2.PacketBeginningMessage:
    return _msg_of_type(bt2.PacketBeginningMessage)


def const_pkt_beginning_msg() -> bt2.PacketBeginningMessageConst:
    return _msg_of_type(bt2.PacketBeginningMessageConst)


def pkt_end_msg() -> bt2.PacketEndMessage:
    return _msg_of_type(bt2.PacketEndMessage)


def ev_msg() -> bt2.EventMessage:
    return _msg_of_type(bt2.EventMessage)


def const_ev_msg() -> bt2.EventMessageConst:
    return _msg_of_type(bt2.EventMessageConst)


# Proxy sink component class.
#
# This sink accepts a list of a single item as its
# initialization object.
#
# This sink creates a single input port `in`. When it consumes from this
# port, it puts the returned message in the initialization list as the
# first item.
class _TestProxySink(bt2.UserSinkComponent):
    def __init__(
        self,
        config: bt2.UserSinkComponentConfiguration,
        params: bt2.ComponentParams,
        msg_list: typing.List[typing.Optional[bt2.MessageConst]],
    ):
        assert msg_list is not None
        self._msg_list = msg_list
        self._add_input_port("in")

    def _user_graph_is_configured(self):
        self._msg_iter = self._create_message_iterator(self._input_ports["in"])

    def _user_consume(self):
        assert self._msg_list[0] is None
        self._msg_list[0] = next(self._msg_iter)


# This is a helper message iterator for tests.
#
# The constructor accepts a graph and an output port.
#
# Internally, it adds a proxy sink to the graph and connects the
# received output port to the input port of the proxy sink component.
# Its __next__() method then uses the proxy sink component to transfer
# the consumed message to its user.
#
# This message iterator cannot seek.
class TestOutputPortMessageIterator(typing.Iterator[bt2.MessageConst]):
    def __init__(self, graph: bt2.Graph, output_port: bt2.OutputPortConst):
        self._graph = graph
        self._msg_list: typing.List[typing.Optional[bt2.MessageConst]] = [None]

        graph.connect_ports(
            output_port,
            graph.add_component(
                _TestProxySink, "test-proxy-sink", obj=self._msg_list
            ).input_ports["in"],
        )

    # Needed for compatibility with Python 3.5 in which the typing.Iterator
    # protocol is not implemented in the standard library.
    def __iter__(self) -> "TestOutputPortMessageIterator":
        return self

    def __next__(self) -> bt2.MessageConst:
        assert self._msg_list[0] is None
        self._graph.run_once()
        msg = self._msg_list[0]
        assert msg is not None
        self._msg_list[0] = None
        return msg


# Creates a const field of the given field class `fc`, the `field_name`
# member of the packet context.
#
# The field is part of a dummy stream, itself part of a dummy trace
# created from the trace class `tc`.
#
# The overloads give the specific const field type from the type of
# `fc`.
@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.BoolFieldClass,
    field_value_setter_func: typing.Callable[[bt2.BoolField], None],
    field_name: str = ...,
) -> bt2.BoolFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.BitArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.BitArrayField], None],
    field_name: str = ...,
) -> bt2.BitArrayFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.UnsignedEnumerationFieldClass,
    field_value_setter_func: typing.Callable[[bt2.UnsignedEnumerationField], None],
    field_name: str = ...,
) -> bt2.UnsignedEnumerationFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.SignedEnumerationFieldClass,
    field_value_setter_func: typing.Callable[[bt2.SignedEnumerationField], None],
    field_name: str = ...,
) -> bt2.SignedEnumerationFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.EnumerationFieldClass,
    field_value_setter_func: typing.Callable[[bt2.EnumerationField], None],
    field_name: str = ...,
) -> bt2.EnumerationFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.UnsignedIntegerFieldClass,
    field_value_setter_func: typing.Callable[[bt2.UnsignedIntegerField], None],
    field_name: str = ...,
) -> bt2.UnsignedIntegerFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.SignedIntegerFieldClass,
    field_value_setter_func: typing.Callable[[bt2.SignedIntegerField], None],
    field_name: str = ...,
) -> bt2.SignedIntegerFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.IntegerFieldClass,
    field_value_setter_func: typing.Callable[[bt2.IntegerField], None],
    field_name: str = ...,
) -> bt2.IntegerFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.SinglePrecisionRealFieldClass,
    field_value_setter_func: typing.Callable[[bt2.SinglePrecisionRealField], None],
    field_name: str = ...,
) -> bt2.SinglePrecisionRealFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.DoublePrecisionRealFieldClass,
    field_value_setter_func: typing.Callable[[bt2.DoublePrecisionRealField], None],
    field_name: str = ...,
) -> bt2.DoublePrecisionRealFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.RealFieldClass,
    field_value_setter_func: typing.Callable[[bt2.RealField], None],
    field_name: str = ...,
) -> bt2.RealFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.StringFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StringField], None],
    field_name: str = ...,
) -> bt2.StringFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.StructureFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StructureField], None],
    field_name: str = ...,
) -> bt2.StructureFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithBoolSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.OptionFieldWithBoolSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.OptionFieldWithBoolSelectorFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithUnsignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.OptionFieldWithUnsignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.OptionFieldWithUnsignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithSignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.OptionFieldWithSignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.OptionFieldWithSignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithIntegerSelectorField,
    field_value_setter_func: typing.Callable[[bt2.OptionField], None],
    field_name: str = ...,
) -> bt2.OptionFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithSelectorField,
    field_value_setter_func: typing.Callable[[bt2.OptionField], None],
    field_name: str = ...,
) -> bt2.OptionFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClass,
    field_value_setter_func: typing.Callable[[bt2.OptionField], None],
    field_name: str = ...,
) -> bt2.OptionFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithoutSelectorField,
    field_value_setter_func: typing.Callable[[bt2.VariantField], None],
    field_name: str = ...,
) -> bt2.VariantFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithUnsignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.VariantFieldWithUnsignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.VariantFieldWithUnsignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithSignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.VariantFieldWithSignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.VariantFieldWithSignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithIntegerSelectorField,
    field_value_setter_func: typing.Callable[[bt2.VariantField], None],
    field_name: str = ...,
) -> bt2.VariantFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClass,
    field_value_setter_func: typing.Callable[[bt2.VariantField], None],
    field_name: str = ...,
) -> bt2.VariantFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.StaticArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StaticArrayField], None],
    field_name: str = ...,
) -> bt2.StaticArrayFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.DynamicArrayFieldClassWithLengthField,
    field_value_setter_func: typing.Callable[
        [bt2.DynamicArrayFieldWithLengthField], None
    ],
    field_name: str = ...,
) -> bt2.DynamicArrayFieldWithLengthFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.DynamicArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.DynamicArrayField], None],
    field_name: str = ...,
) -> bt2.DynamicArrayFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.ArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.ArrayField], None],
    field_name: str = ...,
) -> bt2.ArrayFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.StaticBlobFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StaticBlobField], None],
    field_name: str = ...,
) -> bt2.StaticBlobFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.DynamicBlobFieldClassWithLengthField,
    field_value_setter_func: typing.Callable[
        [bt2.DynamicBlobFieldWithLengthField], None
    ],
    field_name: str = ...,
) -> bt2.DynamicBlobFieldWithLengthFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.DynamicBlobFieldClass,
    field_value_setter_func: typing.Callable[[bt2.DynamicBlobField], None],
    field_name: str = ...,
) -> bt2.DynamicBlobFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.BlobFieldClass,
    field_value_setter_func: typing.Callable[[bt2.BlobField], None],
    field_name: str = ...,
) -> bt2.BlobFieldConst: ...


@typing.overload
def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.FieldClass,
    field_value_setter_func: typing.Callable[[bt2.Field], None],
    field_name: str = ...,
) -> bt2.FieldConst: ...


def create_const_field(
    tc: bt2.TraceClass,
    fc: bt2.FieldClass,
    field_value_setter_func: typing.Callable[[typing.Any], None],
    field_name: str = "const field",
) -> bt2.FieldConst:
    class MyIter(bt2.UserMessageIterator):
        def __init__(
            self,
            config: bt2.MessageIteratorConfiguration,
            self_port_output: bt2.UserComponentOutputPort,
        ):
            stream = tc().create_stream(
                tc.create_stream_class(
                    packet_context_field_class=tc.create_structure_field_class(
                        members=((field_name, fc),)
                    ),
                    supports_packets=True,
                )
            )

            pkt = stream.create_packet()
            pkt_context_field = pkt.context_field
            assert pkt_context_field is not None
            field_value_setter_func(pkt_context_field[field_name])

            self._msgs = self._gen_msgs(stream, pkt)

        def _gen_msgs(self, stream: bt2.Stream, pkt: bt2.Packet):
            yield self._create_stream_beginning_message(stream)
            yield self._create_packet_beginning_message(pkt)

        def __next__(self):
            return next(self._msgs)

    class MySrc(bt2.UserSourceComponent, message_iterator_class=MyIter):
        def __init__(
            self,
            config: bt2.UserSourceComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            self._add_output_port("out", params)

    graph = bt2.Graph(tc.graph_mip_version)
    msg_iter = TestOutputPortMessageIterator(
        graph, graph.add_component(MySrc, "my_source", None).output_ports["out"]
    )

    # Ignore first message (stream beginning)
    _ = next(msg_iter)
    pkt_beginning_msg = next(msg_iter)
    assert isinstance(pkt_beginning_msg, bt2.PacketBeginningMessageConst)
    pkt_context_field = pkt_beginning_msg.packet.context_field
    assert pkt_context_field is not None
    return pkt_context_field[field_name]


# Creates and returns a const field class from the field class `fc`.
#
# This function creates a dummy graph with a source component that
# produces messages containing a field of class `fc`. By iterating the
# messages as a downstream component, the field class becomes const.
#
# `tc` is the trace class used to create the stream class and trace.
#
# `fc` is the field class to convert to a const field class.
#
# `field_value_setter_func` is a callable that receives the created
# field and sets its value. This is necessary because the field must
# have a value before being part of a message.
#
# `field_name` is the name of the packet context member which contains
# the field.
#
# The overloads give the specific const field class type from the type
# of `fc`.
@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.BoolFieldClass,
    field_value_setter_func: typing.Callable[[bt2.BoolField], None],
    field_name: str = ...,
) -> bt2.BoolFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.BitArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.BitArrayField], None],
    field_name: str = ...,
) -> bt2.BitArrayFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.UnsignedEnumerationFieldClass,
    field_value_setter_func: typing.Callable[[bt2.UnsignedEnumerationField], None],
    field_name: str = ...,
) -> bt2.UnsignedEnumerationFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.SignedEnumerationFieldClass,
    field_value_setter_func: typing.Callable[[bt2.SignedEnumerationField], None],
    field_name: str = ...,
) -> bt2.SignedEnumerationFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.EnumerationFieldClass,
    field_value_setter_func: typing.Callable[[bt2.EnumerationField], None],
    field_name: str = ...,
) -> bt2.EnumerationFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.UnsignedIntegerFieldClass,
    field_value_setter_func: typing.Callable[[bt2.UnsignedIntegerField], None],
    field_name: str = ...,
) -> bt2.UnsignedIntegerFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.SignedIntegerFieldClass,
    field_value_setter_func: typing.Callable[[bt2.SignedIntegerField], None],
    field_name: str = ...,
) -> bt2.SignedIntegerFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.IntegerFieldClass,
    field_value_setter_func: typing.Callable[[bt2.IntegerField], None],
    field_name: str = ...,
) -> bt2.IntegerFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.SinglePrecisionRealFieldClass,
    field_value_setter_func: typing.Callable[[bt2.SinglePrecisionRealField], None],
    field_name: str = ...,
) -> bt2.SinglePrecisionRealFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.DoublePrecisionRealFieldClass,
    field_value_setter_func: typing.Callable[[bt2.DoublePrecisionRealField], None],
    field_name: str = ...,
) -> bt2.DoublePrecisionRealFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.RealFieldClass,
    field_value_setter_func: typing.Callable[[bt2.RealField], None],
    field_name: str = ...,
) -> bt2.RealFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.StringFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StringField], None],
    field_name: str = ...,
) -> bt2.StringFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.StructureFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StructureField], None],
    field_name: str = ...,
) -> bt2.StructureFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithBoolSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.OptionFieldWithBoolSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.OptionFieldClassWithBoolSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithUnsignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.OptionFieldWithUnsignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.OptionFieldClassWithUnsignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithSignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.OptionFieldWithSignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.OptionFieldClassWithSignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithIntegerSelectorField,
    field_value_setter_func: typing.Callable[[bt2.OptionField], None],
    field_name: str = ...,
) -> bt2.OptionFieldClassWithIntegerSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClassWithSelectorField,
    field_value_setter_func: typing.Callable[[bt2.OptionField], None],
    field_name: str = ...,
) -> bt2.OptionFieldClassWithSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.OptionFieldClass,
    field_value_setter_func: typing.Callable[[bt2.OptionField], None],
    field_name: str = ...,
) -> bt2.OptionFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithoutSelectorField,
    field_value_setter_func: typing.Callable[[bt2.VariantField], None],
    field_name: str = ...,
) -> bt2.VariantFieldClassWithoutSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithUnsignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.VariantFieldWithUnsignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.VariantFieldClassWithUnsignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithSignedIntegerSelectorField,
    field_value_setter_func: typing.Callable[
        [bt2.VariantFieldWithSignedIntegerSelectorField], None
    ],
    field_name: str = ...,
) -> bt2.VariantFieldClassWithSignedIntegerSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClassWithIntegerSelectorField,
    field_value_setter_func: typing.Callable[[bt2.VariantField], None],
    field_name: str = ...,
) -> bt2.VariantFieldClassWithIntegerSelectorFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.VariantFieldClass,
    field_value_setter_func: typing.Callable[[bt2.VariantField], None],
    field_name: str = ...,
) -> bt2.VariantFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.StaticArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StaticArrayField], None],
    field_name: str = ...,
) -> bt2.StaticArrayFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.DynamicArrayFieldClassWithLengthField,
    field_value_setter_func: typing.Callable[
        [bt2.DynamicArrayFieldWithLengthField], None
    ],
    field_name: str = ...,
) -> bt2.DynamicArrayFieldClassWithLengthFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.DynamicArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.DynamicArrayField], None],
    field_name: str = ...,
) -> bt2.DynamicArrayFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.ArrayFieldClass,
    field_value_setter_func: typing.Callable[[bt2.ArrayField], None],
    field_name: str = ...,
) -> bt2.ArrayFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.StaticBlobFieldClass,
    field_value_setter_func: typing.Callable[[bt2.StaticBlobField], None],
    field_name: str = ...,
) -> bt2.StaticBlobFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.DynamicBlobFieldClassWithLengthField,
    field_value_setter_func: typing.Callable[
        [bt2.DynamicBlobFieldWithLengthField], None
    ],
    field_name: str = ...,
) -> bt2.DynamicBlobFieldClassWithLengthFieldConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.DynamicBlobFieldClass,
    field_value_setter_func: typing.Callable[[bt2.DynamicBlobField], None],
    field_name: str = ...,
) -> bt2.DynamicBlobFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.BlobFieldClass,
    field_value_setter_func: typing.Callable[[bt2.BlobField], None],
    field_name: str = ...,
) -> bt2.BlobFieldClassConst: ...


@typing.overload
def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.FieldClass,
    field_value_setter_func: typing.Callable[[bt2.Field], None],
    field_name: str = ...,
) -> bt2.FieldClassConst: ...


def create_const_fc(
    tc: bt2.TraceClass,
    fc: bt2.FieldClass,
    field_value_setter_func: typing.Callable[[typing.Any], None],
    field_name: str = "const field",
) -> bt2.FieldClassConst:
    class MyIter(bt2.UserMessageIterator):
        def __init__(
            self,
            config: bt2.MessageIteratorConfiguration,
            self_port_output: bt2.UserComponentOutputPort,
        ):
            stream = tc().create_stream(
                tc.create_stream_class(
                    packet_context_field_class=tc.create_structure_field_class(
                        members=((field_name, fc),)
                    ),
                    supports_packets=True,
                )
            )

            pkt = stream.create_packet()
            pkt_context_field = pkt.context_field
            assert pkt_context_field is not None
            field_value_setter_func(pkt_context_field[field_name])

            self._msgs = self._gen_msgs(stream, pkt)

        def _gen_msgs(self, stream: bt2.Stream, pkt: bt2.Packet):
            yield self._create_stream_beginning_message(stream)
            yield self._create_packet_beginning_message(pkt)

        def __next__(self):
            return next(self._msgs)

    class MySrc(bt2.UserSourceComponent, message_iterator_class=MyIter):
        def __init__(
            self,
            config: bt2.UserSourceComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            self._add_output_port("out", params)

    graph = bt2.Graph(tc.graph_mip_version)
    msg_iter = TestOutputPortMessageIterator(
        graph, graph.add_component(MySrc, "my_source", None).output_ports["out"]
    )

    # Ignore first message (stream beginning)
    _ = next(msg_iter)
    pkt_beginning_msg = next(msg_iter)
    assert isinstance(pkt_beginning_msg, bt2.PacketBeginningMessageConst)
    pkt_context_field = pkt_beginning_msg.packet.context_field
    assert pkt_context_field is not None
    return pkt_context_field[field_name].cls


# Creates a trace of the trace class `tc` with `trace_kwargs`, and a
# stream class of `tc` with `sc_kwargs`, makes a stream beginning
# message for a stream of this trace and class go through a graph, and
# returns the (const) stream of this message.
def create_const_stream(
    tc: bt2.TraceClass,
    trace_kwargs: typing.Optional[typing.Dict[str, typing.Any]] = None,
    sc_kwargs: typing.Optional[typing.Dict[str, typing.Any]] = None,
) -> bt2.StreamConst:
    class MyIter(bt2.UserMessageIterator):
        def __init__(
            self,
            config: bt2.MessageIteratorConfiguration,
            self_port_output: bt2.UserComponentOutputPort,
        ):
            self._msgs = self._gen_msgs(
                tc(**(trace_kwargs or {})).create_stream(
                    tc.create_stream_class(**(sc_kwargs or {}))
                )
            )

        def _gen_msgs(self, stream: bt2.Stream):
            yield self._create_stream_beginning_message(stream)

        def __next__(self):
            return next(self._msgs)

    class MySrc(bt2.UserSourceComponent, message_iterator_class=MyIter):
        def __init__(
            self,
            config: bt2.UserSourceComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            self._add_output_port("out", params)

    graph = bt2.Graph(tc.graph_mip_version)
    msg_iter = TestOutputPortMessageIterator(
        graph, graph.add_component(MySrc, "my_source").output_ports["out"]
    )
    msg = next(msg_iter)
    assert isinstance(msg, bt2.StreamBeginningMessageConst)
    stream = msg.stream
    assert type(stream) is bt2.StreamConst
    return stream


# Runs `msg_iter_next_func` in
# bt2.UserMessageIterator.__next__() context.
#
# For convenience, this function creates a trace and a stream.
#
# To allow the caller to customize the created stream class, the
# `create_stream_class_func` callback is invoked during component
# initialization. It gets passed a trace class and a clock class, and
# must return a stream class.
#
# The `msg_iter_next_func` callback receives two arguments: the message
# iterator and the created stream.
#
# This function returns the value returned by `msg_iter_next_func`.
def run_in_message_iterator_next(
    create_stream_class_func: typing.Callable[
        [bt2.TraceClass, bt2.ClockClass], bt2.StreamClass
    ],
    msg_iter_next_func: typing.Callable[[bt2.UserMessageIterator, bt2.Stream], _RetT],
) -> _RetT:
    class MyIter(bt2.UserMessageIterator):
        def __init__(
            self,
            config: bt2.MessageIteratorConfiguration,
            port: bt2.UserComponentOutputPort,
        ):
            tc, sc = typing.cast(
                typing.Tuple[bt2.TraceClass, bt2.StreamClass], port.user_data
            )
            self._stream = tc().create_stream(sc)

        def __next__(self):
            results.append(msg_iter_next_func(self, self._stream))
            raise bt2.Stop

    class MySrc(bt2.UserSourceComponent, message_iterator_class=MyIter):
        def __init__(
            self,
            config: bt2.UserSourceComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            tc = self._create_trace_class()
            self._add_output_port(
                "out", (tc, create_stream_class_func(tc, self._create_clock_class()))
            )

    class MySink(bt2.UserSinkComponent):
        def __init__(
            self,
            config: bt2.UserSinkComponentConfiguration,
            params: bt2.ComponentParams,
            obj: object,
        ):
            self._input_port = self._add_input_port("in")

        def _user_graph_is_configured(self):
            self._input_iter = self._create_message_iterator(self._input_port)

        def _user_consume(self):
            next(self._input_iter)

    graph = bt2.Graph()
    results: typing.List[_RetT] = []
    graph.connect_ports(
        graph.add_component(MySrc, "ze source").output_ports["out"],
        graph.add_component(MySink, "ze sink").input_ports["in"],
    )
    graph.run()

    # We deliberately pop the result out of `results`. See the big
    # comment about that in run_in_component_init().
    assert len(results) == 1
    return results.pop()


# Object which has a MIP version (`graph_mip_version` property).
_MipObj = typing.Union[bt2.TraceClassConst, bt2.FieldClassConst, bt2.FieldConst]


# Returns a context manager which expects its block to raise
# `ValueError` because it uses the feature `what`, which needs the MIP
# version `cond` (for example, "0" or "≥ 1"), with the MIP version of
# `obj`.
def raises_mip_unavail(
    what: str, cond: str, obj: _MipObj
) -> typing.ContextManager[pytest.ExceptionInfo[ValueError]]:
    return pytest.raises(
        ValueError,
        match=re.escape(
            f"{what} is only available with MIP version {cond} (currently {obj.graph_mip_version})"
        ),
    )


# Returns a context manager which expects its block to raise
# `ValueError` because it uses `what` with the unsupported MIP version
# of `obj`.
def raises_mip_unsupported(
    what: str, obj: _MipObj
) -> typing.ContextManager[pytest.ExceptionInfo[ValueError]]:
    return pytest.raises(
        ValueError,
        match=re.escape(f"{what} is not supported with MIP {obj.graph_mip_version}"),
    )


# Checks the get() method of the mapping `mapping`, which must contain
# the key `key`, but not the key `missing_key`.
#
# Checks that get() returns a value of the same type as
# `mapping[key]` for `key`, and the default value for `missing_key`,
# whether the default value is omitted, passed positionally, or passed
# as the `default` keyword argument.
def check_mapping_get(
    mapping: typing.Mapping[_KeyT, object],
    key: _KeyT,
    missing_key: _KeyT,
):
    default = object()
    expected_type = type(mapping[key])

    # `typing.Mapping.get()` doesn't accept `default` as a keyword
    # argument, but the mapping objects of the `bt2` package do.
    get_kw: typing.Callable[..., object] = mapping.get

    assert type(mapping.get(key)) is expected_type
    assert type(mapping.get(key, default)) is expected_type
    assert type(get_kw(key, default=default)) is expected_type
    assert mapping.get(missing_key) is None
    assert mapping.get(missing_key, default) is default
    assert get_kw(missing_key, default=default) is default
