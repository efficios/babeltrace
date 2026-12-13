/*
 * Copyright 2019-2020 (c) Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_HPP
#define BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_HPP

#include <functional>
#include <type_traits>

#include "common/assert.h"

namespace bt2 {

/*
 * Wrapper of libbabeltrace2 borrowed object pointer.
 *
 * An instance of this class wraps a pointer to a libbabeltrace2 object
 * of type `LibObjT` _without_ managing any reference counting.
 *
 * `LibObjT` is the direct libbabeltrace2 object type, for example
 * `bt_stream_class` or `const bt_value`.
 *
 * This is an abstract base class for any libbabeltrace2 object wrapper.
 *
 * The user of a wrapper, including methods of a derived class, can call
 * libObjPtr() to access the raw libbabeltrace2 object pointer.
 *
 * You may only build a wrapper with a pointer which isn't `nullptr`.
 *
 * See `OptionalBorrowedObject` for an optional version.
 */
template <typename LibObjT>
class BorrowedObject
{
    static_assert(!std::is_pointer_v<LibObjT>, "`LibObjT` must not be a pointer");

    /*
     * This makes it possible for a `BorrowedObject<const bt_something>`
     * instance to get assigned an instance of
     * `BorrowedObject<bt_something>` (“copy” constructor and
     * “assignment” operator).
     *
     * C++ forbids the other way around.
     */
    template <typename>
    friend class BorrowedObject;

private:
    /*
     * Whether or not you can assign this object from a borrowed object
     * of type `OtherLibObjT`.
     *
     * If `LibObjT` is const (for example, `const bt_value`), then
     * you may always assign from its non-const equivalent (for
     * example, `bt_value`). In C (correct):
     *
     *     bt_value * const meow = bt_value_bool_create_init(BT_TRUE);
     *     const bt_value * const mix = meow;
     *
     * If `LibObjT` is non-const, then you may not assign from its
     * const equivalent. In C (not correct):
     *
     *     const bt_value * const meow =
     *         bt_value_array_borrow_element_by_index_const(some_val, 17);
     *     bt_value * const mix = meow;
     */
    template <typename OtherLibObjT>
    static constexpr bool _assignableFromConst =
        std::is_const_v<LibObjT> || !std::is_const_v<OtherLibObjT>;

public:
    /* libbabeltrace2 object type */
    using LibObj = LibObjT;

    /* libbabeltrace2 raw object pointer type */
    using LibObjPtr = LibObjT *;

protected:
    /*
     * Builds a borrowed object to wrap the libbabeltrace2 object
     * pointer `libObjPtr`.
     *
     * `libObjPtr` must not be `nullptr`.
     */
    explicit BorrowedObject(const LibObjPtr libObjPtr) noexcept
        : _mLibObjPtr {libObjPtr}
    {
        BT_ASSERT_DBG(libObjPtr);
    }

    /*
     * Generic “copy” constructor.
     *
     * This converting constructor accepts both an
     * instance of this class and an instance (`other`) of
     * `BorrowedObject<ConstLibObjT>`, where `ConstLibObjT` is the
     * `const` version of `LibObjT`, if applicable. `OtherLibObjT` is
     * the type of the other libbabeltrace2 object.
     *
     * This makes it possible for a `BorrowedObject<const bt_something>`
     * instance to be built from an instance of
     * `BorrowedObject<bt_something>`. C++ forbids the other way around.
     */
    template <typename OtherLibObjT>
    BorrowedObject(const BorrowedObject<OtherLibObjT>& other) noexcept
        : BorrowedObject {other._mLibObjPtr}
    {
        static_assert(_assignableFromConst<OtherLibObjT>,
                      "Don't assign a non-const wrapper from a const wrapper.");
    }

    /*
     * Generic “assignment” operator.
     *
     * This operator accepts both an instance of this class and
     * an instance (`other`) of `BorrowedObject<ConstLibObjT>`,
     * where `ConstLibObjT` is the `const` version of `LibObjT`,
     * if applicable. `OtherLibObjT` is the type of the other
     * libbabeltrace2 object.
     *
     * This makes it possible for a `BorrowedObject<const bt_something>`
     * instance to get assigned an instance of
     * `BorrowedObject<bt_something>`. C++ forbids the other way around,
     * therefore we use a static assertion to show a more relevant
     * context in the compiler error message.
     *
     * Returns this wrapper.
     */
    template <typename OtherLibObjT>
    BorrowedObject operator=(const BorrowedObject<OtherLibObjT>& other) noexcept
    {
        static_assert(_assignableFromConst<OtherLibObjT>,
                      "Don't assign a non-const wrapper from a const wrapper.");

        _mLibObjPtr = other._mLibObjPtr;
        return *this;
    }

public:
    /*
     * Returns the hash of this object, solely based on its raw
     * libbabeltrace2 pointer.
     */
    std::size_t hash() const noexcept
    {
        return std::hash<LibObjPtr> {}(_mLibObjPtr);
    }

    /*
     * Returns whether or not this object is the exact same as `other`,
     * solely based on the raw libbabeltrace2 pointers.
     */
    bool isSame(const BorrowedObject& other) const noexcept
    {
        return _mLibObjPtr == other._mLibObjPtr;
    }

    /*
     * Returns the wrapped libbabeltrace2 object pointer.
     */
    LibObjPtr libObjPtr() const noexcept
    {
        return _mLibObjPtr;
    }

private:
    LibObjPtr _mLibObjPtr;
};

/*
 * Returns the constant version of the wrapper `obj`.
 *
 * For example, when `obj` is a `bt2::ClockClass`, this function returns
 * a `bt2::ConstClockClass` which wraps the same libbabeltrace2 object.
 *
 * Template parameters:
 *
 * `ObjTmplT`:
 *     Wrapper class template.
 *
 * `LibObjT`:
 *     libbabeltrace2 object type of `obj`.
 *
 * `RestT`:
 *     Other template parameters of `ObjTmplT`, if any.
 */
template <template <typename, typename...> class ObjTmplT, typename LibObjT, typename... RestT>
ObjTmplT<const LibObjT, RestT...> asConst(const ObjTmplT<LibObjT, RestT...> obj) noexcept
{
    return ObjTmplT<const LibObjT, RestT...> {obj};
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_HPP */
