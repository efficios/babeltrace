/*
 * Copyright (c) 2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_FIELD_PATH_HPP
#define BABELTRACE_CPP_COMMON_BT2_FIELD_PATH_HPP

#include <cstdint>
#include <tuple>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "shared-object.hpp"
#include "visit.hpp"

namespace bt2 {

class ConstIndexFieldPathItem;
class ConstCurrentArrayElementFieldPathItem;
class ConstCurrentOptionContentFieldPathItem;

/* clang-format off */

WISE_ENUM_CLASS(FieldPathItemType,
    (Index,                 BT_FIELD_PATH_ITEM_TYPE_INDEX),
    (CurrentArrayElement,   BT_FIELD_PATH_ITEM_TYPE_CURRENT_ARRAY_ELEMENT),
    (CurrentOptionContent,  BT_FIELD_PATH_ITEM_TYPE_CURRENT_OPTION_CONTENT))

/* clang-format on */

class ConstFieldPathItem : public BorrowedObject<const bt_field_path_item>
{
public:
    explicit ConstFieldPathItem(const LibObjPtr libObjPtr) noexcept
        : BorrowedObject {libObjPtr}
    {
    }

    FieldPathItemType type() const noexcept
    {
        return static_cast<FieldPathItemType>(this->_libType());
    }

    bool isIndex() const noexcept
    {
        return this->_libType() == BT_FIELD_PATH_ITEM_TYPE_INDEX;
    }

    bool isCurrentArrayElement() const noexcept
    {
        return this->_libType() == BT_FIELD_PATH_ITEM_TYPE_CURRENT_ARRAY_ELEMENT;
    }

    bool isCurrentOptionContent() const noexcept
    {
        return this->_libType() == BT_FIELD_PATH_ITEM_TYPE_CURRENT_OPTION_CONTENT;
    }

    ConstIndexFieldPathItem asIndex() const noexcept;
    ConstCurrentArrayElementFieldPathItem asCurrentArrayElement() const noexcept;
    ConstCurrentOptionContentFieldPathItem asCurrentOptionContent() const noexcept;

private:
    bt_field_path_item_type _libType() const noexcept
    {
        return bt_field_path_item_get_type(this->libObjPtr());
    }
};

class ConstIndexFieldPathItem final : public ConstFieldPathItem
{
public:
    explicit ConstIndexFieldPathItem(const LibObjPtr libObjPtr) noexcept
        : ConstFieldPathItem {libObjPtr}
    {
        BT_ASSERT_DBG(this->isIndex());
    }

    std::uint64_t index() const noexcept
    {
        return bt_field_path_item_index_get_index(this->libObjPtr());
    }
};

inline ConstIndexFieldPathItem ConstFieldPathItem::asIndex() const noexcept
{
    return ConstIndexFieldPathItem {this->libObjPtr()};
}

class ConstCurrentArrayElementFieldPathItem final : public ConstFieldPathItem
{
public:
    explicit ConstCurrentArrayElementFieldPathItem(const LibObjPtr libObjPtr) noexcept
        : ConstFieldPathItem {libObjPtr}
    {
        BT_ASSERT_DBG(this->isCurrentArrayElement());
    }
};

inline ConstCurrentArrayElementFieldPathItem
ConstFieldPathItem::asCurrentArrayElement() const noexcept
{
    return ConstCurrentArrayElementFieldPathItem {this->libObjPtr()};
}

class ConstCurrentOptionContentFieldPathItem final : public ConstFieldPathItem
{
public:
    explicit ConstCurrentOptionContentFieldPathItem(const LibObjPtr libObjPtr) noexcept
        : ConstFieldPathItem {libObjPtr}
    {
        BT_ASSERT_DBG(this->isCurrentOptionContent());
    }
};

inline ConstCurrentOptionContentFieldPathItem
ConstFieldPathItem::asCurrentOptionContent() const noexcept
{
    return ConstCurrentOptionContentFieldPathItem {this->libObjPtr()};
}

/* clang-format off */

WISE_ENUM_CLASS(FieldPathScope,
    (PacketContext, BT_FIELD_PATH_SCOPE_PACKET_CONTEXT),
    (EventCommonContext, BT_FIELD_PATH_SCOPE_EVENT_COMMON_CONTEXT),
    (EventSpecificContext, BT_FIELD_PATH_SCOPE_EVENT_SPECIFIC_CONTEXT),
    (EventPayload, BT_FIELD_PATH_SCOPE_EVENT_PAYLOAD))

/* clang-format on */

class ConstFieldPath final : public BorrowedObject<const bt_field_path>
{
public:
    using Shared = SharedObject<ConstFieldPath, const bt_field_path, bt_field_path_get_ref,
                                bt_field_path_put_ref>;
    using Iterator = BorrowedObjectIterator<ConstFieldPath>;

    explicit ConstFieldPath(const LibObjPtr libObjPtr) noexcept
        : BorrowedObject {libObjPtr}
    {
    }

    FieldPathScope rootScope() const noexcept
    {
        return static_cast<FieldPathScope>(bt_field_path_get_root_scope(this->libObjPtr()));
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_path_get_item_count(this->libObjPtr());
    }

    ConstFieldPathItem operator[](const std::uint64_t index) const noexcept
    {
        return ConstFieldPathItem {
            bt_field_path_borrow_item_by_index_const(this->libObjPtr(), index)};
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }
};

namespace internal {

/*
 * Visiting traits of the field path item hierarchy.
 */
template <>
struct VisitTraits<bt_field_path_item> final
{
    /* clang-format off */
    template <typename>
    using FinalObjs = std::tuple<ConstIndexFieldPathItem,
                                 ConstCurrentArrayElementFieldPathItem,
                                 ConstCurrentOptionContentFieldPathItem>;
    /* clang-format on */

    template <typename FuncT>
    static decltype(auto) dispatch(const ConstFieldPathItem item, const FuncT& func)
    {
        switch (item.type()) {
        case FieldPathItemType::Index:
            return func(item.asIndex());
        case FieldPathItemType::CurrentArrayElement:
            return func(item.asCurrentArrayElement());
        case FieldPathItemType::CurrentOptionContent:
            return func(item.asCurrentOptionContent());
        }

        bt_common_abort();
    }
};

} /* namespace internal */
} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_FIELD_PATH_HPP */
