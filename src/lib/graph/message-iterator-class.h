/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2017-2018 Philippe Proulx <pproulx@efficios.com>
 * Copyright 2015 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 */

#ifndef BABELTRACE_LIB_GRAPH_MESSAGE_ITERATOR_CLASS_H
#define BABELTRACE_LIB_GRAPH_MESSAGE_ITERATOR_CLASS_H

#include <stdbool.h>
#include <glib.h>
#include <babeltrace2/babeltrace.h>
#include "common/macros.h"
#include "common/object-struct.h"

struct bt_message_iterator_class {
	struct bt_object base;
	BT_IF_DEV_MODE(bool frozen);

	struct {
		bt_message_iterator_class_initialize_method initialize;
		bt_message_iterator_class_finalize_method finalize;
		bt_message_iterator_class_next_method next;
		bt_message_iterator_class_seek_ns_from_origin_method seek_ns_from_origin;
		bt_message_iterator_class_seek_beginning_method seek_beginning;
		bt_message_iterator_class_can_seek_ns_from_origin_method can_seek_ns_from_origin;
		bt_message_iterator_class_can_seek_beginning_method can_seek_beginning;
	} methods;
};

#ifdef BT_DEV_MODE
void bt_message_iterator_class_freeze(
		const struct bt_message_iterator_class *message_iterator_class);
#else
# define bt_message_iterator_class_freeze(_cls)
#endif

#endif /* BABELTRACE_LIB_GRAPH_MESSAGE_ITERATOR_CLASS_H */
