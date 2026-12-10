/*
 * Copyright (c) 2020-2021 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_TRACE_IR_HPP
#define BABELTRACE_CPP_COMMON_BT2_TRACE_IR_HPP

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <optional>
#include <type_traits>
#include <vector>

#include <babeltrace2/babeltrace.h>

#include "common/macros.h"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/bt2s/span.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object.hpp"
#include "clock-class.hpp"
#include "field-class.hpp"
#include "field-location.hpp"
#include "field.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "internal/utils.hpp"
#include "optional-borrowed-object.hpp"
#include "shared-object.hpp"
#include "value.hpp"

namespace bt2 {

template <typename LibObjT>
class CommonEvent;

template <typename LibObjT>
class CommonPacket;

template <typename LibObjT>
class CommonStream;

template <typename LibObjT>
class CommonTrace;

template <typename LibObjT>
class CommonEventClass;

template <typename LibObjT>
class CommonStreamClass;

template <typename LibObjT>
class CommonTraceClass;

namespace internal {

template <typename LibObjT>
using DepStructField = DepType<LibObjT, StructureField, ConstStructureField>;

} /* namespace internal */

/*
 * Wraps an event.
 *
 * Template for:
 *
 * • `Event`
 * • `ConstEvent`
 */
template <typename LibObjT>
class CommonEvent final : public BorrowedObject<LibObjT>
{
private:
    using _Packet = internal::DepPacket<LibObjT>;
    using _Stream = internal::DepStream<LibObjT>;
    using _StructureField = internal::DepStructField<LibObjT>;

public:
    using Class = internal::DepType<LibObjT, CommonEventClass<bt_event_class>,
                                    CommonEventClass<const bt_event_class>>;

    explicit CommonEvent(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstEvent` from an `Event`.
     */
    template <typename OtherLibObjT>
    CommonEvent(const CommonEvent<OtherLibObjT> event) noexcept
        : BorrowedObject<LibObjT> {event}
    {
    }

    Class cls() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return Class {bt_event_borrow_class_const(this->libObjPtr())};
        } else {
            return Class {bt_event_borrow_class(this->libObjPtr())};
        }
    }

    _Stream stream() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_event_borrow_stream_const(this->libObjPtr())};
        } else {
            return _Stream {bt_event_borrow_stream(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<_Packet> packet() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_event_borrow_packet_const(this->libObjPtr());
        } else {
            return bt_event_borrow_packet(this->libObjPtr());
        }
    }

    OptionalBorrowedObject<_StructureField> payloadField() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_event_borrow_payload_field_const(this->libObjPtr());
        } else {
            return bt_event_borrow_payload_field(this->libObjPtr());
        }
    }

    OptionalBorrowedObject<_StructureField> specificContextField() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_event_borrow_specific_context_field_const(this->libObjPtr());
        } else {
            return bt_event_borrow_specific_context_field(this->libObjPtr());
        }
    }

    OptionalBorrowedObject<_StructureField> commonContextField() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_event_borrow_common_context_field_const(this->libObjPtr());
        } else {
            return bt_event_borrow_common_context_field(this->libObjPtr());
        }
    }
};

using Event = CommonEvent<bt_event>;
using ConstEvent = CommonEvent<const bt_event>;

/*
 * Wraps a packet.
 *
 * Template for:
 *
 * • `Packet`
 * • `ConstPacket`
 */
template <typename LibObjT>
class CommonPacket final : public BorrowedObject<LibObjT>
{
private:
    using _Stream = internal::DepStream<LibObjT>;
    using _StructureField = internal::DepStructField<LibObjT>;

public:
    using Shared = SharedObject<CommonPacket, LibObjT, bt_packet_get_ref, bt_packet_put_ref>;

    explicit CommonPacket(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstPacket` from a `Packet`.
     */
    template <typename OtherLibObjT>
    CommonPacket(const CommonPacket<OtherLibObjT> packet) noexcept
        : BorrowedObject<LibObjT> {packet}
    {
    }

    _Stream stream() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_packet_borrow_stream_const(this->libObjPtr())};
        } else {
            return _Stream {bt_packet_borrow_stream(this->libObjPtr())};
        }
    }

    OptionalBorrowedObject<_StructureField> contextField() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_packet_borrow_context_field_const(this->libObjPtr());
        } else {
            return bt_packet_borrow_context_field(this->libObjPtr());
        }
    }
};

using Packet = CommonPacket<bt_packet>;
using ConstPacket = CommonPacket<const bt_packet>;

/*
 * Wraps a stream.
 *
 * Template for:
 *
 * • `Stream`
 * • `ConstStream`
 */
template <typename LibObjT>
class CommonStream final : public BorrowedObject<LibObjT>
{
private:
    using _Trace = internal::DepType<LibObjT, CommonTrace<bt_trace>, CommonTrace<const bt_trace>>;

public:
    using Shared = SharedObject<CommonStream, LibObjT, bt_stream_get_ref, bt_stream_put_ref>;
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    using Class = internal::DepType<LibObjT, CommonStreamClass<bt_stream_class>,
                                    CommonStreamClass<const bt_stream_class>>;

    explicit CommonStream(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstStream` from a `Stream`.
     */
    template <typename OtherLibObjT>
    CommonStream(const CommonStream<OtherLibObjT> stream) noexcept
        : BorrowedObject<LibObjT> {stream}
    {
    }

    Packet::Shared createPacket() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStream`.");

        return internal::sharedFromCreatedObjPtr<Packet>(bt_packet_create(this->libObjPtr()));
    }

    Class cls() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return Class {bt_stream_borrow_class_const(this->libObjPtr())};
        } else {
            return Class {bt_stream_borrow_class(this->libObjPtr())};
        }
    }

    _Trace trace() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Trace {bt_stream_borrow_trace_const(this->libObjPtr())};
        } else {
            return _Trace {bt_stream_borrow_trace(this->libObjPtr())};
        }
    }

    std::uint64_t id() const noexcept
    {
        return bt_stream_get_id(this->libObjPtr());
    }

    CommonStream name(const bt2c::CStringView name) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStream`.");

        if (bt_stream_set_name(this->libObjPtr(), name) == BT_STREAM_SET_NAME_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_stream_get_name(this->libObjPtr());
    }

    template <typename LibValT>
    CommonStream userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStream`.");

        bt_stream_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {bt_stream_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {bt_stream_borrow_user_attributes(this->libObjPtr())};
        }
    }
};

using Stream = CommonStream<bt_stream>;
using ConstStream = CommonStream<const bt_stream>;

/*
 * Wraps a trace.
 *
 * Template for:
 *
 * • `Trace`
 * • `ConstTrace`
 */
template <typename LibObjT>
class CommonTrace final : public BorrowedObject<LibObjT>
{
private:
    using _Stream = internal::DepStream<LibObjT>;

public:
    using Shared = SharedObject<CommonTrace, LibObjT, bt_trace_get_ref, bt_trace_put_ref>;
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    using Class = internal::DepType<LibObjT, CommonTraceClass<bt_trace_class>,
                                    CommonTraceClass<const bt_trace_class>>;

    struct ConstEnvironmentEntry
    {
        bt2c::CStringView name;
        ConstValue value;
    };

    explicit CommonTrace(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstTrace` from a `Trace`.
     */
    template <typename OtherLibObjT>
    CommonTrace(const CommonTrace<OtherLibObjT> trace) noexcept
        : BorrowedObject<LibObjT> {trace}
    {
    }

    Class cls() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return Class {bt_trace_borrow_class_const(this->libObjPtr())};
        } else {
            return Class {bt_trace_borrow_class(this->libObjPtr())};
        }
    }

    CommonTrace nameSpace(const bt2c::CStringView nameSpace) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        if (bt_trace_set_namespace(this->libObjPtr(), nameSpace) ==
            BT_TRACE_SET_NAMESPACE_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView nameSpace() const noexcept
    {
        return bt_trace_get_namespace(this->libObjPtr());
    }

    CommonTrace name(const bt2c::CStringView name) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        if (bt_trace_set_name(this->libObjPtr(), name) == BT_TRACE_SET_NAME_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_trace_get_name(this->libObjPtr());
    }

    CommonTrace uid(const bt2c::CStringView uid) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        if (bt_trace_set_uid(this->libObjPtr(), uid) == BT_TRACE_SET_UID_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView uid() const noexcept
    {
        return bt_trace_get_uid(this->libObjPtr());
    }

    IdentityView identity() const noexcept
    {
        return IdentityView {this->nameSpace(), this->name(), this->uid()};
    }

    CommonTrace uuid(const bt2c::UuidView& uuid) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        bt_trace_set_uuid(this->libObjPtr(), uuid.begin());
        return *this;
    }

    std::optional<bt2c::UuidView> uuid() const noexcept
    {
        if (const auto uuid = bt_trace_get_uuid(this->libObjPtr())) {
            return bt2c::UuidView {uuid};
        }

        return std::nullopt;
    }

    std::uint64_t length() const noexcept
    {
        return bt_trace_get_stream_count(this->libObjPtr());
    }

    _Stream operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _Stream {bt_trace_borrow_stream_by_index_const(this->libObjPtr(), index)};
        } else {
            return _Stream {bt_trace_borrow_stream_by_index(this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<_Stream> streamById(const std::uint64_t id) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_trace_borrow_stream_by_id_const(this->libObjPtr(), id);
        } else {
            return bt_trace_borrow_stream_by_id(this->libObjPtr(), id);
        }
    }

    CommonTrace environmentEntry(const bt2c::CStringView name, const std::int64_t val) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        if (bt_trace_set_environment_entry_integer(this->libObjPtr(), name, val) ==
            BT_TRACE_SET_ENVIRONMENT_ENTRY_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    CommonTrace environmentEntry(const bt2c::CStringView name, const bt2c::CStringView val) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        if (bt_trace_set_environment_entry_string(this->libObjPtr(), name, val) ==
            BT_TRACE_SET_ENVIRONMENT_ENTRY_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    std::uint64_t environmentSize() const noexcept
    {
        return bt_trace_get_environment_entry_count(this->libObjPtr());
    }

    ConstEnvironmentEntry environmentEntry(const std::uint64_t index) const noexcept
    {
        const char *name;
        const bt_value *libObjPtr;

        bt_trace_borrow_environment_entry_by_index_const(this->libObjPtr(), index, &name,
                                                         &libObjPtr);
        return ConstEnvironmentEntry {name, ConstValue {libObjPtr}};
    }

    OptionalBorrowedObject<ConstValue> environmentEntry(const bt2c::CStringView name) const noexcept
    {
        return bt_trace_borrow_environment_entry_value_by_name_const(this->libObjPtr(), name);
    }

    template <typename LibValT>
    CommonTrace userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTrace`.");

        bt_trace_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {bt_trace_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {bt_trace_borrow_user_attributes(this->libObjPtr())};
        }
    }
};

using Trace = CommonTrace<bt_trace>;
using ConstTrace = CommonTrace<const bt_trace>;

namespace internal {

template <typename LibObjT>
using DepStructFc = DepType<LibObjT, StructureFieldClass, ConstStructureFieldClass>;

} /* namespace internal */

/* Avoid `-Wshadow` error on GCC, conflicting with `bt2::Error` */
BT_DIAG_PUSH
BT_DIAG_IGNORE_SHADOW

/* clang-format off */

WISE_ENUM_CLASS(EventClassLogLevel,
    (Emergency,     BT_EVENT_CLASS_LOG_LEVEL_EMERGENCY),
    (Alert,         BT_EVENT_CLASS_LOG_LEVEL_ALERT),
    (Critical,      BT_EVENT_CLASS_LOG_LEVEL_CRITICAL),
    (Error,         BT_EVENT_CLASS_LOG_LEVEL_ERROR),
    (Warning,       BT_EVENT_CLASS_LOG_LEVEL_WARNING),
    (Notice,        BT_EVENT_CLASS_LOG_LEVEL_NOTICE),
    (Info,          BT_EVENT_CLASS_LOG_LEVEL_INFO),
    (DebugSystem,   BT_EVENT_CLASS_LOG_LEVEL_DEBUG_SYSTEM),
    (DebugProgram,  BT_EVENT_CLASS_LOG_LEVEL_DEBUG_PROGRAM),
    (DebugProcess,  BT_EVENT_CLASS_LOG_LEVEL_DEBUG_PROCESS),
    (DebugModule,   BT_EVENT_CLASS_LOG_LEVEL_DEBUG_MODULE),
    (DebugUnit,     BT_EVENT_CLASS_LOG_LEVEL_DEBUG_UNIT),
    (DebugFunction, BT_EVENT_CLASS_LOG_LEVEL_DEBUG_FUNCTION),
    (DebugLine,     BT_EVENT_CLASS_LOG_LEVEL_DEBUG_LINE),
    (Debug,         BT_EVENT_CLASS_LOG_LEVEL_DEBUG))

/* clang-format on */

BT_DIAG_POP

/*
 * Wraps an event class.
 *
 * Template for:
 *
 * • `EventClass`
 * • `ConstEventClass`
 */
template <typename LibObjT>
class CommonEventClass final : public BorrowedObject<LibObjT>
{
private:
    using _StructureFieldClass = internal::DepStructFc<LibObjT>;

    using _StreamClass = internal::DepType<LibObjT, CommonStreamClass<bt_stream_class>,
                                           CommonStreamClass<const bt_stream_class>>;

public:
    using Shared =
        SharedObject<CommonEventClass, LibObjT, bt_event_class_get_ref, bt_event_class_put_ref>;
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    explicit CommonEventClass(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstEventClass` from an `EventClass`.
     */
    template <typename OtherLibObjT>
    CommonEventClass(const CommonEventClass<OtherLibObjT> eventClass) noexcept
        : BorrowedObject<LibObjT> {eventClass}
    {
    }

    _StreamClass streamClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _StreamClass {bt_event_class_borrow_stream_class_const(this->libObjPtr())};
        } else {
            return _StreamClass {bt_event_class_borrow_stream_class(this->libObjPtr())};
        }
    }

    std::uint64_t id() const noexcept
    {
        return bt_event_class_get_id(this->libObjPtr());
    }

    CommonEventClass nameSpace(const bt2c::CStringView nameSpace) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        if (bt_event_class_set_namespace(this->libObjPtr(), nameSpace) ==
            BT_EVENT_CLASS_SET_NAMESPACE_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView nameSpace() const noexcept
    {
        return bt_event_class_get_namespace(this->libObjPtr());
    }

    CommonEventClass name(const bt2c::CStringView name) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        if (bt_event_class_set_name(this->libObjPtr(), name) ==
            BT_EVENT_CLASS_SET_NAME_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_event_class_get_name(this->libObjPtr());
    }

    CommonEventClass uid(const bt2c::CStringView uid) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        if (bt_event_class_set_uid(this->libObjPtr(), uid) ==
            BT_EVENT_CLASS_SET_UID_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView uid() const noexcept
    {
        return bt_event_class_get_uid(this->libObjPtr());
    }

    CommonEventClass logLevel(const EventClassLogLevel logLevel) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        bt_event_class_set_log_level(this->libObjPtr(),
                                     static_cast<bt_event_class_log_level>(logLevel));
        return *this;
    }

    std::optional<EventClassLogLevel> logLevel() const noexcept
    {
        bt_event_class_log_level libLogLevel;

        if (bt_event_class_get_log_level(this->libObjPtr(), &libLogLevel)) {
            return static_cast<EventClassLogLevel>(libLogLevel);
        }

        return std::nullopt;
    }

    CommonEventClass emfUri(const bt2c::CStringView emfUri) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        if (bt_event_class_set_emf_uri(this->libObjPtr(), emfUri) ==
            BT_EVENT_CLASS_SET_EMF_URI_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView emfUri() const noexcept
    {
        return bt_event_class_get_emf_uri(this->libObjPtr());
    }

    CommonEventClass payloadFieldClass(const StructureFieldClass fc) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        const auto status =
            bt_event_class_set_payload_field_class(this->libObjPtr(), fc.libObjPtr());

        if (status == BT_EVENT_CLASS_SET_FIELD_CLASS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    OptionalBorrowedObject<_StructureFieldClass> payloadFieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_event_class_borrow_payload_field_class_const(this->libObjPtr());
        } else {
            return bt_event_class_borrow_payload_field_class(this->libObjPtr());
        }
    }

    CommonEventClass specificContextFieldClass(const StructureFieldClass fc) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        const auto status =
            bt_event_class_set_specific_context_field_class(this->libObjPtr(), fc.libObjPtr());

        if (status == BT_EVENT_CLASS_SET_FIELD_CLASS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    OptionalBorrowedObject<_StructureFieldClass> specificContextFieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_event_class_borrow_specific_context_field_class_const(this->libObjPtr());
        } else {
            return bt_event_class_borrow_specific_context_field_class(this->libObjPtr());
        }
    }

    template <typename LibValT>
    CommonEventClass userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstEventClass`.");

        bt_event_class_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {bt_event_class_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {bt_event_class_borrow_user_attributes(this->libObjPtr())};
        }
    }
};

using EventClass = CommonEventClass<bt_event_class>;
using ConstEventClass = CommonEventClass<const bt_event_class>;

/*
 * Wraps a stream class.
 *
 * Template for:
 *
 * • `StreamClass`
 * • `ConstStreamClass`
 */
template <typename LibObjT>
class CommonStreamClass final : public BorrowedObject<LibObjT>
{
private:
    using _StructureFieldClass = internal::DepStructFc<LibObjT>;

    using _TraceClass = internal::DepType<LibObjT, CommonTraceClass<bt_trace_class>,
                                          CommonTraceClass<const bt_trace_class>>;

    using _EventClass = internal::DepType<LibObjT, CommonEventClass<bt_event_class>,
                                          CommonEventClass<const bt_event_class>>;

    using _ClockClass = internal::DepType<LibObjT, ClockClass, ConstClockClass>;

public:
    using Shared =
        SharedObject<CommonStreamClass, LibObjT, bt_stream_class_get_ref, bt_stream_class_put_ref>;
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    explicit CommonStreamClass(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstStreamClass` from a `StreamClass`.
     */
    template <typename OtherLibObjT>
    CommonStreamClass(const CommonStreamClass<OtherLibObjT> streamClass) noexcept
        : BorrowedObject<LibObjT> {streamClass}
    {
    }

    Stream::Shared instantiate(const Trace trace) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        return internal::sharedFromCreatedObjPtr<Stream>(
            bt_stream_create(this->libObjPtr(), trace.libObjPtr()));
    }

    Stream::Shared instantiate(const Trace trace, const std::uint64_t id) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        return internal::sharedFromCreatedObjPtr<Stream>(
            bt_stream_create_with_id(this->libObjPtr(), trace.libObjPtr(), id));
    }

    EventClass::Shared createEventClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        return internal::sharedFromCreatedObjPtr<EventClass>(
            bt_event_class_create(this->libObjPtr()));
    }

    EventClass::Shared createEventClass(const std::uint64_t id) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        return internal::sharedFromCreatedObjPtr<EventClass>(
            bt_event_class_create_with_id(this->libObjPtr(), id));
    }

    _TraceClass traceClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _TraceClass {bt_stream_class_borrow_trace_class_const(this->libObjPtr())};
        } else {
            return _TraceClass {bt_stream_class_borrow_trace_class(this->libObjPtr())};
        }
    }

    std::uint64_t id() const noexcept
    {
        return bt_stream_class_get_id(this->libObjPtr());
    }

    CommonStreamClass nameSpace(const bt2c::CStringView nameSpace) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        if (bt_stream_class_set_namespace(this->libObjPtr(), nameSpace) ==
            BT_STREAM_CLASS_SET_NAMESPACE_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView nameSpace() const noexcept
    {
        return bt_stream_class_get_namespace(this->libObjPtr());
    }

    CommonStreamClass name(const bt2c::CStringView name) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        if (bt_stream_class_set_name(this->libObjPtr(), name) ==
            BT_STREAM_CLASS_SET_NAME_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_stream_class_get_name(this->libObjPtr());
    }

    CommonStreamClass uid(const bt2c::CStringView uid) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        if (bt_stream_class_set_uid(this->libObjPtr(), uid) ==
            BT_STREAM_CLASS_SET_UID_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    bt2c::CStringView uid() const noexcept
    {
        return bt_stream_class_get_uid(this->libObjPtr());
    }

    CommonStreamClass assignsAutomaticEventClassId(const bool val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        bt_stream_class_set_assigns_automatic_event_class_id(this->libObjPtr(),
                                                             static_cast<bt_bool>(val));
        return *this;
    }

    bool assignsAutomaticEventClassId() const noexcept
    {
        return static_cast<bool>(
            bt_stream_class_assigns_automatic_event_class_id(this->libObjPtr()));
    }

    CommonStreamClass assignsAutomaticStreamId(const bool val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        bt_stream_class_set_assigns_automatic_stream_id(this->libObjPtr(),
                                                        static_cast<bt_bool>(val));
        return *this;
    }

    bool assignsAutomaticStreamId() const noexcept
    {
        return static_cast<bool>(bt_stream_class_assigns_automatic_stream_id(this->libObjPtr()));
    }

    CommonStreamClass supportsPackets(const bool supportsPackets,
                                      const bool withBeginningDefaultClkSnapshot,
                                      const bool withEndDefaultClkSnapshot) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        bt_stream_class_set_supports_packets(this->libObjPtr(),
                                             static_cast<bt_bool>(supportsPackets),
                                             static_cast<bt_bool>(withBeginningDefaultClkSnapshot),
                                             static_cast<bt_bool>(withEndDefaultClkSnapshot));
        return *this;
    }

    bool supportsPackets() const noexcept
    {
        return static_cast<bool>(bt_stream_class_supports_packets(this->libObjPtr()));
    }

    bool packetsHaveBeginningClockSnapshot() const noexcept
    {
        return static_cast<bool>(
            bt_stream_class_packets_have_beginning_default_clock_snapshot(this->libObjPtr()));
    }

    bool packetsHaveEndClockSnapshot() const noexcept
    {
        return static_cast<bool>(
            bt_stream_class_packets_have_end_default_clock_snapshot(this->libObjPtr()));
    }

    CommonStreamClass supportsDiscardedEvents(const bool supportsDiscardedEvents,
                                              const bool withDefaultClkSnapshots) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        bt_stream_class_set_supports_discarded_events(
            this->libObjPtr(), static_cast<bt_bool>(supportsDiscardedEvents),
            static_cast<bt_bool>(withDefaultClkSnapshots));
        return *this;
    }

    bool supportsDiscardedEvents() const noexcept
    {
        return static_cast<bool>(bt_stream_class_supports_discarded_events(this->libObjPtr()));
    }

    bool discardedEventsHaveDefaultClockSnapshots() const noexcept
    {
        return static_cast<bool>(
            bt_stream_class_discarded_events_have_default_clock_snapshots(this->libObjPtr()));
    }

    CommonStreamClass supportsDiscardedPackets(const bool supportsDiscardedPackets,
                                               const bool withDefaultClkSnapshots) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        bt_stream_class_set_supports_discarded_packets(
            this->libObjPtr(), static_cast<bt_bool>(supportsDiscardedPackets),
            static_cast<bt_bool>(withDefaultClkSnapshots));
        return *this;
    }

    bool supportsDiscardedPackets() const noexcept
    {
        return static_cast<bool>(bt_stream_class_supports_discarded_packets(this->libObjPtr()));
    }

    bool discardedPacketsHaveDefaultClockSnapshots() const noexcept
    {
        return static_cast<bool>(
            bt_stream_class_discarded_packets_have_default_clock_snapshots(this->libObjPtr()));
    }

    CommonStreamClass defaultClockClass(const ClockClass clkCls) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        const auto status =
            bt_stream_class_set_default_clock_class(this->libObjPtr(), clkCls.libObjPtr());

        BT_ASSERT(status == BT_STREAM_CLASS_SET_DEFAULT_CLOCK_CLASS_STATUS_OK);
        return *this;
    }

    OptionalBorrowedObject<_ClockClass> defaultClockClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_stream_class_borrow_default_clock_class_const(this->libObjPtr());
        } else {
            return bt_stream_class_borrow_default_clock_class(this->libObjPtr());
        }
    }

    std::uint64_t length() const noexcept
    {
        return bt_stream_class_get_event_class_count(this->libObjPtr());
    }

    _EventClass operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _EventClass {
                bt_stream_class_borrow_event_class_by_index_const(this->libObjPtr(), index)};
        } else {
            return _EventClass {
                bt_stream_class_borrow_event_class_by_index(this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<_EventClass> eventClassById(const std::uint64_t id) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_stream_class_borrow_event_class_by_id_const(this->libObjPtr(), id);
        } else {
            return bt_stream_class_borrow_event_class_by_id(this->libObjPtr(), id);
        }
    }

    CommonStreamClass packetContextFieldClass(const StructureFieldClass fc) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        const auto status =
            bt_stream_class_set_packet_context_field_class(this->libObjPtr(), fc.libObjPtr());

        if (status == BT_STREAM_CLASS_SET_FIELD_CLASS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    OptionalBorrowedObject<_StructureFieldClass> packetContextFieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_stream_class_borrow_packet_context_field_class_const(this->libObjPtr());
        } else {
            return bt_stream_class_borrow_packet_context_field_class(this->libObjPtr());
        }
    }

    CommonStreamClass commonEventContextFieldClass(const StructureFieldClass fc) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        const auto status =
            bt_stream_class_set_event_common_context_field_class(this->libObjPtr(), fc.libObjPtr());

        if (status == BT_STREAM_CLASS_SET_FIELD_CLASS_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    OptionalBorrowedObject<_StructureFieldClass> commonEventContextFieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_stream_class_borrow_event_common_context_field_class_const(this->libObjPtr());
        } else {
            return bt_stream_class_borrow_event_common_context_field_class(this->libObjPtr());
        }
    }

    template <typename LibValT>
    CommonStreamClass userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstStreamClass`.");

        bt_stream_class_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {bt_stream_class_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {bt_stream_class_borrow_user_attributes(this->libObjPtr())};
        }
    }
};

using StreamClass = CommonStreamClass<bt_stream_class>;
using ConstStreamClass = CommonStreamClass<const bt_stream_class>;

/*
 * Wraps a trace class.
 *
 * Template for:
 *
 * • `TraceClass`
 * • `ConstTraceClass`
 */
template <typename LibObjT>
class CommonTraceClass final : public BorrowedObject<LibObjT>
{
private:
    using _StreamClass = internal::DepType<LibObjT, CommonStreamClass<bt_stream_class>,
                                           CommonStreamClass<const bt_stream_class>>;

public:
    using Shared =
        SharedObject<CommonTraceClass, LibObjT, bt_trace_class_get_ref, bt_trace_class_put_ref>;
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    explicit CommonTraceClass(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstTraceClass` from a `TraceClass`.
     */
    template <typename OtherLibObjT>
    CommonTraceClass(const CommonTraceClass<OtherLibObjT> traceClass) noexcept
        : BorrowedObject<LibObjT> {traceClass}
    {
    }

    Trace::Shared instantiate() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<Trace>(bt_trace_create(this->libObjPtr()));
    }

    std::uint64_t graphMipVersion() const noexcept
    {
        return bt_trace_class_get_graph_mip_version(this->libObjPtr());
    }

    ConstFieldLocation::Shared createFieldLocation(const ConstFieldLocation::Scope scope,
                                                   const bt2s::span<const char * const> items) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<ConstFieldLocation>(
            bt_field_location_create(this->libObjPtr(), static_cast<bt_field_location_scope>(scope),
                                     items.data(), items.size()));
    }

    ConstFieldLocation::Shared createFieldLocation(const ConstFieldLocation::Scope scope,
                                                   const bt2s::span<const std::string> items) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto ptrItems = std::invoke([items] {
            std::vector<const char *> v;

            for (auto& item : items) {
                v.push_back(item.data());
            }

            return v;
        });

        return this->createFieldLocation(scope, ptrItems);
    }

    ConstFieldLocation::Shared
    createFieldLocation(const ConstFieldLocation::Scope scope,
                        const std::initializer_list<const char *> items) const
    {
        return this->createFieldLocation(
            scope, bt2s::span<const char * const> {items.begin(), items.size()});
    }

    StreamClass::Shared createStreamClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<StreamClass>(
            bt_stream_class_create(this->libObjPtr()));
    }

    StreamClass::Shared createStreamClass(const std::uint64_t id) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<StreamClass>(
            bt_stream_class_create_with_id(this->libObjPtr(), id));
    }

    BoolFieldClass::Shared createBoolFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<BoolFieldClass>(
            bt_field_class_bool_create(this->libObjPtr()));
    }

    BitArrayFieldClass::Shared createBitArrayFieldClass(
        const std::uint64_t length,
        const std::initializer_list<BitArrayFieldClass::NewFlag> flags = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<BitArrayFieldClass>(
            bt_field_class_bit_array_create(this->libObjPtr(), length));

        for (const auto& flag : flags) {
            fc->addFlag(flag.label, flag.ranges);
        }

        return fc;
    }

    UnsignedIntegerFieldClass::Shared createUnsignedIntegerFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<UnsignedIntegerFieldClass>(
            bt_field_class_integer_unsigned_create(this->libObjPtr()));
    }

    SignedIntegerFieldClass::Shared createSignedIntegerFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<SignedIntegerFieldClass>(
            bt_field_class_integer_signed_create(this->libObjPtr()));
    }

    UnsignedEnumerationFieldClass::Shared createUnsignedEnumerationFieldClass(
        const std::initializer_list<UnsignedEnumerationFieldClass::NewMapping> mappings = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<UnsignedEnumerationFieldClass>(
            bt_field_class_enumeration_unsigned_create(this->libObjPtr()));

        for (const auto& mapping : mappings) {
            fc->addMapping(mapping.label, mapping.ranges);
        }

        return fc;
    }

    SignedEnumerationFieldClass::Shared createSignedEnumerationFieldClass(
        const std::initializer_list<SignedEnumerationFieldClass::NewMapping> mappings = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<SignedEnumerationFieldClass>(
            bt_field_class_enumeration_signed_create(this->libObjPtr()));

        for (const auto& mapping : mappings) {
            fc->addMapping(mapping.label, mapping.ranges);
        }

        return fc;
    }

    SinglePrecisionRealFieldClass::Shared createSinglePrecisionRealFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<SinglePrecisionRealFieldClass>(
            bt_field_class_real_single_precision_create(this->libObjPtr()));
    }

    DoublePrecisionRealFieldClass::Shared createDoublePrecisionRealFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DoublePrecisionRealFieldClass>(
            bt_field_class_real_double_precision_create(this->libObjPtr()));
    }

    StringFieldClass::Shared createStringFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<StringFieldClass>(
            bt_field_class_string_create(this->libObjPtr()));
    }

    StaticArrayFieldClass::Shared createStaticArrayFieldClass(const FieldClass elementFieldClass,
                                                              const std::uint64_t length) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<StaticArrayFieldClass>(
            bt_field_class_array_static_create(this->libObjPtr(), elementFieldClass.libObjPtr(),
                                               length));
    }

    DynamicArrayFieldClass::Shared
    createDynamicArrayFieldClass(const FieldClass elementFieldClass) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DynamicArrayFieldClass>(
            bt_field_class_array_dynamic_create(this->libObjPtr(), elementFieldClass.libObjPtr(),
                                                nullptr));
    }

    DynamicArrayWithLengthFieldClass::Shared
    createDynamicArrayFieldClass(const FieldClass elementFieldClass,
                                 const UnsignedIntegerFieldClass lengthFieldClass) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DynamicArrayWithLengthFieldClass>(
            bt_field_class_array_dynamic_create(this->libObjPtr(), elementFieldClass.libObjPtr(),
                                                lengthFieldClass.libObjPtr()));
    }

    DynamicArrayFieldClass::Shared
    createDynamicArrayWithoutLengthFieldLocationFieldClass(const FieldClass elementFieldClass) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DynamicArrayFieldClass>(
            bt_field_class_array_dynamic_without_length_field_location_create(
                this->libObjPtr(), elementFieldClass.libObjPtr()));
    }

    DynamicArrayWithLengthFieldClass::Shared createDynamicArrayWithLengthFieldLocationFieldClass(
        const FieldClass elementFieldClass, const ConstFieldLocation lengthFieldLocation) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DynamicArrayWithLengthFieldClass>(
            bt_field_class_array_dynamic_with_length_field_location_create(
                this->libObjPtr(), elementFieldClass.libObjPtr(), lengthFieldLocation.libObjPtr()));
    }

    StaticBlobFieldClass::Shared createStaticBlobFieldClass(const std::uint64_t length) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<StaticBlobFieldClass>(
            bt_field_class_blob_static_create(this->libObjPtr(), length));
    }

    DynamicBlobFieldClass::Shared createDynamicBlobWithoutLengthFieldLocationFieldClass() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DynamicBlobFieldClass>(
            bt_field_class_blob_dynamic_without_length_field_location_create(this->libObjPtr()));
    }

    DynamicBlobWithLengthFieldClass::Shared createDynamicBlobWithLengthFieldLocationFieldClass(
        const ConstFieldLocation lengthFieldLocation) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<DynamicBlobWithLengthFieldClass>(
            bt_field_class_blob_dynamic_with_length_field_location_create(
                this->libObjPtr(), lengthFieldLocation.libObjPtr()));
    }

    StructureFieldClass::Shared createStructureFieldClass(
        const std::initializer_list<StructureFieldClass::NewMember> members = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<StructureFieldClass>(
            bt_field_class_structure_create(this->libObjPtr()));

        for (const auto& member : members) {
            fc->appendMember(member.name, member.fieldClass, member.userAttributes);
        }

        return fc;
    }

    OptionFieldClass::Shared createOptionFieldClass(const FieldClass optionalFieldClass) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionFieldClass>(
            bt_field_class_option_without_selector_create(this->libObjPtr(),
                                                          optionalFieldClass.libObjPtr()));
    }

    OptionFieldClass::Shared
    createOptionWithoutSelectorFieldLocationFieldClass(const FieldClass optionalFieldClass) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionFieldClass>(
            bt_field_class_option_without_selector_field_location_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr()));
    }

    OptionWithBoolSelectorFieldClass::Shared
    createOptionWithBoolSelectorFieldClass(const FieldClass optionalFieldClass,
                                           const FieldClass selectorFieldClass) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionWithBoolSelectorFieldClass>(
            bt_field_class_option_with_selector_field_bool_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr(), selectorFieldClass.libObjPtr()));
    }

    OptionWithBoolSelectorFieldClass::Shared createOptionWithBoolSelectorFieldLocationFieldClass(
        const FieldClass optionalFieldClass, const ConstFieldLocation selectorFieldLocation) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionWithBoolSelectorFieldClass>(
            bt_field_class_option_with_selector_field_location_bool_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr(),
                selectorFieldLocation.libObjPtr()));
    }

    OptionWithUnsignedIntegerSelectorFieldClass::Shared
    createOptionWithUnsignedIntegerSelectorFieldClass(
        const FieldClass optionalFieldClass, const UnsignedIntegerFieldClass selectorFieldClass,
        const ConstUnsignedIntegerRangeSet ranges) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionWithUnsignedIntegerSelectorFieldClass>(
            bt_field_class_option_with_selector_field_integer_unsigned_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr(), selectorFieldClass.libObjPtr(),
                ranges.libObjPtr()));
    }

    OptionWithUnsignedIntegerSelectorFieldClass::Shared
    createOptionWithUnsignedIntegerSelectorFieldLocationFieldClass(
        const FieldClass optionalFieldClass, const ConstFieldLocation selectorFieldLocation,
        const ConstUnsignedIntegerRangeSet ranges) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionWithUnsignedIntegerSelectorFieldClass>(
            bt_field_class_option_with_selector_field_location_integer_unsigned_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr(),
                selectorFieldLocation.libObjPtr(), ranges.libObjPtr()));
    }

    OptionWithSignedIntegerSelectorFieldClass::Shared
    createOptionWithSignedIntegerSelectorFieldClass(
        const FieldClass optionalFieldClass, const SignedIntegerFieldClass selectorFieldClass,
        const ConstSignedIntegerRangeSet ranges) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionWithSignedIntegerSelectorFieldClass>(
            bt_field_class_option_with_selector_field_integer_signed_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr(), selectorFieldClass.libObjPtr(),
                ranges.libObjPtr()));
    }

    OptionWithSignedIntegerSelectorFieldClass::Shared
    createOptionWithSignedIntegerSelectorFieldLocationFieldClass(
        const FieldClass optionalFieldClass, const ConstFieldLocation selectorFieldLocation,
        const ConstSignedIntegerRangeSet ranges) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        return internal::sharedFromCreatedObjPtr<OptionWithSignedIntegerSelectorFieldClass>(
            bt_field_class_option_with_selector_field_location_integer_signed_create(
                this->libObjPtr(), optionalFieldClass.libObjPtr(),
                selectorFieldLocation.libObjPtr(), ranges.libObjPtr()));
    }

    VariantWithoutSelectorFieldClass::Shared createVariantFieldClass(
        const std::initializer_list<VariantWithoutSelectorFieldClass::NewOption> options = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<VariantWithoutSelectorFieldClass>(
            bt_field_class_variant_create(this->libObjPtr(), nullptr));

        this->_appendVariantOptions(*fc, options);
        return fc;
    }

    VariantWithoutSelectorFieldClass::Shared createVariantWithoutSelectorFieldLocationFieldClass(
        const std::initializer_list<VariantWithoutSelectorFieldClass::NewOption> options = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<VariantWithoutSelectorFieldClass>(
            bt_field_class_variant_without_selector_field_location_create(this->libObjPtr()));

        this->_appendVariantOptions(*fc, options);
        return fc;
    }

    VariantWithUnsignedIntegerSelectorFieldClass::Shared
    createVariantWithUnsignedIntegerSelectorFieldClass(
        const UnsignedIntegerFieldClass selectorFieldClass,
        const std::initializer_list<VariantWithUnsignedIntegerSelectorFieldClass::NewOption>
            options = {}) const
    {
        return this->_createVariantWithIntegerSelectorFieldClass<
            VariantWithUnsignedIntegerSelectorFieldClass>(selectorFieldClass, options);
    }

    VariantWithUnsignedIntegerSelectorFieldClass::Shared
    createVariantWithUnsignedIntegerSelectorFieldLocationFieldClass(
        const ConstFieldLocation selectorFieldLocation,
        const std::initializer_list<VariantWithUnsignedIntegerSelectorFieldClass::NewOption>
            options = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc =
            internal::sharedFromCreatedObjPtr<VariantWithUnsignedIntegerSelectorFieldClass>(
                bt_field_class_variant_with_selector_field_location_integer_unsigned_create(
                    this->libObjPtr(), selectorFieldLocation.libObjPtr()));

        for (const auto& option : options) {
            fc->appendOption(option.name, option.fieldClass, option.ranges, option.userAttributes);
        }

        return fc;
    }

    VariantWithSignedIntegerSelectorFieldClass::Shared
    createVariantWithSignedIntegerSelectorFieldClass(
        const SignedIntegerFieldClass selectorFieldClass,
        const std::initializer_list<VariantWithSignedIntegerSelectorFieldClass::NewOption> options =
            {}) const
    {
        return this->_createVariantWithIntegerSelectorFieldClass<
            VariantWithSignedIntegerSelectorFieldClass>(selectorFieldClass, options);
    }

    VariantWithSignedIntegerSelectorFieldClass::Shared
    createVariantWithSignedIntegerSelectorFieldLocationFieldClass(
        const ConstFieldLocation selectorFieldLocation,
        const std::initializer_list<VariantWithSignedIntegerSelectorFieldClass::NewOption> options =
            {}) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc =
            internal::sharedFromCreatedObjPtr<VariantWithSignedIntegerSelectorFieldClass>(
                bt_field_class_variant_with_selector_field_location_integer_signed_create(
                    this->libObjPtr(), selectorFieldLocation.libObjPtr()));

        for (const auto& option : options) {
            fc->appendOption(option.name, option.fieldClass, option.ranges, option.userAttributes);
        }

        return fc;
    }

    CommonTraceClass assignsAutomaticStreamClassId(const bool val) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        bt_trace_class_set_assigns_automatic_stream_class_id(this->libObjPtr(),
                                                             static_cast<bt_bool>(val));
        return *this;
    }

    bool assignsAutomaticStreamClassId() const noexcept
    {
        return static_cast<bool>(
            bt_trace_class_assigns_automatic_stream_class_id(this->libObjPtr()));
    }

    std::uint64_t length() const noexcept
    {
        return bt_trace_class_get_stream_class_count(this->libObjPtr());
    }

    _StreamClass operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _StreamClass {
                bt_trace_class_borrow_stream_class_by_index_const(this->libObjPtr(), index)};
        } else {
            return _StreamClass {
                bt_trace_class_borrow_stream_class_by_index(this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<_StreamClass> streamClassById(const std::uint64_t id) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_trace_class_borrow_stream_class_by_id_const(this->libObjPtr(), id);
        } else {
            return bt_trace_class_borrow_stream_class_by_id(this->libObjPtr(), id);
        }
    }

    template <typename LibValT>
    CommonTraceClass userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        bt_trace_class_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {bt_trace_class_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {bt_trace_class_borrow_user_attributes(this->libObjPtr())};
        }
    }

private:
    static void _appendVariantOptions(
        const VariantWithoutSelectorFieldClass fc,
        const std::initializer_list<VariantWithoutSelectorFieldClass::NewOption> options)
    {
        for (const auto& option : options) {
            fc.appendOption(option.name, option.fieldClass, option.userAttributes);
        }
    }

    template <typename ObjT>
    typename ObjT::Shared _createVariantWithIntegerSelectorFieldClass(
        const IntegerFieldClass selectorFieldClass,
        const std::initializer_list<typename ObjT::NewOption> options) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstTraceClass`.");

        const auto fc = internal::sharedFromCreatedObjPtr<ObjT>(
            bt_field_class_variant_create(this->libObjPtr(), selectorFieldClass.libObjPtr()));

        for (const auto& option : options) {
            fc->appendOption(option.name, option.fieldClass, option.ranges, option.userAttributes);
        }

        return fc;
    }
};

using TraceClass = CommonTraceClass<bt_trace_class>;
using ConstTraceClass = CommonTraceClass<const bt_trace_class>;

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_TRACE_IR_HPP */
