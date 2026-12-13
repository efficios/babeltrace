/*
 * Copyright (c) 2019-2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_SHARED_OBJECT_HPP
#define BABELTRACE_CPP_COMMON_BT2_SHARED_OBJECT_HPP

#include <utility>

#include "optional-borrowed-object.hpp"

namespace bt2 {

/*
 * Shared version of wrapper of libbabeltrace2 borrowed object pointer.
 *
 * An instance of this class wraps an optional instance of
 * `ObjT` and manages the reference counting of the underlying
 * libbabeltrace2 object.
 *
 * When you move a shared object, it becomes empty, in that operator*()
 * and operator->() will either fail to assert in debug mode or trigger
 * a segmentation fault. You may call the reset() method to make a
 * shared object empty. Check whether or not a shared object is empty
 * with operator bool().
 *
 * The public ways to build a shared object are:
 *
 * SharedObject():
 *     Builds an empty shared object.
 *
 * createWithoutRef():
 *     Builds a shared object without getting an initial reference.
 *
 * createWithRef():
 *     Builds a shared object, getting an initial reference.
 *
 * Template parameters:
 *
 * `ObjT`:
 *     Wrapper type.
 *
 * `LibObjT`:
 *     libbabeltrace2 object type, for example `bt_stream_class`
 *     or `const bt_value`.
 *
 * `GetRefFuncV`:
 *     libbabeltrace2 function which increments the reference count of a
 *     `LibObjT` object, for example bt_stream_class_get_ref().
 *
 * `PutRefFuncV`:
 *     libbabeltrace2 function which decrements the reference count of a
 *     `LibObjT` object, for example bt_stream_class_put_ref().
 */
template <typename ObjT, typename LibObjT, auto GetRefFuncV, auto PutRefFuncV>
class SharedObject final
{
    /*
     * This makes it possible for a
     * `SharedObject<Something, bt_something, ...>` instance to get
     * assigned an instance of
     * `SharedObject<SpecificSomething, bt_something, ...>` (copy/move
     * constructors and assignment operators), given that
     * `SpecificSomething` inherits `Something`.
     */
    template <typename, typename, auto, auto>
    friend class SharedObject;

public:
    /*
     * Builds an empty shared object.
     */
    explicit SharedObject() noexcept
    {
    }

private:
    /*
     * Builds a shared object from `obj` without getting a reference.
     */
    explicit SharedObject(const ObjT& obj) noexcept
        : _mObj {obj}
    {
    }

    /*
     * Common generic “copy” constructor.
     *
     * This constructor is meant to be delegated to by the copy
     * constructor and the generic “copy” constructor.
     *
     * The second parameter, of type `int`, makes it possible to
     * delegate by deduction as you can't explicit the template
     * parameters when delegating to a constructor template.
     */
    template <typename OtherObjT, typename OtherLibObjT>
    SharedObject(const SharedObject<OtherObjT, OtherLibObjT, GetRefFuncV, PutRefFuncV>& other,
                 int) noexcept
        : _mObj {other._mObj}
    {
        this->_getRef();
    }

    /*
     * Common generic “move” constructor.
     *
     * See the comment of the common generic “copy” constructor above.
     */
    template <typename OtherObjT, typename OtherLibObjT>
    SharedObject(SharedObject<OtherObjT, OtherLibObjT, GetRefFuncV, PutRefFuncV>&& other,
                 int) noexcept
        : _mObj {other._mObj}
    {
        /* Reset moved-from object */
        other._reset();
    }

public:
    /*
     * Builds and returns a shared object wrapping the borrowed object
     * `obj` _without_ getting a reference.
     */
    static SharedObject createWithoutRef(const ObjT& obj) noexcept
    {
        return SharedObject {obj};
    }

    /*
     * Builds a wrapper with the libbabeltrace2 raw pointer `libObjPtr`
     * and calls createWithoutRef(const ObjT&), returning a shared
     * object wrapping `libObjPtr`.
     */
    static SharedObject createWithoutRef(LibObjT * const libObjPtr) noexcept
    {
        return SharedObject::createWithoutRef(ObjT {libObjPtr});
    }

    /*
     * Builds and returns a shared object wrapping the borrowed object
     * `obj`, immediately getting a new reference.
     */
    static SharedObject createWithRef(const ObjT& obj) noexcept
    {
        SharedObject sharedObj {obj};

        sharedObj._getRefNoNullCheck();
        return sharedObj;
    }

    /*
     * Copy constructor.
     *
     * `other` keeps its current reference count.
     */
    SharedObject(const SharedObject& other) noexcept
        : SharedObject {other, 0}
    {
    }

    /*
     * Move constructor.
     */
    SharedObject(SharedObject&& other) noexcept
        : SharedObject {std::move(other), 0}
    {
    }

    /*
     * Copy assignment operator, returning this shared object.
     *
     * `other` keeps its current reference count.
     */
    SharedObject& operator=(const SharedObject& other) noexcept
    {
        /* Use generic "copy" assignment operator */
        return this->operator= <ObjT, LibObjT>(other);
    }

    /*
     * Move assignment operator, returning this shared object.
     */
    SharedObject& operator=(SharedObject&& other) noexcept
    {
        /* Use generic "move" assignment operator */
        return this->operator= <ObjT, LibObjT>(std::move(other));
    }

    /*
     * Generic “copy” constructor.
     *
     * See the `friend class SharedObject` comment above.
     */
    template <typename OtherObjT, typename OtherLibObjT>
    SharedObject(
        const SharedObject<OtherObjT, OtherLibObjT, GetRefFuncV, PutRefFuncV>& other) noexcept
        : SharedObject {other, 0}
    {
    }

    /*
     * Generic “move” constructor.
     *
     * See the `friend class SharedObject` comment above.
     */
    template <typename OtherObjT, typename OtherLibObjT>
    SharedObject(SharedObject<OtherObjT, OtherLibObjT, GetRefFuncV, PutRefFuncV>&& other) noexcept
        : SharedObject {std::move(other), 0}
    {
    }

    /*
     * Generic “copy” assignment operator.
     *
     * See the `friend class SharedObject` comment above.
     */
    template <typename OtherObjT, typename OtherLibObjT>
    SharedObject&
    operator=(const SharedObject<OtherObjT, OtherLibObjT, GetRefFuncV, PutRefFuncV>& other) noexcept
    {
        /* Put current object's reference */
        this->_putRef();

        /* Set new current object and get a reference */
        _mObj = other._mObj;
        this->_getRef();

        return *this;
    }

    /*
     * Generic “move” assignment operator.
     *
     * See the `friend class SharedObject` comment above.
     */
    template <typename OtherObjT, typename OtherLibObjT>
    SharedObject&
    operator=(SharedObject<OtherObjT, OtherLibObjT, GetRefFuncV, PutRefFuncV>&& other) noexcept
    {
        /* Put current object's reference */
        this->_putRef();

        /* Set new current object */
        _mObj = other._mObj;

        /* Reset moved-from object */
        other._reset();

        return *this;
    }

    ~SharedObject()
    {
        this->_putRef();
    }

    /*
     * Returns the wrapped borrowed object.
     */
    ObjT operator*() const noexcept
    {
        return *_mObj;
    }

    /*
     * Returns a proxy of the wrapped borrowed object.
     */
    BorrowedObjectProxy<ObjT> operator->() const noexcept
    {
        return _mObj.operator->();
    }

    /*
     * Returns true if this shared object is not empty.
     */
    explicit operator bool() const noexcept
    {
        return _mObj.hasObject();
    }

    /*
     * Makes this shared object empty.
     */
    void reset() noexcept
    {
        this->_putRef();
        this->_reset();
    }

    /*
     * Transfers the reference of the object which this shared object
     * wrapper manages and returns it (managed borrowed object), making
     * the caller become an active owner.
     *
     * This method makes this object empty.
     */
    ObjT release() noexcept
    {
        const auto obj = *_mObj;

        this->_reset();
        return obj;
    }

private:
    /*
     * Resets this shared object.
     *
     * To be used when moving it.
     */
    void _reset() noexcept
    {
        _mObj.reset();
    }

    /*
     * Gets a new reference using the configured libbabeltrace2
     * reference incrementation function, only if `_mObj` isn't null.
     */
    void _getRef() const noexcept
    {
        if (_mObj) {
            this->_getRefNoNullCheck();
        }
    }

    /*
     * Gets a new reference using the configured libbabeltrace2
     * reference incrementation function without any null check.
     */
    void _getRefNoNullCheck() const noexcept
    {
        GetRefFuncV(_mObj.libObjPtr());
    }

    /*
     * Puts a reference using the configured libbabeltrace2 reference
     * decrementation function, only if `_mObj` isn't null.
     */
    void _putRef() const noexcept
    {
        if (_mObj) {
            PutRefFuncV(_mObj.libObjPtr());
        }
    }

    OptionalBorrowedObject<ObjT> _mObj;
};

/*
 * Returns a shared object which wraps `obj`, getting a new reference.
 *
 * `ObjT` is the wrapper type, which must have a `Shared` type alias.
 *
 * For example, when `obj` is a `bt2::ClockClass`, this function returns
 * a `bt2::ClockClass::Shared`.
 */
template <typename ObjT>
typename ObjT::Shared toShared(const ObjT obj) noexcept
{
    return ObjT::Shared::createWithRef(obj);
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_SHARED_OBJECT_HPP */
