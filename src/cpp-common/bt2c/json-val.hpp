/*
 * Copyright (c) 2022-2024 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_JSON_VAL_HPP
#define BABELTRACE_CPP_COMMON_BT2C_JSON_VAL_HPP

/*
 * JSON VALUE OBJECT SYSTEM
 * ━━━━━━━━━━━━━━━━━━━━━━━━
 * This file offers the `bt2c::JsonVal` abstract base class and its
 * concrete subclasses to represent JSON [1] values, as well as the
 * createJsonVal() functions to create them.
 *
 * Those objects contain raw values, but also original text locations
 * (`bt2c::TextLoc`) to help with error reporting accuracy.
 *
 * See `parse-json-as-val.hpp` to parse some JSON text as a JSON
 * value object.
 *
 * [1]: https://www.json.org/
 */

#include <cstdlib>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/assert.h"

#include "text-loc.hpp"

namespace bt2c {

/*
 * JSON value type.
 */
enum class JsonValType
{
    /* Null value (`JsonNullVal`) */
    Null,

    /* Boolean value (`JsonBoolVal`) */
    Bool,

    /* Signed integer value (`JsonSIntVal`) */
    SInt,

    /* Unsigned integer value (`JsonUIntVal`) */
    UInt,

    /* Real value (`JsonRealVal`) */
    Real,

    /* String value (`JsonStrVal`) */
    Str,

    /* Array value (`JsonArrayVal`) */
    Array,

    /* Object value (`JsonObjVal`) */
    Obj,
};

class JsonNullVal;

template <typename, JsonValType>
class JsonScalarVal;

/*
 * JSON boolean value.
 *
 * `JsonScalarVal` with `bool` and `JsonValType::Bool`.
 */
using JsonBoolVal = JsonScalarVal<bool, JsonValType::Bool>;

/*
 * JSON signed integer value.
 *
 * `JsonScalarVal` with `long long` and `JsonValType::SInt`.
 */
using JsonSIntVal = JsonScalarVal<long long, JsonValType::SInt>;

/*
 * JSON unsigned integer value.
 *
 * `JsonScalarVal` with `unsigned long long` and `JsonValType::UInt`.
 */
using JsonUIntVal = JsonScalarVal<unsigned long long, JsonValType::UInt>;

/*
 * JSON real value.
 *
 * `JsonScalarVal` with `double` and `JsonValType::Real`.
 */
using JsonRealVal = JsonScalarVal<double, JsonValType::Real>;

/*
 * JSON string value.
 *
 * `JsonScalarVal` with `std::string` and `JsonValType::Str`.
 */
using JsonStrVal = JsonScalarVal<std::string, JsonValType::Str>;

class JsonArrayVal;
class JsonObjVal;

/*
 * Visitor of JSON value.
 *
 * Inherit this class and override the virtual visit() methods.
 *
 * Then, visit a JSON value as such:
 *
 *     MyVisitor visitor;
 *
 *     myJsonVal.accept(visitor);
 */
class JsonValVisitor
{
protected:
    explicit JsonValVisitor() = default;

public:
    virtual ~JsonValVisitor() = default;

    /*
     * Visits a JSON null value.
     */
    virtual void visit(const JsonNullVal&)
    {
    }

    /*
     * Visits a JSON boolean value.
     */
    virtual void visit(const JsonBoolVal&)
    {
    }

    /*
     * Visits a JSON signed integer value.
     */
    virtual void visit(const JsonSIntVal&)
    {
    }

    /*
     * Visits a JSON unsigned integer value.
     */
    virtual void visit(const JsonUIntVal&)
    {
    }

    /*
     * Visits a JSON real value.
     */
    virtual void visit(const JsonRealVal&)
    {
    }

    /*
     * Visits a JSON string value.
     */
    virtual void visit(const JsonStrVal&)
    {
    }

    /*
     * Visits a JSON array value.
     */
    virtual void visit(const JsonArrayVal&)
    {
    }

    /*
     * Visits a JSON object value.
     */
    virtual void visit(const JsonObjVal&)
    {
    }
};

/*
 * JSON value abstract base class.
 *
 * Check the specific type with type() or with the various
 * is*() methods.
 *
 * Cast to a concrete JSON value object with the various as*() methods.
 *
 * Check the original text location of a JSON value object with loc().
 *
 * Accept a visitor with accept().
 *
 * NOTE: The copy/move constructors/operators are deleted to simplify
 * the interface.
 */
class JsonVal
{
public:
    /* Useful JSON type alias */
    using Type = JsonValType;

    /* Unique pointer to constant JSON value */
    using UP = std::unique_ptr<const JsonVal>;

protected:
    /*
     * Builds a JSON value of type `type` located at `loc`.
     */
    explicit JsonVal(Type type, TextLoc&& loc) noexcept;

public:
    /* Deleted copy/move constructors/operators to simplify */
    JsonVal(const JsonVal&) = delete;
    JsonVal(JsonVal&&) = delete;
    JsonVal& operator=(const JsonVal&) = delete;
    JsonVal& operator=(JsonVal&&) = delete;

    virtual ~JsonVal() = default;

    /*
     * Specific type.
     */
    Type type() const noexcept
    {
        return _mType;
    }

    /*
     * Original text location.
     */
    const TextLoc& loc() const noexcept
    {
        return _mLoc;
    }

    /*
     * Whether or not this JSON value is a null value.
     */
    bool isNull() const noexcept
    {
        return _mType == Type::Null;
    }

    /*
     * Whether or not this JSON value is a boolean value.
     */
    bool isBool() const noexcept
    {
        return _mType == Type::Bool;
    }

    /*
     * Whether or not this JSON value is a signed integer value.
     */
    bool isSInt() const noexcept
    {
        return _mType == Type::SInt;
    }

    /*
     * Whether or not this JSON value is an unsigned integer value.
     */
    bool isUInt() const noexcept
    {
        return _mType == Type::UInt;
    }

    /*
     * Whether or not this JSON value is a real number.
     */
    bool isReal() const noexcept
    {
        return _mType == Type::Real;
    }

    /*
     * Whether or not this JSON value is a string value.
     */
    bool isStr() const noexcept
    {
        return _mType == Type::Str;
    }

    /*
     * Whether or not this JSON value is an array value.
     */
    bool isArray() const noexcept
    {
        return _mType == Type::Array;
    }

    /*
     * Whether or not this JSON value is an object value.
     */
    bool isObj() const noexcept
    {
        return _mType == Type::Obj;
    }

    /*
     * This JSON value as a null value.
     *
     * This JSON value must be a null value (isNull() returns true).
     */
    const JsonNullVal& asNull() const noexcept;

    /*
     * This JSON value as a boolean value.
     *
     * This JSON value must be a boolean value (isBool() returns true).
     */
    const JsonBoolVal& asBool() const noexcept;

    /*
     * This JSON value as a signed integer value.
     *
     * This JSON value must be a signed integer value (isSInt()
     * returns true).
     */
    const JsonSIntVal& asSInt() const noexcept;

    /*
     * This JSON value as an unsigned integer value.
     *
     * This JSON value must be an unsigned integer value (isUInt()
     * returns true).
     */
    const JsonUIntVal& asUInt() const noexcept;

    /*
     * This JSON value as a real value.
     *
     * This JSON value must be a real value (isReal() returns true).
     */
    const JsonRealVal& asReal() const noexcept;

    /*
     * This JSON value as a string value.
     *
     * This JSON value must be a string value (isStr() returns true).
     */
    const JsonStrVal& asStr() const noexcept;

    /*
     * This JSON value as an array value.
     *
     * This JSON value must be an array value (isArray() returns true).
     */
    const JsonArrayVal& asArray() const noexcept;

    /*
     * This JSON value as an object value.
     *
     * This JSON value must be an object value (isObj() returns true).
     */
    const JsonObjVal& asObj() const noexcept;

    /*
     * Accepts `visitor` to visit this JSON value.
     *
     * This method calls the corresponding visit() virtual method of
     * `visitor` depending on the type of this JSON value.
     */
    void accept(JsonValVisitor& visitor) const;

private:
    virtual void _accept(JsonValVisitor& visitor) const = 0;

    /* JSON value type */
    Type _mType;

    /* Location of this value within some original JSON text */
    TextLoc _mLoc;
};

/*
 * JSON null value.
 *
 * Type: `JsonValType::Null`.
 */
class JsonNullVal : public JsonVal
{
public:
    /* Unique pointer to constant JSON null value */
    using UP = std::unique_ptr<const JsonNullVal>;

    /*
     * Builds a JSON null value located at `loc`.
     */
    explicit JsonNullVal(TextLoc loc) noexcept;

private:
    void _accept(JsonValVisitor& visitor) const override;
};

/*
 * JSON scalar value template.
 *
 * Such a JSON value holds a raw value of type `ValT`. Its type() method
 * returns `TypeV`.
 *
 * Get the raw value of a JSON scalar value with val() or operator*().
 */
template <typename ValT, JsonValType TypeV>
class JsonScalarVal : public JsonVal
{
public:
    /* Raw value type */
    using Val = ValT;

    /* Unique pointer to constant JSON scalar value */
    using UP = std::unique_ptr<const JsonScalarVal<ValT, TypeV>>;

    /*
     * Builds a JSON scalar value, located at `loc`, with the raw
     * value `val`.
     */
    explicit JsonScalarVal(ValT val, TextLoc loc) noexcept
        : JsonVal {TypeV, std::move(loc)},
          _mVal {std::move(val)}
    {
    }

    /*
     * Raw value.
     *
     * See also operator*().
     */
    const ValT& val() const noexcept
    {
        return _mVal;
    }

    /*
     * Raw value.
     *
     * See also val().
     */
    const ValT& operator*() const noexcept
    {
        return _mVal;
    }

private:
    void _accept(JsonValVisitor& visitor) const override
    {
        visitor.visit(*this);
    }

private:
    /* Raw value */
    ValT _mVal;
};

/*
 * JSON compound value template.
 *
 * Such a JSON value holds a container of JSON values of type
 * `ContainerT`. Its type() method returns `TypeV`.
 *
 * Iterate a JSON compound value with begin() and end().
 *
 * Get the number of elements contained in a JSON compound value with
 * size() and check for emptiness with isEmpty().
 */
template <typename ContainerT, JsonValType TypeV>
class JsonCompoundVal : public JsonVal
{
public:
    /* Container type */
    using Container = ContainerT;

protected:
    /*
     * Builds a JSON compound value, located at `loc`, containing the
     * JSON values `vals`.
     */
    explicit JsonCompoundVal(ContainerT&& vals, TextLoc&& loc)
        : JsonVal {TypeV, std::move(loc)},
          _mVals {std::move(vals)}
    {
    }

public:
    /*
     * Constant container iterator at the first value.
     */
    typename ContainerT::const_iterator begin() const noexcept
    {
        return _mVals.begin();
    }

    /*
     * Constant container iterator after the last value.
     */
    typename ContainerT::const_iterator end() const noexcept
    {
        return _mVals.end();
    }

    /*
     * Number of contained JSON values.
     */
    std::size_t size() const noexcept
    {
        return _mVals.size();
    }

    /*
     * Whether or not this JSON compound value is empty.
     */
    bool isEmpty() const noexcept
    {
        return _mVals.empty();
    }

protected:
    /* %Container of JSON values */
    ContainerT _mVals;
};

/*
 * JSON array value.
 *
 * Get a contained JSON value by index with operator[]().
 */
class JsonArrayVal : public JsonCompoundVal<std::vector<JsonVal::UP>, JsonValType::Array>
{
public:
    /* Unique pointer to constant JSON array value */
    using UP = std::unique_ptr<const JsonArrayVal>;

    /*
     * Builds a JSON array value, located at `loc`, containing the JSON
     * values `vals`.
     */
    explicit JsonArrayVal(Container&& vals, TextLoc loc);

    /*
     * Contained JSON value at index `index`.
     *
     * `index` must be less than size().
     */
    const JsonVal& operator[](const std::size_t index) const noexcept
    {
        BT_ASSERT_DBG(index < this->_mVals.size());
        return *_mVals[index];
    }

private:
    void _accept(JsonValVisitor& visitor) const override;
};

/*
 * JSON object value.
 *
 * Get a contained JSON value by key with one of:
 *
 * • operator[]()
 * • val(const std::string&) const
 * • val(const std::string&, const JsonValT&) const
 *
 * Get the raw value of a contained JSON scalar value by key with
 * one of:
 *
 * • rawBoolVal()
 * • rawUIntVal()
 * • rawSIntVal()
 * • rawRealVal()
 * • rawStrVal()
 * • rawVal(const std::string&, bool) const
 * • rawVal(const std::string&, unsigned long long) const
 * • rawVal(const std::string&, const long long) const
 * • rawVal(const std::string&, const double) const
 * • rawVal(const std::string&, const char * const) const
 * • rawVal(const std::string&, const typename JsonValT::Val) const
 *
 * Check if a JSON object value contains a JSON value with a specific
 * key with hasValue().
 */
class JsonObjVal :
    public JsonCompoundVal<std::unordered_map<std::string, JsonVal::UP>, JsonValType::Obj>
{
public:
    /* Unique pointer to constant JSON object value */
    using UP = std::unique_ptr<const JsonObjVal>;

    /*
     * Builds a JSON object value, located at `loc`, containing the JSON
     * values `vals`.
     */
    explicit JsonObjVal(Container&& vals, TextLoc loc);

    /*
     * Contained JSON value having the key `key`, or `nullptr` if
     * not found.
     */
    const JsonVal *operator[](const std::string& key) const noexcept
    {
        const auto it = _mVals.find(key);

        if (it == _mVals.end()) {
            return nullptr;
        }

        return it->second.get();
    }

    /*
     * Contained JSON value having the key `key`.
     *
     * hasValue() with `key` must return true.
     */
    template <typename JsonValT>
    const JsonValT& val(const std::string& key) const noexcept
    {
        const auto val = (*this)[key];

        BT_ASSERT(val);
        return static_cast<const JsonValT&>(*val);
    }

    /*
     * Raw value of the contained JSON boolean value having the
     * key `key`.
     *
     * Preconditions:
     *
     * • hasValue() with `key` returns true.
     * • val() with `key` returns a JSON boolean value.
     */
    bool rawBoolVal(const std::string& key) const noexcept
    {
        return *this->val<JsonBoolVal>(key);
    }

    /*
     * Raw value of the contained JSON unsigned integer value having the
     * key `key`.
     *
     * Preconditions:
     *
     * • hasValue() with `key` returns true.
     * • val() with `key` returns a JSON unsigned integer value.
     */
    unsigned long long rawUIntVal(const std::string& key) const noexcept
    {
        return *this->val<JsonUIntVal>(key);
    }

    /*
     * Raw value of the contained JSON signed integer value having the
     * key `key`.
     *
     * Preconditions:
     *
     * • hasValue() with `key` returns true.
     * • val() with `key` returns a JSON signed integer value.
     */
    long long rawSIntVal(const std::string& key) const noexcept
    {
        return *this->val<JsonSIntVal>(key);
    }

    /*
     * Raw value of the contained JSON real value having the key `key`.
     *
     * Preconditions:
     *
     * • hasValue() with `key` returns true.
     * • val() with `key` returns a JSON real value.
     */
    double rawRealVal(const std::string& key) const noexcept
    {
        return *this->val<JsonRealVal>(key);
    }

    /*
     * Raw value of the contained JSON string value having the
     * key `key`.
     *
     * Preconditions:
     *
     * • hasValue() with `key` returns true.
     * • val() with `key` returns a JSON string value.
     */
    const std::string& rawStrVal(const std::string& key) const noexcept
    {
        return *this->val<JsonStrVal>(key);
    }

    /*
     * Contained JSON value of type `JsonValT` having the key `key`, or
     * `defJsonVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON value of type `JsonValT`.
     */
    template <typename JsonValT>
    const JsonValT& val(const std::string& key, const JsonValT& defJsonVal) const noexcept
    {
        const auto jsonVal = (*this)[key];

        return jsonVal ? static_cast<const JsonValT&>(*jsonVal) : defJsonVal;
    }

    /*
     * Raw value of the contained JSON scalar value of type `JsonValT`
     * having the key `key`, or `defVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON value of type `JsonValT`.
     */
    template <typename JsonValT>
    typename JsonValT::Val rawVal(const std::string& key,
                                  const typename JsonValT::Val defVal) const noexcept
    {
        const auto jsonVal = (*this)[key];

        return jsonVal ? *static_cast<const JsonValT&>(*jsonVal) : defVal;
    }

    /*
     * Raw value of the contained JSON boolean value having the key
     * `key`, or `defVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON boolean value.
     */
    bool rawVal(const std::string& key, const bool defVal) const noexcept
    {
        return this->rawVal<JsonBoolVal>(key, defVal);
    }

    /*
     * Raw value of the contained JSON unsigned integer value having the
     * key `key`, or `defVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON unsigned integer value.
     */
    unsigned long long rawVal(const std::string& key,
                              const unsigned long long defVal) const noexcept
    {
        return this->rawVal<JsonUIntVal>(key, defVal);
    }

    /*
     * Raw value of the contained JSON signed integer value having the
     * key `key`, or `defVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON signed integer value.
     */
    long long rawVal(const std::string& key, const long long defVal) const noexcept
    {
        return this->rawVal<JsonSIntVal>(key, defVal);
    }

    /*
     * Raw value of the contained JSON real value having the key `key`,
     * or `defVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON real value.
     */
    double rawVal(const std::string& key, const double defVal) const noexcept
    {
        return this->rawVal<JsonRealVal>(key, defVal);
    }

    /*
     * Raw value of the contained JSON string value having the key
     * `key`, or `defVal` if not found.
     *
     * If hasValue() with `key` returns true, then operator[]() with
     * `key` must return a JSON string value.
     */
    const char *rawVal(const std::string& key, const char * const defVal) const noexcept
    {
        const auto jsonVal = (*this)[key];

        return jsonVal ? (*jsonVal->asStr()).c_str() : defVal;
    }

    /*
     * Whether or not this JSON object value has a value with the
     * key `key`.
     */
    bool hasValue(const std::string& key) const noexcept
    {
        return _mVals.find(key) != _mVals.end();
    }

private:
    void _accept(JsonValVisitor& visitor) const override;
};

/*
 * Creates and returns a new JSON null value located at `loc`.
 */
JsonNullVal::UP createJsonVal(TextLoc loc);

/*
 * Creates and returns a new JSON boolean value, located at `loc`, with
 * the raw value `val`.
 */
JsonBoolVal::UP createJsonVal(bool val, TextLoc loc);

/*
 * Creates and returns a new JSON signed integer value, located at
 * `loc`, with the raw value `val`.
 */
JsonSIntVal::UP createJsonVal(long long val, TextLoc loc);

/*
 * Creates and returns a new JSON unsigned integer value, located at
 * `loc`, with the raw value `val`.
 */
JsonUIntVal::UP createJsonVal(unsigned long long val, TextLoc loc);

/*
 * Creates and returns a new JSON real value, located at `loc`, with the
 * raw value `val`.
 */
JsonRealVal::UP createJsonVal(double val, TextLoc loc);

/*
 * Creates and returns a new JSON string value, located at `loc`, with
 * the raw value `val`.
 */
JsonStrVal::UP createJsonVal(std::string val, TextLoc loc);

/*
 * Creates and returns a new JSON array value, located at `loc`,
 * containing the JSON values `vals`.
 */
JsonArrayVal::UP createJsonVal(JsonArrayVal::Container&& vals, TextLoc loc);

/*
 * Creates and returns a new JSON object value, located at `loc`,
 * containing the JSON values `vals`.
 */
JsonObjVal::UP createJsonVal(JsonObjVal::Container&& vals, TextLoc loc);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_JSON_VAL_HPP */
