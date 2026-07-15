/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2017-2018 Philippe Proulx <pproulx@efficios.com>
 * Copyright 2013, 2014 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 */

#ifndef BABELTRACE_LIB_TRACE_IR_STREAM_CLASS_H
#define BABELTRACE_LIB_TRACE_IR_STREAM_CLASS_H

#include "common/assert.h"
#include "common/object.h"
#include <glib.h>
#include <stdbool.h>

#include "field-class.h"

struct bt_stream_class {
	struct bt_object base;

	/* Owned by this */
	struct bt_value *user_attributes;

	gchar *ns;
	gchar *name;
	gchar *uid;

	uint64_t id;
	bool assigns_automatic_event_class_id;
	bool assigns_automatic_stream_id;
	bool supports_packets;
	bool packets_have_beginning_default_clock_snapshot;
	bool packets_have_end_default_clock_snapshot;
	bool supports_discarded_events;
	bool supports_discarded_packets;
	bool discarded_events_have_default_clock_snapshots;
	bool discarded_packets_have_default_clock_snapshots;
	struct bt_field_class_structure *packet_context_fc;
	struct bt_field_class_structure *event_common_context_fc;
	struct bt_clock_class *default_clock_class;

	/* Array of `struct bt_event_class *` */
	GPtrArray *event_classes;

	BT_IF_DEV_MODE(bool frozen);
};

#ifdef BT_DEV_MODE
void bt_stream_class_freeze(const struct bt_stream_class *stream_class);
#else
# define bt_stream_class_freeze(_sc)
#endif

static inline
struct bt_trace_class *bt_stream_class_borrow_trace_class_inline(
		const struct bt_stream_class *stream_class)
{
	BT_ASSERT_DBG(stream_class);
	return (void *) bt_object_borrow_parent(&stream_class->base);
}

#endif /* BABELTRACE_LIB_TRACE_IR_STREAM_CLASS_H */
