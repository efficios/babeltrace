/*
 * Copyright (c) 2021 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_MESSAGE_HPP
#define BABELTRACE_CPP_COMMON_BT2_MESSAGE_HPP

#include <cstdint>
#include <optional>
#include <tuple>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "cpp-common/bt2/clock-snapshot.hpp"
#include "cpp-common/bt2/trace-ir.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "internal/utils.hpp"
#include "optional-borrowed-object.hpp"
#include "shared-object.hpp"
#include "trace-ir.hpp"
#include "visit.hpp"

namespace bt2 {

template <typename ObjT, typename LibObjT>
using SharedMessage = SharedObject<ObjT, LibObjT, bt_message_get_ref, bt_message_put_ref>;

template <typename LibObjT>
class CommonStreamBeginningMessage;

template <typename LibObjT>
class CommonStreamEndMessage;

template <typename LibObjT>
class CommonEventMessage;

template <typename LibObjT>
class CommonPacketBeginningMessage;

template <typename LibObjT>
class CommonPacketEndMessage;

template <typename LibObjT>
class CommonDiscardedEventsMessage;

template <typename LibObjT>
class CommonDiscardedPacketsMessage;

template <typename LibObjT>
class CommonMessageIteratorInactivityMessage;

/* Avoid `-Wshadow` error on GCC, conflicting with `bt2::Event` */
BT_DIAG_PUSH
BT_DIAG_IGNORE_SHADOW

/* clang-format off */

WISE_ENUM_CLASS(MessageType,
    (StreamBeginning, BT_MESSAGE_TYPE_STREAM_BEGINNING),
    (StreamEnd, BT_MESSAGE_TYPE_STREAM_END),
    (Event, BT_MESSAGE_TYPE_EVENT),
    (PacketBeginning, BT_MESSAGE_TYPE_PACKET_BEGINNING),
    (PacketEnd, BT_MESSAGE_TYPE_PACKET_END),
    (DiscardedEvents, BT_MESSAGE_TYPE_DISCARDED_EVENTS),
    (DiscardedPackets, BT_MESSAGE_TYPE_DISCARDED_PACKETS),
    (MessageIteratorInactivity, BT_MESSAGE_TYPE_MESSAGE_ITERATOR_INACTIVITY));

/* clang-format on */

BT_DIAG_POP

/*
 * Wraps a message of any type.
 *
 * Template for:
 *
 * • `Message`
 * • `ConstMessage`
 *
 * Base of:
 *
 * • `CommonStreamBeginningMessage`
 * • `CommonStreamEndMessage`
 * • `CommonPacketBeginningMessage`
 * • `CommonPacketEndMessage`
 * • `CommonEventMessage`
 * • `CommonDiscardedEventsMessage`
 * • `CommonDiscardedPacketsMessage`
 * • `CommonMessageIteratorInactivityMessage`
 */
template <typename LibObjT>
class CommonMessage : public BorrowedObject<LibObjT>
{
public:
    using Shared = SharedMessage<CommonMessage<LibObjT>, LibObjT>;

    explicit CommonMessage(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstMessage` from a `Message`.
     */
    template <typename OtherLibObjT>
    CommonMessage(const CommonMessage<OtherLibObjT> val) noexcept
        : BorrowedObject<LibObjT> {val}
    {
    }

    MessageType type() const noexcept
    {
        return static_cast<MessageType>(bt_message_get_type(this->libObjPtr()));
    }

    bool isStreamBeginning() const noexcept
    {
        return this->type() == MessageType::StreamBeginning;
    }

    bool isStreamEnd() const noexcept
    {
        return this->type() == MessageType::StreamEnd;
    }

    bool isEvent() const noexcept
    {
        return this->type() == MessageType::Event;
    }

    bool isPacketBeginning() const noexcept
    {
        return this->type() == MessageType::PacketBeginning;
    }

    bool isPacketEnd() const noexcept
    {
        return this->type() == MessageType::PacketEnd;
    }

    bool isDiscardedEvents() const noexcept
    {
        return this->type() == MessageType::DiscardedEvents;
    }

    bool isDiscardedPackets() const noexcept
    {
        return this->type() == MessageType::DiscardedPackets;
    }

    bool isMessageIteratorInactivity() const noexcept
    {
        return this->type() == MessageType::MessageIteratorInactivity;
    }

    template <typename MessageT>
    MessageT as() const noexcept
    {
        return MessageT {this->libObjPtr()};
    }

    CommonStreamBeginningMessage<LibObjT> asStreamBeginning() const noexcept
    {
        return CommonStreamBeginningMessage<LibObjT> {this->libObjPtr()};
    }

    CommonStreamEndMessage<LibObjT> asStreamEnd() const noexcept
    {
        return CommonStreamEndMessage<LibObjT> {this->libObjPtr()};
    }

    CommonEventMessage<LibObjT> asEvent() const noexcept
    {
        return CommonEventMessage<LibObjT> {this->libObjPtr()};
    }

    CommonPacketBeginningMessage<LibObjT> asPacketBeginning() const noexcept
    {
        return CommonPacketBeginningMessage<LibObjT> {this->libObjPtr()};
    }

    CommonPacketEndMessage<LibObjT> asPacketEnd() const noexcept
    {
        return CommonPacketEndMessage<LibObjT> {this->libObjPtr()};
    }

    CommonDiscardedEventsMessage<LibObjT> asDiscardedEvents() const noexcept
    {
        return CommonDiscardedEventsMessage<LibObjT> {this->libObjPtr()};
    }

    CommonDiscardedPacketsMessage<LibObjT> asDiscardedPackets() const noexcept
    {
        return CommonDiscardedPacketsMessage<LibObjT> {this->libObjPtr()};
    }

    CommonMessageIteratorInactivityMessage<LibObjT> asMessageIteratorInactivity() const noexcept
    {
        return CommonMessageIteratorInactivityMessage<LibObjT> {this->libObjPtr()};
    }
};

using Message = CommonMessage<bt_message>;
using ConstMessage = CommonMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_STREAM_BEGINNING`.
 *
 * Template for:
 *
 * • `StreamBeginningMessage`
 * • `ConstStreamBeginningMessage`
 */
template <typename LibObjT>
class CommonStreamBeginningMessage final : public CommonMessage<LibObjT>
{
private:
    using _Stream = internal::DepStream<LibObjT>;

public:
    using Shared = SharedMessage<CommonStreamBeginningMessage<LibObjT>, LibObjT>;

    explicit CommonStreamBeginningMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isStreamBeginning());
    }

    /*
     * Builds a `ConstStreamBeginningMessage` from a
     * `StreamBeginningMessage`.
     */
    template <typename OtherLibObjT>
    CommonStreamBeginningMessage(const CommonStreamBeginningMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Stream stream() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_message_stream_beginning_borrow_stream_const(this->libObjPtr())};
        } else {
            return _Stream {bt_message_stream_beginning_borrow_stream(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_stream_beginning_borrow_stream_class_default_clock_class_const(
            this->libObjPtr());
    }

    CommonStreamBeginningMessage defaultClockSnapshot(const std::uint64_t val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstStreamBeginningMessage`.");

        bt_message_stream_beginning_set_default_clock_snapshot(this->libObjPtr(), val);
        return *this;
    }

    OptionalBorrowedObject<ConstClockSnapshot> defaultClockSnapshot() const noexcept
    {
        const bt_clock_snapshot *libObjPtr;
        const auto state = bt_message_stream_beginning_borrow_default_clock_snapshot_const(
            this->libObjPtr(), &libObjPtr);

        if (state == BT_MESSAGE_STREAM_CLOCK_SNAPSHOT_STATE_KNOWN) {
            return libObjPtr;
        }

        return {};
    }
};

using StreamBeginningMessage = CommonStreamBeginningMessage<bt_message>;
using ConstStreamBeginningMessage = CommonStreamBeginningMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_STREAM_END`.
 *
 * Template for:
 *
 * • `StreamEndMessage`
 * • `ConstStreamEndMessage`
 */
template <typename LibObjT>
class CommonStreamEndMessage final : public CommonMessage<LibObjT>
{
private:
    using _Stream = internal::DepStream<LibObjT>;

public:
    using Shared = SharedMessage<CommonStreamEndMessage<LibObjT>, LibObjT>;

    explicit CommonStreamEndMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isStreamEnd());
    }

    /*
     * Builds a `ConstStreamEndMessage` from a `StreamEndMessage`.
     */
    template <typename OtherLibObjT>
    CommonStreamEndMessage(const CommonStreamEndMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Stream stream() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_message_stream_end_borrow_stream_const(this->libObjPtr())};
        } else {
            return _Stream {bt_message_stream_end_borrow_stream(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_stream_end_borrow_stream_class_default_clock_class_const(
            this->libObjPtr());
    }

    CommonStreamEndMessage defaultClockSnapshot(const std::uint64_t val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstStreamEndMessage`.");

        bt_message_stream_end_set_default_clock_snapshot(this->libObjPtr(), val);
        return *this;
    }

    OptionalBorrowedObject<ConstClockSnapshot> defaultClockSnapshot() const noexcept
    {
        const bt_clock_snapshot *libObjPtr;
        const auto state = bt_message_stream_end_borrow_default_clock_snapshot_const(
            this->libObjPtr(), &libObjPtr);

        if (state == BT_MESSAGE_STREAM_CLOCK_SNAPSHOT_STATE_KNOWN) {
            return libObjPtr;
        }

        return {};
    }
};

using StreamEndMessage = CommonStreamEndMessage<bt_message>;
using ConstStreamEndMessage = CommonStreamEndMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_PACKET_BEGINNING`.
 *
 * Template for:
 *
 * • `PacketBeginningMessage`
 * • `ConstPacketBeginningMessage`
 */
template <typename LibObjT>
class CommonPacketBeginningMessage final : public CommonMessage<LibObjT>
{
private:
    using _Packet = internal::DepPacket<LibObjT>;

public:
    using Shared = SharedMessage<CommonPacketBeginningMessage<LibObjT>, LibObjT>;

    explicit CommonPacketBeginningMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isPacketBeginning());
    }

    /*
     * Builds a `ConstPacketBeginningMessage` from a
     * `PacketBeginningMessage`.
     */
    template <typename OtherLibObjT>
    CommonPacketBeginningMessage(const CommonPacketBeginningMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Packet packet() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Packet {bt_message_packet_beginning_borrow_packet_const(this->libObjPtr())};
        } else {
            return _Packet {bt_message_packet_beginning_borrow_packet(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_packet_beginning_borrow_stream_class_default_clock_class_const(
            this->libObjPtr());
    }

    ConstClockSnapshot defaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_packet_beginning_borrow_default_clock_snapshot_const(this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }
};

using PacketBeginningMessage = CommonPacketBeginningMessage<bt_message>;
using ConstPacketBeginningMessage = CommonPacketBeginningMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_PACKET_END`.
 *
 * Template for:
 *
 * • `PacketEndMessage`
 * • `ConstPacketEndMessage`
 */
template <typename LibObjT>
class CommonPacketEndMessage final : public CommonMessage<LibObjT>
{
private:
    using _Packet = internal::DepPacket<LibObjT>;

public:
    using Shared = SharedMessage<CommonPacketEndMessage<LibObjT>, LibObjT>;

    explicit CommonPacketEndMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isPacketEnd());
    }

    /*
     * Builds a `ConstPacketEndMessage` from a `PacketEndMessage`.
     */
    template <typename OtherLibObjT>
    CommonPacketEndMessage(const CommonPacketEndMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Packet packet() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Packet {bt_message_packet_end_borrow_packet_const(this->libObjPtr())};
        } else {
            return _Packet {bt_message_packet_end_borrow_packet(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_packet_end_borrow_stream_class_default_clock_class_const(
            this->libObjPtr());
    }

    ConstClockSnapshot defaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_packet_end_borrow_default_clock_snapshot_const(this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }
};

using PacketEndMessage = CommonPacketEndMessage<bt_message>;
using ConstPacketEndMessage = CommonPacketEndMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_EVENT`.
 *
 * Template for:
 *
 * • `EventMessage`
 * • `ConstEventMessage`
 */
template <typename LibObjT>
class CommonEventMessage final : public CommonMessage<LibObjT>
{
private:
    using _Event = internal::DepType<LibObjT, CommonEvent<bt_event>, CommonEvent<const bt_event>>;

public:
    using Shared = SharedMessage<CommonEventMessage<LibObjT>, LibObjT>;

    explicit CommonEventMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isEvent());
    }

    /*
     * Builds a `ConstEventMessage` from an `EventMessage`.
     */
    template <typename OtherLibObjT>
    CommonEventMessage(const CommonEventMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Event event() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Event {bt_message_event_borrow_event_const(this->libObjPtr())};
        } else {
            return _Event {bt_message_event_borrow_event(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_event_borrow_stream_class_default_clock_class_const(this->libObjPtr());
    }

    ConstClockSnapshot defaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_event_borrow_default_clock_snapshot_const(this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }
};

using EventMessage = CommonEventMessage<bt_message>;
using ConstEventMessage = CommonEventMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_DISCARDED_EVENTS`.
 *
 * Template for:
 *
 * • `DiscardedEventsMessage`
 * • `ConstDiscardedEventsMessage`
 */
template <typename LibObjT>
class CommonDiscardedEventsMessage final : public CommonMessage<LibObjT>
{
private:
    using _Stream = internal::DepStream<LibObjT>;

public:
    using Shared = SharedMessage<CommonDiscardedEventsMessage<LibObjT>, LibObjT>;

    explicit CommonDiscardedEventsMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDiscardedEvents());
    }

    /*
     * Builds a `ConstDiscardedEventsMessage` from a
     * `DiscardedEventsMessage`.
     */
    template <typename OtherLibObjT>
    CommonDiscardedEventsMessage(const CommonDiscardedEventsMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Stream stream() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_message_discarded_events_borrow_stream_const(this->libObjPtr())};
        } else {
            return _Stream {bt_message_discarded_events_borrow_stream(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_discarded_events_borrow_stream_class_default_clock_class_const(
            this->libObjPtr());
    }

    ConstClockSnapshot beginningDefaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_discarded_events_borrow_beginning_default_clock_snapshot_const(
                this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }

    ConstClockSnapshot endDefaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_discarded_events_borrow_end_default_clock_snapshot_const(this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }

    CommonDiscardedEventsMessage count(const std::uint64_t count) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstDiscardedEventsMessage`.");

        bt_message_discarded_events_set_count(this->libObjPtr(), count);
        return *this;
    }

    std::optional<std::uint64_t> count() const noexcept
    {
        std::uint64_t count;

        if (bt_message_discarded_events_get_count(this->libObjPtr(), &count)) {
            return count;
        }

        return std::nullopt;
    }
};

using DiscardedEventsMessage = CommonDiscardedEventsMessage<bt_message>;
using ConstDiscardedEventsMessage = CommonDiscardedEventsMessage<const bt_message>;

/*
 * Wraps a message of type `BT_MESSAGE_TYPE_DISCARDED_PACKETS`.
 *
 * Template for:
 *
 * • `DiscardedPacketsMessage`
 * • `ConstDiscardedPacketsMessage`
 */
template <typename LibObjT>
class CommonDiscardedPacketsMessage final : public CommonMessage<LibObjT>
{
private:
    using _Stream = internal::DepStream<LibObjT>;

public:
    using Shared = SharedMessage<CommonDiscardedPacketsMessage<LibObjT>, LibObjT>;

    explicit CommonDiscardedPacketsMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDiscardedPackets());
    }

    /*
     * Builds a `ConstDiscardedPacketsMessage` from a
     * `DiscardedPacketsMessage`.
     */
    template <typename OtherLibObjT>
    CommonDiscardedPacketsMessage(const CommonDiscardedPacketsMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    _Stream stream() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_message_discarded_packets_borrow_stream_const(this->libObjPtr())};
        } else {
            return _Stream {bt_message_discarded_packets_borrow_stream(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<ConstClockClass> streamClassDefaultClockClass() const noexcept
    {
        return bt_message_discarded_packets_borrow_stream_class_default_clock_class_const(
            this->libObjPtr());
    }

    ConstClockSnapshot beginningDefaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_discarded_packets_borrow_beginning_default_clock_snapshot_const(
                this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }

    ConstClockSnapshot endDefaultClockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_discarded_packets_borrow_end_default_clock_snapshot_const(this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }

    CommonDiscardedPacketsMessage count(const std::uint64_t count) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstDiscardedPacketsMessage`.");

        bt_message_discarded_packets_set_count(this->libObjPtr(), count);
        return *this;
    }

    std::optional<std::uint64_t> count() const noexcept
    {
        std::uint64_t count;

        if (bt_message_discarded_packets_get_count(this->libObjPtr(), &count)) {
            return count;
        }

        return std::nullopt;
    }
};

using DiscardedPacketsMessage = CommonDiscardedPacketsMessage<bt_message>;
using ConstDiscardedPacketsMessage = CommonDiscardedPacketsMessage<const bt_message>;

/*
 * Wraps a message of type
 * `BT_MESSAGE_TYPE_MESSAGE_ITERATOR_INACTIVITY`.
 *
 * Template for:
 *
 * • `MessageIteratorInactivityMessage`
 * • `ConstMessageIteratorInactivityMessage`
 */
template <typename LibObjT>
class CommonMessageIteratorInactivityMessage final : public CommonMessage<LibObjT>
{
public:
    using Shared = SharedMessage<CommonMessageIteratorInactivityMessage<LibObjT>, LibObjT>;

    explicit CommonMessageIteratorInactivityMessage(LibObjT * const libObjPtr) noexcept
        : CommonMessage<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isMessageIteratorInactivity());
    }

    /*
     * Builds a `ConstMessageIteratorInactivityMessage` from a
     * `MessageIteratorInactivityMessage`.
     */
    template <typename OtherLibObjT>
    CommonMessageIteratorInactivityMessage(
        const CommonMessageIteratorInactivityMessage<OtherLibObjT> val) noexcept
        : CommonMessage<LibObjT> {val}
    {
    }

    ConstClockSnapshot clockSnapshot() const noexcept
    {
        const auto libObjPtr =
            bt_message_message_iterator_inactivity_borrow_clock_snapshot_const(this->libObjPtr());

        return ConstClockSnapshot {libObjPtr};
    }
};

using MessageIteratorInactivityMessage = CommonMessageIteratorInactivityMessage<bt_message>;
using ConstMessageIteratorInactivityMessage =
    CommonMessageIteratorInactivityMessage<const bt_message>;

namespace internal {

/*
 * Visiting traits of the message hierarchy.
 */
template <>
struct VisitTraits<bt_message> final
{
    /* clang-format off */
    template <typename LibObjT>
    using FinalObjs = std::tuple<CommonStreamBeginningMessage<LibObjT>,
                                 CommonStreamEndMessage<LibObjT>,
                                 CommonEventMessage<LibObjT>,
                                 CommonPacketBeginningMessage<LibObjT>,
                                 CommonPacketEndMessage<LibObjT>,
                                 CommonDiscardedEventsMessage<LibObjT>,
                                 CommonDiscardedPacketsMessage<LibObjT>,
                                 CommonMessageIteratorInactivityMessage<LibObjT>>;
    /* clang-format on */

    template <typename LibObjT, typename FuncT>
    static decltype(auto) dispatch(const CommonMessage<LibObjT> msg, const FuncT& func)
    {
        switch (msg.type()) {
        case MessageType::StreamBeginning:
            return func(msg.asStreamBeginning());
        case MessageType::StreamEnd:
            return func(msg.asStreamEnd());
        case MessageType::Event:
            return func(msg.asEvent());
        case MessageType::PacketBeginning:
            return func(msg.asPacketBeginning());
        case MessageType::PacketEnd:
            return func(msg.asPacketEnd());
        case MessageType::DiscardedEvents:
            return func(msg.asDiscardedEvents());
        case MessageType::DiscardedPackets:
            return func(msg.asDiscardedPackets());
        case MessageType::MessageIteratorInactivity:
            return func(msg.asMessageIteratorInactivity());
        }

        bt_common_abort();
    }
};

} /* namespace internal */

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_MESSAGE_HPP */
