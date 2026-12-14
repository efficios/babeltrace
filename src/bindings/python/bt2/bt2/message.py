# SPDX-License-Identifier: MIT
#
# Copyright (c) 2017 Philippe Proulx <pproulx@efficios.com>

import typing

from bt2 import event as bt2_event
from bt2 import utils as bt2_utils
from bt2 import object as bt2_object
from bt2 import packet as bt2_packet
from bt2 import stream as bt2_stream
from bt2 import native_bt
from bt2 import clock_snapshot as bt2_clock_snapshot


def _create_from_ptr(ptr):
    msg_type = native_bt.message_get_type(ptr)
    return _MESSAGE_TYPE_TO_CLS[msg_type]._create_from_ptr(ptr)


class MessageConst(bt2_object._SharedObject):
    @staticmethod
    def _get_ref(ptr):
        native_bt.message_get_ref(ptr)

    @staticmethod
    def _put_ref(ptr):
        native_bt.message_put_ref(ptr)

    @staticmethod
    def _check_has_default_clock_class(clock_class):
        if clock_class is None:
            raise ValueError(
                "cannot get default clock snapshot: stream class has no default clock class"
            )


class Message(MessageConst):
    pass


class _MessageWithDefaultClockSnapshot:
    def _get_default_clock_snapshot(self, borrow_clock_snapshot_ptr):
        return bt2_clock_snapshot.ClockSnapshotConst._create_from_ptr_and_get_ref(
            borrow_clock_snapshot_ptr(self._ptr),
            self._ptr,
            self._get_ref,
            self._put_ref,
        )


class EventMessageConst(MessageConst, _MessageWithDefaultClockSnapshot):
    _borrow_default_clock_snapshot = staticmethod(
        native_bt.message_event_borrow_default_clock_snapshot_const
    )
    _borrow_event = staticmethod(native_bt.message_event_borrow_event_const)
    _event_pycls = property(lambda _: bt2_event.EventConst)

    @property
    def default_clock_snapshot(self) -> bt2_clock_snapshot.ClockSnapshotConst:
        self._check_has_default_clock_class(self.event.stream.cls.default_clock_class)
        return self._get_default_clock_snapshot(self._borrow_default_clock_snapshot)

    @property
    def _event(self):
        return self._event_pycls._create_from_ptr_and_get_ref(
            self._borrow_event(self._ptr), self._ptr, self._get_ref, self._put_ref
        )

    @property
    def event(self) -> bt2_event.EventConst:
        return self._event


class EventMessage(EventMessageConst, Message):
    _borrow_event = staticmethod(native_bt.message_event_borrow_event)
    _stream_pycls = property(lambda _: bt2_stream.Stream)
    _event_pycls = property(lambda _: bt2_event.Event)

    @property
    def event(self) -> bt2_event.Event:
        return self._event


class _PacketMessageConst(MessageConst, _MessageWithDefaultClockSnapshot):
    _packet_pycls = bt2_packet.PacketConst

    @property
    def default_clock_snapshot(self) -> bt2_clock_snapshot.ClockSnapshotConst:
        self._check_has_default_clock_class(self.packet.stream.cls.default_clock_class)
        return self._get_default_clock_snapshot(self._borrow_default_clock_snapshot_ptr)

    @property
    def packet(self) -> bt2_packet.PacketConst:
        return self._packet_pycls._create_from_ptr_and_get_ref(
            self._borrow_packet(self._ptr)
        )


class _PacketMessage(_PacketMessageConst, Message):
    _packet_pycls = bt2_packet.Packet


class PacketBeginningMessageConst(_PacketMessageConst):
    _borrow_packet = staticmethod(
        native_bt.message_packet_beginning_borrow_packet_const
    )
    _borrow_default_clock_snapshot_ptr = staticmethod(
        native_bt.message_packet_beginning_borrow_default_clock_snapshot_const
    )


class PacketBeginningMessage(_PacketMessage):
    _borrow_packet = staticmethod(native_bt.message_packet_beginning_borrow_packet)


class PacketEndMessageConst(_PacketMessageConst):
    _borrow_packet = staticmethod(native_bt.message_packet_end_borrow_packet_const)
    _borrow_default_clock_snapshot_ptr = staticmethod(
        native_bt.message_packet_end_borrow_default_clock_snapshot_const
    )


class PacketEndMessage(_PacketMessage):
    _borrow_packet = staticmethod(native_bt.message_packet_end_borrow_packet)


class _StreamMessageConst(MessageConst, _MessageWithDefaultClockSnapshot):
    _stream_pycls = property(lambda _: bt2_stream.StreamConst)

    @property
    def stream(self) -> bt2_stream.StreamConst:
        return self._stream_pycls._create_from_ptr_and_get_ref(
            self._borrow_stream_ptr(self._ptr)
        )

    @property
    def default_clock_snapshot(
        self,
    ) -> typing.Union[
        bt2_clock_snapshot.ClockSnapshotConst, bt2_clock_snapshot.UnknownClockSnapshot
    ]:
        self._check_has_default_clock_class(self.stream.cls.default_clock_class)

        snapshot_ptr = self._borrow_default_clock_snapshot_ptr(self._ptr)

        if snapshot_ptr is None:
            return bt2_clock_snapshot.UnknownClockSnapshot._create()

        return bt2_clock_snapshot.ClockSnapshotConst._create_from_ptr_and_get_ref(
            snapshot_ptr, self._ptr, self._get_ref, self._put_ref
        )


class _StreamMessage(_StreamMessageConst, Message):
    def _set_default_clock_snapshot(self, raw_value):
        bt2_utils._check_uint64(raw_value)
        self._bt_set_default_clock_snapshot(self._ptr, raw_value)

    _stream_pycls = property(lambda _: bt2_stream.Stream)


class StreamBeginningMessageConst(_StreamMessageConst):
    _borrow_stream_ptr = staticmethod(
        native_bt.message_stream_beginning_borrow_stream_const
    )
    _borrow_default_clock_snapshot_ptr = staticmethod(
        native_bt.message_stream_beginning_borrow_default_clock_snapshot_const
    )


class StreamBeginningMessage(_StreamMessage):
    _borrow_stream_ptr = staticmethod(native_bt.message_stream_beginning_borrow_stream)
    _bt_set_default_clock_snapshot = staticmethod(
        native_bt.message_stream_beginning_set_default_clock_snapshot
    )


class StreamEndMessageConst(_StreamMessageConst):
    _borrow_stream_ptr = staticmethod(native_bt.message_stream_end_borrow_stream_const)
    _borrow_default_clock_snapshot_ptr = staticmethod(
        native_bt.message_stream_end_borrow_default_clock_snapshot_const
    )


class StreamEndMessage(_StreamMessage):
    _borrow_stream_ptr = staticmethod(native_bt.message_stream_end_borrow_stream)
    _bt_set_default_clock_snapshot = staticmethod(
        native_bt.message_stream_end_set_default_clock_snapshot
    )


class MessageIteratorInactivityMessageConst(
    MessageConst, _MessageWithDefaultClockSnapshot
):
    _borrow_clock_snapshot_ptr = staticmethod(
        native_bt.message_message_iterator_inactivity_borrow_clock_snapshot_const
    )

    @property
    def clock_snapshot(self) -> bt2_clock_snapshot.ClockSnapshotConst:
        # This kind of message always has a clock class: no
        # need to call self._check_has_default_clock_class() here.
        return self._get_default_clock_snapshot(self._borrow_clock_snapshot_ptr)


class MessageIteratorInactivityMessage(MessageIteratorInactivityMessageConst, Message):
    pass


class _DiscardedMessageConst(MessageConst, _MessageWithDefaultClockSnapshot):
    _stream_pycls = property(lambda _: bt2_stream.StreamConst)

    @property
    def stream(self) -> bt2_stream.StreamConst:
        return self._stream_pycls._create_from_ptr_and_get_ref(
            self._borrow_stream_ptr(self._ptr)
        )

    @property
    def count(self) -> typing.Optional[int]:
        return self._get_count(self._ptr)

    def _check_has_default_clock_snapshots(self):
        if not self._has_default_clock_snapshots:
            raise ValueError(
                "cannot get default clock snapshot: such a message has no clock snapshots for this stream class"
            )

    @property
    def beginning_default_clock_snapshot(
        self,
    ) -> bt2_clock_snapshot.ClockSnapshotConst:
        self._check_has_default_clock_snapshots()
        return self._get_default_clock_snapshot(
            self._borrow_beginning_clock_snapshot_ptr
        )

    @property
    def end_default_clock_snapshot(self) -> bt2_clock_snapshot.ClockSnapshotConst:
        self._check_has_default_clock_snapshots()
        return self._get_default_clock_snapshot(self._borrow_end_clock_snapshot_ptr)


class _DiscardedMessage(_DiscardedMessageConst, Message):
    _stream_pycls = property(lambda _: bt2_stream.Stream)

    def _set_count(self, count):
        bt2_utils._check_uint64(count)

        if count == 0:
            raise ValueError(f"discarded {self._item_name} count is 0")

        self._bt_set_count(self._ptr, count)


class DiscardedEventsMessageConst(_DiscardedMessageConst):
    _borrow_stream_ptr = staticmethod(
        native_bt.message_discarded_events_borrow_stream_const
    )
    _get_count = staticmethod(native_bt.message_discarded_events_get_count)
    _borrow_beginning_clock_snapshot_ptr = staticmethod(
        native_bt.message_discarded_events_borrow_beginning_default_clock_snapshot_const
    )
    _borrow_end_clock_snapshot_ptr = staticmethod(
        native_bt.message_discarded_events_borrow_end_default_clock_snapshot_const
    )

    @property
    def _has_default_clock_snapshots(self):
        return self.stream.cls.discarded_events_have_default_clock_snapshots


class DiscardedEventsMessage(DiscardedEventsMessageConst, _DiscardedMessage):
    _borrow_stream_ptr = staticmethod(native_bt.message_discarded_events_borrow_stream)
    _bt_set_count = staticmethod(native_bt.message_discarded_events_set_count)
    _item_name = "event"


class DiscardedPacketsMessageConst(_DiscardedMessageConst):
    _borrow_stream_ptr = staticmethod(
        native_bt.message_discarded_packets_borrow_stream_const
    )
    _get_count = staticmethod(native_bt.message_discarded_packets_get_count)
    _borrow_beginning_clock_snapshot_ptr = staticmethod(
        native_bt.message_discarded_packets_borrow_beginning_default_clock_snapshot_const
    )
    _borrow_end_clock_snapshot_ptr = staticmethod(
        native_bt.message_discarded_packets_borrow_end_default_clock_snapshot_const
    )

    @property
    def _has_default_clock_snapshots(self):
        return self.stream.cls.discarded_packets_have_default_clock_snapshots


class DiscardedPacketsMessage(DiscardedPacketsMessageConst, _DiscardedMessage):
    _borrow_stream_ptr = staticmethod(native_bt.message_discarded_packets_borrow_stream)
    _bt_set_count = staticmethod(native_bt.message_discarded_packets_set_count)
    _item_name = "packet"


_MESSAGE_TYPE_TO_CLS = {
    native_bt.MESSAGE_TYPE_EVENT: EventMessage,
    native_bt.MESSAGE_TYPE_MESSAGE_ITERATOR_INACTIVITY: MessageIteratorInactivityMessage,
    native_bt.MESSAGE_TYPE_STREAM_BEGINNING: StreamBeginningMessage,
    native_bt.MESSAGE_TYPE_STREAM_END: StreamEndMessage,
    native_bt.MESSAGE_TYPE_PACKET_BEGINNING: PacketBeginningMessage,
    native_bt.MESSAGE_TYPE_PACKET_END: PacketEndMessage,
    native_bt.MESSAGE_TYPE_DISCARDED_EVENTS: DiscardedEventsMessage,
    native_bt.MESSAGE_TYPE_DISCARDED_PACKETS: DiscardedPacketsMessage,
}

_MESSAGE_TYPE_TO_CLS = {
    native_bt.MESSAGE_TYPE_EVENT: EventMessageConst,
    native_bt.MESSAGE_TYPE_MESSAGE_ITERATOR_INACTIVITY: MessageIteratorInactivityMessageConst,
    native_bt.MESSAGE_TYPE_STREAM_BEGINNING: StreamBeginningMessageConst,
    native_bt.MESSAGE_TYPE_STREAM_END: StreamEndMessageConst,
    native_bt.MESSAGE_TYPE_PACKET_BEGINNING: PacketBeginningMessageConst,
    native_bt.MESSAGE_TYPE_PACKET_END: PacketEndMessageConst,
    native_bt.MESSAGE_TYPE_DISCARDED_EVENTS: DiscardedEventsMessageConst,
    native_bt.MESSAGE_TYPE_DISCARDED_PACKETS: DiscardedPacketsMessageConst,
}
