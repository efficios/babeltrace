/*
 * Copyright (c) 2023 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_OPTIONAL_BORROWED_OBJECT_HPP
#define BABELTRACE_CPP_COMMON_BT2_OPTIONAL_BORROWED_OBJECT_HPP

#include <type_traits>

#include "borrowed-object-proxy.hpp"

namespace bt2 {

/*
 * Wrapper of optional libbabeltrace2 borrowed object pointer.
 *
 * An instance of this class template manages an optional contained
 * borrowed object of type `ObjT` (type of wrapper to make optional),
 * that is, a borrowed object that may or may not exist.
 *
 * Such an object considers that a `nullptr` libbabeltrace2 object
 * pointer means _none_. Therefore, using an `OptionalBorrowedObject`
 * isn't more costly, in time and space, as using a libbabeltrace2
 * object pointer in C, but offers the typical C++ optional interface.
 *
 * There's no `std::nullopt` equivalent: just use
 * OptionalBorrowedObject() or call reset().
 *
 * There are constructors and assignment operators which accept an
 * instance of another wrapper object or of another optional borrowed
 * object. For those, static assertions make sure that the assignment
 * would work with borrowed objects, for example:
 *
 *     auto sharedIntVal = bt2::createValue(23L);
 *
 *     bt2::OptionalBorrowedObject<Value> myVal {*sharedIntVal};
 *
 * This is needed because `OptionalBorrowedObject` only keeps a
 * libbabeltrace2 pointer (`_mLibObjPtr`), therefore it doesn't
 * automatically know the relation between wrapper classes.
 */
template <typename ObjT>
class OptionalBorrowedObject final
{
public:
    /* Wrapper type */
    using Obj = ObjT;

    /* libbabeltrace2 raw object pointer type */
    using LibObjPtr = typename ObjT::LibObjPtr;

    /*
     * Builds an optional borrowed object without an object.
     *
     * Intentionally not explicit.
     */
    OptionalBorrowedObject() noexcept = default;

    /*
     * Builds an optional borrowed object with an instance of `ObjT`
     * wrapping the libbabeltrace2 pointer `libObjPtr`.
     *
     * Intentionally not explicit.
     */
    OptionalBorrowedObject(const LibObjPtr libObjPtr) noexcept
        : _mLibObjPtr {libObjPtr}
    {
    }

    /*
     * Builds an optional borrowed object with an instance of `ObjT`
     * constructed from the other wrapper `obj`.
     *
     * It must be possible to construct an instance of `ObjT` with an
     * instance of `OtherObjT`.
     *
     * Intentionally not explicit.
     */
    template <typename OtherObjT>
    OptionalBorrowedObject(const OtherObjT obj) noexcept
        : _mLibObjPtr {obj.libObjPtr()}
    {
        static_assert(std::is_constructible_v<ObjT, OtherObjT>,
                      "`ObjT` is constructible with an instance of `OtherObjT`.");
    }

    /*
     * Builds an optional borrowed object from the other optional
     * borrowed object `optObj`, with or without an object.
     *
     * It must be possible to construct an instance of `ObjT` with an
     * instance of `OtherObjT`.
     *
     * Intentionally not explicit.
     */
    template <typename OtherObjT>
    OptionalBorrowedObject(const OptionalBorrowedObject<OtherObjT> optObj) noexcept
        : _mLibObjPtr {optObj.libObjPtr()}
    {
        static_assert(std::is_constructible_v<ObjT, OtherObjT>,
                      "`ObjT` is constructible with an instance of `OtherObjT`.");
    }

    /*
     * Makes this optional borrowed object have an instance of `ObjT`
     * wrapping the libbabeltrace2 pointer `libObjPtr`, returning this
     * optional borrowed object.
     */
    OptionalBorrowedObject& operator=(const LibObjPtr libObjPtr) noexcept
    {
        _mLibObjPtr = libObjPtr;
        return *this;
    }

    /*
     * Returns the wrapped libbabeltrace2 object pointer (may
     * be `nullptr`).
     */
    LibObjPtr libObjPtr() const noexcept
    {
        return _mLibObjPtr;
    }

    /*
     * Returns an instance of `ObjT` constructed from the wrapped
     * libbabeltrace2 object pointer.
     */
    ObjT object() const noexcept
    {
        return ObjT {_mLibObjPtr};
    }

    /*
     * Alias of object().
     */
    ObjT operator*() const noexcept
    {
        return this->object();
    }

    /*
     * Returns a proxy of an instance of `ObjT` constructed from the
     * wrapped libbabeltrace2 object pointer.
     */
    BorrowedObjectProxy<ObjT> operator->() const noexcept
    {
        return BorrowedObjectProxy<ObjT> {_mLibObjPtr};
    }

    /*
     * Returns whether or not this optional borrowed object contains a
     * wrapped object.
     */
    bool hasObject() const noexcept
    {
        return _mLibObjPtr;
    }

    /*
     * Alias of hasObject().
     */
    explicit operator bool() const noexcept
    {
        return this->hasObject();
    }

    /*
     * Makes this optional borrowed object empty.
     */
    void reset() noexcept
    {
        _mLibObjPtr = nullptr;
    }

private:
    typename ObjT::LibObjPtr _mLibObjPtr = nullptr;
};

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_OPTIONAL_BORROWED_OBJECT_HPP */
