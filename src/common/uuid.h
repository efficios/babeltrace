/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (C) 2019 Michael Jeanson <mjeanson@efficios.com>
 */

#ifndef BABELTRACE_COMMON_UUID_H
#define BABELTRACE_COMMON_UUID_H

/*
 * UUID API (C)
 * ━━━━━━━━━━━━
 * If you're writing C++ code, use `cpp-common/bt2c/uuid.hpp` instead.
 *
 * This file offers a C API to parse and generate UUIDs [1].
 *
 * The type `bt_uuid_t` is a simple array of `BT_UUID_LEN` bytes to
 * contain a UUID.
 *
 * Generate a new UUID with bt_uuid_generate().
 *
 * Parse an existing UUID with bt_uuid_from_str()
 * and bt_uuid_from_c_str().
 *
 * Convert a UUID to its textual representation with bt_uuid_to_str().
 *
 * Use `BT_UUID_FMT` and BT_UUID_FMT_VALUES() to format a UUID with a
 * printf(3)-style function.
 *
 * Compare UUIDs with bt_uuid_compare().
 *
 * Copy a UUID with bt_uuid_copy().
 *
 * [1]: https://en.wikipedia.org/wiki/Universally_unique_identifier
 */

#include <inttypes.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Length of the textual representation of a UUID, excluding a
 * terminating null character.
 */
#define BT_UUID_STR_LEN 36 /* Excludes final \0 */

/*
 * Length (number of bytes) of a binary UUID.
 */
#define BT_UUID_LEN 16

/* Binary UUID type */
typedef uint8_t bt_uuid_t[BT_UUID_LEN];

/*
 * Partial printf(3)-style format string to format a binary UUID.
 *
 * Use this in combination with BT_UUID_FMT_VALUES(), for example:
 *
 *     printf("Hey %s, here's my UUID: " BT_UUID_FMT,
 *            name, BT_UUID_FMT_VALUES(my_uuid));
 */
#define BT_UUID_FMT \
	"%02" SCNx8 "%02" SCNx8 "%02" SCNx8 "%02" SCNx8 "-%02" SCNx8 \
	"%02" SCNx8 "-%02" SCNx8 "%02" SCNx8 "-%02" SCNx8 "%02" SCNx8 \
	"-%02" SCNx8 "%02" SCNx8 "%02" SCNx8 "%02" SCNx8 "%02" SCNx8 \
	"%02" SCNx8

/*
 * Expands to `BT_UUID_LEN` individual arguments, the `BT_UUID_LEN`
 * bytes of the UUID `uuid` (type `bt_uuid_t`).
 *
 * See `BT_UUID_FMT` for usage.
 */
#define BT_UUID_FMT_VALUES(uuid) \
	(uuid)[0], (uuid)[1], (uuid)[2], (uuid)[3], (uuid)[4], (uuid)[5], \
	(uuid)[6], (uuid)[7], (uuid)[8], (uuid)[9], (uuid)[10], (uuid)[11], \
	(uuid)[12], (uuid)[13], (uuid)[14], (uuid)[15]

/*
 * Generates a new UUID, writing it to `uuid_out`.
 *
 * `uuid_out` must not be `NULL`.
 */
void bt_uuid_generate(bt_uuid_t uuid_out);

/*
 * Writes the textual representation of `uuid_in` to `*str_out`.
 *
 * Preconditions:
 *
 * • `uuid_in` is not `NULL`.
 *
 * • `str_out` is not `NULL`.
 *
 * • `str_out` points to a buffer of at least
 *   `BT_UUID_STR_LEN` + 1 bytes.
 *
 * See also `BT_UUID_FMT` and BT_UUID_FMT_VALUES().
 */
void bt_uuid_to_str(const bt_uuid_t uuid_in, char *str_out);

/*
 * Decodes the C string `str` containing the textual representation of a
 * UUID into `uuid_out`.
 *
 * Neither `str` nor `uuid_out` may be `NULL`.
 *
 * Returns 0 on success, or -1 if `str` doesn't contain a valid textual
 * representation of UUID.
 *
 * See also bt_uuid_from_str().
 */
int bt_uuid_from_c_str(const char *str, bt_uuid_t uuid_out);

/*
 * Decodes the string between `begin` and `end` (excluded) containing
 * the textual representation of a UUID into `uuid_out`.
 *
 * Preconditions:
 *
 * • `begin` is not `NULL`.
 * • `end` is not `NULL`.
 * • `begin` ≤ `end`.
 * • `uuid_out` is not `NULL`.
 *
 * Returns 0 on success, or -1 if the string between `begin` and `end`
 * doesn't contain a valid textual representation of UUID.
 *
 * See also bt_uuid_from_c_str().
 */
int bt_uuid_from_str(const char *begin, const char *end, bt_uuid_t uuid_out);

/*
 * Compares the UUIDs `uuid_a` and `uuid_b`, returning:
 *
 * Negative value:
 *     `uuid_a` is less than `uuid_b`.
 *
 * 0:
 *     `uuid_a` is equal to `uuid_b`.
 *
 * Positive value:
 *     `uuid_a` is greater than `uuid_b`.
 *
 * Neither `uuid_a` nor `uuid_b` may be `NULL`.
 */
int bt_uuid_compare(const bt_uuid_t uuid_a, const bt_uuid_t uuid_b);

/*
 * Copies the UUID `uuid_src` into `uuid_dest`.
 *
 * Neither `uuid_dest` nor `uuid_src` may be `NULL`.
 */
void bt_uuid_copy(bt_uuid_t uuid_dest, const bt_uuid_t uuid_src);

#ifdef __cplusplus
}
#endif

#endif /* BABELTRACE_COMMON_UUID_H */
