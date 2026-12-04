/*
 * Copyright (c) 2026 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_TZ_HPP
#define BABELTRACE_CPP_COMMON_BT2C_TZ_HPP

#include <ctime>
#include <optional>

#include "common/assert.h"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/bt2c/date-time.hpp"
#include "cpp-common/bt2c/glib-up.hpp"
#include "cpp-common/bt2c/logging.hpp"

namespace bt2c {

/*
 * Time zone.
 *
 * A time zone is one of:
 *
 * Local time zone (`Tz::Kind::Local`):
 *     Local time zone of the system, as localtime() and mktime()
 *     see it.
 *
 * UTC (`Tz::Kind::Utc`):
 *     Coordinated Universal Time.
 *
 * Fixed UTC offset (`Tz::Kind::FixedOffset`):
 *     Fixed offset from UTC, without daylight saving time.
 *
 * Named time zone (`Tz::Kind::Named`):
 *     Time zone which a `GTimeZone` [1] identifier names, for example
 *     `America/Toronto`, honoring its own daylight saving time rules.
 *
 * Create a time zone with createLocal(), createUtc(),
 * createFixedOffset(), createNamed(), or createFromStr().
 *
 * With a time zone, you may:
 *
 * • Get the UTC offset in effect at some time with utcOffsetSec().
 *
 * • Convert a time (seconds from the Unix epoch) to a date/time in this
 *   time zone with dateTime().
 *
 * • Convert a date/time in this time zone to a time
 *   with secFromDateTime().
 *
 * A time zone object is movable, but not copyable.
 *
 * [1]: https://docs.gtk.org/glib/struct.TimeZone.html
 */
class Tz final
{
public:
    /*
     * Time zone kind.
     */
    enum class Kind
    {
        /* Local time zone of the system */
        Local,

        /* UTC */
        Utc,

        /* Fixed UTC offset */
        FixedOffset,

        /* Named time zone */
        Named,
    };

private:
    explicit Tz(Kind kind, int offsetSec = 0, GTimeZoneUP gTz = {}) noexcept;

public:
    /*
     * Returns the local time zone of the system.
     */
    static Tz createLocal() noexcept
    {
        return Tz {Kind::Local};
    }

    /*
     * Returns UTC.
     */
    static Tz createUtc() noexcept
    {
        return Tz {Kind::Utc};
    }

    /*
     * Returns the time zone having the fixed UTC offset `offsetSec`
     * (seconds), positive east of UTC.
     *
     * The absolute value of `offsetSec` must be less than 86,400
     * (one day).
     */
    static Tz createFixedOffset(const int offsetSec) noexcept
    {
        BT_ASSERT_DBG(offsetSec > -86'400 && offsetSec < 86'400);
        return Tz {Kind::FixedOffset, offsetSec};
    }

    /*
     * Returns the named time zone `id`, or `std::nullopt` if GLib can't
     * find or parse it.
     *
     * `id` is a `GTimeZone` identifier [1], for example
     * `America/Toronto` or `EST5EDT,M3.2.0,M11.1.0`.
     *
     * [1]: https://docs.gtk.org/glib/ctor.TimeZone.new_identifier.html
     */
    static std::optional<Tz> createNamed(CStringView id);

    /*
     * Returns the time zone which the string `str` represents.
     *
     * `str` is one of:
     *
     * `local`:
     *     Local time zone (see createLocal()).
     *
     * `utc`:
     *     UTC (see createUtc()).
     *
     * `+HH:MM`:
     * `-HH:MM`:
     *     Fixed UTC offset (see createFixedOffset()), where `HH` is
     *     within [`00`, `23`] and `MM` is within [`00`, `59`].
     *
     *     `-00:00` is invalid: RFC 3339 gives it the meaning of an
     *     unknown local offset.
     *
     * Anything else:
     *     Time zone identifier (see createNamed()).
     *
     * Appends an error cause using `logger` and throws `Error` if `str`
     * is invalid.
     *
     * NOTE: The appended error cause doesn't mention where `str` comes
     * from: catch the exception to append a cause with this context.
     */
    static Tz createFromStr(CStringView str, const Logger& logger);

    /*
     * Kind of this time zone.
     */
    Kind kind() const noexcept
    {
        return _mKind;
    }

    /*
     * Returns the UTC offset (seconds), positive east of UTC, of this
     * time zone in effect at `sec` (seconds from the Unix epoch), or
     * `std::nullopt` if an underlying timing call fails (only possible
     * with the local time zone).
     *
     * The returned offset isn't necessarily a whole number of minutes,
     * for example with some historical time zones.
     */
    std::optional<int> utcOffsetSec(std::time_t sec) const noexcept;

    /*
     * Returns the date/time of `sec` (seconds from the Unix epoch)
     * in this time zone, or `std::nullopt` if an underlying timing
     * call fails, if `sec` shifted by the UTC offset doesn't fit in
     * `std::time_t`, or if the year doesn't fit in an `int`.
     *
     * See also secFromDateTime().
     */
    std::optional<DateTime> dateTime(std::time_t sec) const noexcept;

    /*
     * Returns the time (seconds from the Unix epoch) of the date/time
     * `dateTime` in this time zone, or `std::nullopt` if an underlying
     * timing call fails, if the year is out of range for those calls,
     * or if the resulting time doesn't fit in `std::time_t`.
     *
     * When `dateTime` is ambiguous or doesn't exist because of a UTC
     * offset transition, with a named time zone:
     *
     * • If `dateTime` occurs twice (UTC offset decrease, for example
     *   at the end of daylight saving time), this method uses its
     *   first occurrence.
     *
     * • If `dateTime` doesn't exist (UTC offset increase, for example
     *   at the start of daylight saving time), this method uses the
     *   time of this transition.
     *
     * With the local time zone, this behavior depends on mktime().
     *
     * This method treats a leap second (second 60) as the first second
     * of the next minute, unless the local time zone of the system
     * knows about leap seconds.
     *
     * See also dateTime().
     */
    std::optional<std::time_t> secFromDateTime(const DateTime& dateTime) const noexcept;

private:
    /* Kind of this time zone */
    Kind _mKind;

    /* UTC offset (seconds) when `_mKind` is `Kind::FixedOffset` */
    int _mOffsetSec;

    /* GLib time zone when `_mKind` is `Kind::Named` */
    GTimeZoneUP _mGTz;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_TZ_HPP */
