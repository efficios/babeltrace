/*
 * Copyright (c) 2026 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_DATE_TIME_HPP
#define BABELTRACE_CPP_COMMON_BT2C_DATE_TIME_HPP

#include "common/assert.h"

namespace bt2c {

/*
 * Calendar date.
 *
 * A date is a year, a month, and a day of month of the proleptic
 * Gregorian calendar.
 *
 * A date object is always valid: build one with Date::Date() after
 * checking its parts with isValid().
 */
class Date final
{
public:
    /*
     * Returns whether or not the year `year`, the month `month` (1 is
     * January), and the day of month `day` (1 is the first day) make a
     * valid date.
     *
     * `month` must be within [1, 12] and `day` must be within [1, N],
     * where N is the number of days of the month `month` of the year
     * `year` (honoring leap years).
     */
    static bool isValid(int year, unsigned int month, unsigned int day) noexcept;

    /*
     * Builds a date having the year `year`, the month `month` (1 is
     * January), and the day of month `day` (1 is the first day).
     *
     * isValid() must return true given the same parameters.
     */
    explicit Date(const int year, const unsigned int month, const unsigned int day) noexcept
        : _mYear {year},
          _mMonth {month},
          _mDay {day}
    {
        BT_ASSERT_DBG(isValid(year, month, day));
    }

    /*
     * Year.
     */
    int year() const noexcept
    {
        return _mYear;
    }

    /*
     * Month (1 is January).
     */
    unsigned int month() const noexcept
    {
        return _mMonth;
    }

    /*
     * Day of month (1 is the first day).
     */
    unsigned int day() const noexcept
    {
        return _mDay;
    }

    /*
     * Returns whether or not this date is equal to `other`.
     */
    bool operator==(const Date& other) const noexcept
    {
        return _mYear == other._mYear && _mMonth == other._mMonth && _mDay == other._mDay;
    }

    /*
     * Returns whether or not this date is not equal to `other`.
     */
    bool operator!=(const Date& other) const noexcept
    {
        return !(*this == other);
    }

private:
    int _mYear;
    unsigned int _mMonth;
    unsigned int _mDay;
};

/*
 * Time of day.
 *
 * A time of day is an hour, a minute, and a second.
 *
 * A time of day object is always valid: build one with
 * TimeOfDay::TimeOfDay() after checking its parts with isValid().
 */
class TimeOfDay final
{
public:
    /*
     * Returns whether or not the hour `hour`, the minute `minute`, and
     * the second `second` make a valid time of day.
     *
     * `hour` must be within [0, 23], `minute` within [0, 59], and
     * `second` within [0, 60] (60 being a leap second).
     */
    static bool isValid(const unsigned int hour, const unsigned int minute,
                        const unsigned int second) noexcept
    {
        return hour <= 23 && minute <= 59 && second <= 60;
    }

    /*
     * Builds a time of day having the hour `hour`, the minute `minute`,
     * and the second `second` (60 is a leap second).
     *
     * isValid() must return true given the same parameters.
     */
    explicit TimeOfDay(const unsigned int hour = 0, const unsigned int minute = 0,
                       const unsigned int second = 0) noexcept
        : _mHour {hour},
          _mMinute {minute},
          _mSecond {second}
    {
        BT_ASSERT_DBG(isValid(hour, minute, second));
    }

    /*
     * Hour.
     */
    unsigned int hour() const noexcept
    {
        return _mHour;
    }

    /*
     * Minute.
     */
    unsigned int minute() const noexcept
    {
        return _mMinute;
    }

    /*
     * Second (60 is a leap second).
     */
    unsigned int second() const noexcept
    {
        return _mSecond;
    }

    /*
     * Returns whether or not this time of day is equal to `other`.
     */
    bool operator==(const TimeOfDay& other) const noexcept
    {
        return _mHour == other._mHour && _mMinute == other._mMinute && _mSecond == other._mSecond;
    }

    /*
     * Returns whether or not this time of day is not equal to `other`.
     */
    bool operator!=(const TimeOfDay& other) const noexcept
    {
        return !(*this == other);
    }

private:
    unsigned int _mHour;
    unsigned int _mMinute;
    unsigned int _mSecond;
};

/*
 * Date and time of day.
 *
 * A date/time is a date (`Date`) and a time of day (`TimeOfDay`),
 * _without_ any time zone.
 *
 * A date/time object is always valid because its parts are too.
 */
class DateTime final
{
public:
    /*
     * Builds a date/time having the date `date` and the time of
     * day `timeOfDay`.
     */
    explicit DateTime(const Date& date, const TimeOfDay& timeOfDay = TimeOfDay {}) noexcept
        : _mDate {date},
          _mTimeOfDay {timeOfDay}
    {
    }

    /*
     * Builds a date/time having the date `year`/`month`/`day` and the
     * time of day `hour`:`minute`:`second`.
     *
     * `month` is 1 for January, `day` is 1 for the first day of the
     * month, and `second` is 60 for a leap second.
     *
     * Preconditions:
     *
     * • Date::isValid() returns true given `year`, `month`, and `day`.
     *
     * • TimeOfDay::isValid() returns true given `hour`, `minute`,
     *   and `second`.
     */
    explicit DateTime(const int year, const unsigned int month, const unsigned int day,
                      const unsigned int hour = 0, const unsigned int minute = 0,
                      const unsigned int second = 0) noexcept
        : _mDate {year, month, day},
          _mTimeOfDay {hour, minute, second}
    {
    }

    /*
     * Date.
     */
    const Date& date() const noexcept
    {
        return _mDate;
    }

    /*
     * Time of day.
     */
    const TimeOfDay& timeOfDay() const noexcept
    {
        return _mTimeOfDay;
    }

    /*
     * Returns whether or not this date/time is equal to `other`.
     */
    bool operator==(const DateTime& other) const noexcept
    {
        return _mDate == other._mDate && _mTimeOfDay == other._mTimeOfDay;
    }

    /*
     * Returns whether or not this date/time is not equal to `other`.
     */
    bool operator!=(const DateTime& other) const noexcept
    {
        return !(*this == other);
    }

private:
    Date _mDate;
    TimeOfDay _mTimeOfDay;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_DATE_TIME_HPP */
