/*
 * Copyright (c) 2024 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_FMT_HPP
#define BABELTRACE_CPP_COMMON_BT2C_FMT_HPP

/*!
@file

@brief
    Custom {fmt} formatting.

@ingroup common-cpp-bt2c

@code{.cpp}
#include "cpp-common/bt2c/fmt.hpp"
@endcode

When you include this file, you get custom {fmt} formatting of:

- A bt2::ConstValue instance.
- A bt2c::BitDataLen instance.
- A bt2c::Date, bt2c::TimeOfDay, or bt2c::DateTime instance, using the
  ISO&nbsp;8601 extended format (for example, <code>2026-10-23</code>,
  <code>14:10:33</code>, and <code>2026-10-23T14:10:33</code>).

  The year of a date has at least four digits. A year outside
  [0,&nbsp;9999] also has an explicit sign (for example,
  <code>-0044-03-15</code> and <code>+10000-01-01</code>).

- A bt2c::SafeInt instance, like its raw value (format specifications
  apply, for example <code>{:\#x}</code>).
*/

#include <array>
#include <cstddef>
#include <string_view>

#include <fmt/format.h> /* IWYU pragma: keep */

#include "cpp-common/bt2/value.hpp"

#include "data-len.hpp"
#include "date-time.hpp"
#include "safe-int.hpp"

namespace bt2 {

inline std::string format_as(const bt2::ConstValue val) noexcept
{
    switch (val.type()) {
    case ValueType::Null:
        return "null";

    case ValueType::Bool:
        return val.asBool().value() ? "true" : "false";

    case ValueType::UnsignedInteger:
        return fmt::format("{}u", val.asUnsignedInteger().value());

    case ValueType::SignedInteger:
        return fmt::format("{}", val.asSignedInteger().value());

    case ValueType::Real:
        return fmt::format("{}", val.asReal().value());

    case ValueType::String:
        return fmt::format("\"{}\"", val.asString().value());

    case ValueType::Array:
    {
        std::string ret {'['};
        const char *maybeComma = "";

        for (const auto elem : val.asArray()) {
            ret += fmt::format("{}{}", maybeComma, elem);
            maybeComma = ", ";
        }

        ret += ']';
        return ret;
    }

    case ValueType::Map:
    {
        std::string ret {'{'};
        const char *maybeComma = "";

        val.asMap().forEach([&](const auto k, const auto v) {
            ret += fmt::format("{}{}: {}", maybeComma, k, v);
            maybeComma = ", ";
        });

        ret += '}';
        return ret;
    }
    }

    bt_common_abort();
}

} /* namespace bt2 */

namespace bt2c {

inline std::string format_as(const Date& date)
{
    if (date.year() >= 0 && date.year() <= 9999) {
        return fmt::format("{:04}-{:02}-{:02}", date.year(), date.month(), date.day());
    }

    /* ISO 8601 expanded representation */
    return fmt::format("{:+05}-{:02}-{:02}", date.year(), date.month(), date.day());
}

inline std::string format_as(const TimeOfDay& timeOfDay)
{
    return fmt::format("{:02}:{:02}:{:02}", timeOfDay.hour(), timeOfDay.minute(),
                       timeOfDay.second());
}

inline std::string format_as(const DateTime& dateTime)
{
    return fmt::format("{}T{}", dateTime.date(), dateTime.timeOfDay());
}

template <typename ValT, SafeIntPolicy PolicyV>
constexpr ValT format_as(const SafeInt<ValT, PolicyV> safeVal) noexcept
{
    return safeVal.val();
}

} /* namespace bt2c */

/*
 * Formatter for a `bt2c::BitDataLen` instance.
 *
 * The format specifier is one of:
 *
 * `B` (default):
 *     Format the quantity in bytes (floored), for example, `193932B`.
 *
 *     If the data length isn't a multiple of 8 bits, then the number of
 *     extra bits follows, for example, `193932B+3b`.
 *
 * `b`:
 *     Format the quantity in bits, for example, `283492b`.
 *
 * `h`:
 *     Format the quantity in bytes using the largest binary unit which
 *     yields a quantity of at least one, for example, `133GiB`.
 *
 *     If the data length isn't an exact quantity of that unit, even by
 *     a single bit, then the quantity has a single decimal digit and a
 *     `~` prefix, for example, `~133.4GiB`.
 */
template <>
struct fmt::formatter<bt2c::BitDataLen>
{
    constexpr fmt::format_parse_context::iterator parse(fmt::format_parse_context& ctx)
    {
        auto it = ctx.begin();

        if (it != ctx.end()) {
            if (*it == 'b') {
                _mUnit = _Unit::Bits;
                ++it;
            } else if (*it == 'B') {
                _mUnit = _Unit::Bytes;
                ++it;
            } else if (*it == 'h') {
                _mUnit = _Unit::HumanReadableBytes;
                ++it;
            }
        }

        if (it != ctx.end() && *it != '}') {
            throw fmt::format_error {"invalid `bt2c::BitDataLen` format specifier"};
        }

        return it;
    }

    fmt::format_context::iterator format(const bt2c::BitDataLen len, fmt::format_context& ctx) const
    {
        if (_mUnit == _Unit::Bits) {
            return fmt::format_to(ctx.out(), "{}b", len.bits());
        } else if (_mUnit == _Unit::HumanReadableBytes) {
            return this->_formatHumanReadableBytes(len, ctx);
        }

        const auto it = fmt::format_to(ctx.out(), "{}B", len.bytes());

        if (len.hasExtraBits()) {
            return fmt::format_to(it, "+{}b", len.extraBitCount());
        }

        return it;
    }

private:
    enum class _Unit
    {
        Bits,
        Bytes,
        HumanReadableBytes,
    };

    /*
     * Formats to `ctx` the number of bytes of `len` using the largest
     * binary unit which yields a quantity of at least one, for example,
     * `133GiB`.
     *
     * If `len` isn't an exact quantity of that unit, then the quantity
     * has a single decimal digit and a `~` prefix, for example,
     * `~133.4GiB`.
     */
    static fmt::format_context::iterator _formatHumanReadableBytes(const bt2c::BitDataLen len,
                                                                   fmt::format_context& ctx)
    {
        static constexpr std::array<std::string_view, 7> units {"B",   "KiB", "MiB", "GiB",
                                                                "TiB", "PiB", "EiB"};

        auto val = static_cast<double>(len.bits()) / 8.;

        /* At most 2^60 (EiB): can't overflow */
        bt2c::SafeIntDbg<unsigned long long> unitLen {1ULL};
        std::size_t unitIndex = 0;

        /*
         * The 1023.95 threshold, instead of 1024, makes a quantity
         * which would be rounded up to `1024.0` below use the next unit
         * instead.
         */
        while (unitIndex < units.size() - 1 && val >= 1023.95) {
            val /= 1024.;
            unitLen *= 1024ULL;
            ++unitIndex;
        }

        /*
         * Exact quantity of the selected unit: no decimal digit,
         * no `~` prefix.
         */
        if (len.bits() % (unitLen * 8ULL).val() == 0) {
            return fmt::format_to(ctx.out(), "{}{}", len.bytes() / unitLen.val(), units[unitIndex]);
        }

        return fmt::format_to(ctx.out(), "~{:.1f}{}", val, units[unitIndex]);
    }

    _Unit _mUnit = _Unit::Bytes;
};

#endif /* BABELTRACE_CPP_COMMON_BT2C_FMT_HPP */
