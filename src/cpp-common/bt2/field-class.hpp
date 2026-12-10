/*
 * Copyright (c) 2020 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_FIELD_CLASS_HPP
#define BABELTRACE_CPP_COMMON_BT2_FIELD_CLASS_HPP

#include <cstdint>
#include <functional>
#include <optional>
#include <tuple>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/vendor/wise-enum/wise_enum.h"

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "exc.hpp"
#include "field-location.hpp"
#include "field-path.hpp"
#include "fmt-wise-enum.hpp" /* IWYU pragma: keep */
#include "integer-range-set.hpp"
#include "internal/utils.hpp"
#include "optional-borrowed-object.hpp"
#include "shared-object.hpp"
#include "value.hpp"
#include "visit.hpp"

namespace bt2 {

template <typename ObjT, typename LibObjT>
using SharedFieldClass =
    SharedObject<ObjT, LibObjT, bt_field_class_get_ref, bt_field_class_put_ref>;

template <typename LibObjT>
class CommonBoolFieldClass;

template <typename LibObjT>
class CommonBitArrayFieldClass;

template <typename LibObjT>
class CommonIntegerFieldClass;

template <typename LibObjT>
class CommonUnsignedIntegerFieldClass;

template <typename LibObjT>
class CommonSignedIntegerFieldClass;

template <typename LibObjT>
class ConstEnumerationFieldClassMapping;

using ConstUnsignedEnumerationFieldClassMapping =
    ConstEnumerationFieldClassMapping<const bt_field_class_enumeration_unsigned_mapping>;

using ConstSignedEnumerationFieldClassMapping =
    ConstEnumerationFieldClassMapping<const bt_field_class_enumeration_signed_mapping>;

template <typename LibObjT>
class CommonEnumerationFieldClass;

template <typename LibObjT, typename MappingT>
class CommonSpecificEnumerationFieldClass;

template <typename LibObjT>
class CommonRealFieldClass;

template <typename LibObjT>
class CommonSinglePrecisionRealFieldClass;

template <typename LibObjT>
class CommonDoublePrecisionRealFieldClass;

template <typename LibObjT>
class CommonStringFieldClass;

template <typename LibObjT>
class CommonStructureFieldClass;

template <typename LibObjT>
class CommonArrayFieldClass;

template <typename LibObjT>
class CommonStaticArrayFieldClass;

template <typename LibObjT>
class CommonDynamicArrayFieldClass;

template <typename LibObjT>
class CommonDynamicArrayWithLengthFieldClass;

template <typename LibObjT>
class CommonBlobFieldClass;

template <typename LibObjT>
class CommonStaticBlobFieldClass;

template <typename LibObjT>
class CommonDynamicBlobFieldClass;

template <typename LibObjT>
class CommonDynamicBlobWithLengthFieldClass;

template <typename LibObjT>
class CommonOptionFieldClass;

template <typename LibObjT>
class CommonOptionWithSelectorFieldClass;

template <typename LibObjT>
class CommonOptionWithBoolSelectorFieldClass;

template <typename LibObjT>
class CommonVariantFieldClass;

template <typename LibObjT, typename RangeSetT>
class CommonOptionWithSpecificIntegerSelectorFieldClass;

template <typename LibObjT>
class CommonVariantWithoutSelectorFieldClass;

template <typename LibObjT>
class CommonVariantWithSelectorFieldClass;

template <typename LibObjT>
class ConstVariantWithIntegerSelectorFieldClassOption;

using ConstVariantWithUnsignedIntegerSelectorFieldClassOption =
    ConstVariantWithIntegerSelectorFieldClassOption<
        const bt_field_class_variant_with_selector_field_integer_unsigned_option>;

using ConstVariantWithSignedIntegerSelectorFieldClassOption =
    ConstVariantWithIntegerSelectorFieldClassOption<
        const bt_field_class_variant_with_selector_field_integer_signed_option>;

template <typename LibObjT, typename OptionT>
class CommonVariantWithSpecificIntegerSelectorFieldClass;

template <typename LibObjT>
class CommonEventClass;

template <typename LibObjT>
class CommonStreamClass;

template <typename LibObjT>
class CommonTraceClass;

/* clang-format off */

WISE_ENUM_CLASS((FieldClassType, std::uint64_t),
    (Bool,                                       BT_FIELD_CLASS_TYPE_BOOL),
    (BitArray,                                   BT_FIELD_CLASS_TYPE_BIT_ARRAY),
    (Integer,                                    BT_FIELD_CLASS_TYPE_INTEGER),
    (UnsignedInteger,                            BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER),
    (SignedInteger,                              BT_FIELD_CLASS_TYPE_SIGNED_INTEGER),
    (Enumeration,                                BT_FIELD_CLASS_TYPE_ENUMERATION),
    (UnsignedEnumeration,                        BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION),
    (SignedEnumeration,                          BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION),
    (Real,                                       BT_FIELD_CLASS_TYPE_REAL),
    (SinglePrecisionReal,                        BT_FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL),
    (DoublePrecisionReal,                        BT_FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL),
    (String,                                     BT_FIELD_CLASS_TYPE_STRING),
    (Blob,                                       BT_FIELD_CLASS_TYPE_BLOB),
    (StaticBlob,                                 BT_FIELD_CLASS_TYPE_STATIC_BLOB),
    (DynamicBlob,                                BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB),
    (DynamicBlobWithoutLengthField,              BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD),
    (DynamicBlobWithLengthField,                 BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD),
    (Structure,                                  BT_FIELD_CLASS_TYPE_STRUCTURE),
    (Array,                                      BT_FIELD_CLASS_TYPE_ARRAY),
    (StaticArray,                                BT_FIELD_CLASS_TYPE_STATIC_ARRAY),
    (DynamicArray,                               BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY),
    (DynamicArrayWithoutLengthField,             BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD),
    (DynamicArrayWithLengthField,                BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD),
    (Option,                                     BT_FIELD_CLASS_TYPE_OPTION),
    (OptionWithoutSelectorField,                 BT_FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD),
    (OptionWithSelectorField,                    BT_FIELD_CLASS_TYPE_OPTION_WITH_SELECTOR_FIELD),
    (OptionWithBoolSelectorField,                BT_FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD),
    (OptionWithIntegerSelectorField,             BT_FIELD_CLASS_TYPE_OPTION_WITH_INTEGER_SELECTOR_FIELD),
    (OptionWithUnsignedIntegerSelectorField,     BT_FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD),
    (OptionWithSignedIntegerSelectorField,       BT_FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD),
    (Variant,                                    BT_FIELD_CLASS_TYPE_VARIANT),
    (VariantWithoutSelectorField,                BT_FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD),
    (VariantWithSelectorField,                   BT_FIELD_CLASS_TYPE_VARIANT_WITH_SELECTOR_FIELD),
    (VariantWithIntegerSelectorField,            BT_FIELD_CLASS_TYPE_VARIANT_WITH_INTEGER_SELECTOR_FIELD),
    (VariantWithUnsignedIntegerSelectorField,    BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD),
    (VariantWithSignedIntegerSelectorField,      BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD))

/* clang-format on */

/*
 * Wraps a field class of any type.
 *
 * Template for:
 *
 * • `FieldClass`
 * • `ConstFieldClass`
 *
 * Base of:
 *
 * • `CommonBoolFieldClass`
 * • `CommonBitArrayFieldClass`
 * • `CommonIntegerFieldClass`
 * • `CommonRealFieldClass`
 * • `CommonStringFieldClass`
 * • `CommonStructureFieldClass`
 * • `CommonArrayFieldClass`
 * • `CommonBlobFieldClass`
 * • `CommonOptionFieldClass`
 * • `CommonVariantFieldClass`
 */
template <typename LibObjT>
class CommonFieldClass : public BorrowedObject<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonFieldClass<LibObjT>, LibObjT>;
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    explicit CommonFieldClass(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstFieldClass` from a `FieldClass`.
     */
    template <typename OtherLibObjT>
    CommonFieldClass(const CommonFieldClass<OtherLibObjT> fc) noexcept
        : BorrowedObject<LibObjT> {fc}
    {
    }

    FieldClassType type() const noexcept
    {
        return static_cast<FieldClassType>(bt_field_class_get_type(this->libObjPtr()));
    }

    bool isBool() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_BOOL);
    }

    bool isBitArray() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_BIT_ARRAY);
    }

    bool isInteger() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_INTEGER);
    }

    bool isUnsignedInteger() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER);
    }

    bool isSignedInteger() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_SIGNED_INTEGER);
    }

    bool isEnumeration() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_ENUMERATION);
    }

    bool isUnsignedEnumeration() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION);
    }

    bool isSignedEnumeration() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION);
    }

    bool isReal() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_REAL);
    }

    bool isSinglePrecisionReal() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL);
    }

    bool isDoublePrecisionReal() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL);
    }

    bool isString() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_STRING);
    }

    bool isStructure() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_STRUCTURE);
    }

    bool isArray() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_ARRAY);
    }

    bool isStaticArray() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_STATIC_ARRAY);
    }

    bool isDynamicArray() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY);
    }

    bool isDynamicArrayWithoutLength() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD);
    }

    bool isDynamicArrayWithLength() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD);
    }

    bool isOption() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION);
    }

    bool isOptionWithoutSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD);
    }

    bool isOptionWithSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION_WITH_SELECTOR_FIELD);
    }

    bool isOptionWithBoolSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD);
    }

    bool isOptionWithIntegerSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION_WITH_INTEGER_SELECTOR_FIELD);
    }

    bool isOptionWithUnsignedIntegerSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD);
    }

    bool isOptionWithSignedIntegerSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD);
    }

    bool isVariant() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_VARIANT);
    }

    bool isVariantWithoutSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD);
    }

    bool isVariantWithSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_VARIANT_WITH_SELECTOR_FIELD);
    }

    bool isVariantWithIntegerSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_VARIANT_WITH_INTEGER_SELECTOR_FIELD);
    }

    bool isVariantWithUnsignedIntegerSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD);
    }

    bool isVariantWithSignedIntegerSelector() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD);
    }

    bool isBlob() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_BLOB);
    }

    bool isStaticBlob() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_STATIC_BLOB);
    }

    bool isDynamicBlob() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB);
    }

    bool isDynamicBlobWithoutLength() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD);
    }

    bool isDynamicBlobWithLength() const noexcept
    {
        return this->_libTypeIs(BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD);
    }

    template <typename FieldClassT>
    FieldClassT as() const noexcept
    {
        return FieldClassT {this->libObjPtr()};
    }

    CommonBoolFieldClass<LibObjT> asBool() const noexcept
    {
        return CommonBoolFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonBitArrayFieldClass<LibObjT> asBitArray() const noexcept
    {
        return CommonBitArrayFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonIntegerFieldClass<LibObjT> asInteger() const noexcept
    {
        return CommonIntegerFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonUnsignedIntegerFieldClass<LibObjT> asUnsignedInteger() const noexcept
    {
        return CommonUnsignedIntegerFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonSignedIntegerFieldClass<LibObjT> asSignedInteger() const noexcept
    {
        return CommonSignedIntegerFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonEnumerationFieldClass<LibObjT> asEnumeration() const noexcept
    {
        return CommonEnumerationFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonSpecificEnumerationFieldClass<LibObjT, ConstUnsignedEnumerationFieldClassMapping>
    asUnsignedEnumeration() const noexcept
    {
        BT_ASSERT_DBG(this->isUnsignedEnumeration());
        return CommonSpecificEnumerationFieldClass<LibObjT,
                                                   ConstUnsignedEnumerationFieldClassMapping> {
            this->libObjPtr()};
    }

    CommonSpecificEnumerationFieldClass<LibObjT, ConstSignedEnumerationFieldClassMapping>
    asSignedEnumeration() const noexcept
    {
        BT_ASSERT_DBG(this->isSignedEnumeration());
        return CommonSpecificEnumerationFieldClass<LibObjT,
                                                   ConstSignedEnumerationFieldClassMapping> {
            this->libObjPtr()};
    }

    CommonRealFieldClass<LibObjT> asReal() const noexcept
    {
        return CommonRealFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonSinglePrecisionRealFieldClass<LibObjT> asSinglePrecisionReal() const noexcept
    {
        return CommonSinglePrecisionRealFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonDoublePrecisionRealFieldClass<LibObjT> asDoublePrecisionReal() const noexcept
    {
        return CommonDoublePrecisionRealFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonStringFieldClass<LibObjT> asString() const noexcept
    {
        return CommonStringFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonStructureFieldClass<LibObjT> asStructure() const noexcept
    {
        return CommonStructureFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonArrayFieldClass<LibObjT> asArray() const noexcept
    {
        return CommonArrayFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonStaticArrayFieldClass<LibObjT> asStaticArray() const noexcept
    {
        return CommonStaticArrayFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonDynamicArrayFieldClass<LibObjT> asDynamicArray() const noexcept
    {
        return CommonDynamicArrayFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonDynamicArrayWithLengthFieldClass<LibObjT> asDynamicArrayWithLength() const noexcept
    {
        return CommonDynamicArrayWithLengthFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonBlobFieldClass<LibObjT> asBlob() const noexcept
    {
        BT_ASSERT_DBG(this->isBlob());
        return CommonBlobFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonStaticBlobFieldClass<LibObjT> asStaticBlob() const noexcept
    {
        BT_ASSERT_DBG(this->isStaticBlob());
        return CommonStaticBlobFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonDynamicBlobFieldClass<LibObjT> asDynamicBlob() const noexcept
    {
        return CommonDynamicBlobFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonDynamicBlobWithLengthFieldClass<LibObjT> asDynamicBlobWithLength() const noexcept
    {
        BT_ASSERT_DBG(this->isDynamicBlobWithLength());
        return CommonDynamicBlobWithLengthFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonOptionFieldClass<LibObjT> asOption() const noexcept
    {
        return CommonOptionFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonOptionWithSelectorFieldClass<LibObjT> asOptionWithSelector() const noexcept
    {
        return CommonOptionWithSelectorFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonOptionWithBoolSelectorFieldClass<LibObjT> asOptionWithBoolSelector() const noexcept
    {
        return CommonOptionWithBoolSelectorFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonOptionWithSpecificIntegerSelectorFieldClass<LibObjT, ConstUnsignedIntegerRangeSet>
    asOptionWithUnsignedIntegerSelector() const noexcept
    {
        BT_ASSERT_DBG(this->isOptionWithUnsignedIntegerSelector());
        return CommonOptionWithSpecificIntegerSelectorFieldClass<LibObjT,
                                                                 ConstUnsignedIntegerRangeSet> {
            this->libObjPtr()};
    }

    CommonOptionWithSpecificIntegerSelectorFieldClass<LibObjT, ConstSignedIntegerRangeSet>
    asOptionWithSignedIntegerSelector() const noexcept
    {
        BT_ASSERT_DBG(this->isOptionWithSignedIntegerSelector());
        return CommonOptionWithSpecificIntegerSelectorFieldClass<LibObjT,
                                                                 ConstSignedIntegerRangeSet> {
            this->libObjPtr()};
    }

    CommonVariantFieldClass<LibObjT> asVariant() const noexcept
    {
        return CommonVariantFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonVariantWithoutSelectorFieldClass<LibObjT> asVariantWithoutSelector() const noexcept
    {
        return CommonVariantWithoutSelectorFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonVariantWithSelectorFieldClass<LibObjT> asVariantWithSelector() const noexcept
    {
        return CommonVariantWithSelectorFieldClass<LibObjT> {this->libObjPtr()};
    }

    CommonVariantWithSpecificIntegerSelectorFieldClass<
        LibObjT, ConstVariantWithUnsignedIntegerSelectorFieldClassOption>
    asVariantWithUnsignedIntegerSelector() const noexcept
    {
        BT_ASSERT_DBG(this->isVariantWithUnsignedIntegerSelector());
        return CommonVariantWithSpecificIntegerSelectorFieldClass<
            LibObjT, ConstVariantWithUnsignedIntegerSelectorFieldClassOption> {this->libObjPtr()};
    }

    CommonVariantWithSpecificIntegerSelectorFieldClass<
        LibObjT, ConstVariantWithSignedIntegerSelectorFieldClassOption>
    asVariantWithSignedIntegerSelector() const noexcept
    {
        BT_ASSERT_DBG(this->isVariantWithSignedIntegerSelector());
        return CommonVariantWithSpecificIntegerSelectorFieldClass<
            LibObjT, ConstVariantWithSignedIntegerSelectorFieldClassOption> {this->libObjPtr()};
    }

    template <typename LibValT>
    CommonFieldClass userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstFieldClass`.");

        bt_field_class_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {bt_field_class_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {bt_field_class_borrow_user_attributes(this->libObjPtr())};
        }
    }

    std::uint64_t graphMipVersion() const noexcept
    {
        return bt_field_class_get_graph_mip_version(this->libObjPtr());
    }

protected:
    bool _libTypeIs(const bt_field_class_type type) const noexcept
    {
        return bt_field_class_type_is(bt_field_class_get_type(this->libObjPtr()), type);
    }
};

using FieldClass = CommonFieldClass<bt_field_class>;
using ConstFieldClass = CommonFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_BOOL`.
 *
 * Template for:
 *
 * • `BoolFieldClass`
 * • `ConstBoolFieldClass`
 */
template <typename LibObjT>
class CommonBoolFieldClass final : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonBoolFieldClass<LibObjT>, LibObjT>;

    explicit CommonBoolFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBool());
    }

    /*
     * Builds a `ConstBoolFieldClass` from a `BoolFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonBoolFieldClass(const CommonBoolFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }
};

using BoolFieldClass = CommonBoolFieldClass<bt_field_class>;
using ConstBoolFieldClass = CommonBoolFieldClass<const bt_field_class>;

class ConstBitArrayFieldClassFlag final : public BorrowedObject<const bt_field_class_bit_array_flag>
{
public:
    using RangeSet = ConstUnsignedIntegerRangeSet;

    explicit ConstBitArrayFieldClassFlag(const LibObjPtr libObjPtr) noexcept
        : BorrowedObject {libObjPtr}
    {
    }

    RangeSet ranges() const noexcept
    {
        return RangeSet {
            bt_field_class_bit_array_flag_borrow_index_ranges_const(this->libObjPtr())};
    }

    bt2c::CStringView label() const noexcept
    {
        return bt_field_class_bit_array_flag_get_label(this->libObjPtr());
    }
};

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_BIT_ARRAY`.
 *
 * Template for:
 *
 * • `BitArrayFieldClass`
 * • `ConstBitArrayFieldClass`
 */
template <typename LibObjT>
class CommonBitArrayFieldClass final : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonBitArrayFieldClass<LibObjT>, LibObjT>;
    using Iterator = BorrowedObjectIterator<CommonBitArrayFieldClass>;

    /* Flag to add when creating a bit array field class */
    struct NewFlag final
    {
        /* Label of the flag */
        bt2c::CStringView label;

        /* Bit index ranges of the flag */
        ConstBitArrayFieldClassFlag::RangeSet ranges;
    };

    explicit CommonBitArrayFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBitArray());
    }

    /*
     * Builds a `ConstBitArrayFieldClass` from a `BitArrayFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonBitArrayFieldClass(const CommonBitArrayFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_bit_array_get_length(this->libObjPtr());
    }

    ConstBitArrayFieldClassFlag operator[](const std::uint64_t index) const noexcept
    {
        return ConstBitArrayFieldClassFlag {
            bt_field_class_bit_array_borrow_flag_by_index_const(this->libObjPtr(), index)};
    }

    OptionalBorrowedObject<ConstBitArrayFieldClassFlag>
    operator[](const bt2c::CStringView label) const noexcept
    {
        return bt_field_class_bit_array_borrow_flag_by_label_const(this->libObjPtr(), label);
    }

    std::uint64_t flagCount() const noexcept
    {
        return bt_field_class_bit_array_get_flag_count(this->libObjPtr());
    }

    CommonBitArrayFieldClass addFlag(const bt2c::CStringView label,
                                     const ConstBitArrayFieldClassFlag::RangeSet ranges) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstBitArrayFieldClass`.");

        if (bt_field_class_bit_array_add_flag(this->libObjPtr(), label, ranges.libObjPtr()) ==
            BT_FIELD_CLASS_BIT_ARRAY_ADD_FLAG_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->flagCount()};
    }
};

using BitArrayFieldClass = CommonBitArrayFieldClass<bt_field_class>;
using ConstBitArrayFieldClass = CommonBitArrayFieldClass<const bt_field_class>;

/* clang-format off */

WISE_ENUM_CLASS(DisplayBase,
    (Binary,        BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_BINARY),
    (Octal,         BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_OCTAL),
    (Decimal,       BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_DECIMAL),
    (Hexadecimal,   BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_HEXADECIMAL))

/* clang-format on */

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_INTEGER`.
 *
 * Template for:
 *
 * • `IntegerFieldClass`
 * • `ConstIntegerFieldClass`
 *
 * Base of:
 *
 * • `CommonUnsignedIntegerFieldClass`
 * • `CommonSignedIntegerFieldClass`
 * • `CommonEnumerationFieldClass`
 */
template <typename LibObjT>
class CommonIntegerFieldClass : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonIntegerFieldClass<LibObjT>, LibObjT>;

    enum
    {
        SmallFieldValueHint = BT_FIELD_CLASS_INTEGER_FIELD_VALUE_HINT_SMALL,
    };

    explicit CommonIntegerFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isInteger());
    }

    /*
     * Builds a `ConstIntegerFieldClass` from an `IntegerFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonIntegerFieldClass(const CommonIntegerFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    CommonIntegerFieldClass fieldValueRange(const std::uint64_t n) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstIntegerFieldClass`.");

        bt_field_class_integer_set_field_value_range(this->libObjPtr(), n);
        return *this;
    }

    std::uint64_t fieldValueRange() const noexcept
    {
        return bt_field_class_integer_get_field_value_range(this->libObjPtr());
    }

    CommonIntegerFieldClass fieldValueHints(const std::uint64_t hints) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstIntegerFieldClass`.");

        bt_field_class_integer_set_field_value_hints(this->libObjPtr(), hints);
        return *this;
    }

    std::uint64_t fieldValueHints() const noexcept
    {
        return bt_field_class_integer_get_field_value_hints(this->libObjPtr());
    }

    bool hasFieldValueHint(const std::uint64_t hint) const noexcept
    {
        return static_cast<bool>(bt_field_class_integer_has_field_value_hint(
            this->libObjPtr(), static_cast<bt_field_class_integer_field_value_hint>(hint)));
    }

    CommonIntegerFieldClass preferredDisplayBase(const DisplayBase base) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstIntegerFieldClass`.");

        bt_field_class_integer_set_preferred_display_base(
            this->libObjPtr(), static_cast<bt_field_class_integer_preferred_display_base>(base));
        return *this;
    }

    DisplayBase preferredDisplayBase() const noexcept
    {
        return static_cast<DisplayBase>(
            bt_field_class_integer_get_preferred_display_base(this->libObjPtr()));
    }
};

using IntegerFieldClass = CommonIntegerFieldClass<bt_field_class>;
using ConstIntegerFieldClass = CommonIntegerFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER`.
 *
 * Template for:
 *
 * • `UnsignedIntegerFieldClass`
 * • `ConstUnsignedIntegerFieldClass`
 *
 * Base of `CommonSpecificEnumerationFieldClass` for an unsigned
 * enumeration field class.
 */
template <typename LibObjT>
class CommonUnsignedIntegerFieldClass : public CommonIntegerFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonUnsignedIntegerFieldClass, LibObjT>;

    explicit CommonUnsignedIntegerFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonIntegerFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isUnsignedInteger());
    }

    /*
     * Builds a `ConstUnsignedIntegerFieldClass` from an
     * `UnsignedIntegerFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonUnsignedIntegerFieldClass(const CommonUnsignedIntegerFieldClass<OtherLibObjT> fc) noexcept
        : CommonIntegerFieldClass<LibObjT> {fc}
    {
    }
};

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_SIGNED_INTEGER`.
 *
 * Template for:
 *
 * • `SignedIntegerFieldClass`
 * • `ConstSignedIntegerFieldClass`
 *
 * Base of `CommonSpecificEnumerationFieldClass` for a signed
 * enumeration field class.
 */
template <typename LibObjT>
class CommonSignedIntegerFieldClass : public CommonIntegerFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonSignedIntegerFieldClass, LibObjT>;

    explicit CommonSignedIntegerFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonIntegerFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isSignedInteger());
    }

    /*
     * Builds a `ConstSignedIntegerFieldClass` from a
     * `SignedIntegerFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonSignedIntegerFieldClass(const CommonSignedIntegerFieldClass<OtherLibObjT> fc) noexcept
        : CommonIntegerFieldClass<LibObjT> {fc}
    {
    }
};

using UnsignedIntegerFieldClass = CommonUnsignedIntegerFieldClass<bt_field_class>;
using ConstUnsignedIntegerFieldClass = CommonUnsignedIntegerFieldClass<const bt_field_class>;
using SignedIntegerFieldClass = CommonSignedIntegerFieldClass<bt_field_class>;
using ConstSignedIntegerFieldClass = CommonSignedIntegerFieldClass<const bt_field_class>;

/*
 * Wraps an enumeration field class mapping (unsigned or signed).
 *
 * Template for:
 *
 * • `ConstUnsignedEnumerationFieldClassMapping`
 * • `ConstSignedEnumerationFieldClassMapping`
 */
template <typename LibObjT>
class ConstEnumerationFieldClassMapping final : public BorrowedObject<LibObjT>
{
private:
    static constexpr auto _isUnsigned =
        std::is_same_v<LibObjT, const bt_field_class_enumeration_unsigned_mapping>;

public:
    using RangeSet =
        std::conditional_t<_isUnsigned, ConstUnsignedIntegerRangeSet, ConstSignedIntegerRangeSet>;

    explicit ConstEnumerationFieldClassMapping(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    RangeSet ranges() const noexcept
    {
        if constexpr (_isUnsigned) {
            return RangeSet {
                bt_field_class_enumeration_unsigned_mapping_borrow_ranges_const(this->libObjPtr())};
        } else {
            return RangeSet {
                bt_field_class_enumeration_signed_mapping_borrow_ranges_const(this->libObjPtr())};
        }
    }

    bt2c::CStringView label() const noexcept
    {
        if constexpr (_isUnsigned) {
            return bt_field_class_enumeration_mapping_get_label(
                bt_field_class_enumeration_unsigned_mapping_as_mapping_const(this->libObjPtr()));
        } else {
            return bt_field_class_enumeration_mapping_get_label(
                bt_field_class_enumeration_signed_mapping_as_mapping_const(this->libObjPtr()));
        }
    }
};

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_ENUMERATION`.
 *
 * Template for:
 *
 * • `EnumerationFieldClass`
 * • `ConstEnumerationFieldClass`
 */
template <typename LibObjT>
class CommonEnumerationFieldClass : public CommonIntegerFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonEnumerationFieldClass<LibObjT>, LibObjT>;

    explicit CommonEnumerationFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonIntegerFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isEnumeration());
    }

    /*
     * Builds a `ConstEnumerationFieldClass` from an
     * `EnumerationFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonEnumerationFieldClass(const CommonEnumerationFieldClass<OtherLibObjT> fc) noexcept
        : CommonIntegerFieldClass<LibObjT> {fc}
    {
    }

    /*
     * Builds one of:
     *
     * • An `EnumerationFieldClass` from an
     *   `UnsignedEnumerationFieldClass` or a
     *   `SignedEnumerationFieldClass`.
     *
     * • A `ConstEnumerationFieldClass` from any of those or their const
     *   versions.
     */
    template <typename OtherLibObjT, typename MappingT>
    CommonEnumerationFieldClass(
        const CommonSpecificEnumerationFieldClass<OtherLibObjT, MappingT> fc) noexcept
        : CommonIntegerFieldClass<LibObjT> {fc}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_enumeration_get_mapping_count(this->libObjPtr());
    }
};

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION` or
 * `BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION`, depending on `MappingT`.
 *
 * Template for:
 *
 * • `UnsignedEnumerationFieldClass`
 * • `ConstUnsignedEnumerationFieldClass`
 * • `SignedEnumerationFieldClass`
 * • `ConstSignedEnumerationFieldClass`
 *
 * `MappingT` is the type of the mappings, one of:
 *
 * • `ConstUnsignedEnumerationFieldClassMapping`
 * • `ConstSignedEnumerationFieldClassMapping`
 */
template <typename LibObjT, typename MappingT>
class CommonSpecificEnumerationFieldClass final :
    public std::conditional_t<std::is_same_v<MappingT, ConstUnsignedEnumerationFieldClassMapping>,
                              CommonUnsignedIntegerFieldClass<LibObjT>,
                              CommonSignedIntegerFieldClass<LibObjT>>
{
private:
    static constexpr auto _isUnsigned =
        std::is_same_v<MappingT, ConstUnsignedEnumerationFieldClassMapping>;

    using _ThisSpecificIntegerFieldClass =
        std::conditional_t<_isUnsigned, CommonUnsignedIntegerFieldClass<LibObjT>,
                           CommonSignedIntegerFieldClass<LibObjT>>;

public:
    using Shared = SharedFieldClass<CommonSpecificEnumerationFieldClass, LibObjT>;
    using Iterator = BorrowedObjectIterator<CommonSpecificEnumerationFieldClass>;
    using Mapping = MappingT;

    /* Mapping to add when creating an enumeration field class */
    struct NewMapping final
    {
        /* Label of the mapping */
        bt2c::CStringView label;

        /* Ranges of the mapping */
        typename Mapping::RangeSet ranges;
    };

    explicit CommonSpecificEnumerationFieldClass(LibObjT * const libObjPtr) noexcept
        : _ThisSpecificIntegerFieldClass {libObjPtr}
    {
        BT_ASSERT_DBG(this->isEnumeration());
    }

    /*
     * Builds one of:
     *
     * • A `ConstUnsignedEnumerationFieldClass` from an
     *   `UnsignedEnumerationFieldClass`.
     *
     * • A `ConstSignedEnumerationFieldClass` from a
     *   `SignedEnumerationFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonSpecificEnumerationFieldClass(
        const CommonSpecificEnumerationFieldClass<OtherLibObjT, MappingT> fc) noexcept
        : _ThisSpecificIntegerFieldClass {fc}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_enumeration_get_mapping_count(this->libObjPtr());
    }

    Mapping operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (_isUnsigned) {
            return Mapping {bt_field_class_enumeration_unsigned_borrow_mapping_by_index_const(
                this->libObjPtr(), index)};
        } else {
            return Mapping {bt_field_class_enumeration_signed_borrow_mapping_by_index_const(
                this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<Mapping> operator[](const bt2c::CStringView label) const noexcept
    {
        if constexpr (_isUnsigned) {
            return bt_field_class_enumeration_unsigned_borrow_mapping_by_label_const(
                this->libObjPtr(), label);
        } else {
            return bt_field_class_enumeration_signed_borrow_mapping_by_label_const(
                this->libObjPtr(), label);
        }
    }

    CommonSpecificEnumerationFieldClass addMapping(const bt2c::CStringView label,
                                                   const typename Mapping::RangeSet ranges) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::Const*EnumerationFieldClass`.");

        const auto status = std::invoke([&] {
            if constexpr (_isUnsigned) {
                return bt_field_class_enumeration_unsigned_add_mapping(this->libObjPtr(), label,
                                                                       ranges.libObjPtr());
            } else {
                return bt_field_class_enumeration_signed_add_mapping(this->libObjPtr(), label,
                                                                     ranges.libObjPtr());
            }
        });

        if (status == BT_FIELD_CLASS_ENUMERATION_ADD_MAPPING_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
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

using EnumerationFieldClass = CommonEnumerationFieldClass<bt_field_class>;
using ConstEnumerationFieldClass = CommonEnumerationFieldClass<const bt_field_class>;

using UnsignedEnumerationFieldClass =
    CommonSpecificEnumerationFieldClass<bt_field_class, ConstUnsignedEnumerationFieldClassMapping>;

using ConstUnsignedEnumerationFieldClass =
    CommonSpecificEnumerationFieldClass<const bt_field_class,
                                        ConstUnsignedEnumerationFieldClassMapping>;

using SignedEnumerationFieldClass =
    CommonSpecificEnumerationFieldClass<bt_field_class, ConstSignedEnumerationFieldClassMapping>;

using ConstSignedEnumerationFieldClass =
    CommonSpecificEnumerationFieldClass<const bt_field_class,
                                        ConstSignedEnumerationFieldClassMapping>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_REAL`.
 *
 * Template for:
 *
 * • `RealFieldClass`
 * • `ConstRealFieldClass`
 *
 * Base of:
 *
 * • `CommonSinglePrecisionRealFieldClass`
 * • `CommonDoublePrecisionRealFieldClass`
 */
template <typename LibObjT>
class CommonRealFieldClass : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonRealFieldClass<LibObjT>, LibObjT>;

    explicit CommonRealFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isReal());
    }

    /*
     * Builds a `ConstRealFieldClass` from a `RealFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonRealFieldClass(const CommonRealFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }
};

using RealFieldClass = CommonRealFieldClass<bt_field_class>;
using ConstRealFieldClass = CommonRealFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL`.
 *
 * Template for:
 *
 * • `SinglePrecisionRealFieldClass`
 * • `ConstSinglePrecisionRealFieldClass`
 */
template <typename LibObjT>
class CommonSinglePrecisionRealFieldClass final : public CommonRealFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonSinglePrecisionRealFieldClass<LibObjT>, LibObjT>;

    explicit CommonSinglePrecisionRealFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonRealFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isSinglePrecisionReal());
    }

    /*
     * Builds a `ConstSinglePrecisionRealFieldClass` from a
     * `SinglePrecisionRealFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonSinglePrecisionRealFieldClass(
        const CommonSinglePrecisionRealFieldClass<OtherLibObjT> fc) noexcept
        : CommonRealFieldClass<LibObjT> {fc}
    {
    }
};

using SinglePrecisionRealFieldClass = CommonSinglePrecisionRealFieldClass<bt_field_class>;

using ConstSinglePrecisionRealFieldClass =
    CommonSinglePrecisionRealFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL`.
 *
 * Template for:
 *
 * • `DoublePrecisionRealFieldClass`
 * • `ConstDoublePrecisionRealFieldClass`
 */
template <typename LibObjT>
class CommonDoublePrecisionRealFieldClass final : public CommonRealFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonDoublePrecisionRealFieldClass<LibObjT>, LibObjT>;

    explicit CommonDoublePrecisionRealFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonRealFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDoublePrecisionReal());
    }

    /*
     * Builds a `ConstDoublePrecisionRealFieldClass` from a
     * `DoublePrecisionRealFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonDoublePrecisionRealFieldClass(
        const CommonDoublePrecisionRealFieldClass<OtherLibObjT> fc) noexcept
        : CommonRealFieldClass<LibObjT> {fc}
    {
    }
};

using DoublePrecisionRealFieldClass = CommonDoublePrecisionRealFieldClass<bt_field_class>;

using ConstDoublePrecisionRealFieldClass =
    CommonDoublePrecisionRealFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_STRING`.
 *
 * Template for:
 *
 * • `StringFieldClass`
 * • `ConstStringFieldClass`
 */
template <typename LibObjT>
class CommonStringFieldClass final : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonStringFieldClass<LibObjT>, LibObjT>;

    explicit CommonStringFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isString());
    }

    /*
     * Builds a `ConstStringFieldClass` from a `StringFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonStringFieldClass(const CommonStringFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }
};

using StringFieldClass = CommonStringFieldClass<bt_field_class>;
using ConstStringFieldClass = CommonStringFieldClass<const bt_field_class>;

/*
 * Wraps a structure field class member.
 *
 * Template for:
 *
 * • `StructureFieldClassMember`
 * • `ConstStructureFieldClassMember`
 */
template <typename LibObjT>
class CommonStructureFieldClassMember final : public BorrowedObject<LibObjT>
{
private:
    using _FieldClass = internal::DepFc<LibObjT>;

public:
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    explicit CommonStructureFieldClassMember(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstStructureFieldClassMember` from a
     * `StructureFieldClassMember`.
     */
    template <typename OtherLibObjT>
    CommonStructureFieldClassMember(const CommonStructureFieldClassMember<OtherLibObjT> fc) noexcept
        : BorrowedObject<LibObjT> {fc}
    {
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_field_class_structure_member_get_name(this->libObjPtr());
    }

    _FieldClass fieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _FieldClass {
                bt_field_class_structure_member_borrow_field_class_const(this->libObjPtr())};
        } else {
            return _FieldClass {
                bt_field_class_structure_member_borrow_field_class(this->libObjPtr())};
        }
    }

    template <typename LibValT>
    CommonStructureFieldClassMember
    userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstStructureFieldClassMember`.");

        bt_field_class_structure_member_set_user_attributes(this->libObjPtr(),
                                                            userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {
                bt_field_class_structure_member_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {
                bt_field_class_structure_member_borrow_user_attributes(this->libObjPtr())};
        }
    }
};

using StructureFieldClassMember = CommonStructureFieldClassMember<bt_field_class_structure_member>;

using ConstStructureFieldClassMember =
    CommonStructureFieldClassMember<const bt_field_class_structure_member>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_STRUCTURE`.
 *
 * Template for:
 *
 * • `StructureFieldClass`
 * • `ConstStructureFieldClass`
 */
template <typename LibObjT>
class CommonStructureFieldClass final : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonStructureFieldClass<LibObjT>, LibObjT>;
    using Iterator = BorrowedObjectIterator<CommonStructureFieldClass<LibObjT>>;

    using Member =
        internal::DepType<LibObjT, StructureFieldClassMember, ConstStructureFieldClassMember>;

    /* Member to append when creating a structure field class */
    struct NewMember final
    {
        /* Name of the member */
        bt2c::CStringView name;

        /* Field class of the member */
        FieldClass fieldClass;

        /* User attributes of the member */
        OptionalBorrowedObject<ConstMapValue> userAttributes = {};
    };

    explicit CommonStructureFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isStructure());
    }

    /*
     * Builds a `ConstStructureFieldClass` from a `StructureFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonStructureFieldClass(const CommonStructureFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    CommonStructureFieldClass
    appendMember(const bt2c::CStringView name, const FieldClass fc,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstStructureFieldClass`.");

        const auto status =
            bt_field_class_structure_append_member(this->libObjPtr(), name, fc.libObjPtr());

        if (status == BT_FIELD_CLASS_STRUCTURE_APPEND_MEMBER_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        if (userAttrs) {
            (*this)[this->length() - 1].userAttributes(*userAttrs);
        }

        return *this;
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_structure_get_member_count(this->libObjPtr());
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }

    Member operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return Member {
                bt_field_class_structure_borrow_member_by_index_const(this->libObjPtr(), index)};
        } else {
            return Member {
                bt_field_class_structure_borrow_member_by_index(this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<Member> operator[](const bt2c::CStringView name) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_field_class_structure_borrow_member_by_name_const(this->libObjPtr(), name);
        } else {
            return bt_field_class_structure_borrow_member_by_name(this->libObjPtr(), name);
        }
    }
};

using StructureFieldClass = CommonStructureFieldClass<bt_field_class>;
using ConstStructureFieldClass = CommonStructureFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_ARRAY`.
 *
 * Template for:
 *
 * • `ArrayFieldClass`
 * • `ConstArrayFieldClass`
 *
 * Base of:
 *
 * • `CommonStaticArrayFieldClass`
 * • `CommonDynamicArrayFieldClass`
 */
template <typename LibObjT>
class CommonArrayFieldClass : public CommonFieldClass<LibObjT>
{
private:
    using _FieldClass = internal::DepFc<LibObjT>;

public:
    using Shared = SharedFieldClass<CommonArrayFieldClass<LibObjT>, LibObjT>;

    explicit CommonArrayFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isArray());
    }

    /*
     * Builds a `ConstArrayFieldClass` from an `ArrayFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonArrayFieldClass(const CommonArrayFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    _FieldClass elementFieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _FieldClass {
                bt_field_class_array_borrow_element_field_class_const(this->libObjPtr())};
        } else {
            return _FieldClass {bt_field_class_array_borrow_element_field_class(this->libObjPtr())};
        }
    }
};

using ArrayFieldClass = CommonArrayFieldClass<bt_field_class>;
using ConstArrayFieldClass = CommonArrayFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_STATIC_ARRAY`.
 *
 * Template for:
 *
 * • `StaticArrayFieldClass`
 * • `ConstStaticArrayFieldClass`
 */
template <typename LibObjT>
class CommonStaticArrayFieldClass final : public CommonArrayFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonStaticArrayFieldClass<LibObjT>, LibObjT>;

    explicit CommonStaticArrayFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonArrayFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isStaticArray());
    }

    /*
     * Builds a `ConstStaticArrayFieldClass` from a
     * `StaticArrayFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonStaticArrayFieldClass(const CommonStaticArrayFieldClass<OtherLibObjT> fc) noexcept
        : CommonArrayFieldClass<LibObjT> {fc}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_array_static_get_length(this->libObjPtr());
    }
};

using StaticArrayFieldClass = CommonStaticArrayFieldClass<bt_field_class>;
using ConstStaticArrayFieldClass = CommonStaticArrayFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY`.
 *
 * Template for:
 *
 * • `DynamicArrayFieldClass`
 * • `ConstDynamicArrayFieldClass`
 *
 * Base of `CommonDynamicArrayWithLengthFieldClass`.
 */
template <typename LibObjT>
class CommonDynamicArrayFieldClass : public CommonArrayFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonDynamicArrayFieldClass<LibObjT>, LibObjT>;

    explicit CommonDynamicArrayFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonArrayFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDynamicArray());
    }

    /*
     * Builds a `ConstDynamicArrayFieldClass` from a
     * `DynamicArrayFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonDynamicArrayFieldClass(const CommonDynamicArrayFieldClass<OtherLibObjT> fc) noexcept
        : CommonArrayFieldClass<LibObjT> {fc}
    {
    }
};

using DynamicArrayFieldClass = CommonDynamicArrayFieldClass<bt_field_class>;
using ConstDynamicArrayFieldClass = CommonDynamicArrayFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD`.
 *
 * Template for:
 *
 * • `DynamicArrayWithLengthFieldClass`
 * • `ConstDynamicArrayWithLengthFieldClass`
 */
template <typename LibObjT>
class CommonDynamicArrayWithLengthFieldClass final : public CommonDynamicArrayFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonDynamicArrayWithLengthFieldClass<LibObjT>, LibObjT>;

    explicit CommonDynamicArrayWithLengthFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonDynamicArrayFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDynamicArrayWithLength());
    }

    /*
     * Builds a `ConstDynamicArrayWithLengthFieldClass` from a
     * `DynamicArrayWithLengthFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonDynamicArrayWithLengthFieldClass(
        const CommonDynamicArrayWithLengthFieldClass<OtherLibObjT> fc) noexcept
        : CommonDynamicArrayFieldClass<LibObjT> {fc}
    {
    }

    ConstFieldPath lengthFieldPath() const noexcept
    {
        return ConstFieldPath {
            bt_field_class_array_dynamic_with_length_field_borrow_length_field_path_const(
                this->libObjPtr())};
    }

    ConstFieldLocation lengthFieldLocation() const noexcept
    {
        return ConstFieldLocation {
            bt_field_class_array_dynamic_with_length_field_borrow_length_field_location_const(
                this->libObjPtr())};
    }
};

using DynamicArrayWithLengthFieldClass = CommonDynamicArrayWithLengthFieldClass<bt_field_class>;

using ConstDynamicArrayWithLengthFieldClass =
    CommonDynamicArrayWithLengthFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_BLOB`.
 *
 * Template for:
 *
 * • `BlobFieldClass`
 * • `ConstBlobFieldClass`
 *
 * Base of:
 *
 * • `CommonStaticBlobFieldClass`
 * • `CommonDynamicBlobFieldClass`
 */
template <typename LibObjT>
class CommonBlobFieldClass : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonBlobFieldClass<LibObjT>, LibObjT>;

    explicit CommonBlobFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isBlob());
    }

    /*
     * Builds a `ConstBlobFieldClass` from a `BlobFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonBlobFieldClass(const CommonBlobFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    bt2c::CStringView mediaType() const noexcept
    {
        return bt_field_class_blob_get_media_type(this->libObjPtr());
    }

    CommonBlobFieldClass mediaType(const bt2c::CStringView mediaType) const
    {
        static_assert(!std::is_const_v<LibObjT>, "Not available with `bt2::ConstBlobFieldClass`.");

        if (bt_field_class_blob_set_media_type(this->libObjPtr(), mediaType) ==
            BT_FIELD_CLASS_BLOB_SET_MEDIA_TYPE_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        return *this;
    }
};

using BlobFieldClass = CommonBlobFieldClass<bt_field_class>;
using ConstBlobFieldClass = CommonBlobFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_STATIC_BLOB`.
 *
 * Template for:
 *
 * • `StaticBlobFieldClass`
 * • `ConstStaticBlobFieldClass`
 */
template <typename LibObjT>
class CommonStaticBlobFieldClass final : public CommonBlobFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonStaticBlobFieldClass<LibObjT>, LibObjT>;

    explicit CommonStaticBlobFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonBlobFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isStaticBlob());
    }

    /*
     * Builds a `ConstStaticBlobFieldClass` from a
     * `StaticBlobFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonStaticBlobFieldClass(const CommonStaticBlobFieldClass<OtherLibObjT> fc) noexcept
        : CommonBlobFieldClass<LibObjT> {fc}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_blob_static_get_length(this->libObjPtr());
    }
};

using StaticBlobFieldClass = CommonStaticBlobFieldClass<bt_field_class>;
using ConstStaticBlobFieldClass = CommonStaticBlobFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB`.
 *
 * Template for:
 *
 * • `DynamicBlobFieldClass`
 * • `ConstDynamicBlobFieldClass`
 *
 * Base of `CommonDynamicBlobWithLengthFieldClass`.
 */
template <typename LibObjT>
class CommonDynamicBlobFieldClass : public CommonBlobFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonDynamicBlobFieldClass<LibObjT>, LibObjT>;

    explicit CommonDynamicBlobFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonBlobFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDynamicBlob());
    }

    /*
     * Builds a `ConstDynamicBlobFieldClass` from a
     * `DynamicBlobFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonDynamicBlobFieldClass(const CommonDynamicBlobFieldClass<OtherLibObjT> fc) noexcept
        : CommonBlobFieldClass<LibObjT> {fc}
    {
    }
};

using DynamicBlobFieldClass = CommonDynamicBlobFieldClass<bt_field_class>;
using ConstDynamicBlobFieldClass = CommonDynamicBlobFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD`.
 *
 * Template for:
 *
 * • `DynamicBlobWithLengthFieldClass`
 * • `ConstDynamicBlobWithLengthFieldClass`
 */
template <typename LibObjT>
class CommonDynamicBlobWithLengthFieldClass final : public CommonDynamicBlobFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonDynamicBlobWithLengthFieldClass<LibObjT>, LibObjT>;

    explicit CommonDynamicBlobWithLengthFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonDynamicBlobFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isDynamicBlobWithLength());
    }

    /*
     * Builds a `ConstDynamicBlobWithLengthFieldClass` from a
     * `DynamicBlobWithLengthFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonDynamicBlobWithLengthFieldClass(
        const CommonDynamicBlobWithLengthFieldClass<OtherLibObjT> fc) noexcept
        : CommonDynamicBlobFieldClass<LibObjT> {fc}
    {
    }

    ConstFieldLocation lengthFieldLocation() const noexcept
    {
        return ConstFieldLocation {
            bt_field_class_blob_dynamic_with_length_field_borrow_length_field_location_const(
                this->libObjPtr())};
    }
};

using DynamicBlobWithLengthFieldClass = CommonDynamicBlobWithLengthFieldClass<bt_field_class>;

using ConstDynamicBlobWithLengthFieldClass =
    CommonDynamicBlobWithLengthFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_OPTION`.
 *
 * Template for:
 *
 * • `OptionFieldClass`
 * • `ConstOptionFieldClass`
 *
 * Base of `CommonOptionWithSelectorFieldClass`.
 */
template <typename LibObjT>
class CommonOptionFieldClass : public CommonFieldClass<LibObjT>
{
private:
    using _FieldClass = internal::DepFc<LibObjT>;

public:
    using Shared = SharedFieldClass<CommonOptionFieldClass<LibObjT>, LibObjT>;

    explicit CommonOptionFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isOption());
    }

    /*
     * Builds a `ConstOptionFieldClass` from an `OptionFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonOptionFieldClass(const CommonOptionFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    _FieldClass fieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _FieldClass {bt_field_class_option_borrow_field_class_const(this->libObjPtr())};
        } else {
            return _FieldClass {bt_field_class_option_borrow_field_class(this->libObjPtr())};
        }
    }
};

using OptionFieldClass = CommonOptionFieldClass<bt_field_class>;
using ConstOptionFieldClass = CommonOptionFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_OPTION_WITH_SELECTOR_FIELD`.
 *
 * Template for:
 *
 * • `OptionWithSelectorFieldClass`
 * • `ConstOptionWithSelectorFieldClass`
 *
 * Base of:
 *
 * • `CommonOptionWithBoolSelectorFieldClass`
 * • `CommonOptionWithSpecificIntegerSelectorFieldClass`
 */
template <typename LibObjT>
class CommonOptionWithSelectorFieldClass : public CommonOptionFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonOptionWithSelectorFieldClass<LibObjT>, LibObjT>;

    explicit CommonOptionWithSelectorFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonOptionFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isOptionWithSelector());
    }

    /*
     * Builds a `ConstOptionWithSelectorFieldClass` from an
     * `OptionWithSelectorFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonOptionWithSelectorFieldClass(
        const CommonOptionWithSelectorFieldClass<OtherLibObjT> fc) noexcept
        : CommonOptionFieldClass<LibObjT> {fc}
    {
    }

    ConstFieldPath selectorFieldPath() const noexcept
    {
        return ConstFieldPath {
            bt_field_class_option_with_selector_field_borrow_selector_field_path_const(
                this->libObjPtr())};
    }

    ConstFieldLocation selectorFieldLocation() const noexcept
    {
        return ConstFieldLocation {
            bt_field_class_option_with_selector_field_borrow_selector_field_location_const(
                this->libObjPtr())};
    }
};

using OptionWithSelectorFieldClass = CommonOptionWithSelectorFieldClass<bt_field_class>;
using ConstOptionWithSelectorFieldClass = CommonOptionWithSelectorFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD`.
 *
 * Template for:
 *
 * • `OptionWithBoolSelectorFieldClass`
 * • `ConstOptionWithBoolSelectorFieldClass`
 */
template <typename LibObjT>
class CommonOptionWithBoolSelectorFieldClass : public CommonOptionWithSelectorFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonOptionWithBoolSelectorFieldClass<LibObjT>, LibObjT>;

    explicit CommonOptionWithBoolSelectorFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonOptionWithSelectorFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isOptionWithBoolSelector());
    }

    /*
     * Builds a `ConstOptionWithBoolSelectorFieldClass` from an
     * `OptionWithBoolSelectorFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonOptionWithBoolSelectorFieldClass(
        const CommonOptionWithBoolSelectorFieldClass<OtherLibObjT> fc) noexcept
        : CommonOptionWithSelectorFieldClass<LibObjT> {fc}
    {
    }

    bool selectorIsReversed() const noexcept
    {
        return bt_field_class_option_with_selector_field_bool_selector_is_reversed(
            this->libObjPtr());
    }
};

using OptionWithBoolSelectorFieldClass = CommonOptionWithBoolSelectorFieldClass<bt_field_class>;

using ConstOptionWithBoolSelectorFieldClass =
    CommonOptionWithBoolSelectorFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD` or
 * `BT_FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD`,
 * depending on `RangeSetT`.
 *
 * Template for:
 *
 * • `OptionWithUnsignedIntegerSelectorFieldClass`
 * • `ConstOptionWithUnsignedIntegerSelectorFieldClass`
 * • `OptionWithSignedIntegerSelectorFieldClass`
 * • `ConstOptionWithSignedIntegerSelectorFieldClass`
 *
 * `RangeSetT` is the type of the selector field ranges, one of:
 *
 * • `ConstUnsignedIntegerRangeSet`
 * • `ConstSignedIntegerRangeSet`
 */
template <typename LibObjT, typename RangeSetT>
class CommonOptionWithSpecificIntegerSelectorFieldClass :
    public CommonOptionWithSelectorFieldClass<LibObjT>
{
private:
    static constexpr auto _isUnsigned = std::is_same_v<RangeSetT, ConstUnsignedIntegerRangeSet>;

public:
    using Shared = SharedFieldClass<CommonOptionWithSpecificIntegerSelectorFieldClass, LibObjT>;
    using RangeSet = RangeSetT;

    explicit CommonOptionWithSpecificIntegerSelectorFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonOptionWithSelectorFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isOptionWithIntegerSelector());
    }

    /*
     * Builds one of:
     *
     * • A `ConstOptionWithUnsignedIntegerSelectorFieldClass` from an
     *   `OptionWithUnsignedIntegerSelectorFieldClass`.
     *
     * • A `ConstOptionWithSignedIntegerSelectorFieldClass` from an
     *   `OptionWithSignedIntegerSelectorFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonOptionWithSpecificIntegerSelectorFieldClass(
        const CommonOptionWithSpecificIntegerSelectorFieldClass<OtherLibObjT, RangeSetT>
            fc) noexcept
        : CommonOptionWithSelectorFieldClass<LibObjT> {fc}
    {
    }

    RangeSet ranges() const noexcept
    {
        if constexpr (_isUnsigned) {
            return RangeSet {
                bt_field_class_option_with_selector_field_integer_unsigned_borrow_selector_ranges_const(
                    this->libObjPtr())};
        } else {
            return RangeSet {
                bt_field_class_option_with_selector_field_integer_signed_borrow_selector_ranges_const(
                    this->libObjPtr())};
        }
    }
};

using OptionWithUnsignedIntegerSelectorFieldClass =
    CommonOptionWithSpecificIntegerSelectorFieldClass<bt_field_class, ConstUnsignedIntegerRangeSet>;

using ConstOptionWithUnsignedIntegerSelectorFieldClass =
    CommonOptionWithSpecificIntegerSelectorFieldClass<const bt_field_class,
                                                      ConstUnsignedIntegerRangeSet>;

using OptionWithSignedIntegerSelectorFieldClass =
    CommonOptionWithSpecificIntegerSelectorFieldClass<bt_field_class, ConstSignedIntegerRangeSet>;

using ConstOptionWithSignedIntegerSelectorFieldClass =
    CommonOptionWithSpecificIntegerSelectorFieldClass<const bt_field_class,
                                                      ConstSignedIntegerRangeSet>;

/*
 * Wraps a variant field class option.
 *
 * Template for:
 *
 * • `VariantFieldClassOption`
 * • `ConstVariantFieldClassOption`
 */
template <typename LibObjT>
class CommonVariantFieldClassOption : public BorrowedObject<LibObjT>
{
private:
    using _FieldClass = internal::DepFc<LibObjT>;

public:
    using UserAttributes = internal::DepUserAttrs<LibObjT>;

    explicit CommonVariantFieldClassOption(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    /*
     * Builds a `ConstVariantFieldClassOption` from a
     * `VariantFieldClassOption`.
     */
    template <typename OtherLibObjT>
    CommonVariantFieldClassOption(const CommonVariantFieldClassOption<OtherLibObjT> fc) noexcept
        : BorrowedObject<LibObjT> {fc}
    {
    }

    bt2c::CStringView name() const noexcept
    {
        return bt_field_class_variant_option_get_name(this->libObjPtr());
    }

    _FieldClass fieldClass() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return _FieldClass {
                bt_field_class_variant_option_borrow_field_class_const(this->libObjPtr())};
        } else {
            return _FieldClass {
                bt_field_class_variant_option_borrow_field_class(this->libObjPtr())};
        }
    }

    template <typename LibValT>
    CommonVariantFieldClassOption
    userAttributes(const CommonMapValue<LibValT> userAttrs) const noexcept
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstVariantFieldClassOption`.");

        bt_field_class_variant_option_set_user_attributes(this->libObjPtr(), userAttrs.libObjPtr());
        return *this;
    }

    UserAttributes userAttributes() const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return UserAttributes {
                bt_field_class_variant_option_borrow_user_attributes_const(this->libObjPtr())};
        } else {
            return UserAttributes {
                bt_field_class_variant_option_borrow_user_attributes(this->libObjPtr())};
        }
    }
};

using VariantFieldClassOption = CommonVariantFieldClassOption<bt_field_class_variant_option>;

using ConstVariantFieldClassOption =
    CommonVariantFieldClassOption<const bt_field_class_variant_option>;

/*
 * Wraps an option of a variant field class with an unsigned or signed
 * integer selector field.
 *
 * Template for:
 *
 * • `ConstVariantWithUnsignedIntegerSelectorFieldClassOption`
 * • `ConstVariantWithSignedIntegerSelectorFieldClassOption`
 */
template <typename LibObjT>
class ConstVariantWithIntegerSelectorFieldClassOption : public BorrowedObject<LibObjT>
{
private:
    static constexpr auto _isUnsigned =
        std::is_same_v<LibObjT,
                       const bt_field_class_variant_with_selector_field_integer_unsigned_option>;

public:
    using RangeSet =
        std::conditional_t<_isUnsigned, ConstUnsignedIntegerRangeSet, ConstSignedIntegerRangeSet>;

    explicit ConstVariantWithIntegerSelectorFieldClassOption(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    ConstVariantFieldClassOption asBaseOption() const noexcept
    {
        if constexpr (_isUnsigned) {
            return ConstVariantFieldClassOption {
                bt_field_class_variant_with_selector_field_integer_unsigned_option_as_option_const(
                    this->libObjPtr())};
        } else {
            return ConstVariantFieldClassOption {
                bt_field_class_variant_with_selector_field_integer_signed_option_as_option_const(
                    this->libObjPtr())};
        }
    }

    bt2c::CStringView name() const noexcept
    {
        return this->asBaseOption().name();
    }

    ConstFieldClass fieldClass() const noexcept
    {
        return this->asBaseOption().fieldClass();
    }

    RangeSet ranges() const noexcept
    {
        if constexpr (_isUnsigned) {
            return RangeSet {
                bt_field_class_variant_with_selector_field_integer_unsigned_option_borrow_ranges_const(
                    this->libObjPtr())};
        } else {
            return RangeSet {
                bt_field_class_variant_with_selector_field_integer_signed_option_borrow_ranges_const(
                    this->libObjPtr())};
        }
    }
};

/*
 * Wraps a field class of type `BT_FIELD_CLASS_TYPE_VARIANT`.
 *
 * Template for:
 *
 * • `VariantFieldClass`
 * • `ConstVariantFieldClass`
 *
 * Base of:
 *
 * • `CommonVariantWithoutSelectorFieldClass`
 * • `CommonVariantWithSelectorFieldClass`
 */
template <typename LibObjT>
class CommonVariantFieldClass : public CommonFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonVariantFieldClass<LibObjT>, LibObjT>;
    using Iterator = BorrowedObjectIterator<CommonVariantFieldClass>;

    using Option =
        internal::DepType<LibObjT, VariantFieldClassOption, ConstVariantFieldClassOption>;

    explicit CommonVariantFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isVariant());
    }

    /*
     * Builds a `ConstVariantFieldClass` from a `VariantFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonVariantFieldClass(const CommonVariantFieldClass<OtherLibObjT> fc) noexcept
        : CommonFieldClass<LibObjT> {fc}
    {
    }

    std::uint64_t length() const noexcept
    {
        return bt_field_class_variant_get_option_count(this->libObjPtr());
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }

    Option operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return Option {
                bt_field_class_variant_borrow_option_by_index_const(this->libObjPtr(), index)};
        } else {
            return Option {bt_field_class_variant_borrow_option_by_index(this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<Option> operator[](const bt2c::CStringView name) const noexcept
    {
        if constexpr (std::is_const_v<LibObjT>) {
            return bt_field_class_variant_borrow_option_by_name_const(this->libObjPtr(), name);
        } else {
            return bt_field_class_variant_borrow_option_by_name(this->libObjPtr(), name);
        }
    }
};

using VariantFieldClass = CommonVariantFieldClass<bt_field_class>;
using ConstVariantFieldClass = CommonVariantFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD`.
 *
 * Template for:
 *
 * • `VariantWithoutSelectorFieldClass`
 * • `ConstVariantWithoutSelectorFieldClass`
 */
template <typename LibObjT>
class CommonVariantWithoutSelectorFieldClass : public CommonVariantFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonVariantWithoutSelectorFieldClass<LibObjT>, LibObjT>;

    /* Option to append when creating a variant field class */
    struct NewOption final
    {
        /* Name of the option (may be `nullptr`) */
        bt2c::CStringView name;

        /* Field class of the option */
        FieldClass fieldClass;

        /* User attributes of the option */
        OptionalBorrowedObject<ConstMapValue> userAttributes = {};
    };

    explicit CommonVariantWithoutSelectorFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonVariantFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isVariantWithoutSelector());
    }

    /*
     * Builds a `ConstVariantWithoutSelectorFieldClass` from a
     * `VariantWithoutSelectorFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonVariantWithoutSelectorFieldClass(
        const CommonVariantWithoutSelectorFieldClass<OtherLibObjT> fc) noexcept
        : CommonVariantFieldClass<LibObjT> {fc}
    {
    }

    CommonVariantWithoutSelectorFieldClass
    appendOption(const char * const name, const FieldClass fc,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstVariantWithoutSelectorFieldClass`.");

        const auto status = bt_field_class_variant_without_selector_append_option(
            this->libObjPtr(), name, fc.libObjPtr());

        if (status ==
            BT_FIELD_CLASS_VARIANT_WITHOUT_SELECTOR_FIELD_APPEND_OPTION_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        if (userAttrs) {
            (*this)[this->length() - 1].userAttributes(*userAttrs);
        }

        return *this;
    }

    CommonVariantWithoutSelectorFieldClass
    appendOption(const bt2c::CStringView name, const FieldClass fc,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        return this->appendOption(name.data(), fc, userAttrs);
    }

    CommonVariantWithoutSelectorFieldClass
    appendOption(const std::optional<std::string>& name, const FieldClass fc,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        return this->appendOption(name ? name->data() : nullptr, fc, userAttrs);
    }
};

using VariantWithoutSelectorFieldClass = CommonVariantWithoutSelectorFieldClass<bt_field_class>;
using ConstVariantWithoutSelectorFieldClass =
    CommonVariantWithoutSelectorFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_VARIANT_WITH_SELECTOR_FIELD`.
 *
 * Template for:
 *
 * • `VariantWithSelectorFieldClass`
 * • `ConstVariantWithSelectorFieldClass`
 *
 * Base of `CommonVariantWithSpecificIntegerSelectorFieldClass`.
 */
template <typename LibObjT>
class CommonVariantWithSelectorFieldClass : public CommonVariantFieldClass<LibObjT>
{
public:
    using Shared = SharedFieldClass<CommonVariantWithSelectorFieldClass<LibObjT>, LibObjT>;

    explicit CommonVariantWithSelectorFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonVariantFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isVariantWithSelector());
    }

    /*
     * Builds a `ConstVariantWithSelectorFieldClass` from a
     * `VariantWithSelectorFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonVariantWithSelectorFieldClass(
        const CommonVariantWithSelectorFieldClass<OtherLibObjT> fc) noexcept
        : CommonVariantFieldClass<LibObjT> {fc}
    {
    }

    ConstFieldPath selectorFieldPath() const noexcept
    {
        return ConstFieldPath {
            bt_field_class_variant_with_selector_field_borrow_selector_field_path_const(
                this->libObjPtr())};
    }

    ConstFieldLocation selectorFieldLocation() const noexcept
    {
        return ConstFieldLocation {
            bt_field_class_variant_with_selector_field_borrow_selector_field_location_const(
                this->libObjPtr())};
    }
};

using VariantWithSelectorFieldClass = CommonVariantWithSelectorFieldClass<bt_field_class>;
using ConstVariantWithSelectorFieldClass =
    CommonVariantWithSelectorFieldClass<const bt_field_class>;

/*
 * Wraps a field class of type
 * `BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD` or
 * `BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD`,
 * depending on `OptionT`.
 *
 * Template for:
 *
 * • `VariantWithUnsignedIntegerSelectorFieldClass`
 * • `ConstVariantWithUnsignedIntegerSelectorFieldClass`
 * • `VariantWithSignedIntegerSelectorFieldClass`
 * • `ConstVariantWithSignedIntegerSelectorFieldClass`
 *
 * `OptionT` is the type of the options, one of:
 *
 * • `ConstVariantWithUnsignedIntegerSelectorFieldClassOption`
 * • `ConstVariantWithSignedIntegerSelectorFieldClassOption`
 */
template <typename LibObjT, typename OptionT>
class CommonVariantWithSpecificIntegerSelectorFieldClass :
    public CommonVariantWithSelectorFieldClass<LibObjT>
{
private:
    static constexpr auto _isUnsigned =
        std::is_same_v<OptionT, ConstVariantWithUnsignedIntegerSelectorFieldClassOption>;

public:
    using Shared = SharedFieldClass<CommonVariantWithSpecificIntegerSelectorFieldClass, LibObjT>;
    using Option = OptionT;

    using Iterator =
        BorrowedObjectIterator<CommonVariantWithSpecificIntegerSelectorFieldClass<LibObjT, Option>>;

    /* Option to append when creating a variant field class */
    struct NewOption final
    {
        /* Name of the option (may be `nullptr`) */
        bt2c::CStringView name;

        /* Field class of the option */
        FieldClass fieldClass;

        /* Selector ranges of the option */
        typename Option::RangeSet ranges;

        /* User attributes of the option */
        OptionalBorrowedObject<ConstMapValue> userAttributes = {};
    };

    explicit CommonVariantWithSpecificIntegerSelectorFieldClass(LibObjT * const libObjPtr) noexcept
        : CommonVariantWithSelectorFieldClass<LibObjT> {libObjPtr}
    {
        BT_ASSERT_DBG(this->isVariantWithIntegerSelector());
    }

    /*
     * Builds one of:
     *
     * • A `ConstVariantWithUnsignedIntegerSelectorFieldClass` from a
     *   `VariantWithUnsignedIntegerSelectorFieldClass`.
     *
     * • A `ConstVariantWithSignedIntegerSelectorFieldClass` from a
     *   `VariantWithSignedIntegerSelectorFieldClass`.
     */
    template <typename OtherLibObjT>
    CommonVariantWithSpecificIntegerSelectorFieldClass(
        const CommonVariantWithSpecificIntegerSelectorFieldClass<OtherLibObjT, OptionT> fc) noexcept
        : CommonVariantWithSelectorFieldClass<LibObjT> {fc}
    {
    }

    Option operator[](const std::uint64_t index) const noexcept
    {
        if constexpr (_isUnsigned) {
            return Option {
                bt_field_class_variant_with_selector_field_integer_unsigned_borrow_option_by_index_const(
                    this->libObjPtr(), index)};
        } else {
            return Option {
                bt_field_class_variant_with_selector_field_integer_signed_borrow_option_by_index_const(
                    this->libObjPtr(), index)};
        }
    }

    OptionalBorrowedObject<Option> operator[](const bt2c::CStringView name) const noexcept
    {
        if constexpr (_isUnsigned) {
            return bt_field_class_variant_with_selector_field_integer_unsigned_borrow_option_by_name_const(
                this->libObjPtr(), name);
        } else {
            return bt_field_class_variant_with_selector_field_integer_signed_borrow_option_by_name_const(
                this->libObjPtr(), name);
        }
    }

    CommonVariantWithSpecificIntegerSelectorFieldClass
    appendOption(const char * const name, const FieldClass fc,
                 const typename Option::RangeSet ranges,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        static_assert(!std::is_const_v<LibObjT>,
                      "Not available with `bt2::ConstVariantWith*IntegerSelectorFieldClass`.");

        const auto status = std::invoke([&] {
            if constexpr (_isUnsigned) {
                return bt_field_class_variant_with_selector_field_integer_unsigned_append_option(
                    this->libObjPtr(), name, fc.libObjPtr(), ranges.libObjPtr());
            } else {
                return bt_field_class_variant_with_selector_field_integer_signed_append_option(
                    this->libObjPtr(), name, fc.libObjPtr(), ranges.libObjPtr());
            }
        });

        if (status ==
            BT_FIELD_CLASS_VARIANT_WITH_SELECTOR_FIELD_APPEND_OPTION_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }

        if (userAttrs) {
            /*
             * `Option` is a const-only wrapper: borrow the generic
             * (mutable) variant field class option to set its user
             * attributes.
             */
            this->asVariant()[this->length() - 1].userAttributes(*userAttrs);
        }

        return *this;
    }

    CommonVariantWithSpecificIntegerSelectorFieldClass
    appendOption(const bt2c::CStringView name, const FieldClass fc,
                 const typename Option::RangeSet ranges,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        return this->appendOption(name.data(), fc, ranges, userAttrs);
    }

    CommonVariantWithSpecificIntegerSelectorFieldClass
    appendOption(const std::optional<std::string>& name, const FieldClass fc,
                 const typename Option::RangeSet ranges,
                 const OptionalBorrowedObject<ConstMapValue> userAttrs = {}) const
    {
        return this->appendOption(name ? name->data() : nullptr, fc, ranges, userAttrs);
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

using VariantWithUnsignedIntegerSelectorFieldClass =
    CommonVariantWithSpecificIntegerSelectorFieldClass<
        bt_field_class, ConstVariantWithUnsignedIntegerSelectorFieldClassOption>;

using ConstVariantWithUnsignedIntegerSelectorFieldClass =
    CommonVariantWithSpecificIntegerSelectorFieldClass<
        const bt_field_class, ConstVariantWithUnsignedIntegerSelectorFieldClassOption>;

using VariantWithSignedIntegerSelectorFieldClass =
    CommonVariantWithSpecificIntegerSelectorFieldClass<
        bt_field_class, ConstVariantWithSignedIntegerSelectorFieldClassOption>;

using ConstVariantWithSignedIntegerSelectorFieldClass =
    CommonVariantWithSpecificIntegerSelectorFieldClass<
        const bt_field_class, ConstVariantWithSignedIntegerSelectorFieldClassOption>;

namespace internal {

/*
 * Visiting traits of the field class hierarchy.
 *
 * Some final classes are also base classes:
 *
 * `CommonUnsignedIntegerFieldClass`, `CommonSignedIntegerFieldClass`:
 *     Final classes of integer field classes which aren't enumeration
 *     field classes.
 *
 * `CommonDynamicBlobFieldClass`:
 *     Final class of dynamic BLOB field classes without a length field.
 *
 * `CommonDynamicArrayFieldClass`:
 *     Final class of dynamic array field classes without a
 *     length field.
 *
 * `CommonOptionFieldClass`:
 *     Final class of option field classes without a selector field.
 */
template <>
struct VisitTraits<bt_field_class> final
{
    /* clang-format off */
    template <typename LibObjT>
    using FinalObjs = std::tuple<
        CommonBoolFieldClass<LibObjT>,
        CommonBitArrayFieldClass<LibObjT>,
        CommonUnsignedIntegerFieldClass<LibObjT>,
        CommonSignedIntegerFieldClass<LibObjT>,
        CommonSpecificEnumerationFieldClass<LibObjT, ConstUnsignedEnumerationFieldClassMapping>,
        CommonSpecificEnumerationFieldClass<LibObjT, ConstSignedEnumerationFieldClassMapping>,
        CommonSinglePrecisionRealFieldClass<LibObjT>,
        CommonDoublePrecisionRealFieldClass<LibObjT>,
        CommonStringFieldClass<LibObjT>,
        CommonStaticBlobFieldClass<LibObjT>,
        CommonDynamicBlobFieldClass<LibObjT>,
        CommonDynamicBlobWithLengthFieldClass<LibObjT>,
        CommonStructureFieldClass<LibObjT>,
        CommonStaticArrayFieldClass<LibObjT>,
        CommonDynamicArrayFieldClass<LibObjT>,
        CommonDynamicArrayWithLengthFieldClass<LibObjT>,
        CommonOptionFieldClass<LibObjT>,
        CommonOptionWithBoolSelectorFieldClass<LibObjT>,
        CommonOptionWithSpecificIntegerSelectorFieldClass<LibObjT, ConstUnsignedIntegerRangeSet>,
        CommonOptionWithSpecificIntegerSelectorFieldClass<LibObjT, ConstSignedIntegerRangeSet>,
        CommonVariantWithoutSelectorFieldClass<LibObjT>,
        CommonVariantWithSpecificIntegerSelectorFieldClass<
            LibObjT, ConstVariantWithUnsignedIntegerSelectorFieldClassOption>,
        CommonVariantWithSpecificIntegerSelectorFieldClass<
            LibObjT, ConstVariantWithSignedIntegerSelectorFieldClassOption>>;
    /* clang-format on */

    template <typename LibObjT, typename FuncT>
    static decltype(auto) dispatch(const CommonFieldClass<LibObjT> fc, const FuncT& func)
    {
        switch (fc.type()) {
        case FieldClassType::Bool:
            return func(fc.asBool());
        case FieldClassType::BitArray:
            return func(fc.asBitArray());
        case FieldClassType::UnsignedInteger:
            return func(fc.asUnsignedInteger());
        case FieldClassType::SignedInteger:
            return func(fc.asSignedInteger());
        case FieldClassType::UnsignedEnumeration:
            return func(fc.asUnsignedEnumeration());
        case FieldClassType::SignedEnumeration:
            return func(fc.asSignedEnumeration());
        case FieldClassType::SinglePrecisionReal:
            return func(fc.asSinglePrecisionReal());
        case FieldClassType::DoublePrecisionReal:
            return func(fc.asDoublePrecisionReal());
        case FieldClassType::String:
            return func(fc.asString());
        case FieldClassType::StaticBlob:
            return func(fc.asStaticBlob());
        case FieldClassType::DynamicBlobWithoutLengthField:
            return func(fc.asDynamicBlob());
        case FieldClassType::DynamicBlobWithLengthField:
            return func(fc.asDynamicBlobWithLength());
        case FieldClassType::Structure:
            return func(fc.asStructure());
        case FieldClassType::StaticArray:
            return func(fc.asStaticArray());
        case FieldClassType::DynamicArrayWithoutLengthField:
            return func(fc.asDynamicArray());
        case FieldClassType::DynamicArrayWithLengthField:
            return func(fc.asDynamicArrayWithLength());
        case FieldClassType::OptionWithoutSelectorField:
            return func(fc.asOption());
        case FieldClassType::OptionWithBoolSelectorField:
            return func(fc.asOptionWithBoolSelector());
        case FieldClassType::OptionWithUnsignedIntegerSelectorField:
            return func(fc.asOptionWithUnsignedIntegerSelector());
        case FieldClassType::OptionWithSignedIntegerSelectorField:
            return func(fc.asOptionWithSignedIntegerSelector());
        case FieldClassType::VariantWithoutSelectorField:
            return func(fc.asVariantWithoutSelector());
        case FieldClassType::VariantWithUnsignedIntegerSelectorField:
            return func(fc.asVariantWithUnsignedIntegerSelector());
        case FieldClassType::VariantWithSignedIntegerSelectorField:
            return func(fc.asVariantWithSignedIntegerSelector());

        /* Not the type of a field class instance */
        case FieldClassType::Integer:
        case FieldClassType::Enumeration:
        case FieldClassType::Real:
        case FieldClassType::Blob:
        case FieldClassType::DynamicBlob:
        case FieldClassType::Array:
        case FieldClassType::DynamicArray:
        case FieldClassType::Option:
        case FieldClassType::OptionWithSelectorField:
        case FieldClassType::OptionWithIntegerSelectorField:
        case FieldClassType::Variant:
        case FieldClassType::VariantWithSelectorField:
        case FieldClassType::VariantWithIntegerSelectorField:
            break;
        }

        bt_common_abort();
    }
};

} /* namespace internal */
} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_FIELD_CLASS_HPP */
