/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2018 Philippe Proulx <pproulx@efficios.com>
 */

#define BT_LOG_TAG "LIB/LIB-LOGGING"
#include "lib/logging.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <wchar.h>
#include <glib.h>
#include "common/common.h"
#include "so-handle/so-handle.h"
#include "common/uuid.h"
#include <babeltrace2/babeltrace.h>

#include "logging.h"
#include "value.h"
#include "integer-range-set.h"
#include "object-pool.h"
#include "graph/interrupter.h"
#include "graph/component-class.h"
#include "graph/component.h"
#include "graph/connection.h"
#include "graph/graph.h"
#include "graph/iterator.h"
#include "graph/message/discarded-items.h"
#include "graph/message/event.h"
#include "graph/message/message.h"
#include "graph/message/packet.h"
#include "graph/message/stream.h"
#include "graph/port.h"
#include "plugin/plugin.h"
#include "plugin/plugin-provider.h"
#include "trace-ir/clock-class.h"
#include "trace-ir/clock-snapshot.h"
#include "trace-ir/event-class.h"
#include "trace-ir/event.h"
#include "trace-ir/field-class.h"
#include "trace-ir/field.h"
#include "trace-ir/field-location.h"
#include "trace-ir/field-path.h"
#include "trace-ir/packet.h"
#include "trace-ir/stream-class.h"
#include "trace-ir/stream.h"
#include "trace-ir/trace-class.h"
#include "trace-ir/trace.h"
#include "error.h"

#define LIB_LOGGING_BUF_SIZE	(4096 * 4)

static __thread char lib_logging_buf[LIB_LOGGING_BUF_SIZE];

#define BUF_APPEND(_fmt, ...)						\
	do {								\
		int _count;						\
		size_t _size = LIB_LOGGING_BUF_SIZE -			\
				(size_t) (*buf_ch - lib_logging_buf);	\
		_count = snprintf(*buf_ch, _size, (_fmt), __VA_ARGS__);	\
		BT_ASSERT(_count >= 0);					\
		*buf_ch += MIN(_count, _size);				\
		if (*buf_ch >= lib_logging_buf + LIB_LOGGING_BUF_SIZE - 1) { \
			return;						\
		}							\
	} while (0)

#define BUF_APPEND_UUID(_uuid)						\
	do {								\
		BUF_APPEND(", %suuid=", prefix);			\
		format_uuid(buf_ch, (_uuid));				\
	} while (0)

#define PRFIELD(_expr)	prefix, (_expr)

#define PRFIELD_GSTRING(_expr)	PRFIELD((_expr) ? (_expr)->str : NULL)

#define TMP_PREFIX_LEN 128
#define SET_TMP_PREFIX(_prefix2)					\
	do {								\
		int snprintf_ret =					\
			snprintf(tmp_prefix, TMP_PREFIX_LEN - 1, "%s%s", \
				prefix, (_prefix2));			\
									\
		if (snprintf_ret < 0 || snprintf_ret >= TMP_PREFIX_LEN - 1) { \
			bt_common_abort();					\
		}							\
									\
		tmp_prefix[TMP_PREFIX_LEN - 1] = '\0';			\
	} while (0)

static inline void format_component(char **buf_ch, bool extended,
		const char *prefix, const struct bt_component *component);

static inline void format_port(char **buf_ch, bool extended,
		const char *prefix, const struct bt_port *port);

static inline void format_connection(char **buf_ch, bool extended,
		const char *prefix, const struct bt_connection *connection);

static inline void format_clock_snapshot(char **buf_ch, bool extended,
		const char *prefix, const struct bt_clock_snapshot *clock_snapshot);

static inline void format_field_path(char **buf_ch, bool extended,
		const char *prefix, const struct bt_field_path *field_path);

static inline void format_field_location(char **buf_ch, bool extended ,
		const char *prefix, const struct bt_field_location *field_location);

static inline void format_object(char **buf_ch, const char *prefix,
		const struct bt_object *obj)
{
	BUF_APPEND(", %sref-count=%llu", prefix, obj->ref_count);
}

static inline void format_uuid(char **buf_ch, bt_uuid uuid)
{
	BUF_APPEND("\"" BT_UUID_FMT "\"", BT_UUID_FMT_VALUES(uuid));
}

static inline void format_object_pool(char **buf_ch, const char *prefix,
		const struct bt_object_pool *pool)
{
	BUF_APPEND(", %ssize=%zu", PRFIELD(pool->size));

	if (pool->objects) {
		BUF_APPEND(", %scap=%u", PRFIELD(pool->objects->len));
	}
}

static inline void format_integer_field_class(char **buf_ch, const char *prefix,
		const struct bt_field_class *field_class)
{
	const struct bt_field_class_integer *int_fc =
		(const void *) field_class;

	BUF_APPEND(", %srange-size=%" PRIu64 ", %shints=%" PRIu64 ", %sbase=%s",
		PRFIELD(int_fc->range),
		PRFIELD(int_fc->hints),
		PRFIELD(bt_common_field_class_integer_preferred_display_base_string(int_fc->base)));
}

static inline void format_array_field_class(char **buf_ch, const char *prefix,
		const struct bt_field_class *field_class)
{
	const struct bt_field_class_array *array_fc =
		(const void *) field_class;

	BUF_APPEND(", %selement-fc-addr=%p, %selement-fc-type=%s",
		PRFIELD(array_fc->element_fc),
		PRFIELD(bt_common_field_class_type_string(array_fc->element_fc->type)));
}

static inline void format_blob_field_class(char **buf_ch, const char *prefix,
		const struct bt_field_class_blob *field_class)
{
	BUF_APPEND(", %smedia-type=\"%s\"",
		PRFIELD(field_class->media_type->str));
}

static
void append_ns_name_uid(GString *str, const gchar *ns, const gchar *name,
		const gchar *uid)
{
	if (!ns && !name && !uid) {
		return;
	}

	if (ns) {
		g_string_append_printf(str, ", namespace: `%s`", ns);
	}

	if (name) {
		g_string_append_printf(str, ", name: `%s`", name);
	}

	if (uid) {
		g_string_append_printf(str, ", UID: `%s`", uid);
	}
}

static
void trace_class_trace_ir_path(
		const struct bt_trace_class *trace_class __attribute__((unused)),
		GString *str)
{
	g_string_append(str, "<trace class>");
}

static
void stream_class_trace_ir_path(const struct bt_stream_class *stream_class,
		GString *str)
{
	trace_class_trace_ir_path(
		bt_stream_class_borrow_trace_class_inline(stream_class), str);

	g_string_append_printf(str, "/<stream class %" PRIu64,
		stream_class->id);
	append_ns_name_uid(str, stream_class->ns, stream_class->name,
		stream_class->uid);
	g_string_append_c(str, '>');
}

static
void event_class_trace_ir_path(const struct bt_event_class *event_class,
		GString *str)
{
	stream_class_trace_ir_path(
		bt_event_class_borrow_stream_class_inline(event_class), str);

	g_string_append_printf(str, "/<event class %" PRIu64, event_class->id);
	append_ns_name_uid(str, event_class->ns, event_class->name,
		event_class->uid);
	g_string_append_c(str, '>');
}

/*
 * If `field_class` is a structure field class used as the root of a scope,
 * append the scope's trace IR path prefix to `str` and return `true`.
 * Otherwise, return `false`.
 */
static
bool append_field_class_scope_root_trace_ir_path(
		const struct bt_field_class *field_class, GString *str)
{
	const struct bt_field_class_structure *struct_fc;

	if (!bt_field_class_type_is(field_class->type,
			BT_FIELD_CLASS_TYPE_STRUCTURE)) {
		return false;
	}

	struct_fc = (const struct bt_field_class_structure *) field_class;

	if (struct_fc->scope == BT_FIELD_LOCATION_SCOPE_INVALID) {
		return false;
	}

	switch (struct_fc->scope) {
	case BT_FIELD_LOCATION_SCOPE_PACKET_CONTEXT:
		stream_class_trace_ir_path(struct_fc->stream_class, str);
		g_string_append(str, "/<packet context>");
		break;

	case BT_FIELD_LOCATION_SCOPE_EVENT_COMMON_CONTEXT:
		stream_class_trace_ir_path(struct_fc->stream_class, str);
		g_string_append(str, "/<common event context>");
		break;

	case BT_FIELD_LOCATION_SCOPE_EVENT_SPECIFIC_CONTEXT:
		event_class_trace_ir_path(struct_fc->event_class, str);
		g_string_append(str, "/<specific context>");
		break;

	case BT_FIELD_LOCATION_SCOPE_EVENT_PAYLOAD:
		event_class_trace_ir_path(struct_fc->event_class, str);
		g_string_append(str, "/<payload>");
		break;

	default:
		bt_common_abort();
	}

	return true;
}

static
void field_class_trace_ir_path_recursive(
		const struct bt_field_class *field_class, GString *str)
{
	/* Is this field class part of a composite field class? */
	if (field_class->parent != NULL) {
		field_class_trace_ir_path_recursive(field_class->parent, str);

		if (is_named_container_field_class(field_class->parent)) {
			const char *name_in_parent =
				field_class_name_in_parent(field_class);

			if (name_in_parent) {
				g_string_append_printf(str, "/%s", name_in_parent);
			} else {
				g_string_append_printf(str, "/<option %" PRIu64 ">",
					field_class->index_in_parent);
			}
		} else if (bt_field_class_type_is(field_class->parent->type,
				BT_FIELD_CLASS_TYPE_ARRAY)) {
			g_string_append(str, "/<element>");
		} else {
			BT_ASSERT(bt_field_class_type_is(field_class->parent->type,
				BT_FIELD_CLASS_TYPE_OPTION));
			g_string_append(str, "/<content>");
		}

		return;
	}

	/* Is this field class the root of a scope? */
	if (append_field_class_scope_root_trace_ir_path(field_class, str)) {
		return;
	}

	/* The field class is still dangling. */
	g_string_append(str, "<unconnected>");
}

static
gchar *field_class_trace_ir_path(const struct bt_field_class *field_class)
{
	GString *str = g_string_new(NULL);

	BT_ASSERT(str);
	field_class_trace_ir_path_recursive(field_class, str);
	return g_string_free(str, FALSE);
}

static inline void format_field_class(char **buf_ch, bool extended,
		const char *prefix, const struct bt_field_class *field_class)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %stype=%s",
		PRFIELD(bt_common_field_class_type_string(field_class->type)));

	if (extended) {
		gchar *trace_ir_path = field_class_trace_ir_path(field_class);

#ifdef BT_DEV_MODE
		BUF_APPEND(", %sis-frozen=%d", PRFIELD(field_class->frozen));
#endif
		BUF_APPEND(", %strace-ir-path=\"%s\"", PRFIELD(trace_ir_path));
		g_free(trace_ir_path);
	} else {
		return;
	}

	switch (field_class->type) {
	case BT_FIELD_CLASS_TYPE_BIT_ARRAY:
	{
		const struct bt_field_class_bit_array *ba_fc =
			(const void *) field_class;

		BUF_APPEND(", %slength=%" PRIu64 ", %sflag-count=%u",
			PRFIELD(ba_fc->length), PRFIELD(ba_fc->flags->len));
		break;
	}
	case BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER:
	case BT_FIELD_CLASS_TYPE_SIGNED_INTEGER:
	{
		format_integer_field_class(buf_ch, prefix, field_class);
		break;
	}
	case BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION:
	case BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION:
	{
		const struct bt_field_class_enumeration *enum_fc =
			(const void *) field_class;

		format_integer_field_class(buf_ch, prefix, field_class);
		BUF_APPEND(", %smapping-count=%u",
			PRFIELD(enum_fc->mappings->len));
		break;
	}
	case BT_FIELD_CLASS_TYPE_STRUCTURE:
	{
		const struct bt_field_class_structure *struct_fc =
			(const void *) field_class;

		if (struct_fc->common.named_fcs) {
			BUF_APPEND(", %smember-count=%u",
				PRFIELD(struct_fc->common.named_fcs->len));
		}

		break;
	}
	case BT_FIELD_CLASS_TYPE_STATIC_ARRAY:
	{
		const struct bt_field_class_array_static *array_fc =
			(const void *) field_class;

		format_array_field_class(buf_ch, prefix, field_class);
		BUF_APPEND(", %slength=%" PRIu64, PRFIELD(array_fc->length));
		break;
	}
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD:
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD:
	{
		const struct bt_field_class_array_dynamic *array_fc =
			(const void *) field_class;

		format_array_field_class(buf_ch, prefix, field_class);

		if (field_class->type == BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD) {
			switch (array_fc->length_field.xref_kind) {
			case FIELD_XREF_KIND_PATH:
				BT_ASSERT(array_fc->length_field.path.class);
				SET_TMP_PREFIX("length-fc-");
				format_field_class(buf_ch, extended, tmp_prefix,
					array_fc->length_field.path.class);

				if (array_fc->length_field.path.path) {
					SET_TMP_PREFIX("length-field-path-");
					format_field_path(buf_ch, extended, tmp_prefix,
						array_fc->length_field.path.path);
				}
				break;
			case FIELD_XREF_KIND_LOCATION:
				BT_ASSERT(array_fc->length_field.location);
				SET_TMP_PREFIX("length-fl-");
				format_field_location(buf_ch, extended, tmp_prefix,
					array_fc->length_field.location);
				break;
			}
		}

		break;
	}
	case BT_FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD:
	{
		const struct bt_field_class_option *opt_fc =
			(const void *) field_class;

		BUF_APPEND(", %scontent-fc-addr=%p, %scontent-fc-type=%s",
			PRFIELD(opt_fc->content_fc),
			PRFIELD(bt_common_field_class_type_string(opt_fc->content_fc->type)));

		if (field_class->type !=
				BT_FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD) {
			const struct bt_field_class_option_with_selector_field *opt_with_sel_fc =
				(const void *) field_class;

			switch (opt_with_sel_fc->selector_field_xref_kind) {
			case FIELD_XREF_KIND_PATH:
				BT_ASSERT(opt_with_sel_fc->selector_field.path.class);
				SET_TMP_PREFIX("selector-fc-");
				format_field_class(buf_ch, extended, tmp_prefix,
					opt_with_sel_fc->selector_field.path.class);

				if (opt_with_sel_fc->selector_field.path.path) {
					SET_TMP_PREFIX("selector-field-path-");
					format_field_path(buf_ch, extended, tmp_prefix,
						opt_with_sel_fc->selector_field.path.path);
				}
				break;
			case FIELD_XREF_KIND_LOCATION:
				BT_ASSERT_DBG(opt_with_sel_fc->selector_field.location);
				SET_TMP_PREFIX("selector-fl-");
				format_field_location(buf_ch, extended, tmp_prefix,
					opt_with_sel_fc->selector_field.location);
				break;
			}
		}

		break;
	}
	case BT_FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD:
	{
		const struct bt_field_class_variant *var_fc =
			(const void *) field_class;

		if (var_fc->common.named_fcs) {
			BUF_APPEND(", %soption-count=%u",
				PRFIELD(var_fc->common.named_fcs->len));
		}

		if (field_class->type == BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD ||
				field_class->type == BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD) {
			const struct bt_field_class_variant_with_selector_field *var_with_sel_fc =
				(const void *) var_fc;

			switch (var_with_sel_fc->selector_field_xref_kind) {
			case FIELD_XREF_KIND_PATH:
				BT_ASSERT(var_with_sel_fc->selector_field.path.class);
				SET_TMP_PREFIX("selector-fc-");
				format_field_class(buf_ch, extended, tmp_prefix,
					var_with_sel_fc->selector_field.path.class);


				if (var_with_sel_fc->selector_field.path.path) {
					SET_TMP_PREFIX("selector-field-path-");
					format_field_path(buf_ch, extended, tmp_prefix,
						var_with_sel_fc->selector_field.path.path);
				}
				break;
			case FIELD_XREF_KIND_LOCATION:
				BT_ASSERT(var_with_sel_fc->selector_field.location);
				SET_TMP_PREFIX("selector-fl-");
				format_field_location(buf_ch, extended, tmp_prefix,
					var_with_sel_fc->selector_field.location);
				break;
			}
		}

		break;
	}
	case BT_FIELD_CLASS_TYPE_STATIC_BLOB:
	{
		const struct bt_field_class_blob_static *blob_fc =
			(const void *) field_class;

		format_blob_field_class(buf_ch, prefix, (const void *) blob_fc);
		BUF_APPEND(", %slength=%" PRIu64, PRFIELD(blob_fc->length));
		break;
	}
	case BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD:
	case BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD:
	{
		const struct bt_field_class_blob_dynamic *blob_fc =
			(const void *) field_class;

		format_blob_field_class(buf_ch, prefix, (const void *) blob_fc);

		if (field_class->type == BT_FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD) {
			BT_ASSERT(blob_fc->length_fl);
			SET_TMP_PREFIX("length-fl-");
			format_field_location(buf_ch, extended, tmp_prefix,
				blob_fc->length_fl);
			break;
		}

		break;
	}
	default:
		break;
	}
}

static inline void format_field_integer_extended(char **buf_ch,
		const char *prefix, const struct bt_field *field)
{
	const struct bt_field_integer *integer = (void *) field;
	const struct bt_field_class_integer *field_class =
		(void *) field->class;
	const char *fmt = NULL;

	BT_ASSERT(field_class);

	if (field_class->base == BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_OCTAL) {
		fmt = ", %svalue=%" PRIo64;
	} else if (field_class->base == BT_FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_HEXADECIMAL) {
		fmt = ", %svalue=%" PRIx64;
	}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
	if (field_class->common.type == BT_FIELD_CLASS_TYPE_SIGNED_INTEGER ||
			field_class->common.type == BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION) {
		if (!fmt) {
			fmt = ", %svalue=%" PRId64;
		}

		BUF_APPEND(fmt, PRFIELD(integer->value.i));
	} else {
		if (!fmt) {
			fmt = ", %svalue=%" PRIu64;
		}

		BUF_APPEND(fmt, PRFIELD(integer->value.u));
	}
#pragma GCC diagnostic pop
}

static
void trace_trace_ir_path(const struct bt_trace *trace, GString *str)
{
	g_string_append(str, "<trace");

	if (trace->class->mip_version >= 1) {
		append_ns_name_uid(str, trace->ns, trace->name,
			trace->uid_or_uuid.uid);
	} else {
		if (trace->name) {
			g_string_append_printf(str, ", name: `%s`", trace->name);
		}

		if (trace->uid_or_uuid.uuid.value) {
			g_string_append_printf(str,
				", UUID: " BT_UUID_FMT,
				BT_UUID_FMT_VALUES(
					trace->uid_or_uuid.uuid.value));
		}
	}

	g_string_append_c(str, '>');
}

static
void stream_trace_ir_path(const struct bt_stream *stream, GString *str)
{
	/* This happens during destruction of pool objects */
	if (!stream) {
		g_string_append(str, "<NULL stream>");
		return;
	}

	trace_trace_ir_path(bt_stream_borrow_trace_inline(stream), str);

	g_string_append_printf(str, "/<stream %" PRIu64, stream->id);

	if (stream->name) {
		g_string_append_printf(str, ", name: `%s`", stream->name);
	}

	g_string_append_c(str, '>');
}

static
void event_trace_ir_path(const struct bt_event *event, GString *str)
{
	stream_trace_ir_path(event->stream, str);
	g_string_append(str, "/<event>");
}

/*
 * Like `append_scope_root_trace_ir_path`, but for fields: also shows
 * the owning event or stream instance.
 */
static
bool append_field_scope_root_trace_ir_path(
		const struct bt_field *field, GString *str)
{
	const struct bt_field_structure *struct_field;

	if (!bt_field_class_type_is(field->class->type,
			BT_FIELD_CLASS_TYPE_STRUCTURE)) {
		return false;
	}

	struct_field = (const struct bt_field_structure *) field;

	if (struct_field->scope == BT_FIELD_LOCATION_SCOPE_INVALID) {
		return false;
	}

	switch (struct_field->scope) {
	case BT_FIELD_LOCATION_SCOPE_PACKET_CONTEXT:
		stream_trace_ir_path(struct_field->packet->stream, str);
		g_string_append(str, "/<packet context>");
		break;
	case BT_FIELD_LOCATION_SCOPE_EVENT_COMMON_CONTEXT:
		event_trace_ir_path(struct_field->event, str);
		g_string_append(str, "/<common event context>");
		break;
	case BT_FIELD_LOCATION_SCOPE_EVENT_SPECIFIC_CONTEXT:
		event_trace_ir_path(struct_field->event, str);
		g_string_append(str, "/<specific context>");
		break;
	case BT_FIELD_LOCATION_SCOPE_EVENT_PAYLOAD:
		event_trace_ir_path(struct_field->event, str);
		g_string_append(str, "/<payload>");
		break;
	default:
		bt_common_abort();
	}

	return true;
}

static
void field_trace_ir_path_recursive(const struct bt_field *field, GString *str)
{
	/* Is this field part of a composite field? */
	if (field->parent != NULL) {
		field_trace_ir_path_recursive(field->parent, str);

		if (is_named_container_field_class(field->class->parent)) {
			const char *name_in_parent =
				field_class_name_in_parent(field->class);

			if (name_in_parent) {
				g_string_append_printf(str, "/%s", name_in_parent);
			} else {
				g_string_append_printf(str, "/<option %" PRIu64 ">",
					field->class->index_in_parent);
			}
		} else if (bt_field_class_type_is(field->class->parent->type,
				BT_FIELD_CLASS_TYPE_ARRAY)) {
			g_string_append_printf(str, "[%" PRIu64 "]",
				field->index_in_array);
		} else {
			BT_ASSERT(bt_field_class_type_is(
				field->class->parent->type,
				BT_FIELD_CLASS_TYPE_OPTION));
			g_string_append(str, "/<content>");
		}

		return;
	}

	/* Is this field the root of a scope? */
	if (append_field_scope_root_trace_ir_path(field, str)) {
		return;
	}

	/* The field is still dangling. */
	g_string_append(str, "<unconnected>");
}

static
gchar *field_trace_ir_path(const struct bt_field *field)
{
	GString *str = g_string_new(NULL);

	BT_ASSERT(str);
	field_trace_ir_path_recursive(field, str);
	return g_string_free(str, FALSE);
}

static inline void format_field(char **buf_ch, bool extended,
		const char *prefix, const struct bt_field *field)
{
	gchar *trace_ir_path;

	BUF_APPEND(", %sis-set=%d", PRFIELD(field->is_set));

	if (extended) {
#ifdef BT_DEV_MODE
		BUF_APPEND(", %sis-frozen=%d", PRFIELD(field->frozen));
#endif
	}

	BUF_APPEND(", %sclass-addr=%p", PRFIELD(field->class));

	if (!field->class) {
		return;
	}

	BUF_APPEND(", %sclass-type=%s",
		PRFIELD(bt_common_field_class_type_string(field->class->type)));

	trace_ir_path = field_trace_ir_path(field);
	BUF_APPEND(", %strace-ir-path=\"%s\"", PRFIELD(trace_ir_path));
	g_free(trace_ir_path);

	if (!extended || !field->is_set) {
		return;
	}

	switch (field->class->type) {
	case BT_FIELD_CLASS_TYPE_BOOL:
	{
		const struct bt_field_bool *bool_field = (const void *) field;

		BUF_APPEND(", %svalue=%d", PRFIELD(bool_field->value));
		break;
	}
	case BT_FIELD_CLASS_TYPE_BIT_ARRAY:
	{
		const struct bt_field_bit_array *ba_field = (const void *) field;

		BUF_APPEND(", %svalue-as-int=%" PRIx64,
			PRFIELD(ba_field->value_as_int));
		break;
	}
	case BT_FIELD_CLASS_TYPE_UNSIGNED_INTEGER:
	case BT_FIELD_CLASS_TYPE_SIGNED_INTEGER:
	case BT_FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION:
	case BT_FIELD_CLASS_TYPE_SIGNED_ENUMERATION:
	{
		format_field_integer_extended(buf_ch, prefix, field);
		break;
	}
	case BT_FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL:
	case BT_FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL:
	{
		const struct bt_field_real *real_field = (const void *) field;

		BUF_APPEND(", %svalue=%f", PRFIELD(real_field->value));
		break;
	}
	case BT_FIELD_CLASS_TYPE_STRING:
	{
		const struct bt_field_string *str = (const void *) field;

		if (str->buf) {
			BT_ASSERT(str->buf->data);
			BUF_APPEND(", %spartial-value=\"%.32s\"",
				PRFIELD(str->buf->data));
		}

		break;
	}
	case BT_FIELD_CLASS_TYPE_STATIC_ARRAY:
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD:
	case BT_FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD:
	{
		const struct bt_field_array *array_field = (const void *) field;

		BUF_APPEND(", %slength=%" PRIu64, PRFIELD(array_field->length));

		if (array_field->fields) {
			BUF_APPEND(", %sallocated-length=%u",
				PRFIELD(array_field->fields->len));
		}

		break;
	}
	case BT_FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD:
	case BT_FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD:
	{
		const struct bt_field_variant *var_field = (const void *) field;

		BUF_APPEND(", %sselected-field-index=%" PRIu64,
			PRFIELD(var_field->selected_index));
		break;
	}
	default:
		break;
	}
}

static inline void format_field_path(char **buf_ch, bool extended,
		const char *prefix, const struct bt_field_path *field_path)
{
	uint64_t i;

	if (field_path->items) {
		BT_ASSERT(field_path->items);
		BUF_APPEND(", %sitem-count=%u",
			PRFIELD(field_path->items->len));
	}

	if (!extended || !field_path->items) {
		return;
	}

	BUF_APPEND(", %spath=[%s",
		PRFIELD(bt_common_field_path_scope_string(field_path->root)));

	for (i = 0; i < bt_field_path_get_item_count(field_path); i++) {
		const struct bt_field_path_item *fp_item =
			bt_field_path_borrow_item_by_index_const(field_path, i);

		switch (bt_field_path_item_get_type(fp_item)) {
		case BT_FIELD_PATH_ITEM_TYPE_INDEX:
			BUF_APPEND(", %" PRIu64,
				bt_field_path_item_index_get_index(fp_item));
			break;
		case BT_FIELD_PATH_ITEM_TYPE_CURRENT_ARRAY_ELEMENT:
			BUF_APPEND("%s", ", <CUR>");
			break;
		default:
			bt_common_abort();
		}
	}

	BUF_APPEND("%s", "]");
}

static inline void format_field_location(char **buf_ch, bool extended,
		const char *prefix, const struct bt_field_location *field_location)
{
	uint64_t i;

	BT_ASSERT(field_location->items);

	BUF_APPEND(", %sitem-count=%u", PRFIELD(field_location->items->len));

	if (!extended) {
		return;
	}

	BUF_APPEND(", %sloc=[%s",
		PRFIELD(bt_common_field_location_scope_string(field_location->scope)));

	for (i = 0; i < bt_field_location_get_item_count(field_location); i++) {
		const char *item =
			bt_field_location_get_item_by_index (field_location, i);

		BUF_APPEND(", %s", item);
	}

	BUF_APPEND("%s", "]");
}

static inline void format_trace_class(char **buf_ch, bool extended,
		const char *prefix, const struct bt_trace_class *trace_class)
{
	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(trace_class->frozen));
#endif

	if (trace_class->stream_classes) {
		BUF_APPEND(", %sstream-class-count=%u",
			PRFIELD(trace_class->stream_classes->len));
	}

	BUF_APPEND(", %sassigns-auto-sc-id=%d",
		PRFIELD(trace_class->assigns_automatic_stream_class_id));
}

static inline void format_trace(char **buf_ch, bool extended,
		const char *prefix, const struct bt_trace *trace)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	if (trace->ns) {
		BUF_APPEND(", %snamespace=\"%s\"", PRFIELD(trace->ns));
	}

	if (trace->name) {
		BUF_APPEND(", %sname=\"%s\"", PRFIELD(trace->name));
	}

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(trace->frozen));
#endif

	if (trace->streams) {
		BUF_APPEND(", %sstream-count=%u",
			PRFIELD(trace->streams->len));
	}

	if (!trace->class) {
		return;
	}

	if (trace->class->mip_version >= 1) {
		if (trace->uid_or_uuid.uid) {
			BUF_APPEND(", %suid=\"%s\"", PRFIELD(trace->uid_or_uuid.uid));
		}
	} else {
		if (trace->uid_or_uuid.uuid.value) {
			BUF_APPEND_UUID(trace->uid_or_uuid.uuid.value);
		}
	}

	BUF_APPEND(", %strace-class-addr=%p", PRFIELD(trace->class));
	SET_TMP_PREFIX("trace-class-");
	format_trace_class(buf_ch, false, tmp_prefix, trace->class);
}

static inline void format_stream_class(char **buf_ch, bool extended,
		const char *prefix,
		const struct bt_stream_class *stream_class)
{
	const struct bt_trace_class *trace_class;
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %sid=%" PRIu64, PRFIELD(stream_class->id));

	if (stream_class->ns) {
		BUF_APPEND(", %snamespace=\"%s\"", PRFIELD(stream_class->ns));
	}

	if (stream_class->name) {
		BUF_APPEND(", %sname=\"%s\"", PRFIELD(stream_class->name));
	}

	if (stream_class->uid) {
		BUF_APPEND(", %suid=\"%s\"", PRFIELD(stream_class->uid));
	}

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(stream_class->frozen));
#endif

	if (stream_class->event_classes) {
		BUF_APPEND(", %sevent-class-count=%u",
			PRFIELD(stream_class->event_classes->len));
	}

	BUF_APPEND(", %spacket-context-fc-addr=%p, "
		"%sevent-common-context-fc-addr=%p",
		PRFIELD(stream_class->packet_context_fc),
		PRFIELD(stream_class->event_common_context_fc));
	trace_class = bt_stream_class_borrow_trace_class_inline(stream_class);
	if (!trace_class) {
		return;
	}

	BUF_APPEND(", %sassigns-auto-ec-id=%d, %sassigns-auto-stream-id=%d, "
		"%ssupports-packets=%d, "
		"%spackets-have-begin-default-cs=%d, "
		"%spackets-have-end-default-cs=%d, "
		"%ssupports-discarded-events=%d, "
		"%sdiscarded-events-have-default-cs=%d, "
		"%ssupports-discarded-packets=%d, "
		"%sdiscarded-packets-have-default-cs=%d",
		PRFIELD(stream_class->assigns_automatic_event_class_id),
		PRFIELD(stream_class->assigns_automatic_stream_id),
		PRFIELD(stream_class->supports_packets),
		PRFIELD(stream_class->packets_have_beginning_default_clock_snapshot),
		PRFIELD(stream_class->packets_have_end_default_clock_snapshot),
		PRFIELD(stream_class->supports_discarded_events),
		PRFIELD(stream_class->discarded_events_have_default_clock_snapshots),
		PRFIELD(stream_class->supports_discarded_packets),
		PRFIELD(stream_class->discarded_packets_have_default_clock_snapshots));
	BUF_APPEND(", %strace-class-addr=%p", PRFIELD(trace_class));
	SET_TMP_PREFIX("trace-class-");
	format_trace_class(buf_ch, false, tmp_prefix, trace_class);
}

static inline void format_event_class(char **buf_ch, bool extended,
		const char *prefix, const struct bt_event_class *event_class)
{
	const struct bt_stream_class *stream_class;
	const struct bt_trace_class *trace_class;
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %sid=%" PRIu64, PRFIELD(event_class->id));

	if (event_class->ns) {
		BUF_APPEND(", %snamespace=\"%s\"", PRFIELD(event_class->ns));
	}

	if (event_class->name) {
		BUF_APPEND(", %sname=\"%s\"", PRFIELD(event_class->name));
	}

	if (event_class->uid) {
		BUF_APPEND(", %suid=\"%s\"", PRFIELD(event_class->uid));
	}

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(event_class->frozen));
#endif

	if (event_class->log_level.base.avail) {
		BUF_APPEND(", %slog-level=%s",
			PRFIELD(bt_common_event_class_log_level_string(
				(int) event_class->log_level.value)));
	}

	if (event_class->emf_uri) {
		BUF_APPEND(", %semf-uri=\"%s\"",
			PRFIELD(event_class->emf_uri));
	}

	BUF_APPEND(", %sspecific-context-fc-addr=%p, %spayload-fc-addr=%p",
		PRFIELD(event_class->specific_context_fc),
		PRFIELD(event_class->payload_fc));

	stream_class = bt_event_class_borrow_stream_class_const(event_class);
	if (!stream_class) {
		return;
	}

	BUF_APPEND(", %sstream-class-addr=%p", PRFIELD(stream_class));
	SET_TMP_PREFIX("stream-class-");
	format_stream_class(buf_ch, false, tmp_prefix, stream_class);
	trace_class = bt_stream_class_borrow_trace_class_inline(stream_class);
	if (!trace_class) {
		return;
	}

	BUF_APPEND(", %strace-class-addr=%p", PRFIELD(trace_class));
	SET_TMP_PREFIX("trace-class-");
	format_trace_class(buf_ch, false, tmp_prefix, trace_class);
	SET_TMP_PREFIX("event-pool-");
	format_object_pool(buf_ch, tmp_prefix, &event_class->event_pool);
}

static inline void format_stream(char **buf_ch, bool extended,
		const char *prefix, const struct bt_stream *stream)
{
	const struct bt_stream_class *stream_class;
	const struct bt_trace_class *trace_class = NULL;
	const struct bt_trace *trace = NULL;
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %sid=%" PRIu64, PRFIELD(stream->id));

	if (stream->name) {
		BUF_APPEND(", %sname=\"%s\"", PRFIELD(stream->name));
	}

	if (!extended) {
		return;
	}

	stream_class = bt_stream_borrow_class_const(stream);
	if (stream_class) {
		BUF_APPEND(", %sstream-class-addr=%p", PRFIELD(stream_class));
		SET_TMP_PREFIX("stream-class-");
		format_stream_class(buf_ch, false, tmp_prefix, stream_class);
		trace_class = bt_stream_class_borrow_trace_class_inline(stream_class);
	}

	if (trace_class) {
		BUF_APPEND(", %strace-class-addr=%p", PRFIELD(trace_class));
		SET_TMP_PREFIX("trace-class-");
		format_trace_class(buf_ch, false, tmp_prefix, trace_class);
	}

	trace = bt_stream_borrow_trace_inline(stream);
	if (trace) {
		BUF_APPEND(", %strace-addr=%p", PRFIELD(trace));
		SET_TMP_PREFIX("trace-");
		format_trace(buf_ch, false, tmp_prefix, trace);
	}

	SET_TMP_PREFIX("packet-pool-");
	format_object_pool(buf_ch, tmp_prefix, &stream->packet_pool);
}

static inline void format_packet(char **buf_ch, bool extended,
		const char *prefix, const struct bt_packet *packet)
{
	const struct bt_stream *stream;
	const struct bt_trace_class *trace_class;
	char tmp_prefix[TMP_PREFIX_LEN];

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(packet->frozen));
#endif
	BUF_APPEND(", %scontext-field-addr=%p", PRFIELD(packet->context_field));
	stream = bt_packet_borrow_stream_const(packet);
	if (!stream) {
		return;
	}

	BUF_APPEND(", %sstream-addr=%p", PRFIELD(stream));
	SET_TMP_PREFIX("stream-");
	format_stream(buf_ch, false, tmp_prefix, stream);
	trace_class = (const struct bt_trace_class *) bt_object_borrow_parent(&stream->base);
	if (!trace_class) {
		return;
	}

	BUF_APPEND(", %strace-class-addr=%p", PRFIELD(trace_class));
	SET_TMP_PREFIX("trace-class-");
	format_trace_class(buf_ch, false, tmp_prefix, trace_class);
}

static inline void format_event(char **buf_ch, bool extended,
		const char *prefix, const struct bt_event *event)
{
	const struct bt_trace_class *trace_class;
	const struct bt_stream_class *stream_class;
	char tmp_prefix[TMP_PREFIX_LEN];

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(event->frozen));
#endif
	BUF_APPEND(", %scommon-context-field-addr=%p"
		", %sspecific-context-field-addr=%p"
		", %spayload-field-addr=%p",
		PRFIELD(event->common_context_field),
		PRFIELD(event->specific_context_field),
		PRFIELD(event->payload_field));
	BUF_APPEND(", %sevent-class-addr=%p", PRFIELD(event->class));

	if (!event->class) {
		return;
	}

	SET_TMP_PREFIX("event-class-");
	format_event_class(buf_ch, false, tmp_prefix, event->class);
	stream_class = bt_event_class_borrow_stream_class(event->class);
	if (stream_class) {
		BUF_APPEND(", %sstream-class-addr=%p", PRFIELD(stream_class));
		SET_TMP_PREFIX("stream-class-");
		format_stream_class(buf_ch, false, tmp_prefix,
			stream_class);

		trace_class = bt_stream_class_borrow_trace_class_inline(
			stream_class);
		if (trace_class) {
			BUF_APPEND(", %strace-class-addr=%p",
				PRFIELD(trace_class));
			SET_TMP_PREFIX("trace-class-");
			format_trace_class(buf_ch, false, tmp_prefix,
				trace_class);
		}
	}

	if (event->stream) {
		BUF_APPEND(", %sstream-addr=%p", PRFIELD(event->stream));
		SET_TMP_PREFIX("stream-");
		format_stream(buf_ch, false, tmp_prefix, event->stream);
	}

	if (event->packet) {
		BUF_APPEND(", %spacket-addr=%p", PRFIELD(event->packet));
		SET_TMP_PREFIX("packet-");
		format_packet(buf_ch, false, tmp_prefix, event->packet);
	}
}

static inline void format_clock_class(char **buf_ch, bool extended,
		const char *prefix, const struct bt_clock_class *clock_class)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	if (clock_class->ns) {
		BUF_APPEND(", %snamepace=\"%s\"", PRFIELD(clock_class->ns));
	}

	if (clock_class->name) {
		BUF_APPEND(", %sname=\"%s\"", PRFIELD(clock_class->name));
	}

	if (clock_class->uid) {
		BUF_APPEND(", %suid=\"%s\"", PRFIELD(clock_class->uid));
	}

	BUF_APPEND(", %sfreq=%" PRIu64, PRFIELD(clock_class->frequency));

	if (!extended) {
		return;
	}

	if (clock_class->description) {
		BUF_APPEND(", %spartial-descr=\"%.32s\"",
			PRFIELD(clock_class->description));
	}

	if (clock_class->uuid.value) {
		BUF_APPEND_UUID(clock_class->uuid.value);
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(clock_class->frozen));
#endif

	if (clock_class->precision.base.avail) {
		BUF_APPEND(", %sprecision=%" PRIu64,
			PRFIELD(clock_class->precision.value));
	}

	if (clock_class->accuracy.base.avail) {
		BUF_APPEND(", %saccuracy=%" PRIu64,
			PRFIELD(clock_class->accuracy.value));
	}

	BUF_APPEND(", %soffset-s=%" PRId64 ", "
		"%soffset-cycles=%" PRIu64 ", "
		"%sbase-offset-ns=%" PRId64,
		PRFIELD(clock_class->offset_seconds),
		PRFIELD(clock_class->offset_cycles),
		PRFIELD(clock_class->base_offset.value_ns));

	switch (clock_class->origin_kind) {
	case CLOCK_ORIGIN_KIND_UNIX_EPOCH:
		BUF_APPEND(", %sorigin=unix_epoch", prefix);
		break;
	case CLOCK_ORIGIN_KIND_UNKNOWN:
		BUF_APPEND(", %sorigin=unknown", prefix);
		break;
	case CLOCK_ORIGIN_KIND_CUSTOM:
		BUF_APPEND(", %sorigin-namespace=%s, %sorigin-name=%s, "
			"%sorigin-uid=%s",
			PRFIELD(clock_class->custom_origin.ns ?
				clock_class->custom_origin.ns : "(null)"),
			PRFIELD(clock_class->custom_origin.name),
			PRFIELD(clock_class->custom_origin.uid));
		break;
	}

	SET_TMP_PREFIX("cs-pool-");
	format_object_pool(buf_ch, tmp_prefix, &clock_class->cs_pool);
}

static inline void format_clock_snapshot(char **buf_ch, bool extended,
		const char *prefix, const struct bt_clock_snapshot *clock_snapshot)
{
	char tmp_prefix[TMP_PREFIX_LEN];
	BUF_APPEND(", %svalue=%" PRIu64 ", %sns-from-origin=%" PRId64,
		PRFIELD(clock_snapshot->value_cycles),
		PRFIELD(clock_snapshot->ns_from_origin));

	if (!extended) {
		return;
	}

	BUF_APPEND(", %sis-set=%d", PRFIELD(clock_snapshot->is_set));

	if (clock_snapshot->clock_class) {
		BUF_APPEND(", %sclock-class-addr=%p",
			PRFIELD(clock_snapshot->clock_class));
		SET_TMP_PREFIX("clock-class-");
		format_clock_class(buf_ch, false, tmp_prefix,
			clock_snapshot->clock_class);
	}
}

static inline void format_interrupter(char **buf_ch, const char *prefix,
		const struct bt_interrupter *intr)
{
	BUF_APPEND(", %sis-set=%d", PRFIELD(intr->is_set));
}

static inline void format_value(char **buf_ch, bool extended,
		const char *prefix, const struct bt_value *value)
{
	BUF_APPEND(", %stype=%s",
		PRFIELD(bt_common_value_type_string(bt_value_get_type(value))));

	if (!extended) {
		return;
	}

	switch (bt_value_get_type(value)) {
	case BT_VALUE_TYPE_BOOL:
	{
		bt_bool val = bt_value_bool_get(value);

		BUF_APPEND(", %svalue=%d", PRFIELD(val));
		break;
	}
	case BT_VALUE_TYPE_UNSIGNED_INTEGER:
	{
		BUF_APPEND(", %svalue=%" PRIu64,
			PRFIELD(bt_value_integer_unsigned_get(value)));
		break;
	}
	case BT_VALUE_TYPE_SIGNED_INTEGER:
	{
		BUF_APPEND(", %svalue=%" PRId64,
			PRFIELD(bt_value_integer_signed_get(value)));
		break;
	}
	case BT_VALUE_TYPE_REAL:
	{
		double val = bt_value_real_get(value);

		BUF_APPEND(", %svalue=%f", PRFIELD(val));
		break;
	}
	case BT_VALUE_TYPE_STRING:
	{
		const char *val = bt_value_string_get(value);

		BUF_APPEND(", %spartial-value=\"%.32s\"", PRFIELD(val));
		break;
	}
	case BT_VALUE_TYPE_ARRAY:
	{
		uint64_t count = bt_value_array_get_length(value);

		BUF_APPEND(", %selement-count=%" PRId64, PRFIELD(count));
		break;
	}
	case BT_VALUE_TYPE_MAP:
	{
		int64_t count = bt_value_map_get_size(value);

		BT_ASSERT(count >= 0);
		BUF_APPEND(", %selement-count=%" PRId64, PRFIELD(count));
		break;
	}
	default:
		break;
	}
}

static inline void format_integer_range_set(char **buf_ch, bool extended,
		const char *prefix,
		const struct bt_integer_range_set *range_set)
{
	BUF_APPEND(", %srange-count=%u", PRFIELD(range_set->ranges->len));

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(range_set->frozen));
#endif
}

static inline void format_message(char **buf_ch, bool extended,
		const char *prefix, const struct bt_message *msg)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %stype=%s",
		PRFIELD(bt_common_message_type_string(msg->type)));

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(msg->frozen));
#endif
	BUF_APPEND(", %sgraph-addr=%p", PRFIELD(msg->graph));

	switch (msg->type) {
	case BT_MESSAGE_TYPE_EVENT:
	{
		const struct bt_message_event *msg_event =
			(const void *) msg;

		if (msg_event->event) {
			SET_TMP_PREFIX("event-");
			format_event(buf_ch, true, tmp_prefix,
				msg_event->event);
		}

		if (msg_event->default_cs) {
			SET_TMP_PREFIX("default-cs-");
			format_clock_snapshot(buf_ch, true, tmp_prefix,
				msg_event->default_cs);
		}

		break;
	}
	case BT_MESSAGE_TYPE_STREAM_BEGINNING:
	case BT_MESSAGE_TYPE_STREAM_END:
	{
		const struct bt_message_stream *msg_stream = (const void *) msg;

		if (msg_stream->stream) {
			SET_TMP_PREFIX("stream-");
			format_stream(buf_ch, true, tmp_prefix,
				msg_stream->stream);
		}

		BUF_APPEND(", %sdefault-cs-state=%s",
			PRFIELD(bt_message_stream_clock_snapshot_state_string(
				msg_stream->default_cs_state)));

		if (msg_stream->default_cs_state == BT_MESSAGE_STREAM_CLOCK_SNAPSHOT_STATE_KNOWN) {
			SET_TMP_PREFIX("default-cs-");
			format_clock_snapshot(buf_ch, true, tmp_prefix,
				msg_stream->default_cs);
		}

		break;
	}
	case BT_MESSAGE_TYPE_PACKET_BEGINNING:
	case BT_MESSAGE_TYPE_PACKET_END:
	{
		const struct bt_message_packet *msg_packet = (const void *) msg;

		if (msg_packet->packet) {
			SET_TMP_PREFIX("packet-");
			format_packet(buf_ch, true, tmp_prefix,
				msg_packet->packet);
		}

		if (msg_packet->default_cs) {
			SET_TMP_PREFIX("default-cs-");
			format_clock_snapshot(buf_ch, true, tmp_prefix,
				msg_packet->default_cs);
		}

		break;
	}
	case BT_MESSAGE_TYPE_DISCARDED_EVENTS:
	case BT_MESSAGE_TYPE_DISCARDED_PACKETS:
	{
		const struct bt_message_discarded_items *msg_disc_items =
			(const void *) msg;

		if (msg_disc_items->stream) {
			SET_TMP_PREFIX("stream-");
			format_stream(buf_ch, true, tmp_prefix,
				msg_disc_items->stream);
		}

		if (msg_disc_items->default_begin_cs) {
			SET_TMP_PREFIX("begin-default-cs-");
			format_clock_snapshot(buf_ch, true, tmp_prefix,
				msg_disc_items->default_begin_cs);
		}

		if (msg_disc_items->default_end_cs) {
			SET_TMP_PREFIX("end-default-cs-");
			format_clock_snapshot(buf_ch, true, tmp_prefix,
				msg_disc_items->default_end_cs);
		}

		if (msg_disc_items->count.base.avail) {
			BUF_APPEND(", %scount=%" PRIu64,
				PRFIELD(msg_disc_items->count.value));
		}

		break;
	}
	default:
		break;
	}
}

static inline void format_so_handle(char **buf_ch,
		const char *prefix,
		const struct so_handle *handle)
{
	BUF_APPEND(", %saddr=%p", PRFIELD(handle));

	if (handle->path) {
		BUF_APPEND(", %spath=\"%s\"", PRFIELD_GSTRING(handle->path));
	}
}

static inline void format_component_class(char **buf_ch, bool extended,
		const char *prefix,
		const struct bt_component_class *comp_class)
{
	BUF_APPEND(", %stype=%s, %sname=\"%s\"",
		PRFIELD(bt_common_component_class_type_string(comp_class->type)),
		PRFIELD_GSTRING(comp_class->name));

	if (comp_class->description) {
		BUF_APPEND(", %spartial-descr=\"%.32s\"",
			PRFIELD_GSTRING(comp_class->description));
	}

	if (!extended) {
		return;
	}

#ifdef BT_DEV_MODE
	BUF_APPEND(", %sis-frozen=%d", PRFIELD(comp_class->frozen));
#endif
}

static inline void format_component(char **buf_ch, bool extended,
		const char *prefix, const struct bt_component *component)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %sname=\"%s\", %slog-level=%s",
		PRFIELD_GSTRING(component->name),
		PRFIELD(bt_common_logging_level_string(component->log_level)));

	if (component->class) {
		SET_TMP_PREFIX("class-");
		format_component_class(buf_ch, extended, tmp_prefix,
			component->class);
	}

	if (!extended) {
		return;
	}

	if (component->input_ports) {
		BUF_APPEND(", %sinput-port-count=%u",
			PRFIELD(component->input_ports->len));
	}

	if (component->output_ports) {
		BUF_APPEND(", %soutput-port-count=%u",
			PRFIELD(component->output_ports->len));
	}
}

static inline void format_port(char **buf_ch, bool extended,
		const char *prefix, const struct bt_port *port)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %stype=%s, %sname=\"%s\"",
		PRFIELD(bt_port_type_string(port->type)),
		PRFIELD_GSTRING(port->name));

	if (!extended) {
		return;
	}

	if (port->connection) {
		SET_TMP_PREFIX("conn-");
		format_connection(buf_ch, false, tmp_prefix, port->connection);
	}
}

static inline void format_connection(char **buf_ch, bool extended,
		const char *prefix, const struct bt_connection *connection)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	if (!extended) {
		return;
	}

	if (connection->upstream_port) {
		SET_TMP_PREFIX("upstream-port-");
		format_port(buf_ch, false, tmp_prefix,
			connection->upstream_port);
	}

	if (connection->downstream_port) {
		SET_TMP_PREFIX("downstream-port-");
		format_port(buf_ch, false, tmp_prefix,
			connection->downstream_port);
	}
}

static inline void format_graph(char **buf_ch, bool extended,
		const char *prefix, const struct bt_graph *graph)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	BUF_APPEND(", %scan-consume=%d, %sconfig-state=%s",
		PRFIELD(graph->can_consume),
		PRFIELD(bt_graph_configuration_state_string(graph->config_state)));

	if (!extended) {
		return;
	}

	if (graph->components) {
		BUF_APPEND(", %scomp-count=%u",
			PRFIELD(graph->components->len));
	}

	if (graph->connections) {
		BUF_APPEND(", %sconn-count=%u",
			PRFIELD(graph->connections->len));
	}

	SET_TMP_PREFIX("en-pool-");
	format_object_pool(buf_ch, tmp_prefix, &graph->event_msg_pool);
	SET_TMP_PREFIX("pbn-pool-");
	format_object_pool(buf_ch, tmp_prefix, &graph->packet_begin_msg_pool);
	SET_TMP_PREFIX("pen-pool-");
	format_object_pool(buf_ch, tmp_prefix, &graph->packet_end_msg_pool);
}

static inline void format_message_iterator(char **buf_ch,
		bool extended, const char *prefix,
		const struct bt_message_iterator *iterator)
{
	char tmp_prefix[TMP_PREFIX_LEN];
	const struct bt_message_iterator *
		port_in_iter = (const void *) iterator;

	if (port_in_iter->upstream_component) {
		SET_TMP_PREFIX("upstream-comp-");
		format_component(buf_ch, false, tmp_prefix,
			port_in_iter->upstream_component);
	}

	if (!extended) {
		goto end;
	}

	if (port_in_iter->upstream_port) {
		SET_TMP_PREFIX("upstream-port-");
		format_port(buf_ch, false, tmp_prefix,
			port_in_iter->upstream_port);
	}

	if (port_in_iter->connection) {
		SET_TMP_PREFIX("upstream-conn-");
		format_connection(buf_ch, false, tmp_prefix,
			port_in_iter->connection);
	}

end:
	return;
}

static inline void format_plugin_provider_props(char **buf_ch,
		bool extended, const char *prefix,
		const struct bt_plugin_provider *plugin_provider)
{
	if (plugin_provider->path_set) {
		BUF_APPEND(", %spath=\"%s\"",
			PRFIELD_GSTRING(plugin_provider->path));
	}

	BUF_APPEND(", %sname=\"%s\"",
		PRFIELD_GSTRING(plugin_provider->name));

	if (!extended) {
		return;
	}

	if (plugin_provider->author_set) {
		BUF_APPEND(", %sauthor=\"%s\"",
			PRFIELD_GSTRING(plugin_provider->author));
	}

	if (plugin_provider->license_set) {
		BUF_APPEND(", %slicense=\"%s\"",
			PRFIELD_GSTRING(plugin_provider->license));
	}

	if (plugin_provider->version_set) {
		BUF_APPEND(", %sversion=%u.%u.%u%s",
			PRFIELD(plugin_provider->version.major),
			plugin_provider->version.minor,
			plugin_provider->version.patch,
			plugin_provider->version.extra ?
				plugin_provider->version.extra->str : "");
	}
}

static inline void format_plugin_provider(char **buf_ch, bool extended,
		const char *prefix,
		const struct bt_plugin_provider *plugin_provider)
{
	char tmp_prefix[TMP_PREFIX_LEN];

	format_plugin_provider_props(buf_ch, extended, prefix, plugin_provider);

	if (plugin_provider->so_handle) {
		SET_TMP_PREFIX("so-handle-");
		format_so_handle(
			buf_ch, tmp_prefix,
			plugin_provider->so_handle);
	}
}

static inline void format_plugin(char **buf_ch, bool extended,
		const char *prefix, const struct bt_plugin *plugin)
{
	if (plugin->info.path_set) {
		BUF_APPEND(", %spath=\"%s\"",
			PRFIELD_GSTRING(plugin->info.path));
	}

	BUF_APPEND(", %sname=\"%s\"", PRFIELD_GSTRING(plugin->info.name));

	if (!extended) {
		return;
	}

	if (plugin->info.author_set) {
		BUF_APPEND(", %sauthor=\"%s\"",
			PRFIELD_GSTRING(plugin->info.author));
	}

	if (plugin->info.license_set) {
		BUF_APPEND(", %slicense=\"%s\"",
			PRFIELD_GSTRING(plugin->info.license));
	}

	if (plugin->info.version_set) {
		BUF_APPEND(", %sversion=%u.%u.%u%s",
			PRFIELD(plugin->info.version.major),
			plugin->info.version.minor,
			plugin->info.version.patch,
			plugin->info.version.extra ?
				plugin->info.version.extra->str : "");
	}

	BUF_APPEND(", %ssrc-comp-class-count=%u, %sflt-comp-class-count=%u, "
		"%ssink-comp-class-count=%u",
		PRFIELD(plugin->src_comp_classes->len),
		PRFIELD(plugin->flt_comp_classes->len),
		PRFIELD(plugin->sink_comp_classes->len));

	if (plugin->info.provider) {
		char tmp_prefix[TMP_PREFIX_LEN];

		SET_TMP_PREFIX("provider-");
		format_plugin_provider_props(buf_ch, false, tmp_prefix,
			plugin->info.provider);
	}
}

static inline void format_error_cause(char **buf_ch, bool extended,
		const char *prefix, const struct bt_error_cause *cause)
{
	const struct bt_error_cause_component_class_id *comp_class_id = NULL;

	BUF_APPEND(", %sactor-type=%s, %smodule-name=\"%s\"",
		PRFIELD(bt_error_cause_actor_type_string(cause->actor_type)),
		PRFIELD_GSTRING(cause->module_name));

	if (!extended) {
		return;
	}

	BUF_APPEND(", %spartial-msg=\"%.32s\"",
		PRFIELD_GSTRING(cause->message));

	switch (cause->actor_type) {
	case BT_ERROR_CAUSE_ACTOR_TYPE_COMPONENT:
	{
		const struct bt_error_cause_component_actor *spec_cause =
			(const void *) cause;

		BUF_APPEND(", %scomp-name=\"%s\"",
			PRFIELD_GSTRING(spec_cause->comp_name));
		comp_class_id = &spec_cause->comp_class_id;
		break;
	}
	case BT_ERROR_CAUSE_ACTOR_TYPE_COMPONENT_CLASS:
	{
		const struct bt_error_cause_component_class_actor *spec_cause =
			(const void *) cause;

		comp_class_id = &spec_cause->comp_class_id;
		break;
	}
	case BT_ERROR_CAUSE_ACTOR_TYPE_MESSAGE_ITERATOR:
	{
		const struct bt_error_cause_message_iterator_actor *spec_cause =
			(const void *) cause;

		BUF_APPEND(", %scomp-name=\"%s\", %scomp-out-port-name=\"%s\"",
			PRFIELD_GSTRING(spec_cause->comp_name),
			PRFIELD_GSTRING(spec_cause->output_port_name));
		comp_class_id = &spec_cause->comp_class_id;
		break;
	}
	default:
		break;
	}

	if (comp_class_id) {
		BUF_APPEND(", %scomp-cls-type=%s, %scomp-cls-name=\"%s\", "
			"%splugin-name=\"%s\"",
			PRFIELD(bt_common_component_class_type_string(
				comp_class_id->type)),
			PRFIELD_GSTRING(comp_class_id->name),
			PRFIELD_GSTRING(comp_class_id->plugin_name));
	}
}

static inline void handle_conversion_specifier_bt(
		void *priv_data __attribute__((unused)),
		char **buf_ch,
		size_t avail_size __attribute__((unused)),
		const char **out_fmt_ch, va_list *args)
{
	const char *fmt_ch = *out_fmt_ch;
	bool extended = false;
	char prefix[64];
	char *prefix_ch = prefix;
	const void *obj;

	/* skip "%!" */
	fmt_ch += 2;

	if (*fmt_ch == 'u') {
		/* UUID */
		obj = va_arg(*args, void *);
		format_uuid(buf_ch, obj);
		goto update_fmt;
	}

	if (*fmt_ch == '[') {
		/* local prefix */
		fmt_ch++;

		while (true) {
			if (*fmt_ch == ']') {
				*prefix_ch = '\0';
				fmt_ch++;
				break;
			}

			*prefix_ch = *fmt_ch;
			prefix_ch++;
			fmt_ch++;
		}
	}

	*prefix_ch = '\0';

	if (*fmt_ch == '+') {
		extended = true;
		fmt_ch++;
	}

	obj = va_arg(*args, void *);
	BUF_APPEND("%saddr=%p", prefix, obj);

	if (!obj) {
		goto update_fmt;
	}

	switch (*fmt_ch) {
	case 'F':
		format_field_class(buf_ch, extended, prefix, obj);
		break;
	case 'f':
		format_field(buf_ch, extended, prefix, obj);
		break;
	case 'P':
		format_field_path(buf_ch, extended, prefix, obj);
		break;
	case 'L':
		format_field_location(buf_ch, extended, prefix, obj);
		break;
	case 'E':
		format_event_class(buf_ch, extended, prefix, obj);
		break;
	case 'e':
		format_event(buf_ch, extended, prefix, obj);
		break;
	case 'S':
		format_stream_class(buf_ch, extended, prefix, obj);
		break;
	case 's':
		format_stream(buf_ch, extended, prefix, obj);
		break;
	case 'a':
		format_packet(buf_ch, extended, prefix, obj);
		break;
	case 't':
		format_trace(buf_ch, extended, prefix, obj);
		break;
	case 'T':
		format_trace_class(buf_ch, extended, prefix, obj);
		break;
	case 'K':
		format_clock_class(buf_ch, extended, prefix, obj);
		break;
	case 'k':
		format_clock_snapshot(buf_ch, extended, prefix, obj);
		break;
	case 'v':
		format_value(buf_ch, extended, prefix, obj);
		break;
	case 'R':
		format_integer_range_set(buf_ch, extended, prefix, obj);
		break;
	case 'n':
		format_message(buf_ch, extended, prefix, obj);
		break;
	case 'I':
		/* Empty, the address is automatically printed. */
		break;
	case 'i':
		format_message_iterator(buf_ch, extended, prefix, obj);
		break;
	case 'C':
		format_component_class(buf_ch, extended, prefix, obj);
		break;
	case 'c':
		format_component(buf_ch, extended, prefix, obj);
		break;
	case 'p':
		format_port(buf_ch, extended, prefix, obj);
		break;
	case 'x':
		format_connection(buf_ch, extended, prefix, obj);
		break;
	case 'U':
		format_plugin_provider(buf_ch, extended, prefix, obj);
		break;
	case 'l':
		format_plugin(buf_ch, extended, prefix, obj);
		break;
	case 'g':
		format_graph(buf_ch, extended, prefix, obj);
		break;
	case 'z':
		format_interrupter(buf_ch, prefix, obj);
		break;
	case 'o':
		format_object_pool(buf_ch, prefix, obj);
		break;
	case 'O':
		format_object(buf_ch, prefix, obj);
		break;
	case 'r':
		format_error_cause(buf_ch, extended, prefix, obj);
		break;
	default:
		bt_common_abort();
	}

update_fmt:
	fmt_ch++;
	*out_fmt_ch = fmt_ch;
}

void bt_lib_log_v(const char *file, const char *func, unsigned line,
		int lvl, const char *tag, const char *fmt, va_list *args)
{
	BT_ASSERT(fmt);
	bt_common_custom_vsnprintf(lib_logging_buf, LIB_LOGGING_BUF_SIZE, '!',
		handle_conversion_specifier_bt, NULL, fmt, args);
	bt_log_write(file, func, line, lvl, tag, lib_logging_buf);
}

void bt_lib_log(const char *file, const char *func, unsigned line,
		int lvl, const char *tag, const char *fmt, ...)
{
	va_list args;

	BT_ASSERT(fmt);
	va_start(args, fmt);
	bt_lib_log_v(file, func, line, lvl, tag, fmt, &args);
	va_end(args);
}

void bt_lib_maybe_log_and_append_cause(const char *func, const char *file,
		unsigned line, int lvl, const char *tag,
		const char *fmt, ...)
{
	va_list args;
	bt_current_thread_error_append_cause_status status;

	BT_ASSERT(fmt);
	va_start(args, fmt);
	bt_common_custom_vsnprintf(lib_logging_buf, LIB_LOGGING_BUF_SIZE, '!',
		handle_conversion_specifier_bt, NULL, fmt, &args);
	va_end(args);

	/* Log conditionally, but always append the error cause */
	if (BT_LOG_ON(lvl)) {
		bt_log_write(file, func, line, lvl, tag, lib_logging_buf);
	}

	status = bt_current_thread_error_append_cause_from_unknown(
		BT_LIB_LOG_LIBBABELTRACE2_NAME, file, line, "%s",
		lib_logging_buf);
	if (status) {
		/*
		 * Worst case: this error cause is not appended to the
		 * current thread's error.
		 *
		 * We can accept this as it's an almost impossible
		 * scenario and returning an error here would mean you
		 * need to check the return value of each
		 * BT_LIB_LOG*_APPEND_CAUSE() macro and that would be
		 * cumbersome.
		 */
		BT_LOGE("Cannot append error cause to current thread's "
			"error object: status=%s",
			bt_common_func_status_string(status));
	}
}
