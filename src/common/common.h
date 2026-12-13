/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2018 EfficiOS Inc. and Linux Foundation
 * Copyright (c) 2018 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_COMMON_COMMON_H
#define BABELTRACE_COMMON_COMMON_H

#include <errno.h>
#include <glib.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "common/func-status.h"
#include "common/safe.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * TERMINAL UTILITIES
 * ━━━━━━━━━━━━━━━━━━
 * This part of the API offers definitions and functions to deal with
 * terminal text formatting and properties.
 *
 * Get the current size of the connected terminal, if any,
 * with bt_common_get_term_size().
 *
 * See bt_common_color_get_codes() to use terminal formatting. You
 * may also call one of the bt_common_color_*() functions to retrieve
 * ANSI escape codes. Those functions return an empty string when the
 * connected terminal, if any, doesn't support text formatting.
 */

/*
 * Sets `*width` and `*height` to the current width and height of the
 * connected terminal, if any.
 *
 * On success, `*width` is the number of visible text columns of the
 * connected terminal and `*height` is its number of visible text rows.
 *
 * Neither `width` nor `height` may be `NULL`.
 *
 * Returns 0 on success, or -1 on error (for example, if there's no
 * connected terminal).
 */
int bt_common_get_term_size(unsigned int *width, unsigned int *height);

/*
 * Returns whether or not the connected terminal, if any, supports text
 * formatting, that is:
 *
 * True:
 *     The connected terminal supports text formatting.
 *
 * False:
 *     The connected terminal doesn't support text formatting or there's
 *     no connected terminal.
 */
bool bt_common_colors_supported(void);

/*
 * Returns the ANSI escape code to reset text formatting, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_reset(void);

/*
 * Returns the ANSI escape code to enable bold text, or an empty string
 * if the connected terminal, if any, doesn't support text formatting.
 */
const char *bt_common_color_bold(void);

/*
 * Returns the ANSI escape code to enable the default foreground colour,
 * or an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_default(void);

/*
 * Returns the ANSI escape code to enable red foreground, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_red(void);

/*
 * Returns the ANSI escape code to enable green foreground, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_green(void);

/*
 * Returns the ANSI escape code to enable yellow foreground, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_yellow(void);

/*
 * Returns the ANSI escape code to enable blue foreground, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_blue(void);

/*
 * Returns the ANSI escape code to enable magenta foreground, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_magenta(void);

/*
 * Returns the ANSI escape code to enable cyan foreground, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_cyan(void);

/*
 * Returns the ANSI escape code to enable light gray foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_light_gray(void);

/*
 * Returns the ANSI escape code to enable bright red foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_red(void);

/*
 * Returns the ANSI escape code to enable bright green foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_green(void);

/*
 * Returns the ANSI escape code to enable bright yellow foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_yellow(void);

/*
 * Returns the ANSI escape code to enable bright blue foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_blue(void);

/*
 * Returns the ANSI escape code to enable bright magenta foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_magenta(void);

/*
 * Returns the ANSI escape code to enable bright cyan foreground, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_cyan(void);

/*
 * Returns the ANSI escape code to enable bright light gray foreground,
 * or an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_fg_bright_light_gray(void);

/*
 * Returns the ANSI escape code to enable the default background color,
 * or an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_default(void);

/*
 * Returns the ANSI escape code to enable red background, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_red(void);

/*
 * Returns the ANSI escape code to enable green background, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_green(void);

/*
 * Returns the ANSI escape code to enable yellow background, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_yellow(void);

/*
 * Returns the ANSI escape code to enable blue background, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_blue(void);

/*
 * Returns the ANSI escape code to enable magenta background, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_magenta(void);

/*
 * Returns the ANSI escape code to enable cyan background, or an
 * empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_cyan(void);

/*
 * Returns the ANSI escape code to enable light gray background, or
 * an empty string if the connected terminal, if any, doesn't support
 * text formatting.
 */
const char *bt_common_color_bg_light_gray(void);

/*
 * Type of the `when` parameter of bt_common_color_get_codes().
 */
enum bt_common_color_when {
	/*
	 * Only use text formatting when the connected terminal
	 * supports it.
	 */
	BT_COMMON_COLOR_WHEN_AUTO,

	/*
	 * Always use text formatting, even if the connected terminal
	 * doesn't support it.
	 */
	BT_COMMON_COLOR_WHEN_ALWAYS,

	/*
	 * Never use text formatting, even if the connected terminal
	 * supports it.
	 */
	BT_COMMON_COLOR_WHEN_NEVER,
};

/*
 * Text formatting ANSI escape codes.
 *
 * See also bt_common_color_get_codes().
 */
struct bt_common_color_codes {
	/* Reset text formatting */
	const char *reset;

	/* Enable bold text */
	const char *bold;

	/* Enable default foreground color */
	const char *fg_default;

	/* Enable red foreground */
	const char *fg_red;

	/* Enable green foreground */
	const char *fg_green;

	/* Enable yellow foreground */
	const char *fg_yellow;

	/* Enable blue foreground */
	const char *fg_blue;

	/* Enable magenta foreground */
	const char *fg_magenta;

	/* Enable cyan foreground */
	const char *fg_cyan;

	/* Enable light gray foreground */
	const char *fg_light_gray;

	/* Enable bright red foreground */
	const char *fg_bright_red;

	/* Enable bright green foreground */
	const char *fg_bright_green;

	/* Enable bright yellow foreground */
	const char *fg_bright_yellow;

	/* Enable bright blue foreground */
	const char *fg_bright_blue;

	/* Enable bright magenta foreground */
	const char *fg_bright_magenta;

	/* Enable bright cyan foreground */
	const char *fg_bright_cyan;

	/* Enable bright light gray foreground */
	const char *fg_bright_light_gray;

	/* Enable default background color */
	const char *bg_default;

	/* Enable red background */
	const char *bg_red;

	/* Enable green background */
	const char *bg_green;

	/* Enable yellow background */
	const char *bg_yellow;

	/* Enable blue background */
	const char *bg_blue;

	/* Enable magenta background */
	const char *bg_magenta;

	/* Enable cyan background */
	const char *bg_cyan;

	/* Enable light gray background */
	const char *bg_light_gray;
};

/*
 * Returns the text formatting ANSI escape codes to use depending on
 * `when` and on the capabilities of the connected terminal, if any.
 *
 * `when` is one of:
 *
 * `BT_COMMON_COLOR_WHEN_AUTO`:
 *     Only use text formatting when the connected terminal supports it.
 *
 * `BT_COMMON_COLOR_WHEN_ALWAYS`:
 *     Always use text formatting, even if the connected terminal
 *     doesn't support it.
 *
 * `BT_COMMON_COLOR_WHEN_NEVER`:
 *     Never use text formatting, even if the connected terminal
 *     supports it.
 *
 * To use terminal text formatting:
 *
 * 1. Call this function to get the correct ANSI escape codes depending
 *    on the context (the `when` parameter as well as whether or not the
 *    connected terminal, if any, supports text formatting).
 *
 *    Example:
 *
 *        struct bt_common_color_codes my_codes =
 *            bt_common_color_get_codes(BT_COMMON_COLOR_WHEN_AUTO);
 *
 *    `my_codes` will contain empty strings, which are safe to use, if
 *    there's no text formatting support.
 *
 * 2. Use the returned ANSI escape codes when writing to the standard
 *    output/error stream, for example:
 *
 *        printf("%s%sValue%s: %s%u%s\n",
 *               my_codes.bold, my_codes.fg_blue, my_codes.reset,
 *               my_codes.fg_bright_green, my_value, my_codes.reset);
 */
struct bt_common_color_codes bt_common_color_get_codes(
		enum bt_common_color_when when);

/*
 * Applies the `BABELTRACE_TERM_COLOR` and `NO_COLOR` [1] environment
 * variable overrides on top of `param_when` and then returns the
 * resolved value.
 *
 * Use this when a component (or the CLI) exposes its own color
 * parameter/option and the documentation promises that the environment
 * variables _override_ that parameter.
 *
 * The resolution rules are, in order:
 *
 * 1. If the `NO_COLOR` environment variable is set and not empty,
 *    then `BT_COMMON_COLOR_WHEN_NEVER`.
 *
 * 2. If the `BABELTRACE_TERM_COLOR` environment variable is set to
 *    `always` (case insensitive), then `BT_COMMON_COLOR_WHEN_ALWAYS`.
 *
 * 3. If the `BABELTRACE_TERM_COLOR` environment variable is set to
 *    `never` (case insensitive), then `BT_COMMON_COLOR_WHEN_NEVER`.
 *
 * 4. Otherwise, `param_when`.
 *
 * Pass the result to bt_common_color_get_codes() to get a corresponding
 * `struct bt_common_color_codes` structure.
 *
 * [1]: https://no-color.org/
 */
enum bt_common_color_when bt_common_color_when_from_param(
		enum bt_common_color_when param_when);

/*
 * LTTng LIVE UTILITIES
 * ━━━━━━━━━━━━━━━━━━━━
 * Functions to parse LTTng live URLs.
 */

/*
 * Parts of an LTTng live URL.
 *
 * See also bt_common_parse_lttng_live_url().
 */
struct bt_common_lttng_live_url_parts {
	/* Protocol */
	GString *proto;

	/* Host name */
	GString *hostname;

	/* Target host name */
	GString *target_hostname;

	/* Recording session name */
	GString *session_name;

	/* Port (-1 means the default port) */
	int port;
};

/*
 * Parses `url` to return individual parts.
 *
 * For example, with `url` containing
 *
 *     net://192.168.2.8:6645/host/meow/mix
 *
 * the parts are:
 *
 * ╔════════════════════════╤═══════════════════╤═══════════════╗
 * ║ Part name              │ Member            │ Value         ║
 * ╠════════════════════════╪═══════════════════╪═══════════════╣
 * ║ Protocol               │ `proto`           │ `net`         ║
 * ║ Host name              │ `hostname`        │ `192.168.2.8` ║
 * ║ Port                   │ `port`            │ 6645          ║
 * ║ Target host name       │ `target_hostname` │ `meow`        ║
 * ║ Recording session name │ `session_name`    │ `mix`         ║
 * ╚════════════════════════╧═══════════════════╧═══════════════╝
 *
 * On failure, if `error_buf` isn't `NULL`, `*error_buf` contains
 * details about the failed parsing operation. `error_buf_size` is the
 * size of `error_buf`, or is ignored if `error_buf` is `NULL`.
 *
 * `url` must not be `NULL`.
 *
 * Returns the parts of `url` on success. On failure, at least the
 * `proto` member of the returned structure is `NULL`.
 *
 * Call bt_common_destroy_lttng_live_url_parts() to destroy the
 * returned parts.
 */
struct bt_common_lttng_live_url_parts bt_common_parse_lttng_live_url(
		const char *url, char *error_buf, size_t error_buf_size);

/*
 * Deallocates the allocated members of `parts`.
 */
void bt_common_destroy_lttng_live_url_parts(
		struct bt_common_lttng_live_url_parts *parts);

/*
 * SYSTEM UTILITIES
 * ━━━━━━━━━━━━━━━━
 */

/*
 * Returns whether or not the current process has setuid/setgid access
 * right flags.
 */
bool bt_common_is_setuid_setgid(void);

/*
 * Returns the system page size (bytes), or aborts and logs an error if
 * it's not available.
 *
 * `log_level` is the log level to use (one of the
 * `bt_log_level` enumerators).
 */
size_t bt_common_get_page_size(int log_level);

/*
 * Aborts the current process.
 *
 * Executes the value of the `BABELTRACE_EXEC_ON_ABORT` environment
 * variable, if set, in shell context before terminating the process.
 */
void bt_common_abort(void) __attribute__((noreturn));

/*
 * PATH UTILITIES
 * ━━━━━━━━━━━━━━
 */

/*
 * Returns the system-wide Babeltrace 2 plugin provider path, for
 * example `/usr/lib/babeltrace2/plugin-providers`.
 *
 * Do not free the returned value.
 */
const char *bt_common_get_system_plugin_provider_path(void);

/*
 * Returns the user Babeltrace 2 plugin provider path, for
 * example `/home/user/.local/lib/babeltrace2/plugin-providers`.
 *
 * `log_level` is the log level to use (one of the
 * `bt_log_level` enumerators).
 *
 * You must free the returned value.
 */
char *bt_common_get_home_plugin_provider_path(int log_level);

/*
 * Returns the system-wide Babeltrace 2 plugin path, for
 * example `/usr/lib/babeltrace2/plugins`.
 *
 * Do not free the returned value.
 */
const char *bt_common_get_system_plugin_path(void);

/*
 * Returns the user Babeltrace 2 plugin path, for
 * example `/home/user/.local/lib/babeltrace2/plugins`.
 *
 * `log_level` is the log level to use (one of the
 * `bt_log_level` enumerators).
 *
 * You must free the returned value.
 */
char *bt_common_get_home_plugin_path(int log_level);

/*
 * Appends the list of directories `paths` to the array `dirs` (an array
 * of `GString` pointers).
 *
 * The paths in `paths` are separated by `;` on Windows and `:` on
 * other platforms.
 *
 * For example, if `dirs` initially contains:
 *
 * • `/path/to/meow`
 * • `/path/to/mix`
 *
 * and `paths` is `/tmp/kilo:/home/user/joule`, then when this function
 * returns, `dirs` contains:
 *
 * • `/path/to/meow`
 * • `/path/to/mix`
 * • `/tmp/kilo`
 * • `/home/user/joule`
 *
 * Neither `paths` nor `dirs` may be `NULL`.
 *
 * Returns 0 on success, or -1 on failure.
 */
int bt_common_append_plugin_path_dirs(const char *paths, GPtrArray *dirs);

/*
 * Returns the normalized version of `path`, using `wd`, if set, as the
 * working directory.
 *
 * This function:
 *
 * • If `path` is a relative path, converts it to an absolute path using
 *   `wd` as the working directory, or the current working directory if
 *   `wd` is `NULL`.
 *
 * • Removes contiguous and trailing slashes.
 *
 * • Resolves `..` and `.` in both `path` and `wd`.
 *
 * • Does not resolve symbolic links.
 *
 * `path` must not be `NULL`.
 *
 * Returns a new `GString` containing the normalized version of `path`
 * on success, or `NULL` on failure.
 */
GString *bt_common_normalize_path(const char *path, const char *wd);

/*
 * STRING UTILITIES
 * ━━━━━━━━━━━━━━━━
 */

/*
 * Returns the substring from `input` until any of the characters in
 * `end_chars` (excluded), ignoring escape sequences for characters
 * in `escapable_chars`.
 *
 * An escape sequence is `\` followed by another character.
 *
 * If `input` doesn't contain any of the characters in `end_chars`, then
 * the returned string is exactly `input`. Otherwise, the actual ending
 * character itself isn't part of the returned string.
 *
 * On success, if `end_pos` isn't `NULL`, `*end_pos` points to either
 * the actual ending character or to the null character.
 *
 * For example, with `escapable_chars` set to `ab` and `end_chars` set
 * to `bc`:
 *
 * ╔═════════════════════════════╤═════════════════════════╗
 * ║ `input` parameter           │ Returned string         ║
 * ╠═════════════════════════════╪═════════════════════════╣
 * ║ `home rule m\anager`        │ `home rule m\an`        ║
 * ║ `\belong qu\alified decade` │ `\belong qu\alified de` ║
 * ╚═════════════════════════════╧═════════════════════════╝
 *
 * None of `input`, `escapable_chars`, and `end_chars` may be `NULL`.
 *
 * Returns a new `GString` containing the substring on success, or
 * `NULL` on failure.
 */
GString *bt_common_string_until(const char *input, const char *escapable_chars,
                    const char *end_chars, size_t *end_pos);

/*
 * Returns the quoted version of `input` for a shell, as a new `GString`
 * on success, or `NULL` on failure.
 *
 * If `with_single_quotes` is true, then this function prepends and
 * appends single quotes to the whole returned string. Otherwise, add
 * the single quotes yourself.
 *
 * Examples with `with_single_quotes` set to true:
 *
 * ╔══════════════════════╤════════════════════════════╗
 * ║ `input` parameter    │ Returned string            ║
 * ╠══════════════════════╪════════════════════════════╣
 * ║ `meow/mix.c`         │ `'meow/mix.c'`             ║
 * ║ `In A Gadda Da Vida` │ `'In A Gadda Da Vida'`     ║
 * ║ `j'aime les fraises` │ `'j'"'"'aime les fraises'` ║
 * ╚══════════════════════╧════════════════════════════╝
 *
 * `input` must not be `NULL`.
 */
GString *bt_common_shell_quote(const char *input, bool with_single_quotes);

/*
 * Returns whether or not _all_ the characters of `input` are printable.
 *
 * `input` must not be `NULL`.
 */
bool bt_common_string_is_printable(const char *input);

/*
 * Adds the digit separator `sep` as many times as needed to form groups
 * of `digits_per_group` digits within `str` (updated in place).
 *
 * Examples:
 *
 * • With `str` set to `18363279`, `digits_per_group` set to 3, and
 *   `sep` set to `,`, the updated `str` is `18,363,279`.
 *
 * • With `str` set to `101110100101110101`, `digits_per_group`
 *   set to 4, and `sep` set to `:`, the updated `str`
 *   is `10:1110:1001:0111:0101`.
 *
 * Preconditions:
 *
 * • `str` is not `NULL`.
 *
 * • `str` contains at least one character.
 *
 * • The size of the `str` buffer is at
 *   least `strlen(str)` + (`strlen(str)` / `digits_per_group`) + 1.
 *
 * • `digits_per_group` ≥ 1.
 *
 * • `sep` is not `\0`.
 */
void bt_common_sep_digits(char *str, unsigned int digits_per_group, char sep);

/*
 * Folds `str` to `total_length` columns, indenting each line with
 * `indent` spaces, and returns the resulting string as a new `GString`
 * on success, or `NULL` on failure.
 *
 * This is similar to what the fold(1) command does.
 *
 * If `str` contains a word of which the length is greater than or
 * equal to the contents length (`total_length` − `indent`), then the
 * corresponding folded line is also larger than the contents length. In
 * other words, breaking at spaces is a best effort, but it might not
 * be possible.
 *
 * For example, with `total_length` set to 20 and `indent` to 4, the
 * original string `str`
 *
 *     Chislic ground round turducken venison kielbasashanksalami strip steak prosciutto bresaola.
 *
 * becomes (`␣` means space)
 *
 *     ␣␣␣␣Chislic␣ground
 *     ␣␣␣␣round␣turducken
 *     ␣␣␣␣venison
 *     ␣␣␣␣kielbasashanksalami
 *     ␣␣␣␣strip␣steak
 *     ␣␣␣␣prosciutto
 *     ␣␣␣␣bresaola.
 *
 * `str` must not be `NULL` and `total_length` must be greater than 1.
 */
GString *bt_common_fold(const char *str, unsigned int total_length,
		unsigned int indent);

/*
 * STAR GLOBBING UTILITIES
 * ━━━━━━━━━━━━━━━━━━━━━━━
 */

/*
 * Normalizes, in place, the star globbing pattern `pattern` to be used
 * with bt_common_star_glob_match().
 *
 * `pattern` must not be `NULL`.
 */
void bt_common_normalize_star_glob_pattern(char *pattern);

/*
 * Returns whether or not the star globbing pattern `pattern`
 * of length `pattern_len` matches the string `candidate` of
 * length `candidate_len`.
 *
 * The only supported special character is `*` which matches anything.
 * For example, `b*in` matches `bain` and `bizantin`.
 *
 * Preconditions:
 *
 * • `pattern` is not `NULL`.
 * • `pattern_len` > 0.
 * • `candidate` is not `NULL`.
 * • `candidate_len` > 0.
 */
bool bt_common_star_glob_match(const char *pattern, size_t pattern_len,
                const char *candidate, size_t candidate_len);

/*
 * CUSTOM FORMATTING
 * ━━━━━━━━━━━━━━━━━
 */

/*
 * Custom conversion specifier handling function type
 * for bt_common_custom_vsnprintf().
 *
 * Because this is an internal utility, this function doesn't return a
 * status: it aborts when there's any error (bad `*fmt`, for example).
 *
 * Parameters:
 *
 * `priv_data`:
 *     Private data (`priv_data` parameter when you
 *     called bt_common_custom_vsnprintf()).
 *
 * `buf`:
 *     Address of current output buffer pointer.
 *
 *     `*buf` is where to append new output data.
 *
 *     This function must update `*buf` when it appends new data.
 *
 * `avail_size`:
 *     Number of available bytes from `*buf`.
 *
 * `fmt`:
 *     Address of the current format string pointer.
 *
 *     `*fmt` points to the introductory `%` character of the conversion
 *     specifier which is followed by the value of the `intro` parameter
 *     when you called bt_common_custom_vsnprintf().
 *
 *     This function must update `*fmt` so that it points to the
 *     character _after_ the whole conversion specifier.
 *
 * `args`:
 *     Variable argument list.
 *
 *     Use va_arg(3) to get new arguments from this list and update it
 *     at the same time.
 *
 * Neither `buf` nor `fmt` may be `NULL`.
 */
typedef void (* bt_common_handle_custom_specifier_func)(void *priv_data,
		char **buf, size_t avail_size, const char **fmt, va_list *args);

/*
 * Like vsnprintf(3), but also handles custom conversion specifiers.
 *
 * `fmt` is a typical printf(3)-style format string, but with the
 * following limitations:
 *
 * • The `*` width specifier isn't accepted.
 *
 * • The `*` precision specifier isn't accepted.
 *
 * • The `j` and `t` length modifiers aren't accepted.
 *
 * • The `n` format specifier isn't accepted.
 *
 * • The format specifiers defined in inttypes.h(0p) aren't accepted,
 *   except for `PRId64`, `PRIu64`, `PRIx64`, `PRIX64`, `PRIo64`,
 *   and `PRIi64`.
 *
 * `intro` specifies which special character immediately following an
 * introductory `%` character in `fmt` indicates a custom conversion
 * specifier. For example, if `intro` is `@`, then any `%@` sequence
 * in `fmt` is the _beginning_ of a custom conversion specifier.
 * `handle_specifier` entirely determines the end of a custom
 * conversion specifier.
 *
 * When this function encounters a custom conversion specifier in
 * `fmt`, it calls `handle_specifier`, passing `priv_data`. This
 * callback receives what's needed to consume the conversion specifier
 * from `fmt` and write output data into `buf`, an output buffer of
 * `buf_size` bytes.
 *
 * This function always writes a terminating null character to `buf`.
 *
 * Because this is an internal utility, this function doesn't return a
 * status: it aborts when there's any error (bad `fmt`, for example).
 *
 * Preconditions:
 *
 * • `buf` is not `NULL`.
 * • `buf_size` > 0.
 * • `intro` is not `\0`.
 * • `handle_specifier` is not `NULL`.
 * • `fmt` is not `NULL`.
 * • `fmt` is a valid format string.
 */
void bt_common_custom_vsnprintf(char *buf, size_t buf_size,
		char intro,
		bt_common_handle_custom_specifier_func handle_specifier,
		void *priv_data, const char *fmt, va_list *args);

/*
 * GLib STRING UTILITIES
 * ━━━━━━━━━━━━━━━━━━━━━
 */

/*
 * Appends the whole remaining contents of the file `fp` (at its current
 * reading position) to the string `str`.
 *
 * This function does not rewind `fp` once it's done or on error.
 *
 * Preconditions:
 *
 * • `str` is not `NULL`.
 * • `fp` is not `NULL`.
 * • `fp` is open without any error flag.
 *
 * Returns 0 on success, or -1 on failure.
 */
int bt_common_append_file_content_to_g_string(GString *str, FILE *fp);

/*
 * More efficient version of g_string_append_printf() [1].
 *
 * g_string_append_printf() internally allocates a temporary buffer
 * through vasnprintf() for each call. When we did Babeltrace 2
 * profiling, this clearly appeared at the top of the report.
 *
 * This function is our own efficient version of
 * g_string_append_printf() which operates directly on the
 * `GString` buffer.
 *
 * [1]: https://docs.gtk.org/glib/method.String.append_printf.html
 */
__BT_ATTR_FORMAT_PRINTF(2, 3)
int bt_common_g_string_append_printf(GString *str, const char *fmt, ...);

/*
 * Inline, more efficient version of g_string_append() [1].
 *
 * [1]: https://docs.gtk.org/glib/method.String.append.html
 */
static inline
void bt_common_g_string_append(GString *str, const char *s)
{
	gsize len, allocated_len, s_len;

	/* str->len excludes \0. */
	len = str->len;
	/* Exclude \0. */
	allocated_len = str->allocated_len - 1;
	s_len = strlen(s);
	if (G_UNLIKELY(allocated_len < len + s_len)) {
		/* Resize. */
		g_string_set_size(str, len + s_len);
	} else {
		str->len = len + s_len;
	}
	memcpy(str->str + len, s, s_len + 1);
}

/*
 * Inline, more efficient version of g_string_append_c() [1].
 *
 * [1]: https://docs.gtk.org/glib/method.String.append_c.html
 */
static inline
void bt_common_g_string_append_c(GString *str, char c)
{
	gsize len, allocated_len, s_len;

	/* str->len excludes \0. */
	len = str->len;
	/* Exclude \0. */
	allocated_len = str->allocated_len - 1;
	s_len = 1;
	if (G_UNLIKELY(allocated_len < len + s_len)) {
		/* Resize. */
		g_string_set_size(str, len + s_len);
	} else {
		str->len = len + s_len;
	}
	str->str[len] = c;
	str->str[len + 1] = '\0';
}

/*
 * CLOCK VALUE UTILITIES
 * ━━━━━━━━━━━━━━━━━━━━━
 */

/*
 * Nanoseconds per second as `int64_t`.
 */
#define NS_PER_S_I	INT64_C(1000000000)

/*
 * Nanoseconds per second as `uint64_t`.
 */
#define NS_PER_S_U	UINT64_C(1000000000)

/*
 * Sets `*raw_value` to a raw clock value from the ns-from-origin
 * value `ns_from_origin` considering the offset from origin
 * `cc_offset_seconds` seconds and `cc_offset_cycles` cycles and the
 * frequency `cc_freq` Hz.
 *
 * `cc_freq` must be greater than 0 and `raw_value` must not be `NULL`.
 *
 * Returns 0 on success, or -1 on failure.
 *
 * NOTE: This function computes the result using integers, therefore
 * there might be rounding errors when `cc_freq` isn't 1,000,000,000.
 */
static inline
int bt_common_clock_value_from_ns_from_origin(
		int64_t cc_offset_seconds, uint64_t cc_offset_cycles,
		uint64_t cc_freq, int64_t ns_from_origin,
		uint64_t *raw_value)
{
	int ret = 0;
	int64_t offset_in_ns;
	uint64_t value_in_ns;
	uint64_t rem_value_in_ns;
	uint64_t value_periods;
	uint64_t value_period_cycles;
	int64_t ns_to_add;

	BT_ASSERT_DBG(raw_value);

	/* Compute offset part of requested value, in nanoseconds */
	if (!bt_safe_to_mul_int64(cc_offset_seconds, NS_PER_S_I)) {
		ret = -1;
		goto end;
	}

	offset_in_ns = cc_offset_seconds * NS_PER_S_I;

	if (cc_freq == NS_PER_S_U) {
		ns_to_add = (int64_t) cc_offset_cycles;
	} else {
		if (!bt_safe_to_mul_int64((int64_t) cc_offset_cycles,
				NS_PER_S_I)) {
			ret = -1;
			goto end;
		}

		ns_to_add = ((int64_t) cc_offset_cycles * NS_PER_S_I) /
			(int64_t) cc_freq;
	}

	if (!bt_safe_to_add_int64(offset_in_ns, ns_to_add)) {
		ret = -1;
		goto end;
	}

	offset_in_ns += ns_to_add;

	/* Value part in nanoseconds */
	if (ns_from_origin < offset_in_ns) {
		ret = -1;
		goto end;
	}

	/*
	 * `ns_from_origin - offset_in_ns` isn't negative, but may not fit
	 * `int64_t` when `offset_in_ns` is negative: subtract as unsigned
	 * integers (modulo 2^64) to get its exact value.
	 */
	value_in_ns = (uint64_t) ns_from_origin - (uint64_t) offset_in_ns;

	/* Number of whole clock periods in `value_in_ns` */
	value_periods = value_in_ns / NS_PER_S_U;

	/* Remaining nanoseconds in cycles + whole clock periods in cycles */
	rem_value_in_ns = value_in_ns - value_periods * NS_PER_S_U;

	if (value_periods > UINT64_MAX / cc_freq) {
		ret = -1;
		goto end;
	}

	if (!bt_safe_to_mul_uint64(value_periods, cc_freq)) {
		ret = -1;
		goto end;
	}

	value_period_cycles = value_periods * cc_freq;

	if (!bt_safe_to_mul_uint64(cc_freq, rem_value_in_ns)) {
		ret = -1;
		goto end;
	}

	if (!bt_safe_to_add_uint64(cc_freq * rem_value_in_ns / NS_PER_S_U,
			value_period_cycles)) {
		ret = -1;
		goto end;
	}

	*raw_value = cc_freq * rem_value_in_ns / NS_PER_S_U +
		value_period_cycles;

end:
	return ret;
}

/*
 * ENUMERATOR STRING UTILITIES
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━
 */

/*
 * Returns the string of `class_type`.
 */
static inline
const char *bt_common_field_class_type_string(enum bt_field_class_type class_type)
{
	switch (class_type) {
	case BT_FIELD_CLASS_TYPE_BOOL:
		return "BOOL";
	case BT_FIELD_CLASS_TYPE_BIT_ARRAY:
		return "BIT_ARRAY";
	case BT_FIELD_CLASS_TYPE_INTEGER:
		return "INTEGER";
	case BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER:
		return "UNSIGNED_INTEGER";
	case BT_FIELD_CLASS_TYPE_SIGNED_INTEGER:
		return "SIGNED_INTEGER";
	case BT_FIELD_CLASS_TYPE_ENUMERATION:
		return "ENUMERATION";
	case BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION:
		return "UNSIGNED_ENUMERATION";
	case BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION:
		return "SIGNED_ENUMERATION";
	case BT_FIELD_CLASS_TYPE_REAL:
		return "REAL";
	case BT_FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL:
		return "SINGLE_PRECISION_REAL";
	case BT_FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL:
		return "DOUBLE_PRECISION_REAL";
	case BT_FIELD_CLASS_TYPE_STRING:
		return "STRING";
	case BT_FIELD_CLASS_TYPE_STRUCTURE:
		return "STRUCTURE";
	case BT_FIELD_CLASS_TYPE_ARRAY:
		return "ARRAY";
	case BT_FIELD_CLASS_TYPE_STATIC_ARRAY:
		return "STATIC_ARRAY";
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY:
		return "DYNAMIC_ARRAY";
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD:
		return "DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD";
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD:
		return "DYNAMIC_ARRAY_WITH_LENGTH_FIELD";
	case BT_FIELD_CLASS_TYPE_OPTION:
		return "OPTION";
	case BT_FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD:
		return "OPTION_WITHOUT_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_SELECTOR_FIELD:
		return "OPTION_WITH_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD:
		return "OPTION_WITH_BOOL_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_INTEGER_SELECTOR_FIELD:
		return "OPTION_WITH_INTEGER_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD:
		return "OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD:
		return "OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_VARIANT:
		return "VARIANT";
	case BT_FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD:
		return "VARIANT_WITHOUT_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_SELECTOR_FIELD:
		return "VARIANT_WITH_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_INTEGER_SELECTOR_FIELD:
		return "VARIANT_WITH_INTEGER_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD:
		return "VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD:
		return "VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD";
	case BT_FIELD_CLASS_TYPE_BLOB:
		return "BT_FIELD_CLASS_TYPE_BLOB";
	case BT_FIELD_CLASS_TYPE_STATIC_BLOB:
		return "BT_FIELD_CLASS_TYPE_STATIC_BLOB";
	case BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB:
		return "BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB";
	case BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD:
		return "BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD";
	case BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD:
		return "BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD";
	case __BT_FIELD_CLASS_TYPE_BIG_VALUE:
		bt_common_abort ();
	}

	bt_common_abort();
};

/*
 * Returns the string of `base`.
 */
static inline
const char *bt_common_field_class_integer_preferred_display_base_string(enum bt_field_class_integer_preferred_display_base base)
{
	switch (base) {
	case BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_BINARY:
		return "BINARY";
	case BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_OCTAL:
		return "OCTAL";
	case BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_DECIMAL:
		return "DECIMAL";
	case BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_HEXADECIMAL:
		return "HEXADECIMAL";
	}

	bt_common_abort();
}

/*
 * Returns the string of `scope`.
 */
static inline
const char *bt_common_field_path_scope_string(enum bt_field_path_scope scope)
{
	switch (scope) {
	case BT_FIELD_PATH_SCOPE_PACKET_CONTEXT:
		return "PACKET_CONTEXT";
	case BT_FIELD_PATH_SCOPE_EVENT_COMMON_CONTEXT:
		return "EVENT_COMMON_CONTEXT";
	case BT_FIELD_PATH_SCOPE_EVENT_SPECIFIC_CONTEXT:
		return "EVENT_SPECIFIC_CONTEXT";
	case BT_FIELD_PATH_SCOPE_EVENT_PAYLOAD:
		return "EVENT_PAYLOAD";
	}

	bt_common_abort();
}

/*
 * Returns the string of `scope`.
 */
static inline
const char *bt_common_field_location_scope_string(enum bt_field_location_scope scope)
{
	switch (scope) {
	case BT_FIELD_LOCATION_SCOPE_PACKET_CONTEXT:
		return "PACKET_CONTEXT";
	case BT_FIELD_LOCATION_SCOPE_EVENT_COMMON_CONTEXT:
		return "EVENT_COMMON_CONTEXT";
	case BT_FIELD_LOCATION_SCOPE_EVENT_SPECIFIC_CONTEXT:
		return "EVENT_SPECIFIC_CONTEXT";
	case BT_FIELD_LOCATION_SCOPE_EVENT_PAYLOAD:
		return "EVENT_PAYLOAD";
	}

	bt_common_abort();
}

/*
 * Returns the string of `level`.
 */
static inline
const char *bt_common_event_class_log_level_string(
		enum bt_event_class_log_level level)
{
	switch (level) {
	case BT_EVENT_CLASS_LOG_LEVEL_EMERGENCY:
		return "EMERGENCY";
	case BT_EVENT_CLASS_LOG_LEVEL_ALERT:
		return "ALERT";
	case BT_EVENT_CLASS_LOG_LEVEL_CRITICAL:
		return "CRITICAL";
	case BT_EVENT_CLASS_LOG_LEVEL_ERROR:
		return "ERROR";
	case BT_EVENT_CLASS_LOG_LEVEL_WARNING:
		return "WARNING";
	case BT_EVENT_CLASS_LOG_LEVEL_NOTICE:
		return "NOTICE";
	case BT_EVENT_CLASS_LOG_LEVEL_INFO:
		return "INFO";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_SYSTEM:
		return "DEBUG_SYSTEM";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_PROGRAM:
		return "DEBUG_PROGRAM";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_PROCESS:
		return "DEBUG_PROCESS";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_MODULE:
		return "DEBUG_MODULE";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_UNIT:
		return "DEBUG_UNIT";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_FUNCTION:
		return "DEBUG_FUNCTION";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG_LINE:
		return "DEBUG_LINE";
	case BT_EVENT_CLASS_LOG_LEVEL_DEBUG:
		return "DEBUG";
	}

	bt_common_abort();
};

/*
 * Returns the string of `type`.
 */
static inline
const char *bt_common_value_type_string(enum bt_value_type type)
{
	switch (type) {
	case BT_VALUE_TYPE_NULL:
		return "NULL";
	case BT_VALUE_TYPE_BOOL:
		return "BOOL";
	case BT_VALUE_TYPE_INTEGER:
		return "INTEGER";
	case BT_VALUE_TYPE_UNSIGNED_INTEGER:
		return "UNSIGNED_INTEGER";
	case BT_VALUE_TYPE_SIGNED_INTEGER:
		return "SIGNED_INTEGER";
	case BT_VALUE_TYPE_REAL:
		return "REAL";
	case BT_VALUE_TYPE_STRING:
		return "STRING";
	case BT_VALUE_TYPE_ARRAY:
		return "ARRAY";
	case BT_VALUE_TYPE_MAP:
		return "MAP";
	}

	bt_common_abort();
};

/*
 * Returns the string of `path`.
 *
 * `path` must not be `NULL`.
 */
static inline
GString *bt_common_field_path_string(struct bt_field_path *path)
{
	GString *str = g_string_new(NULL);
	uint64_t i;

	BT_ASSERT_DBG(path);

	if (!str) {
		goto end;
	}

	g_string_append_printf(str, "[%s", bt_common_field_path_scope_string(
		bt_field_path_get_root_scope(path)));

	for (i = 0; i < bt_field_path_get_item_count(path); i++) {
		const struct bt_field_path_item *fp_item =
			bt_field_path_borrow_item_by_index_const(path, i);

		switch (bt_field_path_item_get_type(fp_item)) {
		case BT_FIELD_PATH_ITEM_TYPE_INDEX:
			g_string_append_printf(str, ", %" PRIu64,
				bt_field_path_item_index_get_index(fp_item));
			break;
		case BT_FIELD_PATH_ITEM_TYPE_CURRENT_ARRAY_ELEMENT:
			g_string_append(str, ", <CUR>");
			break;
		default:
			bt_common_abort();
		}
	}

	g_string_append(str, "]");

end:
	return str;
}

/*
 * Returns the string of `level`.
 */
static inline
const char *bt_common_logging_level_string(
		enum bt_logging_level level)
{
	switch (level) {
	case BT_LOGGING_LEVEL_TRACE:
		return "TRACE";
	case BT_LOGGING_LEVEL_DEBUG:
		return "DEBUG";
	case BT_LOGGING_LEVEL_INFO:
		return "INFO";
	case BT_LOGGING_LEVEL_WARNING:
		return "WARNING";
	case BT_LOGGING_LEVEL_ERROR:
		return "ERROR";
	case BT_LOGGING_LEVEL_FATAL:
		return "FATAL";
	case BT_LOGGING_LEVEL_NONE:
		return "NONE";
	}

	bt_common_abort();
};

/*
 * Returns the string of `status`, one of the `BT_FUNC_STATUS_*`
 * definitions of `common/func-status.h`.
 */
static inline
const char *bt_common_func_status_string(int status)
{
	switch (status) {
	case BT_FUNC_STATUS_OVERFLOW_ERROR:
		return "OVERFLOW";
	case BT_FUNC_STATUS_MEMORY_ERROR:
		return "MEMORY_ERROR";
	case BT_FUNC_STATUS_USER_ERROR:
		return "USER_ERROR";
	case BT_FUNC_STATUS_ERROR:
		return "ERROR";
	case BT_FUNC_STATUS_OK:
		return "OK";
	case BT_FUNC_STATUS_END:
		return "END";
	case BT_FUNC_STATUS_NOT_FOUND:
		return "NOT_FOUND";
	case BT_FUNC_STATUS_INTERRUPTED:
		return "INTERRUPTED";
	case BT_FUNC_STATUS_NO_MATCH:
		return "NO_MATCH";
	case BT_FUNC_STATUS_AGAIN:
		return "AGAIN";
	case BT_FUNC_STATUS_UNKNOWN_OBJECT:
		return "UNKNOWN_OBJECT";
	}

	bt_common_abort();
}

/*
 * Returns the string of `type`.
 */
static inline
const char *bt_common_component_class_type_string(
		enum bt_component_class_type type)
{
	switch (type) {
	case BT_COMPONENT_CLASS_TYPE_SOURCE:
		return "SOURCE";
	case BT_COMPONENT_CLASS_TYPE_SINK:
		return "SINK";
	case BT_COMPONENT_CLASS_TYPE_FILTER:
		return "FILTER";
	}

	bt_common_abort();
}

/*
 * Returns the string of `type`.
 */
static inline
const char *bt_common_message_type_string(enum bt_message_type type)
{
	switch (type) {
	case BT_MESSAGE_TYPE_STREAM_BEGINNING:
		return "STREAM_BEGINNING";
	case BT_MESSAGE_TYPE_STREAM_END:
		return "STREAM_END";
	case BT_MESSAGE_TYPE_EVENT:
		return "EVENT";
	case BT_MESSAGE_TYPE_PACKET_BEGINNING:
		return "PACKET_BEGINNING";
	case BT_MESSAGE_TYPE_PACKET_END:
		return "PACKET_END";
	case BT_MESSAGE_TYPE_DISCARDED_EVENTS:
		return "DISCARDED_EVENTS";
	case BT_MESSAGE_TYPE_DISCARDED_PACKETS:
		return "DISCARDED_PACKETS";
	case BT_MESSAGE_TYPE_MESSAGE_ITERATOR_INACTIVITY:
		return "MESSAGE_ITERATOR_INACTIVITY";
	}

	bt_common_abort();
}

#ifdef __cplusplus
}
#endif

#endif /* BABELTRACE_COMMON_COMMON_H */
