/*
 * Copyright (c) 2022 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_GLIB_UP_HPP
#define BABELTRACE_CPP_COMMON_BT2C_GLIB_UP_HPP

/*
 * GLib UNIQUE POINTER TYPES
 * ━━━━━━━━━━━━━━━━━━━━━━━━━
 * The various `bt2c::*UP` types of this file are specific
 * `std::unique_ptr` types with custom deleters to manage the lifetime
 * of GLib objects more easily.
 */

#include <memory>

#include <glib.h>

namespace bt2c {
namespace internal {

struct GCharDeleter final
{
    void operator()(gchar * const p) noexcept
    {
        g_free(p);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `gchar` [1].
 *
 * The custom deleter calls `GLib.free` [2].
 *
 * [1]: https://docs.gtk.org/glib/types.html
 * [2]: https://docs.gtk.org/glib/func.free.html
 */
using GCharUP = std::unique_ptr<gchar, internal::GCharDeleter>;

namespace internal {

struct GStringDeleter final
{
    void operator()(GString * const str)
    {
        g_string_free(str, TRUE);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `GString` [1].
 *
 * The custom deleter calls `GLib.String.free` [2].
 *
 * [1]: https://docs.gtk.org/glib/struct.String.html
 * [2]: https://docs.gtk.org/glib/method.String.free.html
 */
using GStringUP = std::unique_ptr<GString, internal::GStringDeleter>;

namespace internal {

struct GDirDeleter final
{
    void operator()(GDir * const dir)
    {
        g_dir_close(dir);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `GDir` [1].
 *
 * The custom deleter calls `GLib.Dir.close` [2].
 *
 * [1]: https://docs.gtk.org/glib/struct.Dir.html
 * [2]: https://docs.gtk.org/glib/method.Dir.close.html
 */
using GDirUP = std::unique_ptr<GDir, internal::GDirDeleter>;

namespace internal {

struct GMappedFileDeleter final
{
    void operator()(GMappedFile * const f)
    {
        g_mapped_file_unref(f);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `GMappedFile` [1].
 *
 * The custom deleter calls `GLib.MappedFile.unref` [2].
 *
 * [1]: https://docs.gtk.org/glib/struct.MappedFile.html
 * [2]: https://docs.gtk.org/glib/method.MappedFile.unref.html
 */
using GMappedFileUP = std::unique_ptr<GMappedFile, internal::GMappedFileDeleter>;

namespace internal {

struct GTimeZoneDeleter final
{
    void operator()(GTimeZone * const tz) noexcept
    {
        g_time_zone_unref(tz);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `GTimeZone` [1].
 *
 * The custom deleter calls `GLib.TimeZone.unref` [2].
 *
 * [1]: https://docs.gtk.org/glib/struct.TimeZone.html
 * [2]: https://docs.gtk.org/glib/method.TimeZone.unref.html
 */
using GTimeZoneUP = std::unique_ptr<GTimeZone, internal::GTimeZoneDeleter>;

namespace internal {

struct GMatchInfoDeleter final
{
    void operator()(GMatchInfo * const matchInfo) noexcept
    {
        g_match_info_free(matchInfo);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `GMatchInfo` [1].
 *
 * The custom deleter calls `GLib.MatchInfo.free` [2].
 *
 * [1]: https://docs.gtk.org/glib/struct.MatchInfo.html
 * [2]: https://docs.gtk.org/glib/method.MatchInfo.free.html
 */
using GMatchInfoUP = std::unique_ptr<GMatchInfo, internal::GMatchInfoDeleter>;

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_GLIB_UP_HPP */
