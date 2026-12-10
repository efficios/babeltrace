/*
 * Copyright (c) 2024 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_FMT_HPP
#define BABELTRACE_CPP_COMMON_BT2C_FMT_HPP

/*
 * CUSTOM {fmt} FORMATTING
 * ━━━━━━━━━━━━━━━━━━━━━━━
 * When you include this file, you get custom {fmt} formatting of:
 *
 * • A `bt2::ConstValue` instance.
 *
 * • A `bt2c::BitDataLen` or `bt2c::ByteDataLen` instance.
 *
 * • A `bt2c::Date`, `bt2c::TimeOfDay`, or `bt2c::DateTime` instance,
 *   using the ISO 8601 extended format (for example, `2026-10-23`,
 *   `14:10:33`, and `2026-10-23T14:10:33`).
 *
 *   The year of a date has at least four digits. A year outside
 *   [0, 9999] also has an explicit sign (for example, `-0044-03-15`
 *   and `+10000-01-01`).
 *
 * • A `bt2c::SafeInt` instance, like its raw value (format
 *   specifications apply, for example `{:#x}`).
 */

#include <array>
#include <cstddef>
#include <string_view>

#include <fmt/format.h> /* IWYU pragma: keep */

#include "cpp-common/bt2/value.hpp"
#include "cpp-common/bt2/visit.hpp"

#include "data-len.hpp"
#include "date-time.hpp"
#include "safe-int.hpp"

namespace bt2 {

inline std::string format_as(const bt2::ConstValue val) noexcept
{
    return bt2::visit(
        val,
        [](const ConstNullValue) -> std::string {
            return "null";
        },
        [](const ConstBoolValue boolVal) -> std::string {
            return boolVal.value() ? "true" : "false";
        },
        [](const ConstUnsignedIntegerValue intVal) {
            return fmt::format("{}u", intVal.value());
        },
        [](const ConstSignedIntegerValue intVal) {
            return fmt::format("{}", intVal.value());
        },
        [](const ConstRealValue realVal) {
            return fmt::format("{}", realVal.value());
        },
        [](const ConstStringValue strVal) {
            return fmt::format("\"{}\"", strVal.value());
        },
        [](const ConstArrayValue arrayVal) {
            std::string ret {'['};
            const char *maybeComma = "";

            for (const auto elem : arrayVal) {
                ret += fmt::format("{}{}", maybeComma, elem);
                maybeComma = ", ";
            }

            ret += ']';
            return ret;
        },
        [](const ConstMapValue mapVal) {
            std::string ret {'{'};
            const char *maybeComma = "";

            mapVal.forEach([&](const auto k, const auto v) {
                ret += fmt::format("{}{}: {}", maybeComma, k, v);
                maybeComma = ", ";
            });

            ret += '}';
            return ret;
        });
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

namespace internal {

/*
 * Formats to `ctx` the data length of `bytes` bytes and
 * `extraBitCount` bits using the largest binary unit which yields a
 * quantity of at least one, for example, `133GiB`.
 *
 * If the data length isn't an exact quantity of that unit, then the
 * quantity has a single decimal digit and a `~` prefix, for example,
 * `~133.4GiB`.
 */
inline fmt::format_context::iterator
formatHumanReadableBytes(const unsigned long long bytes, const unsigned long long extraBitCount,
                         fmt::format_context& ctx)
{
    static constexpr std::array<std::string_view, 7> units {"B",   "KiB", "MiB", "GiB",
                                                            "TiB", "PiB", "EiB"};

    auto val = static_cast<double>(bytes) + static_cast<double>(extraBitCount) / 8.;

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
    if (extraBitCount == 0 && bytes % unitLen.val() == 0) {
        return fmt::format_to(ctx.out(), "{}{}", bytes / unitLen.val(), units[unitIndex]);
    }

    return fmt::format_to(ctx.out(), "~{:.1f}{}", val, units[unitIndex]);
}

} /* namespace internal */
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
            return bt2c::internal::formatHumanReadableBytes(len.bytes(), len.extraBitCount(), ctx);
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

    _Unit _mUnit = _Unit::Bytes;
};

/*
 * Formatter for a `bt2c::ByteDataLen` instance.
 *
 * The format specifier is one of:
 *
 * `B` (default):
 *     Format the quantity in bytes, for example, `193932B`.
 *
 * `b`:
 *     Format the quantity in bits, for example, `1551456b`.
 *
 * `h`:
 *     Format the quantity in bytes using the largest binary unit which
 *     yields a quantity of at least one, for example, `133GiB`.
 *
 *     If the data length isn't an exact quantity of that unit, then the
 *     quantity has a single decimal digit and a `~` prefix, for
 *     example, `~133.4GiB`.
 */
template <>
struct fmt::formatter<bt2c::ByteDataLen>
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
            throw fmt::format_error {"invalid `bt2c::ByteDataLen` format specifier"};
        }

        return it;
    }

    fmt::format_context::iterator format(const bt2c::ByteDataLen len,
                                         fmt::format_context& ctx) const
    {
        if (_mUnit == _Unit::Bits) {
            return _formatBits(len, ctx);
        } else if (_mUnit == _Unit::HumanReadableBytes) {
            return bt2c::internal::formatHumanReadableBytes(len.bytes(), 0, ctx);
        }

        return fmt::format_to(ctx.out(), "{}B", len.bytes());
    }

private:
    enum class _Unit
    {
        Bits,
        Bytes,
        HumanReadableBytes,
    };

    /*
     * Formats to `ctx` the number of bits of `len`.
     *
     * The number of bits may not fit an `unsigned long long`, therefore
     * don't compute it: with q = bytes / 10 and r = bytes % 10:
     *
     *     bits = 8 * bytes
     *          = 10 * (8q + 8r / 10) + 8r % 10
     *
     * where 8q + 8r / 10 always fits an `unsigned long long` and
     * 8r % 10 is the last decimal digit.
     */
    static fmt::format_context::iterator _formatBits(const bt2c::ByteDataLen len,
                                                     fmt::format_context& ctx)
    {
        const auto bytes = len.bytes();
        const auto lowProd = (bytes % 10) * 8;
        const auto high = (bytes / 10) * 8 + lowProd / 10;
        const auto lastDigit = lowProd % 10;

        if (high == 0) {
            return fmt::format_to(ctx.out(), "{}b", lastDigit);
        }

        return fmt::format_to(ctx.out(), "{}{}b", high, lastDigit);
    }

    _Unit _mUnit = _Unit::Bytes;
};

#endif /* BABELTRACE_CPP_COMMON_BT2C_FMT_HPP */
