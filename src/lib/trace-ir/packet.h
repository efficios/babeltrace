/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2016-2018 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_LIB_TRACE_IR_PACKET_H
#define BABELTRACE_LIB_TRACE_IR_PACKET_H

#include <stdbool.h>
#include "common/object-struct.h"

#include "field.h"

struct bt_packet {
	struct bt_object base;
	struct bt_field_structure *context_field;
	struct bt_stream *stream;
	BT_IF_DEV_MODE(bool frozen);
};

#ifdef BT_DEV_MODE
void bt_packet_set_is_frozen(const struct bt_packet *packet, bool is_frozen);
#else
# define bt_packet_set_is_frozen(_packet, _is_frozen)
#endif /* BT_DEV_MODE */

struct bt_packet *bt_packet_new(struct bt_stream *stream);

void bt_packet_recycle(struct bt_packet *packet);

void bt_packet_destroy(struct bt_packet *packet);

#endif /* BABELTRACE_LIB_TRACE_IR_PACKET_H */
