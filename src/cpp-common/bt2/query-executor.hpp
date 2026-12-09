/*
 * Copyright (c) 2024 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_QUERY_EXECUTOR_HPP
#define BABELTRACE_CPP_COMMON_BT2_QUERY_EXECUTOR_HPP

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2c/c-string-view.hpp"

#include "borrowed-object.hpp"
#include "component-class.hpp"
#include "internal/utils.hpp"
#include "shared-object.hpp"
#include "value.hpp"

namespace bt2 {

/*
 * Wraps a query executor.
 *
 * Template for:
 *
 * • `QueryExecutor`
 * • `ConstQueryExecutor`
 */
template <typename LibObjT>
class CommonQueryExecutor final : public BorrowedObject<LibObjT>
{
public:
    using Shared = SharedObject<CommonQueryExecutor, LibObjT, bt_query_executor_get_ref,
                                bt_query_executor_put_ref>;

    explicit CommonQueryExecutor(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstQueryExecutor` from a `QueryExecutor`.
     */
    template <typename OtherLibObjT>
    CommonQueryExecutor(const CommonQueryExecutor<OtherLibObjT> queryExec) noexcept
        : BorrowedObject<LibObjT> {queryExec}
    {
    }

    static Shared create(const ConstComponentClass compCls, const bt2c::CStringView objectName,
                         const OptionalBorrowedObject<ConstValue> params = {})
    {
        return CommonQueryExecutor::_create(compCls, objectName, params,
                                            static_cast<void *>(nullptr));
    }

    template <typename QueryDataT>
    static Shared create(const ConstComponentClass compCls, const bt2c::CStringView objectName,
                         QueryDataT& queryData,
                         const OptionalBorrowedObject<ConstValue> params = {})
    {
        return CommonQueryExecutor::_create(compCls, objectName, params, &queryData);
    }

    ConstValue::Shared query() const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstQueryExecutor`.");

        const bt_value *res;
        if (const auto status = bt_query_executor_query(this->libObjPtr(), &res);
            status == BT_QUERY_EXECUTOR_QUERY_STATUS_ERROR) {
            throw Error {};
        } else if (status == BT_QUERY_EXECUTOR_QUERY_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        } else if (status == BT_QUERY_EXECUTOR_QUERY_STATUS_AGAIN) {
            throw TryAgain {};
        } else if (status == BT_QUERY_EXECUTOR_QUERY_STATUS_UNKNOWN_OBJECT) {
            throw UnknownObject {};
        }

        return ConstValue::Shared::createWithoutRef(res);
    }

private:
    template <typename QueryDataT>
    static Shared _create(const ConstComponentClass compCls, const bt2c::CStringView objectName,
                          const OptionalBorrowedObject<ConstValue> params,
                          QueryDataT * const queryData)
    {
        return internal::sharedFromCreatedObjPtr<CommonQueryExecutor>(
            bt_query_executor_create_with_method_data(
                compCls.libObjPtr(), objectName, params ? params->libObjPtr() : nullptr,
                const_cast<void *>(static_cast<const void *>(queryData))));
    }
};

using QueryExecutor = CommonQueryExecutor<bt_query_executor>;
using ConstQueryExecutor = CommonQueryExecutor<const bt_query_executor>;

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_QUERY_EXECUTOR_HPP */
