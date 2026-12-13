/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_BT2_VALUE_FROM_JSON_VAL_HPP
#define BABELTRACE_CPP_COMMON_BT2C_BT2_VALUE_FROM_JSON_VAL_HPP

#include "cpp-common/bt2/value.hpp"

#include "json-val.hpp"

namespace bt2c {

/*
 * Converts `jsonVal` to an equivalent libbabeltrace2 value object and
 * returns it.
 *
 * The conversion is as such:
 *
 * ╔════════════════╤════════════════════════════════╗
 * ║ JSON value     │ Resulting libbabeltrace2 value ║
 * ╠════════════════╪════════════════════════════════╣
 * ║ `JsonNullVal`  │ `bt2::NullValue`               ║
 * ║ `JsonBoolVal`  │ `bt2::BoolValue`               ║
 * ║ `JsonSIntVal`  │ `bt2::SignedIntegerValue`      ║
 * ║ `JsonUIntVal`  │ `bt2::UnsignedIntegerValue`    ║
 * ║ `JsonRealVal`  │ `bt2::RealValue`               ║
 * ║ `JsonStrVal`   │ `bt2::StringValue`             ║
 * ║ `JsonArrayVal` │ `bt2::ArrayValue`              ║
 * ║ `JsonObjVal`   │ `bt2::MapValue`                ║
 * ╚════════════════╧════════════════════════════════╝
 */
bt2::Value::Shared bt2ValueFromJsonVal(const JsonVal& jsonVal);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_BT2_VALUE_FROM_JSON_VAL_HPP */
