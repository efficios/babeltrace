/*
 * Copyright (c) 2024 EfficiOS Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_ERROR_HPP
#define BABELTRACE_CPP_COMMON_BT2_ERROR_HPP

#include <cstdint>
#include <memory>
#include <tuple>

#include <fmt/format.h> /* IWYU pragma: keep */

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "component-class.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "visit.hpp"

/*
 * ERROR MANAGEMENT
 * ━━━━━━━━━━━━━━━━
 * This file offers a C++ version of the error management system
 * of libbabeltrace2.
 */

namespace bt2 {

class ConstComponentClassErrorCause;
class ConstComponentErrorCause;
class ConstMessageIteratorErrorCause;

/* Avoid `-Wshadow` error on GCC, conflicting with `bt2::ComponentClass` */
BT_DIAG_PUSH
BT_DIAG_IGNORE_SHADOW

/* clang-format off */

/*
 * Error cause actor type.
 */
WISE_ENUM_CLASS(ErrorCauseActorType,
    /* Unknown */
    (Unknown,           BT_ERROR_CAUSE_ACTOR_TYPE_UNKNOWN),

    /* Component */
    (Component,         BT_ERROR_CAUSE_ACTOR_TYPE_COMPONENT),

    /* Component class */
    (ComponentClass,    BT_ERROR_CAUSE_ACTOR_TYPE_COMPONENT_CLASS),

    /* Message iterator */
    (MessageIterator,   BT_ERROR_CAUSE_ACTOR_TYPE_MESSAGE_ITERATOR))

/* clang-format on */

BT_DIAG_POP

/*
 * Error cause wrapper.
 *
 * Wraps a `const bt_error_cause *` pointer and offers the corresponding
 * general `bt_error_cause_*` API.
 *
 * NOTE: The individual methods of this class aren't documented yet,
 * but they're straightforward to understand if you already know the
 * libbabeltrace2 C API.
 */
class ConstErrorCause : public BorrowedObject<const bt_error_cause>
{
public:
    explicit ConstErrorCause(const LibObjPtr libObjPtr) noexcept
        : BorrowedObject {libObjPtr}
    {
    }

    ErrorCauseActorType actorType() const noexcept
    {
        return static_cast<ErrorCauseActorType>(bt_error_cause_get_actor_type(this->libObjPtr()));
    }

    bool actorTypeIsComponentClass() const noexcept
    {
        return this->actorType() == ErrorCauseActorType::ComponentClass;
    }

    bool actorTypeIsComponent() const noexcept
    {
        return this->actorType() == ErrorCauseActorType::Component;
    }

    bool actorTypeIsMessageIterator() const noexcept
    {
        return this->actorType() == ErrorCauseActorType::MessageIterator;
    }

    ConstComponentClassErrorCause asComponentClass() const noexcept;
    ConstComponentErrorCause asComponent() const noexcept;
    ConstMessageIteratorErrorCause asMessageIterator() const noexcept;

    bt2c::CStringView message() const noexcept
    {
        return bt_error_cause_get_message(this->libObjPtr());
    }

    bt2c::CStringView moduleName() const noexcept
    {
        return bt_error_cause_get_module_name(this->libObjPtr());
    }

    bt2c::CStringView fileName() const noexcept
    {
        return bt_error_cause_get_file_name(this->libObjPtr());
    }

    std::uint64_t lineNumber() const noexcept
    {
        return bt_error_cause_get_line_number(this->libObjPtr());
    }
};

/*
 * Error cause with component class actor wrapper.
 *
 * Wraps a `const bt_error_cause *` pointer and offers the corresponding
 * specific `bt_error_cause_component_class_actor_*` API.
 *
 * NOTE: The individual methods of this class aren't documented yet,
 * but they're straightforward to understand if you already know the
 * libbabeltrace2 C API.
 */
class ConstComponentClassErrorCause final : public ConstErrorCause
{
public:
    explicit ConstComponentClassErrorCause(const LibObjPtr libObjPtr)
        : ConstErrorCause {libObjPtr}
    {
        BT_ASSERT(this->actorTypeIsComponentClass());
    }

    bt2::ComponentClassType componentClassType() const noexcept
    {
        return static_cast<bt2::ComponentClassType>(
            bt_error_cause_component_class_actor_get_component_class_type(this->libObjPtr()));
    }

    bt2c::CStringView componentClassName() const noexcept
    {
        return bt_error_cause_component_class_actor_get_component_class_name(this->libObjPtr());
    }

    bt2c::CStringView pluginName() const noexcept
    {
        return bt_error_cause_component_class_actor_get_plugin_name(this->libObjPtr());
    }
};

inline ConstComponentClassErrorCause ConstErrorCause::asComponentClass() const noexcept
{
    return ConstComponentClassErrorCause {this->libObjPtr()};
}

/*
 * Error cause with component actor wrapper.
 *
 * Wraps a `const bt_error_cause *` pointer and offers the corresponding
 * specific `bt_error_cause_component_actor_*` API.
 *
 * NOTE: The individual methods of this class aren't documented yet,
 * but they're straightforward to understand if you already know the
 * libbabeltrace2 C API.
 */
class ConstComponentErrorCause final : public ConstErrorCause
{
public:
    explicit ConstComponentErrorCause(const LibObjPtr libObjPtr)
        : ConstErrorCause {libObjPtr}
    {
        BT_ASSERT(this->actorTypeIsComponent());
    }

    bt2c::CStringView componentName() const noexcept
    {
        return bt_error_cause_component_actor_get_component_name(this->libObjPtr());
    }

    bt2::ComponentClassType componentClassType() const noexcept
    {
        return static_cast<bt2::ComponentClassType>(
            bt_error_cause_component_actor_get_component_class_type(this->libObjPtr()));
    }

    bt2c::CStringView componentClassName() const noexcept
    {
        return bt_error_cause_component_actor_get_component_class_name(this->libObjPtr());
    }

    bt2c::CStringView pluginName() const noexcept
    {
        return bt_error_cause_component_actor_get_plugin_name(this->libObjPtr());
    }
};

inline ConstComponentErrorCause ConstErrorCause::asComponent() const noexcept
{
    return ConstComponentErrorCause {this->libObjPtr()};
}

/*
 * Error cause with message iterator actor wrapper.
 *
 * Wraps a `const bt_error_cause *` pointer and offers the corresponding
 * specific `bt_error_cause_message_iterator_actor_*` API.
 *
 * NOTE: The individual methods of this class aren't documented yet,
 * but they're straightforward to understand if you already know the
 * libbabeltrace2 C API.
 */
class ConstMessageIteratorErrorCause final : public ConstErrorCause
{
public:
    explicit ConstMessageIteratorErrorCause(const LibObjPtr libObjPtr)
        : ConstErrorCause {libObjPtr}
    {
        BT_ASSERT(this->actorTypeIsMessageIterator());
    }

    bt2c::CStringView componentOutputPortName() const noexcept
    {
        return bt_error_cause_message_iterator_actor_get_component_output_port_name(
            this->libObjPtr());
    }

    bt2c::CStringView componentName() const noexcept
    {
        return bt_error_cause_message_iterator_actor_get_component_name(this->libObjPtr());
    }

    bt2::ComponentClassType componentClassType() const noexcept
    {
        return static_cast<bt2::ComponentClassType>(
            bt_error_cause_message_iterator_actor_get_component_class_type(this->libObjPtr()));
    }

    bt2c::CStringView componentClassName() const noexcept
    {
        return bt_error_cause_message_iterator_actor_get_component_class_name(this->libObjPtr());
    }

    bt2c::CStringView pluginName() const noexcept
    {
        return bt_error_cause_message_iterator_actor_get_plugin_name(this->libObjPtr());
    }
};

inline ConstMessageIteratorErrorCause ConstErrorCause::asMessageIterator() const noexcept
{
    return ConstMessageIteratorErrorCause {this->libObjPtr()};
}

namespace internal {

/*
 * Visiting traits of the error cause hierarchy.
 *
 * `ConstErrorCause` is itself the final class of an error cause having
 * an unknown actor.
 */
template <>
struct VisitTraits<bt_error_cause> final
{
    /* clang-format off */
    template <typename>
    using FinalObjs = std::tuple<ConstErrorCause,
                                 ConstComponentClassErrorCause,
                                 ConstComponentErrorCause,
                                 ConstMessageIteratorErrorCause>;
    /* clang-format on */

    template <typename FuncT>
    static decltype(auto) dispatch(const ConstErrorCause cause, const FuncT& func)
    {
        switch (cause.actorType()) {
        case ErrorCauseActorType::Unknown:
            return func(cause);
        case ErrorCauseActorType::ComponentClass:
            return func(cause.asComponentClass());
        case ErrorCauseActorType::Component:
            return func(cause.asComponent());
        case ErrorCauseActorType::MessageIterator:
            return func(cause.asMessageIterator());
        }

        bt_common_abort();
    }
};

} /* namespace internal */

class ConstError;

namespace internal {

/*
 * Functionality common between `ConstError` and `UniqueConstError`.
 */
template <typename ErrorType>
class ErrorMixin
{
public:
    /*
     * Returns the number of causes of this error.
     */
    std::uint64_t length() const noexcept
    {
        return bt_error_get_cause_count(_libObjPtr());
    }

    /*
     * Returns the borrowed cause of this error at the index `index`.
     *
     * `index` must be less than what length() returns.
     */
    ConstErrorCause operator[](const std::uint64_t index) const noexcept
    {
        return ConstErrorCause {bt_error_borrow_cause_by_index(_libObjPtr(), index)};
    }

private:
    const bt_error *_libObjPtr() const noexcept
    {
        return static_cast<const ErrorType *>(this)->libObjPtr();
    }
};

}; /* namespace internal */

/*
 * Unique error wrapper.
 *
 * This class wraps a `const bt_error *` pointer, as returned
 * by bt_current_thread_take_error().
 *
 * You may not copy an instance of `UniqueConstError`.
 *
 * Get the error of the current thread with takeCurrentThreadError().
 *
 * A `UniqueConstError` instance may be empty: use its operator bool()
 * to check its existence.
 *
 * Destroying a `UniqueConstError` instance releases (frees) the wrapped
 * thread error with bt_error_release().
 *
 * Move back the wrapped thread error to the current thread
 * with moveErrorToCurrentThread().
 */
class UniqueConstError final : public internal::ErrorMixin<UniqueConstError>
{
public:
    /* libbabeltrace2 raw object pointer type */
    using LibObjPtr = const bt_error *;

    /*
     * Builds a unique error to wrap the libbabeltrace2 thread error
     * pointer `libError`.
     */
    explicit UniqueConstError(const LibObjPtr libError) noexcept
        : _mLibError {libError}
    {
    }

    /*
     * Returns whether or not this error exists.
     */
    explicit operator bool() const noexcept
    {
        return this->libObjPtr();
    }

    /*
     * Returns the wrapped libbabeltrace2 thread error pointer.
     *
     * IMPORTANT: Do not call bt_current_thread_move_error() or
     * bt_error_release() with this pointer as this wrapper won't know.
     */
    LibObjPtr libObjPtr() const noexcept
    {
        return _mLibError.get();
    }

    /*
     * Makes this wrapper stop managing the thread error pointer,
     * returning the raw pointer.
     *
     * After this call, operator bool() returns false.
     */
    LibObjPtr release() noexcept
    {
        return _mLibError.release();
    }

    /*
     * Returns an iterator at the first cause of this error.
     *
     * This error must exist.
     */
    BorrowedObjectIterator<ConstError> begin() const noexcept;

    /*
     * Returns an iterator _after_ the last cause of this error.
     *
     * This error must exist.
     */
    BorrowedObjectIterator<ConstError> end() const noexcept;

private:
    struct _LibErrorDeleter final
    {
        void operator()(const LibObjPtr libError) const noexcept
        {
            bt_error_release(libError);
        }
    };

    std::unique_ptr<std::remove_pointer_t<LibObjPtr>, _LibErrorDeleter> _mLibError;
};

/*
 * Error wrapper.
 *
 * This class wraps a `const bt_error *` pointer without managing it:
 * unlike `UniqueConstError`, destroying a `ConstError` instance does
 * not release the wrapped error.
 *
 * Use this class to wrap a `const bt_error *` pointer which you
 * don't own.
 *
 * Unlike `UniqueConstError`, a `ConstError` instance may never be
 * empty: it always wraps a valid error.
 *
 * You may build a `ConstError` from a `UniqueConstError`, borrowing its
 * wrapped pointer.
 */
class ConstError final :
    public BorrowedObject<const bt_error>,
    public internal::ErrorMixin<ConstError>
{
public:
    /* Cause iterator type */
    using Iterator = BorrowedObjectIterator<ConstError>;

    /*
     * Builds an error to wrap the libbabeltrace2 error
     * pointer `libError`.
     *
     * `libError` must not be `nullptr`.
     */
    explicit ConstError(const LibObjPtr libError) noexcept
        : BorrowedObject {libError}
    {
        BT_ASSERT(libError);
    }

    /*
     * Builds an error to wrap the libbabeltrace2 error pointer of the
     * unique error `unique` (borrows its wrapped pointer).
     *
     * `unique` must not be empty.
     *
     * NOTE: Intentionally not explicit.
     */
    ConstError(const UniqueConstError& unique) noexcept
        : ConstError {unique.libObjPtr()}
    {
    }

    /*
     * Returns an iterator at the first cause of this error.
     */
    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    /*
     * Returns an iterator _after_ the last cause of this error.
     */
    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }
};

inline BorrowedObjectIterator<ConstError> UniqueConstError::begin() const noexcept
{
    return ConstError {*this}.begin();
}

inline BorrowedObjectIterator<ConstError> UniqueConstError::end() const noexcept
{
    return ConstError {*this}.end();
}

/*
 * Returns the current thread error, which can be empty, as a unique
 * error using bt_current_thread_take_error().
 */
inline UniqueConstError takeCurrentThreadError() noexcept
{
    return UniqueConstError {bt_current_thread_take_error()};
}

/*
 * Moves the error `error` back to the current thread
 * using bt_current_thread_move_error().
 *
 * After calling this function, `error` is empty.
 */
inline void moveErrorToCurrentThread(UniqueConstError error) noexcept
{
    bt_current_thread_move_error(error.release());
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_ERROR_HPP */
