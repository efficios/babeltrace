/*
 * Copyright (c) 2024 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_PLUGIN_HPP
#define BABELTRACE_CPP_COMMON_BT2_PLUGIN_HPP

#include <cstdint>
#include <optional>

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2c/c-string-view.hpp"

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "component-class.hpp"
#include "plugin-provider.hpp"
#include "shared-object.hpp"
#include "version.hpp"

namespace bt2 {

/*
 * Wraps a plugin to access its component classes of a given type
 * (source, filter, or sink).
 *
 * Template for:
 *
 * • `ConstPlugin::SourceComponentClasses`
 * • `ConstPlugin::FilterComponentClasses`
 * • `ConstPlugin::SinkComponentClasses`
 *
 * `CompClsT` is the type of the component classes, one of:
 *
 * • `ConstSourceComponentClass`
 * • `ConstFilterComponentClass`
 * • `ConstSinkComponentClass`
 *
 * `CompClsCountFuncV` is the libbabeltrace2 function which returns the
 * number of component classes of a plugin, for example
 * bt_plugin_get_source_component_class_count().
 *
 * `CompClsByIndexFuncV` is the libbabeltrace2 function which borrows a
 * component class of a plugin by index, for example
 * bt_plugin_borrow_source_component_class_by_index_const().
 *
 * `CompClsByNameFuncV` is the libbabeltrace2 function which borrows a
 * component class of a plugin by name, for example
 * bt_plugin_borrow_source_component_class_by_name_const().
 */
template <typename CompClsT, auto CompClsCountFuncV, auto CompClsByIndexFuncV,
          auto CompClsByNameFuncV>
class ConstPluginComponentClasses final : public BorrowedObject<const bt_plugin>
{
public:
    using Iterator = BorrowedObjectIterator<ConstPluginComponentClasses>;

    explicit ConstPluginComponentClasses(const LibObjPtr libPluginPtr) noexcept
        : BorrowedObject<const bt_plugin> {libPluginPtr}
    {
    }

    std::uint64_t length() const noexcept
    {
        return CompClsCountFuncV(this->libObjPtr());
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }

    CompClsT operator[](const std::uint64_t index) const noexcept
    {
        return CompClsT {CompClsByIndexFuncV(this->libObjPtr(), index)};
    }

    OptionalBorrowedObject<CompClsT> operator[](const bt2c::CStringView name) const noexcept
    {
        return CompClsByNameFuncV(this->libObjPtr(), name);
    }
};

class ConstPlugin final : public BorrowedObject<const bt_plugin>
{
public:
    using SourceComponentClasses =
        ConstPluginComponentClasses<ConstSourceComponentClass,
                                    bt_plugin_get_source_component_class_count,
                                    bt_plugin_borrow_source_component_class_by_index_const,
                                    bt_plugin_borrow_source_component_class_by_name_const>;
    using FilterComponentClasses =
        ConstPluginComponentClasses<ConstFilterComponentClass,
                                    bt_plugin_get_filter_component_class_count,
                                    bt_plugin_borrow_filter_component_class_by_index_const,
                                    bt_plugin_borrow_filter_component_class_by_name_const>;
    using SinkComponentClasses =
        ConstPluginComponentClasses<ConstSinkComponentClass,
                                    bt_plugin_get_sink_component_class_count,
                                    bt_plugin_borrow_sink_component_class_by_index_const,
                                    bt_plugin_borrow_sink_component_class_by_name_const>;

    using Shared = SharedObject<ConstPlugin, const bt_plugin, bt_plugin_get_ref, bt_plugin_put_ref>;

    explicit ConstPlugin(const LibObjPtr plugin)
        : BorrowedObject {plugin}
    {
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_plugin_get_name(this->libObjPtr());
    }

    bt2c::CStringView description() const noexcept
    {
        return bt_plugin_get_description(this->libObjPtr());
    }

    bt2c::CStringView author() const noexcept
    {
        return bt_plugin_get_author(this->libObjPtr());
    }

    bt2c::CStringView license() const noexcept
    {
        return bt_plugin_get_license(this->libObjPtr());
    }

    bt2c::CStringView path() const noexcept
    {
        return bt_plugin_get_path(this->libObjPtr());
    }

    std::optional<Version> version() const noexcept
    {
        unsigned int major, minor, patch;
        const char *extra;

        if (bt_plugin_get_version(this->libObjPtr(), &major, &minor, &patch, &extra) ==
            BT_PROPERTY_AVAILABILITY_NOT_AVAILABLE) {
            return std::nullopt;
        }

        return Version {major, minor, patch, extra};
    }

    OptionalBorrowedObject<ConstPluginProvider> provider() const noexcept
    {
        return bt_plugin_borrow_provider(this->libObjPtr());
    }

    SourceComponentClasses sourceComponentClasses() const noexcept
    {
        return SourceComponentClasses {this->libObjPtr()};
    }

    FilterComponentClasses filterComponentClasses() const noexcept
    {
        return FilterComponentClasses {this->libObjPtr()};
    }

    SinkComponentClasses sinkComponentClasses() const noexcept
    {
        return SinkComponentClasses {this->libObjPtr()};
    }
};

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_PLUGIN_HPP */
