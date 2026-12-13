/*
 * Copyright (c) 2022-2024 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_VAL_REQ_HPP
#define BABELTRACE_CPP_COMMON_BT2C_VAL_REQ_HPP

/*
 * VALUE REQUIREMENT CLASSES
 * ━━━━━━━━━━━━━━━━━━━━━━━━━
 * The classes of this file are the foundation of any Babeltrace 2 value
 * requirement system.
 *
 * Currently, the component parameter validation and JSON value
 * requirement (see `json-val-req.hpp`) systems use it.
 *
 * A value requirement is a schema validator for a JSON-like object,
 * that is, a null, boolean, unsigned/signed integer, real, string,
 * array, or object/map value.
 *
 * All the class templates accept a `ValT` template parameter which is
 * the base type of the objects to validate, as well as `ValOpsT`, a
 * structure which defines specific value operations.
 *
 * All the value requirement constructors and shared() static methods
 * accept a parent logger `parentLogger` from which the value
 * requirement creates its own logger.
 *
 * NOTE: You must use those classes in libbabeltrace2 context because
 * ValReq::validate() appends causes to the error of the current thread
 * and throws `bt2c::Error` on error.
 *
 * `ValOpsT` operation requirements
 * ────────────────────────────────
 * The requirements of a `ValOpsT` structure are the following
 * static members:
 *
 *     static ValType valType(const ValT& val);
 *     static const char *typeDetStr(ValType type);
 *     static const char *typeStr(ValType type);
 *     static constexpr const char *objValPropName;
 *     static const TextLoc& valLoc(const ValT& val);
 *     static const MeowUInt& asUInt(const ValT& val);
 *     static const MeowStr& asStr(const ValT& val);
 *     static const MeowArray& asArray(const ValT& val);
 *     static const MeowObj& asObj(const ValT& val);
 *     template <typename ScalarValT> using ScalarValRawValT = ...;
 *     static unsigned long long scalarValRawVal(const MeowUInt& val);
 *     static long long scalarValRawVal(const MeowSInt& val);
 *     static double scalarValRawVal(const MeowReal& val);
 *     static const std::string& scalarValRawVal(const MeowStr& val);
 *     static std::size_t arrayValSize(const MeowArray& val);
 *     static const ValT& arrayValElem(const MeowArray& val, std::size_t index);
 *     static const ValT *objValVal(const MeowObj& val, const std::string& key);
 *     static MeowObjIterator objValBegin(const MeowObj& val);
 *     static MeowObjIterator objValEnd(const MeowObj& val);
 *     static const std::string& objValItKey(const MeowObjIterator& it);
 *     static const ValT& objValItVal(const MeowObjIterator& it);
 *
 * where:
 *
 * valType():
 *     Returns the type of `val` as a `bt2c::ValType` value.
 *
 * typeDetStr():
 *     Returns the determiner (lowercase) to use for the value
 *     type `type`.
 *
 *     For example, in “an object”, the determiner is “an”.
 *
 *     This is required to generate an error message.
 *
 * typeStr():
 *     Returns the name (lowercase) of the value type `type`.
 *
 *     This is required to generate an error message.
 *
 * `objValPropName`:
 *     Name (lowercase) of an object value object property.
 *
 * valLoc():
 *     Returns the location of the value `val`.
 *
 *     This is required to generate an error message.
 *
 * asUInt():
 *     Returns `val` as an unsigned integer value object.
 *
 * asStr():
 *     Returns `val` as a string value object.
 *
 * asArray():
 *     Returns `val` as an array value object.
 *
 * asObj():
 *     Returns `val` as an object value object.
 *
 * `ScalarValRawValT`:
 *     Raw value type of the scalar value object type `ScalarValT`.
 *
 * scalarValRawVal():
 *     Returns the raw value of the unsigned integer, signed integer,
 *     real, or string value object `val`.
 *
 * arrayValSize():
 *     Returns the size of the array value object `val`.
 *
 * arrayValElem():
 *     Returns the element of the array value object `val` at the
 *     index `index`.
 *
 * objValVal():
 *     Returns the value of the object value object `val` having the key
 *     `key`, or `nullptr` if there's none.
 *
 * objValBegin():
 *     Returns an iterator at the first element of the object value
 *     object `val`.
 *
 * objValEnd():
 *     Returns an iterator _after_ the last element of the object value
 *     object `val`.
 *
 * objValItKey():
 *     Returns the key of the object value object iterator `it`.
 *
 * objValItVal():
 *     Returns the value object of the object value object
 *     iterator `it`.
 *
 * Type aliases
 * ────────────
 * You'll want to create your own type aliases as such to have your
 * specific value requirement system:
 *
 *     using MeowReq = bt2c::ValReq<Meow, internal::MeowOps>;
 *     using MeowHasTypeReq = bt2c::ValHasTypeReq<Meow, internal::MeowOps>;
 *     using MeowAnyIntReq = bt2c::AnyIntValReq<Meow, internal::MeowOps>;
 *     using MeowUIntReq = bt2c::UIntValReq<Meow, internal::MeowOps>;
 *     using MeowSIntReq = bt2c::SIntValReq<Meow, internal::MeowOps>;
 *
 *     using MeowUIntInRangeReq =
 *         bt2c::IntValInRangeReq<Meow, internal::MeowOps,
 *                                MeowUInt, bt2c::ValType::UInt>;
 *
 *     using MeowSIntInRangeReq =
 *         bt2c::IntValInRangeReq<Meow, internal::MeowOps,
 *                                MeowSInt, bt2c::ValType::SInt>;
 *
 *     using MeowBoolInSetReq =
 *         bt2c::ScalarValInSetReq<Meow, internal::MeowOps,
 *                                 MeowBool, bt2c::ValType::Bool>;
 *
 *     using MeowUIntInSetReq =
 *         bt2c::ScalarValInSetReq<Meow, internal::MeowOps,
 *                                 MeowUInt, bt2c::ValType::UInt>;
 *
 *     using MeowSIntInSetReq =
 *         bt2c::ScalarValInSetReq<Meow, internal::MeowOps,
 *                                 MeowSInt, bt2c::ValType::SInt>;
 *
 *     using MeowStrInSetReq =
 *         bt2c::ScalarValInSetReq<Meow, internal::MeowOps,
 *                                 MeowStr, bt2c::ValType::Str>;
 *
 *     using MeowArrayReq = bt2c::ArrayValReq<Meow, internal::MeowOps>;
 *     using MeowObjPropReq = bt2c::ObjValPropReq<Meow, internal::MeowOps>;
 *     using MeowObjReq = bt2c::ObjValReq<Meow, internal::MeowOps>;
 *
 * Basic usage
 * ───────────
 * You can build a tree of value requirements using your specific value
 * requirement aliases:
 *
 *     MeowObjReq introReq {{
 *         {"system", {MeowStrInSetReq::shared({"linux", "windows"}, logger), true}},
 *         {"version", MeowObjReq::shared({{
 *             {"major", {MeowUIntInRangeReq::shared(2, std::nullopt, logger), true}},
 *             {"minor", {MeowHasTypeReq::shared(bt2c::ValType::UInt, logger), true}},
 *             {"patch", {MeowHasTypeReq::shared(bt2c::ValType::UInt, logger)}},
 *         }})},
 *         {"uuid", {MeowArrayReq::shared(bt2c::Uuid::size(),
 *                                        MeowUIntInRangeReq::shared(0, 255, logger),
 *                                        logger)}},
 *     }};
 *
 * Then, use it to validate a value of your own type:
 *
 *     void validateIntro(const Meow& meow)
 *     {
 *         introReq.validate(meow);
 *     }
 *
 * On validation error, the validate() method appends causes to the
 * error of the current thread, logs, and throws `bt2c::Error`.
 *
 * Extend
 * ──────
 * You may create a class which inherits any of your specific value
 * requirement classes. Implement
 *
 *     virtual void _validate(const ValT&) const;
 *
 * to add more validation, possibly calling the parent validate() to
 * benefit from its validation.
 *
 * Example:
 *
 *     class MeowUuidReq final : public MeowArrayReq
 *     {
 *     public:
 *         explicit MeowUuidReq(const bt2c::Logger& parentLogger) :
 *             MeowArrayReq {
 *                 bt2c::Uuid::size(),
 *                 MeowUIntInRangeReq::shared(0, 255, parentLogger),
 *                 parentLogger
 *             }
 *         {
 *         }
 *
 *         static SP shared(const bt2c::Logger& parentLogger)
 *         {
 *             return std::make_shared<MeowUuidReq>(parentLogger);
 *         }
 *
 *     private:
 *         void _validate(const Meow& meow) const override
 *         {
 *             try {
 *                 MeowArrayReq::_validate(meow);
 *             } catch (const bt2c::Error&) {
 *                 BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_RETHROW_SPEC(
 *                     this->_logger(), meow.loc(), "Invalid UUID.");
 *             }
 *         }
 *     };
 *
 *     class MeowVersionReq final : public MeowObjReq
 *     {
 *     public:
 *         explicit MeowVersionReq(const bt2c::Logger& parentLogger) :
 *             MeowObjReq {{
 *                 {"major", {MeowUIntInRangeReq::shared(2, std::nullopt, parentLogger), true}},
 *                 {"minor", {MeowHasTypeReq::shared(bt2c::ValType::UInt, parentLogger), true}},
 *                 {"patch", {MeowHasTypeReq::shared(bt2c::ValType::UInt, parentLogger)}},
 *             }}
 *         {
 *         }
 *
 *         static SP shared(const bt2c::Logger& parentLogger)
 *         {
 *             return std::make_shared<MeowVersionReq>(parentLogger);
 *         }
 *
 *     private:
 *         void _validate(const Meow& meow) const override
 *         {
 *             try {
 *                 MeowObjReq::_validate(meow);
 *             } catch (const bt2c::Error&) {
 *                 BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_RETHROW_SPEC(
 *                     this->_logger(), meow.loc(), "Invalid version.");
 *             }
 *         }
 *     };
 *
 * Then you may rewrite the example above as such:
 *
 *     MeowObjReq introReq {{
 *         {"system", {MeowStrInSetReq::shared({"linux", "windows"}, logger), true}},
 *         {"version", MeowVersionReq::shared(logger)},
 *         {"uuid", MeowUuidReq::shared(logger)},
 *     }};
 */

#include <limits>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>

#include "logging.hpp"

#include "exc.hpp"
#include "text-loc.hpp"

namespace bt2c {

/*
 * Value requirement abstract base class template.
 *
 * validate() calls _validate().
 */
template <typename ValT, typename ValOpsT>
class ValReq
{
public:
    /* Shared pointer to constant value requirement */
    using SP = std::shared_ptr<const ValReq>;

protected:
    /*
     * Builds a value requirement, creating its own logger from the
     * parent logger `parentLogger`.
     */
    explicit ValReq(const Logger& parentLogger) noexcept
        : _mLogger {parentLogger, "VAL-REQ"}
    {
    }

public:
    /* Deleted copy/move operations to simplify */
    ValReq(const ValReq&) = delete;
    ValReq(ValReq&&) = delete;
    ValReq& operator=(const ValReq&) = delete;
    ValReq& operator=(ValReq&&) = delete;

    virtual ~ValReq() = default;

    /*
     * Validates that `val` satisfies this value requirement.
     *
     * Appends causes to the error of the current thread, logs, and
     * throws `bt2c::Error` on validation error.
     */
    void validate(const ValT& val) const
    {
        this->_validate(val);
    }

protected:
    /*
     * Returns the text location of `val`.
     */
    static const TextLoc& _loc(const ValT& val) noexcept
    {
        return ValOpsT::valLoc(val);
    }

    /*
     * Logger of this value requirement.
     */
    const Logger& _logger() const noexcept
    {
        return _mLogger;
    }

private:
    /*
     * Validation method to implement to validate that `val` satisfies
     * this value requirement.
     *
     * Must append causes to the error of the current thread, log, and
     * throw `bt2c::Error` on validation error.
     */
    virtual void _validate(const ValT& val __attribute__((unused))) const
    {
    }

protected:
    Logger _mLogger;
};

/*
 * Value type.
 */
enum class ValType
{
    /* Null */
    Null,

    /* Boolean */
    Bool,

    /* Signed integer */
    SInt,

    /* Unsigned integer */
    UInt,

    /* Real number */
    Real,

    /* String */
    Str,

    /* Array */
    Array,

    /* Object/map */
    Obj,
};

/*
 * “Value has type” requirement.
 *
 * validate() validates that a value has a given type.
 */
template <typename ValT, typename ValOpsT>
class ValHasTypeReq : public ValReq<ValT, ValOpsT>
{
public:
    /*
     * Builds a “value has type” requirement: validate() validates that
     * the type of the value is `type`.
     */
    explicit ValHasTypeReq(const ValType type, const Logger& parentLogger) noexcept
        : ValReq<ValT, ValOpsT> {parentLogger},
          _mType {type}
    {
    }

    /*
     * Creates and returns a shared pointer to “value has type”
     * requirement, forwarding the parameters to the constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(const ValType type, const Logger& parentLogger)
    {
        return std::make_shared<ValHasTypeReq>(type, parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        if (ValOpsT::valType(val) != _mType) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(val), "Expecting {} {}.",
                ValOpsT::typeDetStr(_mType), ValOpsT::typeStr(_mType));
        }
    }

private:
    /* Required value type */
    ValType _mType;
};

/*
 * Any integer value requirement.
 *
 * validate() validates that a value is an integer value (unsigned
 * or signed).
 */
template <typename ValT, typename ValOpsT>
class AnyIntValReq : public ValReq<ValT, ValOpsT>
{
public:
    /*
     * Builds an any integer value requirement.
     */
    explicit AnyIntValReq(const Logger& parentLogger) noexcept
        : ValReq<ValT, ValOpsT> {parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to any integer value
     * requirement, forwarding the parameters to the constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(const Logger& parentLogger)
    {
        return std::make_shared<AnyIntValReq>(parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        if (!val.isUInt() && !val.isSInt()) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(this->_logger(), Error, this->_loc(val),
                                                            "Expecting an integer.");
        }
    }
};

/*
 * Unsigned integer value requirement.
 *
 * validate() validates that a value is an unsigned integer value.
 */
template <typename ValT, typename ValOpsT>
class UIntValReq : public ValHasTypeReq<ValT, ValOpsT>
{
public:
    /*
     * Builds an unsigned integer value requirement.
     */
    explicit UIntValReq(const Logger& parentLogger) noexcept
        : ValHasTypeReq<ValT, ValOpsT> {ValType::UInt, parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to unsigned integer value
     * requirement, forwarding the parameters to the constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(const Logger& parentLogger)
    {
        return std::make_shared<UIntValReq>(parentLogger);
    }
};

/*
 * Signed integer range value requirement.
 *
 * validate() validates that a value is an integer value (unsigned or
 * signed) and that its raw value is between -9,223,372,036,854,775,808
 * and 9,223,372,036,854,775,807.
 */
template <typename ValT, typename ValOpsT>
class SIntValReq : public AnyIntValReq<ValT, ValOpsT>
{
public:
    /*
     * Builds a signed integer range value requirement.
     */
    explicit SIntValReq(const Logger& parentLogger) noexcept
        : AnyIntValReq<ValT, ValOpsT> {parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to signed integer range
     * value requirement, forwarding the parameters to the constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(const Logger& parentLogger)
    {
        return std::make_shared<SIntValReq>(parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        /* Validate that it's an integer value */
        AnyIntValReq<ValT, ValOpsT>::_validate(val);

        if (ValOpsT::valType(val) == ValType::SInt) {
            /* Always correct */
            return;
        }

        /* Validate the raw value */
        static constexpr auto llMaxAsUll =
            static_cast<unsigned long long>(std::numeric_limits<long long>::max());

        if (const auto rawVal = ValOpsT::scalarValRawVal(ValOpsT::asUInt(val));
            rawVal > llMaxAsUll) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(val),
                "Expecting a signed integer: {} is greater than {}.", rawVal, llMaxAsUll);
        }
    }
};

/*
 * “Integer value in range” requirement template.
 *
 * validate() validates that, given a value V of type `IntValT`:
 *
 * • V has the type enumerator `TypeV`.
 * • The raw value of V is within a given range.
 */
template <typename ValT, typename ValOpsT, typename IntValT, ValType TypeV>
class IntValInRangeReq : public ValHasTypeReq<ValT, ValOpsT>
{
private:
    /* Raw value type */
    using _RawVal = typename ValOpsT::template ScalarValRawValT<IntValT>;

public:
    /*
     * Builds an “integer value in range” requirement.
     *
     * validate() validates that, given an integer value V:
     *
     * • If `minVal` is set, then the raw value of V is greater than or
     *   equal to `*minVal`.
     *
     * • If `maxVal` is set, then the raw value of V is less than or
     *   equal to `*maxVal`.
     *
     * If both `minVal` and `maxVal` are set, then `*minVal` must be
     * less than or equal to `*maxVal`.
     */
    explicit IntValInRangeReq(const std::optional<_RawVal>& minVal,
                              const std::optional<_RawVal>& maxVal,
                              const Logger& parentLogger) noexcept
        : ValHasTypeReq<ValT, ValOpsT> {TypeV, parentLogger},
          _mMinVal {minVal ? *minVal : std::numeric_limits<_RawVal>::min()},
          _mMaxVal {maxVal ? *maxVal : std::numeric_limits<_RawVal>::max()}
    {
    }

    /*
     * Builds an “integer value in range” requirement: validate()
     * validates that the raw value of the integer value is
     * exactly `exactVal`.
     */
    explicit IntValInRangeReq(const _RawVal exactVal, const Logger& parentLogger) noexcept
        : IntValInRangeReq {exactVal, exactVal, parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to “integer value
     * in range” requirement, forwarding the parameters to the
     * corresponding constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(const std::optional<_RawVal>& minVal,
                                                     const std::optional<_RawVal>& maxVal,
                                                     const Logger& parentLogger)
    {
        return std::make_shared<IntValInRangeReq>(minVal, maxVal, parentLogger);
    }

    /*
     * Creates and returns a shared pointer to “integer value
     * in range” requirement, forwarding the parameters to the
     * corresponding constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(const _RawVal exactVal,
                                                     const Logger& parentLogger)
    {
        return std::make_shared<IntValInRangeReq>(exactVal, parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        ValHasTypeReq<ValT, ValOpsT>::_validate(val);

        auto& intVal = static_cast<const IntValT&>(val);
        const auto rawVal = ValOpsT::scalarValRawVal(intVal);

        if (rawVal < _mMinVal) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(intVal),
                "Integer {} is too small: expecting at least {}.", rawVal, _mMinVal);
        }

        if (rawVal > _mMaxVal) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(intVal),
                "Integer {} is too large: expecting at most {}.", rawVal, _mMaxVal);
        }
    }

private:
    /* Minimum raw value */
    _RawVal _mMinVal;

    /* Maximum raw value */
    _RawVal _mMaxVal;
};

namespace internal {

template <typename RawValT>
std::string rawValStr(const RawValT& rawVal)
{
    return fmt::to_string(rawVal);
}

template <>
inline std::string rawValStr<std::string>(const std::string& val)
{
    return fmt::format("`{}`", val);
}

template <>
inline std::string rawValStr<bool>(const bool& val)
{
    return val ? "true" : "false";
}

} /* namespace internal */

/*
 * “Scalar value in set” requirement template.
 *
 * validate() validates that, given a value V of type `ScalarValT`:
 *
 * • V has the type enumerator `TypeV`.
 * • The raw value of V is an element of a given set.
 */
template <typename ValT, typename ValOpsT, typename ScalarValT, ValType TypeV>
class ScalarValInSetReq : public ValHasTypeReq<ValT, ValOpsT>
{
private:
    /* Raw value type */
    using _RawVal = typename ValOpsT::template ScalarValRawValT<ScalarValT>;

public:
    /*
     * Using `std::set` instead of `std::unordered_set` because
     * _setStr() needs the elements in order.
     */

    /* Raw value set type */
    using Set = std::set<_RawVal>;

    /*
     * Builds a “scalar value in set” requirement: validate() validates
     * that the raw value of the scalar value is an element of `set`.
     */
    explicit ScalarValInSetReq(Set set, const Logger& parentLogger)
        : ValHasTypeReq<ValT, ValOpsT> {TypeV, parentLogger},
          _mSet {std::move(set)}
    {
    }

    /*
     * Builds a “scalar value in set” requirement: validate() validates
     * that the raw value of the scalar value is exactly `rawVal`.
     *
     * This is effectively equivalent to using a set of one
     * element (`rawVal`).
     */
    explicit ScalarValInSetReq(_RawVal rawVal, const Logger& parentLogger)
        : ScalarValInSetReq {Set {std::move(rawVal)}, parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to “scalar value
     * in set” requirement, forwarding the parameters to the
     * corresponding constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(Set set, const Logger& parentLogger)
    {
        return std::make_shared<ScalarValInSetReq>(std::move(set), parentLogger);
    }

    /*
     * Creates and returns a shared pointer to “scalar value
     * in set” requirement, forwarding the parameters to the
     * corresponding constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(_RawVal rawVal, const Logger& parentLogger)
    {
        return std::make_shared<ScalarValInSetReq>(std::move(rawVal), parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        ValHasTypeReq<ValT, ValOpsT>::_validate(val);

        auto& scalarVal = static_cast<const ScalarValT&>(val);

        if (const auto& rawVal = ValOpsT::scalarValRawVal(scalarVal);
            _mSet.find(rawVal) == _mSet.end()) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(val), "Unexpected value {}: expecting {}.",
                internal::rawValStr(rawVal), this->_setStr());
        }
    }

private:
    /*
     * Serializes the raw values of `_mSet` and returns the resulting
     * string.
     */
    std::string _setStr() const
    {
        if (_mSet.size() == 1) {
            /* Special case: direct value */
            return internal::rawValStr(*_mSet.begin());
        } else if (_mSet.size() == 2) {
            /* Special case: "or" word without any comma */
            return fmt::format("{} or {}", internal::rawValStr(*_mSet.begin()),
                               internal::rawValStr(*std::next(_mSet.begin())));
        }

        /* Enumeration with at least one comma */
        std::ostringstream ss;

        {
            const auto lastIt = std::prev(_mSet.end());

            for (auto it = _mSet.begin(); it != lastIt; ++it) {
                ss << internal::rawValStr(*it) << ", ";
            }

            ss << "or " << internal::rawValStr(*lastIt);
        }

        return ss.str();
    }

    /* Set of expected raw values */
    Set _mSet;
};

/*
 * Array value requirement.
 *
 * validate() validates that, given a value V:
 *
 * • V is an array value.
 * • The length of V is within a given range.
 * • _All_ the elements of V satisfy a given value requirement.
 */
template <typename ValT, typename ValOpsT>
class ArrayValReq : public ValHasTypeReq<ValT, ValOpsT>
{
public:
    using SP = typename ValReq<ValT, ValOpsT>::SP;

    /*
     * Builds an array value requirement.
     *
     * validate() validates that, for a given array value V:
     *
     * • If `minSize` is set, then the length of V is greater than or
     *   equal to `*minSize`.
     *
     * • If `maxSize` is set, then the length of V is less than or equal
     *   to `*maxSize`.
     *
     * • If `elemValReq` is set, then _all_ the elements of V
     *   satisfy `*elemValReq`.
     *
     * If both `minSize` and `maxSize` are set, then `*minSize` must be
     * less than or equal to `*maxSize`.
     */
    explicit ArrayValReq(const std::optional<std::size_t>& minSize,
                         const std::optional<std::size_t>& maxSize, SP elemValReq,
                         const Logger& parentLogger)
        : ValHasTypeReq<ValT, ValOpsT> {ValType::Array, parentLogger},
          _mMinSize {minSize ? *minSize : std::numeric_limits<std::size_t>::min()},
          _mMaxSize {maxSize ? *maxSize : std::numeric_limits<std::size_t>::max()},
          _mElemValReq {std::move(elemValReq)}
    {
    }

    /*
     * Builds an array value requirement.
     *
     * validate() validates that, for a given array value V:
     *
     * • If `minSize` is set, then the length of V is greater than or
     *   equal to `*minSize`.
     *
     * • If `maxSize` is set, then the length of V is less than or equal
     *   to `*maxSize`.
     *
     * If both `minSize` and `maxSize` are set, then `*minSize` must be
     * less than or equal to `*maxSize`.
     */
    explicit ArrayValReq(const std::optional<std::size_t>& minSize,
                         const std::optional<std::size_t>& maxSize, const Logger& parentLogger)
        : ArrayValReq {minSize, maxSize, nullptr, parentLogger}
    {
    }

    /*
     * Builds an array value requirement.
     *
     * validate() validates that, for a given array value V:
     *
     * • The length of V is exactly `exactSize`.
     *
     * • If `elemValReq` is set, then _all_ the elements of V
     *   satisfy `*elemValReq`.
     */
    explicit ArrayValReq(const std::size_t exactSize, SP elemValReq, const Logger& parentLogger)
        : ArrayValReq {exactSize, exactSize, std::move(elemValReq), parentLogger}
    {
    }

    /*
     * Builds an array value requirement: validate() validates that the
     * length of the array value is exactly `exactSize`.
     */
    explicit ArrayValReq(const std::size_t exactSize, const Logger& parentLogger)
        : ArrayValReq {exactSize, exactSize, nullptr, parentLogger}
    {
    }

    /*
     * Builds an array value requirement: validate() validates that, if
     * `elemValReq` is set, then _all_ the elements of the array value
     * satisfy `*elemValReq`.
     */
    explicit ArrayValReq(SP elemValReq, const Logger& parentLogger)
        : ArrayValReq {std::nullopt, std::nullopt, std::move(elemValReq), parentLogger}
    {
    }

    /*
     * Builds an array value requirement: validate() validates that the
     * value is an array value.
     */
    explicit ArrayValReq(const Logger& parentLogger)
        : ArrayValReq {std::nullopt, std::nullopt, parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to array value requirement,
     * forwarding the parameters to the corresponding constructor.
     */
    static SP shared(const std::optional<std::size_t>& minSize,
                     const std::optional<std::size_t>& maxSize, SP elemValReq,
                     const Logger& parentLogger)
    {
        return std::make_shared<ArrayValReq>(minSize, maxSize, std::move(elemValReq), parentLogger);
    }

    /*
     * Creates and returns a shared pointer to array value requirement,
     * forwarding the parameters to the corresponding constructor.
     */
    static SP shared(const std::optional<std::size_t>& minSize,
                     const std::optional<std::size_t>& maxSize, const Logger& parentLogger)
    {
        return std::make_shared<ArrayValReq>(minSize, maxSize, parentLogger);
    }

    /*
     * Creates and returns a shared pointer to array value requirement,
     * forwarding the parameters to the corresponding constructor.
     */
    static SP shared(const std::size_t exactSize, SP elemValReq, const Logger& parentLogger)
    {
        return std::make_shared<ArrayValReq>(exactSize, std::move(elemValReq), parentLogger);
    }

    /*
     * Creates and returns a shared pointer to array value requirement,
     * forwarding the parameters to the corresponding constructor.
     */
    static SP shared(const std::size_t exactSize, const Logger& parentLogger)
    {
        return std::make_shared<ArrayValReq>(exactSize, parentLogger);
    }

    /*
     * Creates and returns a shared pointer to array value requirement,
     * forwarding the parameters to the corresponding constructor.
     */
    static SP shared(SP elemValReq, const Logger& parentLogger)
    {
        return std::make_shared<ArrayValReq>(std::move(elemValReq), parentLogger);
    }

    /*
     * Creates and returns a shared pointer to array value requirement,
     * forwarding the parameters to the corresponding constructor.
     */
    static SP shared(const Logger& parentLogger)
    {
        return std::make_shared<ArrayValReq>(parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        ValHasTypeReq<ValT, ValOpsT>::_validate(val);

        auto& arrayVal = ValOpsT::asArray(val);
        const auto size = ValOpsT::arrayValSize(arrayVal);

        if (size < _mMinSize) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(val),
                "Size of array ({}) is too small: expecting at least {} elements.", size,
                _mMinSize);
        }

        if (size > _mMaxSize) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                this->_logger(), Error, this->_loc(val),
                "Size of array ({}) is too large: expecting at most {} elements.", size, _mMaxSize);
        }

        if (_mElemValReq) {
            for (std::size_t i = 0; i < size; ++i) {
                auto& elemVal = ValOpsT::arrayValElem(arrayVal, i);

                try {
                    _mElemValReq->validate(elemVal);
                } catch (const Error&) {
                    BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_RETHROW_SPEC(
                        this->_logger(), this->_loc(elemVal), "Invalid array element #{}.", i + 1);
                }
            }
        }
    }

private:
    std::size_t _mMinSize;
    std::size_t _mMaxSize;
    SP _mElemValReq;
};

/*
 * Object/map value property requirement.
 *
 * An instance of this class isn't a value requirement itself: an
 * `ObjValReq` instance contains zero or more `ObjValPropReq` instances
 * which hold:
 *
 * • The value requirement of the property.
 * • Whether or not the property is required.
 */
template <typename ValT, typename ValOpsT>
class ObjValPropReq final
{
public:
    /*
     * Builds an object/map value property requirement, required if
     * `isRequired` is true: if `valReq` is set, then validate()
     * validates that a value satisfies `*valReq`.
     *
     * Not `explicit` to make the construction of `ObjValReq` lighter.
     */
    ObjValPropReq(typename ValReq<ValT, ValOpsT>::SP valReq = nullptr,
                  const bool isRequired = false)
        : _mIsRequired {isRequired},
          _mValReq {std::move(valReq)}
    {
    }

    /*
     * Whether or not the property is required.
     */
    bool isRequired() const noexcept
    {
        return _mIsRequired;
    }

    /*
     * Validates that `val` satisfies the value requirement of this
     * property, if any.
     */
    void validate(const ValT& val) const
    {
        if (_mValReq) {
            _mValReq->validate(val);
        }
    }

private:
    /* Whether or not this property is required */
    bool _mIsRequired = false;

    /* Requirement of the value */
    typename ValReq<ValT, ValOpsT>::SP _mValReq;
};

/*
 * Object/map value requirement.
 *
 * validate() validates that, given a value V:
 *
 * • V is an object/map value.
 *
 * • The properties of V satisfy a given set of object value
 *   property requirements.
 */
template <typename ValT, typename ValOpsT>
class ObjValReq : public ValHasTypeReq<ValT, ValOpsT>
{
public:
    /* Map of property name to property requirement */
    using PropReqs = std::unordered_map<std::string, ObjValPropReq<ValT, ValOpsT>>;

    /* Single entry (pair) within `PropReqs` */
    using PropReqsEntry = typename PropReqs::value_type;

public:
    /*
     * Builds an object value requirement.
     *
     * validate() validates that, for a given object/map value V:
     *
     * • If `allowUnknownProps` is false, then V has no value of which
     *   the key isn't an element of the keys of `propReqs`.
     *
     * • For each property requirement PR having the key K in
     *   `propReqs`: if isRequired() returns true for PR, then a value
     *   having the key K exists in V.
     *
     * • For each value VV having the key K in V: VV satisfies the value
     *   requirement, if any, of `propReqs[K]`.
     */
    explicit ObjValReq(PropReqs propReqs, const bool allowUnknownProps, const Logger& parentLogger)
        : ValHasTypeReq<ValT, ValOpsT> {ValType::Obj, parentLogger},
          _mPropReqs {std::move(propReqs)},
          _mAllowUnknownProps {allowUnknownProps}
    {
    }

    /*
     * Builds an object value requirement.
     *
     * validate() validates that, for a given object/map value V:
     *
     * • V has no value of which the key isn't an element of the keys
     *   of `propReqs`.
     *
     * • For each property requirement PR having the key K in
     *   `propReqs`: if isRequired() returns true for PR, then a value
     *   having the key K exists in V.
     *
     * • For each value VV having the key K in V: VV satisfies the value
     *   requirement, if any, of `propReqs[K]`.
     */
    explicit ObjValReq(PropReqs propReqs, const Logger& parentLogger)
        : ObjValReq {std::move(propReqs), false, parentLogger}
    {
    }

    /*
     * Creates and returns a shared pointer to object/map
     * value requirement, forwarding the parameters to the
     * corresponding constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP
    shared(PropReqs propReqs, const bool allowUnknownProps, const Logger& parentLogger)
    {
        return std::make_shared<ObjValReq>(std::move(propReqs), allowUnknownProps, parentLogger);
    }

    /*
     * Creates and returns a shared pointer to object/map
     * value requirement, forwarding the parameters to the
     * corresponding constructor.
     */
    static typename ValReq<ValT, ValOpsT>::SP shared(PropReqs propReqs, const Logger& parentLogger)
    {
        return std::make_shared<ObjValReq>(std::move(propReqs), parentLogger);
    }

protected:
    void _validate(const ValT& val) const override
    {
        ValHasTypeReq<ValT, ValOpsT>::_validate(val);

        auto& objVal = ValOpsT::asObj(val);
        const auto objValTypeStr = ValOpsT::typeStr(ValType::Obj);

        for (auto& [key, propReq] : _mPropReqs) {
            if (propReq.isRequired() && !ValOpsT::objValVal(objVal, key)) {
                BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                    this->_logger(), Error, this->_loc(objVal), "Missing mandatory {} {} `{}`.",
                    objValTypeStr, ValOpsT::objValPropName, key);
            }
        }

        for (auto it = ValOpsT::objValBegin(objVal); it != ValOpsT::objValEnd(objVal); ++it) {
            auto& key = ValOpsT::objValItKey(it);
            auto& propVal = ValOpsT::objValItVal(it);
            const auto keyPropReqPairIt = _mPropReqs.find(key);

            if (keyPropReqPairIt == _mPropReqs.end()) {
                /* No property requirement found */
                if (_mAllowUnknownProps) {
                    continue;
                } else {
                    BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(
                        this->_logger(), Error, this->_loc(propVal), "Unknown {} {} `{}`.",
                        objValTypeStr, ValOpsT::objValPropName, key);
                }
            }

            try {
                keyPropReqPairIt->second.validate(propVal);
            } catch (const Error&) {
                BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_RETHROW_SPEC(
                    this->_logger(), this->_loc(propVal), "Invalid {} {} `{}`.", objValTypeStr,
                    ValOpsT::objValPropName, key);
            }
        }
    }

private:
    PropReqs _mPropReqs;
    bool _mAllowUnknownProps;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_VAL_REQ_HPP */
