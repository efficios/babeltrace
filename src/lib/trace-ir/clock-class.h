/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2017-2018 Philippe Proulx <pproulx@efficios.com>
 * Copyright 2013, 2014 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 */

#ifndef BABELTRACE_LIB_TRACE_IR_CLOCK_CLASS_H
#define BABELTRACE_LIB_TRACE_IR_CLOCK_CLASS_H

#include "common/object-struct.h"
#include "common/common.h"
#include "lib/object-pool.h"
#include "lib/property.h"
#include "common/uuid.h"
#include "common/assert.h"
#include <stdbool.h>
#include <stdint.h>
#include <glib.h>

#include "common/func-status.h"

struct bt_clock_class {
	struct bt_object base;

	/* Effective MIP version for this clock class */
	uint64_t mip_version;

	/* Owned by this */
	struct bt_value *user_attributes;

	gchar *ns;
	gchar *name;
	gchar *uid;
	gchar *description;

	uint64_t frequency;
	struct bt_property_uint precision;
	struct bt_property_uint accuracy;
	int64_t offset_seconds;
	uint64_t offset_cycles;

	struct {
		bt_uuid_t uuid;

		/* NULL or `uuid` above */
		bt_uuid value;
	} uuid;

	enum {
		CLOCK_ORIGIN_KIND_UNIX_EPOCH = 0,
		CLOCK_ORIGIN_KIND_UNKNOWN,
		CLOCK_ORIGIN_KIND_CUSTOM,
	} origin_kind;

	struct {
		gchar *ns;
		gchar *name;
		gchar *uid;
	} custom_origin;

	/*
	 * This is computed every time you call
	 * bt_clock_class_set_frequency() or
	 * bt_clock_class_set_offset(), as well as initially. It is the
	 * base offset in nanoseconds including both `offset_seconds`
	 * and `offset_cycles` above in the result. It is used to
	 * accelerate future calls to
	 * bt_clock_snapshot_get_ns_from_origin() and
	 * bt_clock_class_cycles_to_ns_from_origin().
	 *
	 * `overflows` is true if the base offset cannot be computed
	 * because of an overflow.
	 */
	struct {
		int64_t value_ns;
		bool overflows;
	} base_offset;

	/* Pool of `struct bt_clock_snapshot *` */
	struct bt_object_pool cs_pool;

	BT_IF_DEV_MODE(bool frozen);
};

#ifdef BT_DEV_MODE
void bt_clock_class_freeze(const struct bt_clock_class *clock_class);
#else
# define bt_clock_class_freeze(_cc)
#endif

bt_bool bt_clock_class_is_valid(struct bt_clock_class *clock_class);

static inline
int bt_clock_class_clock_value_from_ns_from_origin(
		struct bt_clock_class *cc, int64_t ns_from_origin,
		uint64_t *raw_value)
{
	BT_ASSERT_DBG(cc);
	return bt_common_clock_value_from_ns_from_origin(cc->offset_seconds,
		cc->offset_cycles, cc->frequency, ns_from_origin,
		raw_value) ? BT_FUNC_STATUS_OVERFLOW_ERROR : BT_FUNC_STATUS_OK;
}

#endif /* BABELTRACE_LIB_TRACE_IR_CLOCK_CLASS_H */
