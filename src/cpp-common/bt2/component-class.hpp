/*
 * Copyright (c) 2024 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_COMPONENT_CLASS_HPP
#define BABELTRACE_CPP_COMMON_BT2_COMPONENT_CLASS_HPP

#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "shared-object.hpp"

namespace bt2 {

/* clang-format off */

WISE_ENUM_CLASS(ComponentClassType,
    (Source,    BT_COMPONENT_CLASS_TYPE_SOURCE),
    (Filter,    BT_COMPONENT_CLASS_TYPE_FILTER),
    (Sink,      BT_COMPONENT_CLASS_TYPE_SINK))

/* clang-format on */

template <typename LibObjT>
class CommonSpecificComponentClass;

/*
 * Wraps a component class of any type.
 *
 * Template for:
 *
 * • `ComponentClass`
 * • `ConstComponentClass`
 */
template <typename LibObjT>
class CommonComponentClass : public BorrowedObject<LibObjT>
{
public:
    using Shared = SharedObject<CommonComponentClass, LibObjT, bt_component_class_get_ref,
                                bt_component_class_put_ref>;

    explicit CommonComponentClass(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstComponentClass` from a `ComponentClass`.
     */
    template <typename OtherLibObjT>
    CommonComponentClass(const CommonComponentClass<OtherLibObjT> compCls) noexcept
        : BorrowedObject<LibObjT> {compCls}
    {
    }

    /*
     * Builds one of:
     *
     * • A `ComponentClass` from a `SourceComponentClass`,
     *   `FilterComponentClass`, or `SinkComponentClass`.
     *
     * • A `ConstComponentClass` from any of those or their const
     *   versions.
     *
     * Not `explicit` to make it behave like a copy constructor.
     */
    template <typename OtherLibObjT>
    CommonComponentClass(const CommonSpecificComponentClass<OtherLibObjT> other) noexcept
        : BorrowedObject<LibObjT> {other._libCompClsPtr()}
    {
    }

    bool isSource() const noexcept
    {
        return static_cast<bool>(bt_component_class_is_source(this->libObjPtr()));
    }

    bool isFilter() const noexcept
    {
        return static_cast<bool>(bt_component_class_is_filter(this->libObjPtr()));
    }

    bool isSink() const noexcept
    {
        return static_cast<bool>(bt_component_class_is_sink(this->libObjPtr()));
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_component_class_get_name(this->libObjPtr());
    }

    bt2c::CStringView description() const noexcept
    {
        return bt_component_class_get_description(this->libObjPtr());
    }

    bt2c::CStringView help() const noexcept
    {
        return bt_component_class_get_help(this->libObjPtr());
    }
};

using ComponentClass = CommonComponentClass<bt_component_class>;
using ConstComponentClass = CommonComponentClass<const bt_component_class>;

/*
 * Wraps a component class (source, filter, or sink).
 *
 * Template for:
 *
 * • `SourceComponentClass`
 * • `ConstSourceComponentClass`
 * • `FilterComponentClass`
 * • `ConstFilterComponentClass`
 * • `SinkComponentClass`
 * • `ConstSinkComponentClass`
 */
template <typename LibObjT>
class CommonSpecificComponentClass final : public BorrowedObject<LibObjT>
{
    template <typename>
    friend class CommonComponentClass;

private:
    using _ConstLibObjT = std::add_const_t<LibObjT>;

    static constexpr auto _isSource =
        std::is_same_v<_ConstLibObjT, const bt_component_class_source>;
    static constexpr auto _isFilter =
        std::is_same_v<_ConstLibObjT, const bt_component_class_filter>;

    static_assert(_isSource || _isFilter ||
                      std::is_same_v<_ConstLibObjT, const bt_component_class_sink>,
                  "`LibObjT` is a specific libbabeltrace2 component class type.");

    static constexpr auto _getRefFunc = [] {
        if constexpr (_isSource) {
            return bt_component_class_source_get_ref;
        } else if constexpr (_isFilter) {
            return bt_component_class_filter_get_ref;
        } else {
            return bt_component_class_sink_get_ref;
        }
    }();

    static constexpr auto _putRefFunc = [] {
        if constexpr (_isSource) {
            return bt_component_class_source_put_ref;
        } else if constexpr (_isFilter) {
            return bt_component_class_filter_put_ref;
        } else {
            return bt_component_class_sink_put_ref;
        }
    }();

public:
    using Shared = SharedObject<CommonSpecificComponentClass, LibObjT, _getRefFunc, _putRefFunc>;

    CommonSpecificComponentClass(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Only participates in overload resolution when `OtherLibObjT` is
     * the same specific libbabeltrace2 component class type as
     * `LibObjT`, whatever its constness.
     */
    template <
        typename OtherLibObjT,
        std::enable_if_t<std::is_same_v<std::add_const_t<OtherLibObjT>, _ConstLibObjT>, int> = 0>
    CommonSpecificComponentClass(const CommonSpecificComponentClass<OtherLibObjT> compCls) noexcept
        : BorrowedObject<LibObjT> {compCls}
    {
    }

    bt2c::CStringView name() const noexcept
    {
        return ConstComponentClass {*this}.name();
    }

    bt2c::CStringView description() const noexcept
    {
        return ConstComponentClass {*this}.description();
    }

    bt2c::CStringView help() const noexcept
    {
        return ConstComponentClass {*this}.help();
    }

private:
    /*
     * Returns the libbabeltrace2 pointer of this specific component
     * class as a component class.
     */
    auto _libCompClsPtr() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            if constexpr (_isSource) {
                return bt_component_class_source_as_component_class_const(this->libObjPtr());
            } else if constexpr (_isFilter) {
                return bt_component_class_filter_as_component_class_const(this->libObjPtr());
            } else {
                return bt_component_class_sink_as_component_class_const(this->libObjPtr());
            }
        } else {
            if constexpr (_isSource) {
                return bt_component_class_source_as_component_class(this->libObjPtr());
            } else if constexpr (_isFilter) {
                return bt_component_class_filter_as_component_class(this->libObjPtr());
            } else {
                return bt_component_class_sink_as_component_class(this->libObjPtr());
            }
        }
    }
};

using SourceComponentClass = CommonSpecificComponentClass<bt_component_class_source>;
using ConstSourceComponentClass = CommonSpecificComponentClass<const bt_component_class_source>;
using FilterComponentClass = CommonSpecificComponentClass<bt_component_class_filter>;
using ConstFilterComponentClass = CommonSpecificComponentClass<const bt_component_class_filter>;
using SinkComponentClass = CommonSpecificComponentClass<bt_component_class_sink>;
using ConstSinkComponentClass = CommonSpecificComponentClass<const bt_component_class_sink>;

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_COMPONENT_CLASS_HPP */
