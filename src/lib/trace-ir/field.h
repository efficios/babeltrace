/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2017-2018 Philippe Proulx <pproulx@efficios.com>
 * Copyright 2013, 2014 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 */

#ifndef BABELTRACE_LIB_TRACE_IR_FIELD_H
#define BABELTRACE_LIB_TRACE_IR_FIELD_H

#include "common/object-struct.h"
#include <stdint.h>
#include <stdbool.h>
#include <glib.h>
#include "common/assert.h"

#include "field-class.h"

struct bt_field;

typedef struct bt_field *(* bt_field_create_func)(struct bt_field_class *);
typedef void (*bt_field_method_set_is_frozen)(struct bt_field *, bool);
typedef bool (*bt_field_method_is_set)(const struct bt_field *);
typedef void (*bt_field_method_reset)(struct bt_field *);

struct bt_field_methods {
	BT_IF_DEV_MODE(bt_field_method_set_is_frozen set_is_frozen);
	bt_field_method_is_set is_set;
	bt_field_method_reset reset;
};

struct bt_field {
	struct bt_object base;

	/* Owned by this */
	struct bt_field_class *class;

	/* Virtual table for slow path (dev mode) operations */
	struct bt_field_methods *methods;

	/*
	 * If this field is a child of a structure or variant field:
	 *
	 *  ‣ `parent` is the structure or variant field
	 *  ‣ `index_in_array` is unspecified
	 *
	 * Otherwise, if this field is an element of an array field:
	 *
	 *  ‣ `parent` is the array field
	 *  ‣ `index_in_array` is the index of this field in its parent
	 *
	 * Otherwise, `parent` is `NULL` and `index_in_array` is unspecified.
	 */
	struct bt_field *parent;
	uint64_t index_in_array;

	bool is_set;
	BT_IF_DEV_MODE(bool frozen);
};

struct bt_field_bool {
	struct bt_field common;
	bool value;
};

struct bt_field_bit_array {
	struct bt_field common;
	uint64_t value_as_int;
};

struct bt_field_integer {
	struct bt_field common;

	union {
		uint64_t u;
		int64_t i;
	} value;
};

struct bt_field_real {
	struct bt_field common;
	double value;
};

struct bt_field_structure {
	struct bt_field common;

	/* Array of `struct bt_field *`, owned by this */
	GPtrArray *fields;

	/*
	 * `BT_FIELD_LOCATION_SCOPE_INVALID` if this structure field is not
	 * used as the root of a scope, else indicates which scope it is
	 * the root of.
	 *
	 * When valid, the union below points back to the owning event or
	 * packet:
	 *
	 *  ‣ `event` for event common context, event specific context
	 *    and event payload scopes
	 *  ‣ `packet` for the packet context scope
	 */
	enum bt_field_location_scope scope;

	union {
		const struct bt_event *event;
		const struct bt_packet *packet;
	};
};

struct bt_field_option {
	struct bt_field common;

	/* Owned by this */
	struct bt_field *content_field;

	/* Weak: equal to `content_field` above or `NULL` */
	struct bt_field *selected_field;
};

struct bt_field_variant {
	struct bt_field common;

	/* Weak: belongs to `fields` below */
	struct bt_field *selected_field;

	/* Index of currently selected field */
	uint64_t selected_index;

	/* Array of `struct bt_field *`, owned by this */
	GPtrArray *fields;
};

struct bt_field_blob {
	struct bt_field common;

	uint64_t length;
	uint8_t *data;
};

struct bt_field_array {
	struct bt_field common;

	/* Array of `struct bt_field *`, owned by this */
	GPtrArray *fields;

	/* Current effective length */
	uint64_t length;
};

struct bt_field_string {
	struct bt_field common;
	GArray *buf;
	uint64_t length;
};

#ifdef BT_DEV_MODE
# define bt_field_set_is_frozen		_bt_field_set_is_frozen
# define bt_field_is_set		_bt_field_is_set
# define bt_field_reset			_bt_field_reset
# define bt_field_set_single		_bt_field_set_single
#else
# define bt_field_set_is_frozen(_field, _is_frozen)
# define bt_field_is_set(_field)	(BT_FALSE)
# define bt_field_reset(_field)
# define bt_field_set_single(_field, _val)
#endif

void _bt_field_set_is_frozen(const struct bt_field *field, bool is_frozen);

static inline
void _bt_field_reset(const struct bt_field *field)
{
	BT_ASSERT_DBG(field);
	BT_ASSERT_DBG(field->methods->reset);
	field->methods->reset((void *) field);
}

static inline
void _bt_field_set_single(struct bt_field *field, bool value)
{
	BT_ASSERT_DBG(field);
	field->is_set = value;
}

static inline
bt_bool _bt_field_is_set(const struct bt_field *field)
{
	bt_bool is_set = BT_FALSE;

	if (!field) {
		goto end;
	}

	BT_ASSERT_DBG(field->methods->is_set);
	is_set = field->methods->is_set(field);

end:
	return is_set;
}

struct bt_field *bt_field_create(struct bt_field_class *class);

void bt_field_destroy(struct bt_field *field);

#endif /* BABELTRACE_LIB_TRACE_IR_FIELD_H */
