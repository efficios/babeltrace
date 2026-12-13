/*
 * Copyright (c) 2022 Francis Deslauriers <francis.deslauriers@efficios.com>
 * Copyright (c) 2023 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_ITERATOR_HPP
#define BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_ITERATOR_HPP

#include <cstdint>
#include <type_traits>
#include <utility>

#include "common/assert.h"

#include "borrowed-object-proxy.hpp"

namespace bt2 {

/*
 * Wrapper container iterator.
 *
 * An iterator class to iterate an instance of a wrapper container of
 * type `ContainerT`.
 *
 * `ContainerT` must implement operator[]() to return the borrowed
 * object at the index `i`:
 *
 *     SomeObject operator[](std::uint64_t i) const noexcept;
 */
template <typename ContainerT>
class BorrowedObjectIterator final
{
    friend ContainerT;

public:
    /* Type of contained wrappers */
    using Object = std::remove_reference_t<
        decltype(std::declval<ContainerT>()[std::declval<std::uint64_t>()])>;

private:
    explicit BorrowedObjectIterator(const ContainerT container, const uint64_t idx)
        : _mContainer {container},
          _mIdx {idx}
    {
    }

public:
    /*
     * Advances this iterator and returns it.
     */
    BorrowedObjectIterator& operator++() noexcept
    {
        ++_mIdx;
        return *this;
    }

    /*
     * Advances this iterator and returns a copy of it before
     * the increment.
     */
    BorrowedObjectIterator operator++(int) noexcept
    {
        const auto tmp = *this;

        ++(*this);
        return tmp;
    }

    /*
     * Returns true if this iterator is equal to `other`.
     */
    bool operator==(const BorrowedObjectIterator& other) const noexcept
    {
        BT_ASSERT_DBG(_mContainer.isSame(other._mContainer));
        return _mIdx == other._mIdx;
    }

    /*
     * Returns true if this iterator is not equal to `other`.
     */
    bool operator!=(const BorrowedObjectIterator& other) const noexcept
    {
        return !(*this == other);
    }

    /*
     * Returns the current wrapper.
     */
    Object operator*() const noexcept
    {
        return _mContainer[_mIdx];
    }

    /*
     * Returns a proxy of the current wrapper.
     */
    BorrowedObjectProxy<Object> operator->() const noexcept
    {
        return BorrowedObjectProxy<Object> {(**this).libObjPtr()};
    }

private:
    ContainerT _mContainer;
    std::uint64_t _mIdx;
};

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_ITERATOR_HPP */
