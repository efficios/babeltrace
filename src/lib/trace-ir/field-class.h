/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2017-2018 Philippe Proulx <pproulx@efficios.com>
 * Copyright 2013, 2014 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 */

#ifndef BABELTRACE_LIB_TRACE_IR_FIELD_CLASS_H
#define BABELTRACE_LIB_TRACE_IR_FIELD_CLASS_H

#include "common/macros.h"
#include "common/object-struct.h"
#include <stdbool.h>
#include <stdint.h>
#include <glib.h>
#include <babeltrace2/babeltrace.h>

#define BT_FIELD_CLASS_ENUM_MAPPING_AT_INDEX(_fc, _index)		\
	(&bt_g_array_index(((struct bt_field_class_enumeration *) (_fc))->mappings, \
		struct bt_field_class_enumeration_mapping, (_index)))

#define BT_FIELD_CLASS_ENUM_MAPPING_RANGE_AT_INDEX(_mapping, _index)	\
	(&bt_g_array_index((_mapping)->ranges,				\
		struct bt_field_class_enumeration_mapping_range, (_index)))

#define BT_FIELD_LOCATION_SCOPE_INVALID -1

enum field_xref_kind {
	/*
	 * Start at 1 to be able to differentiate a zero-initialized field from
	 * an initialized field.
	 */
	FIELD_XREF_KIND_PATH = 1,
	FIELD_XREF_KIND_LOCATION,
};

struct bt_field_class {
	struct bt_object base;
	enum bt_field_class_type type;
	BT_IF_DEV_MODE(bool frozen);

	/* Owned by this */
	struct bt_value *user_attributes;

	/*
	 * If this field class is a child of a structure or variant field class:
	 *
	 *  ‣ `parent` is the structure or variant field class
	 *  ‣ `index_in_parent` is the index of this field class in its parent
	 *
	 * Otherwise, if this field class is used as the element field class of
	 * an array field class or the content field class of an option field class:
	 *
	 *  ‣ `parent` is the array or option field class
	 *  ‣ `index_in_parent` is unspecified
	 *
	 * Otherwise, `parent` is `NULL` and `index_in_parent` is unspecified.
	 */
	const struct bt_field_class *parent;
	uint64_t index_in_parent;

	/* Effective MIP version for this field class */
	uint64_t mip_version;

	/* Trace class this field class was created from (weak). */
	const struct bt_trace_class *trace_class;
};

struct bt_field_class_bool {
	struct bt_field_class common;
};

struct bt_field_class_bit_array_flag {
	/* Owned by this */
	gchar *label;

	/* Strong reference */
	const bt_integer_range_set_unsigned *range_set;

	/*
	 * Mask to apply to the field's value to determine if this flag is
	 * active.
	 */
	uint64_t mask;
};

struct bt_field_class_bit_array {
	struct bt_field_class common;
	uint64_t length;

	/* Array of `bt_field_class_bit_array_flag`, owned by this */
	GPtrArray *flags;

	/*
	 * This is an array of `const char *` which acts as a temporary
	 * (potentially growing) buffer for
	 * bt_field_class_bit_array_get_active_flag_labels_for_value_as_integer().
	 *
	 * The actual strings are owned by the flags above.
	 */
	GPtrArray *label_buf;
};

struct bt_field_class_integer {
	struct bt_field_class common;

	/*
	 * Value range of fields built from this integer field class:
	 * this is an equivalent integer size in bits. More formally,
	 * `range` is `n` in:
	 *
	 * Unsigned range: [0, 2^n - 1]
	 * Signed range: [-2^(n - 1), 2^(n - 1) - 1]
	 */
	uint64_t range;

	/* Hints (bitwise OR) */
	uint64_t hints;

	enum bt_field_class_integer_preferred_display_base base;
};

struct bt_field_class_enumeration_mapping {
	GString *label;

	/* Owner by this */
	const struct bt_integer_range_set *range_set;
};

struct bt_field_class_enumeration_unsigned_mapping;
struct bt_field_class_enumeration_signed_mapping;

struct bt_field_class_enumeration {
	struct bt_field_class_integer common;

	/* Array of `struct bt_field_class_enumeration_mapping *` */
	GArray *mappings;

	/*
	 * This is an array of `const char *` which acts as a temporary
	 * (potentially growing) buffer for
	 * bt_field_class_enumeration_unsigned_get_mapping_labels_for_value()
	 * and
	 * bt_field_class_enumeration_signed_get_mapping_labels_for_value().
	 *
	 * The actual strings are owned by the mappings above.
	 */
	GPtrArray *label_buf;
};

struct bt_field_class_real {
	struct bt_field_class common;
};

struct bt_field_class_string {
	struct bt_field_class common;
};

/* A named field class is a (name, field class) pair */
struct bt_named_field_class {
	/* MIP > 0: `NULL` if not set */
	GString *name;

	/* Owned by this */
	struct bt_value *user_attributes;

	/* Owned by this */
	struct bt_field_class *fc;

	BT_IF_DEV_MODE(bool frozen);
};

struct bt_field_class_structure_member;
struct bt_field_class_variant_option;
struct bt_field_class_variant_with_selector_field_integer_unsigned_option;
struct bt_field_class_variant_with_selector_field_integer_signed_option;

struct bt_field_class_named_field_class_container {
	struct bt_field_class common;

	/*
	 * Key: `const char *`, not owned by this (owned by named field
	 * class objects contained in `named_fcs` below).
	 *
	 * MIP > 0: the size of this hash table may be less than the
	 * size of `named_fcs` below because, for a variant field class,
	 * its option names are optional.
	 */
	GHashTable *name_to_index;

	/* Array of `struct bt_named_field_class *` */
	GPtrArray *named_fcs;
};

struct bt_field_class_structure {
	struct bt_field_class_named_field_class_container common;

	/*
	 * Set to a valid enumeration value if this structure field class
	 * is used as the root of a scope, else
	 * `BT_FIELD_LOCATION_SCOPE_INVALID`.
	 */
	enum bt_field_location_scope scope;

	union {
		/*
		 * Used if `scope` is one of:
		 *
		 *  ‣ `BT_FIELD_LOCATION_SCOPE_PACKET_CONTEXT`
		 *  ‣ `BT_FIELD_LOCATION_SCOPE_EVENT_COMMON_CONTEXT`
		 */
		const struct bt_stream_class *stream_class;

		/*
		 * Used if `scope` is one of:
		 *
		 *  ‣ `BT_FIELD_LOCATION_SCOPE_EVENT_SPECIFIC_CONTEXT`
		 *  ‣ `BT_FIELD_LOCATION_SCOPE_EVENT_PAYLOAD`
		 */
		const struct bt_event_class *event_class;
	};
};

struct bt_field_class_array {
	struct bt_field_class common;

	/* Owned by this */
	struct bt_field_class *element_fc;
};

struct bt_field_class_array_static {
	struct bt_field_class_array common;
	uint64_t length;
};

struct bt_field_class_array_dynamic {
	struct bt_field_class_array common;

	/* Used with BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD */
	struct {
		enum field_xref_kind xref_kind;

		union {
			/* Used with FIELD_XREF_KIND_PATH */
			struct {
				/* Owned by this */
				struct bt_field_class *class;

				/* Owned by this */
				struct bt_field_path *path;
			} path;

			/* Used with FIELD_XREF_KIND_LOCATION, owned by this */
			const struct bt_field_location *location;
		};
	} length_field;
};

struct bt_field_class_option {
	struct bt_field_class common;

	/* Owned by this */
	struct bt_field_class *content_fc;
};

struct bt_field_class_option_with_selector_field {
	struct bt_field_class_option common;

	enum field_xref_kind selector_field_xref_kind;

	union {
		/* Used with FIELD_XREF_KIND_PATH */
		struct {
			/* Owned by this */
			struct bt_field_class *class;

			/* Owned by this */
			struct bt_field_path *path;
		} path;

		/* Used with FIELD_XREF_KIND_LOCATION, owned by this */
		const struct bt_field_location *location;
	} selector_field;
};

struct bt_field_class_option_with_selector_field_bool {
	struct bt_field_class_option_with_selector_field common;

	/* Owned by this */
	bool sel_is_reversed;
};

struct bt_field_class_option_with_selector_field_integer {
	struct bt_field_class_option_with_selector_field common;

	/* Owned by this */
	const struct bt_integer_range_set *range_set;
};

/* Variant FC (with selector) option: named field class + range set */
struct bt_field_class_variant_with_selector_field_option {
	struct bt_named_field_class common;

	/* Owned by this */
	const struct bt_integer_range_set *range_set;
};

struct bt_field_class_variant {
	/*
	 * Depending on the variant field class type, the contained
	 * named field classes are of type
	 * `struct bt_named_field_class *` if the variant field class
	 * doesn't have a selector, or
	 * `struct bt_field_class_variant_with_selector_field_option *`
	 * if it has.
	 */
	struct bt_field_class_named_field_class_container common;
};

struct bt_field_class_variant_with_selector_field {
	struct bt_field_class_variant common;

	enum field_xref_kind selector_field_xref_kind;

	union {
		/* Used with FIELD_XREF_KIND_PATH */
		struct {
			/*
			* Owned by this, but never dereferenced: only use to find it
			* elsewhere.
			*/
			const struct bt_field_class *class;

			/* Owned by this */
			struct bt_field_path *path;
		} path;

		/* Used with FIELD_XREF_KIND_LOCATION, owned by this */
		const struct bt_field_location *location;
	} selector_field;
};

struct bt_field_class_blob {
	struct bt_field_class common;

	GString *media_type;
};

struct bt_field_class_blob_static {
	struct bt_field_class_blob common;
	uint64_t length;
};

struct bt_field_class_blob_dynamic {
	struct bt_field_class_blob common;
	const struct bt_field_location *length_fl;
};

#ifdef BT_DEV_MODE
void bt_field_class_freeze(const struct bt_field_class *field_class);
#else
# define bt_field_class_freeze(_fc)	((void) _fc)
#endif

#ifdef BT_DEV_MODE
void bt_named_field_class_freeze(const struct bt_named_field_class *named_fc);
#else
# define bt_named_field_class_freeze(_named_fc)	((void) _named_fc)
#endif

void bt_field_class_struct_mark_scope_root(
		struct bt_field_class_structure *struct_fc,
		enum bt_field_location_scope scope,
		const struct bt_stream_class *stream_class,
		const struct bt_event_class *event_class,
		const char *api_func);

const char *field_class_name_in_parent(const struct bt_field_class *fc);

bool is_named_container_field_class(const struct bt_field_class *field_class);

#endif /* BABELTRACE_LIB_TRACE_IR_FIELD_CLASS_H */
