# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict, reportPrivateUsage=false

import math
import typing

import bt2

bt2.register_plugin(__name__, "trace-ir-test")

_FieldType = typing.TypeVar("_FieldType", bound=bt2.Field)


def c(field: bt2.Field, expected_type: typing.Type[_FieldType]) -> _FieldType:
    assert type(field) is expected_type
    return field


# Returns a function which returns its name parameter, with `_` in place
# of any `-` if `underscore_names` is true.
def _name_func(underscore_names: bool) -> typing.Callable[[str], str]:
    def func(name: str):
        return name.replace("-", "_") if underscore_names else name

    return func


# User data of the output port of an `AllFields` component.
class _AllFieldsPortData(typing.NamedTuple):
    # Event class of the single event message
    ec: bt2.EventClass

    # Whether or not the member names contain `_` instead of `-`
    underscore_names: bool


class AllFieldsIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        output_port: bt2.UserComponentOutputPort,
    ):
        mip = self._component._graph_mip_version
        port_data = typing.cast(_AllFieldsPortData, output_port.user_data)
        ec = port_data.ec
        n = _name_func(port_data.underscore_names)
        sc = ec.stream_class
        tc = sc.trace_class
        stream = tc().create_stream(sc)
        ev = self._create_event_message(ec, stream)

        payload = ev.event.payload_field
        assert payload

        payload["bool"] = False
        payload["real_single"] = 2.0
        payload["real_double"] = math.pi

        # Bit array (with flags if MIP > 0)
        c(payload[n("bit-array")], bt2.BitArrayField).value_as_integer = 0b1000000

        payload["int32"] = 121
        payload["int3"] = -1
        payload["int9_hex"] = -92
        payload["uint32"] = 121
        payload["uint61"] = 299792458
        payload["uint5_oct"] = 29

        # Struct
        struct = c(payload["struct"], bt2.StructureField)
        struct["str"] = "Rotisserie St-Hubert"
        struct["option_real"] = math.pi

        payload["string"] = "🎉"

        # Static array
        payload[n("static-array")] = ["🕰", "🦴", " 🎍"]

        # Dynamic array without length field
        payload[n("dynamic-array-without-length-field")] = [1.2, 2 / 3, 42.3, math.pi]

        # Dynamic array with length field
        payload[n("dynamic-array-with-length-field-length")] = 4
        payload[n("dynamic-array-with-length-field")] = [5.2, 5 / 3, 42.5, math.pi * 12]

        # Option without selector field
        payload[n("option-without-selector-field-with-value")] = "NORMANDIN"

        # Options with bool selector field
        payload[n("option-with-bool-selector-field-selector-true")] = True
        payload[n("option-with-bool-selector-field-selector-false")] = False
        payload[n("option-with-bool-selector-field-with-value")] = "Mike's"
        payload[n("option-with-reversed-bool-selector-field-with-value")] = "Boustan"

        # Option with unsigned integer selector field
        payload[n("option-with-unsigned-integer-selector-field-selector")] = 1
        payload[n("option-with-unsigned-integer-selector-field")] = (
            "Barbies resto bar grill"
        )

        # Option with signed integer selector field
        payload[n("option-with-signed-integer-selector-field-selector")] = 1
        payload[n("option-with-signed-integer-selector-field")] = "Pacini"

        # Variant without selector field
        variant = c(payload[n("variant-without-selector-field")], bt2.VariantField)
        variant.selected_option_index = 1
        variant.value = "Couche-Tard"

        # Variant with unsigned integer selector field
        c(
            payload[n("variant-with-unsigned-integer-selector-field-selector")],
            bt2.UnsignedIntegerField,
        ).value = 5
        variant_with_unsigned_integer_selector_field = c(
            payload[n("variant-with-unsigned-integer-selector-field")],
            bt2.VariantFieldWithUnsignedIntegerSelectorField,
        )
        variant_with_unsigned_integer_selector_field.selected_option_index = 0
        variant_with_unsigned_integer_selector_field.value = "Marco Smith"

        # Variant with signed integer selector field
        c(
            payload[n("variant-with-signed-integer-selector-field-selector")],
            bt2.SignedIntegerField,
        ).value = 5
        variant_with_signed_integer_selector_field = c(
            payload[n("variant-with-signed-integer-selector-field")],
            bt2.VariantFieldWithSignedIntegerSelectorField,
        )
        variant_with_signed_integer_selector_field.selected_option_index = 0
        variant_with_signed_integer_selector_field.value = "Pascal Lefebvre"

        if mip > 0:
            # Static blob
            c(payload[n("static-blob")], bt2.StaticBlobField).data = b"Masbourian"

            # Dynamic blob without length field
            dynamic_blob_without_length_field = c(
                payload[n("dynamic-blob-without-length-field")], bt2.DynamicBlobField
            )
            dynamic_blob_without_length_field.length = 3
            dynamic_blob_without_length_field.data = b"mdr"

            # Dynamic blob with length field
            c(
                payload[n("dynamic-blob-with-length-field-length")],
                bt2.UnsignedIntegerField,
            ).value = 5
            dynamic_blob_with_length_field = c(
                payload[n("dynamic-blob-with-length-field")],
                bt2.DynamicBlobFieldWithLengthField,
            )
            dynamic_blob_with_length_field.length = 5
            dynamic_blob_with_length_field.data = b"buick"

        self._msgs = self._gen_msgs(stream, ev)

    def _gen_msgs(self, stream: bt2.Stream, ev: bt2.EventMessage):
        yield self._create_stream_beginning_message(stream)
        yield ev
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


# Source component class which creates a single event message having a
# payload field of which the members exercise many field classes.
#
# Initialization parameter:
#
# `underscore-names` (optional boolean, default: false):
#     If true, use `_` instead of `-` in the member names.
@bt2.plugin_component_class
class AllFields(bt2.UserSourceComponent, message_iterator_class=AllFieldsIter):
    @staticmethod
    def _user_get_supported_mip_versions(
        params: bt2.MapValueConst, obj: object, log_level: bt2.LoggingLevel
    ):
        return [0, 1]

    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        mip = self._graph_mip_version
        underscore_names_param = params.get("underscore-names")
        underscore_names = (
            bool(underscore_names_param)
            if underscore_names_param is not None
            else False
        )
        n = _name_func(underscore_names)
        tc = self._create_trace_class()

        # Dynamic array with length field
        dynamic_array_with_length_field_length = tc.create_unsigned_integer_field_class(
            19
        )

        # Options with bool selector field
        option_with_bool_selector_field_selector_true = tc.create_bool_field_class()
        option_with_bool_selector_field_selector_false = tc.create_bool_field_class()
        option_with_bool_selector_field_selector_true_fl = (
            tc.create_field_location(
                bt2.FieldLocationScope.EVENT_PAYLOAD,
                [n("option-with-bool-selector-field-selector-true")],
            )
            if mip > 0
            else None
        )
        option_with_bool_selector_field_selector_false_fl = (
            tc.create_field_location(
                bt2.FieldLocationScope.EVENT_PAYLOAD,
                [n("option-with-bool-selector-field-selector-false")],
            )
            if mip > 0
            else None
        )

        # Options with integer selector field
        option_with_unsigned_integer_selector_field_selector = (
            tc.create_unsigned_integer_field_class(8)
        )
        option_with_unsigned_integer_selector_field_ranges = (
            bt2.UnsignedIntegerRangeSet([(1, 3), (18, 44)])
        )
        option_with_signed_integer_selector_field_selector = (
            tc.create_signed_integer_field_class(8)
        )
        option_with_signed_integer_selector_field_ranges = bt2.SignedIntegerRangeSet(
            [(1, 3), (18, 44)]
        )

        # Variants with integer selector field
        variant_with_unsigned_selector_field_selector = (
            tc.create_unsigned_integer_field_class(8)
        )
        variant_with_unsigned_selector_field_options = (
            (
                "var_str",
                tc.create_string_field_class(),
                bt2.UnsignedIntegerRangeSet([(5, 5)]),
            ),
        )
        variant_with_signed_selector_field_selector = (
            tc.create_signed_integer_field_class(8)
        )
        variant_with_signed_selector_field_options = (
            (
                "var_str",
                tc.create_string_field_class(),
                bt2.SignedIntegerRangeSet([(5, 5)]),
            ),
        )

        payload = tc.create_structure_field_class(
            members=(
                ("bool", tc.create_bool_field_class()),
                ("real_single", tc.create_single_precision_real_field_class()),
                ("real_double", tc.create_double_precision_real_field_class()),
                (
                    n("bit-array"),
                    tc.create_bit_array_field_class(
                        16,
                        flags=(
                            (
                                (
                                    "flag1",
                                    bt2.UnsignedIntegerRangeSet(((1, 3), (6, 9))),
                                ),
                                ("flag2", bt2.UnsignedIntegerRangeSet([(4, 6)])),
                            )
                            if mip > 0
                            else None
                        ),
                    ),
                ),
                ("int32", tc.create_signed_integer_field_class(32)),
                ("int3", tc.create_signed_integer_field_class(3)),
                (
                    "int9_hex",
                    tc.create_signed_integer_field_class(
                        9,
                        preferred_display_base=bt2.IntegerDisplayBase.HEXADECIMAL,
                    ),
                ),
                ("uint32", tc.create_unsigned_integer_field_class(32)),
                ("uint61", tc.create_unsigned_integer_field_class(61)),
                (
                    "uint5_oct",
                    tc.create_unsigned_integer_field_class(
                        5, preferred_display_base=bt2.IntegerDisplayBase.OCTAL
                    ),
                ),
                (
                    "struct",
                    tc.create_structure_field_class(
                        members=(
                            ("str", tc.create_string_field_class()),
                            (
                                "option_real",
                                tc.create_option_field_class_without_selector_field(
                                    tc.create_double_precision_real_field_class()
                                ),
                            ),
                        )
                    ),
                ),
                ("string", tc.create_string_field_class()),
                (
                    n("dynamic-array-without-length-field"),
                    tc.create_dynamic_array_field_class(
                        tc.create_double_precision_real_field_class()
                    ),
                ),
                (
                    n("dynamic-array-with-length-field-length"),
                    dynamic_array_with_length_field_length,
                ),
                (
                    n("dynamic-array-with-length-field"),
                    (
                        tc.create_dynamic_array_field_class(
                            tc.create_double_precision_real_field_class(),
                            length_fc=dynamic_array_with_length_field_length,
                        )
                        if mip == 0
                        else tc.create_dynamic_array_field_class(
                            tc.create_double_precision_real_field_class(),
                            length_field_location=tc.create_field_location(
                                bt2.FieldLocationScope.EVENT_PAYLOAD,
                                [n("dynamic-array-with-length-field-length")],
                            ),
                        )
                    ),
                ),
                (
                    n("static-array"),
                    tc.create_static_array_field_class(
                        tc.create_string_field_class(), 3
                    ),
                ),
                (
                    n("option-without-selector-field-without-value"),
                    tc.create_option_field_class_without_selector_field(
                        tc.create_double_precision_real_field_class()
                    ),
                ),
                (
                    n("option-without-selector-field-with-value"),
                    tc.create_option_field_class_without_selector_field(
                        tc.create_string_field_class()
                    ),
                ),
                (
                    n("option-with-bool-selector-field-selector-true"),
                    option_with_bool_selector_field_selector_true,
                ),
                (
                    n("option-with-bool-selector-field-selector-false"),
                    option_with_bool_selector_field_selector_false,
                ),
                (
                    n("option-with-bool-selector-field-with-value"),
                    (
                        (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_fc=option_with_bool_selector_field_selector_true,
                            )
                        )
                        if mip == 0
                        else (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_field_location=option_with_bool_selector_field_selector_true_fl,
                            )
                        )
                    ),
                ),
                (
                    n("option-with-bool-selector-field-without-value"),
                    (
                        (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_fc=option_with_bool_selector_field_selector_false,
                            )
                        )
                        if mip == 0
                        else (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_field_location=option_with_bool_selector_field_selector_false_fl,
                            )
                        )
                    ),
                ),
                (
                    n("option-with-reversed-bool-selector-field-with-value"),
                    (
                        (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_fc=option_with_bool_selector_field_selector_false,
                                selector_is_reversed=True,
                            )
                        )
                        if mip == 0
                        else (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_field_location=option_with_bool_selector_field_selector_false_fl,
                                selector_is_reversed=True,
                            )
                        )
                    ),
                ),
                (
                    n("option-with-reversed-bool-selector-field-without-value"),
                    (
                        (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_fc=option_with_bool_selector_field_selector_true,
                                selector_is_reversed=True,
                            )
                        )
                        if mip == 0
                        else (
                            tc.create_option_field_class_with_bool_selector_field(
                                tc.create_string_field_class(),
                                selector_field_location=option_with_bool_selector_field_selector_true_fl,
                                selector_is_reversed=True,
                            )
                        )
                    ),
                ),
                (
                    n("option-with-unsigned-integer-selector-field-selector"),
                    option_with_unsigned_integer_selector_field_selector,
                ),
                (
                    n("option-with-unsigned-integer-selector-field"),
                    (
                        (
                            tc.create_option_field_class_with_integer_selector_field(
                                tc.create_string_field_class(),
                                selector_fc=option_with_unsigned_integer_selector_field_selector,
                                ranges=option_with_unsigned_integer_selector_field_ranges,
                            )
                        )
                        if mip == 0
                        else (
                            tc.create_option_field_class_with_unsigned_integer_selector_field(
                                tc.create_string_field_class(),
                                selector_field_location=tc.create_field_location(
                                    bt2.FieldLocationScope.EVENT_PAYLOAD,
                                    [
                                        n(
                                            "option-with-unsigned-integer-selector-field-selector"
                                        )
                                    ],
                                ),
                                ranges=option_with_unsigned_integer_selector_field_ranges,
                            )
                        )
                    ),
                ),
                (
                    n("option-with-signed-integer-selector-field-selector"),
                    option_with_signed_integer_selector_field_selector,
                ),
                (
                    n("option-with-signed-integer-selector-field"),
                    (
                        (
                            tc.create_option_field_class_with_integer_selector_field(
                                tc.create_string_field_class(),
                                selector_fc=option_with_signed_integer_selector_field_selector,
                                ranges=option_with_signed_integer_selector_field_ranges,
                            )
                        )
                        if mip == 0
                        else (
                            tc.create_option_field_class_with_signed_integer_selector_field(
                                tc.create_string_field_class(),
                                selector_field_location=tc.create_field_location(
                                    bt2.FieldLocationScope.EVENT_PAYLOAD,
                                    [
                                        n(
                                            "option-with-signed-integer-selector-field-selector"
                                        )
                                    ],
                                ),
                                ranges=option_with_signed_integer_selector_field_ranges,
                            )
                        )
                    ),
                ),
                (
                    n("variant-without-selector-field"),
                    (
                        tc.create_variant_field_class(
                            options=(
                                ("opt1", tc.create_string_field_class()),
                                ("opt2", tc.create_string_field_class()),
                            )
                        )
                        if mip == 0
                        else tc.create_variant_field_class_without_selector_field(
                            options=(
                                ("opt1", tc.create_string_field_class()),
                                (None, tc.create_string_field_class()),
                            )
                        )
                    ),
                ),
                (
                    n("variant-with-unsigned-integer-selector-field-selector"),
                    variant_with_unsigned_selector_field_selector,
                ),
                (
                    n("variant-with-unsigned-integer-selector-field"),
                    (
                        tc.create_variant_field_class(
                            selector_fc=variant_with_unsigned_selector_field_selector,
                            options=variant_with_unsigned_selector_field_options,
                        )
                        if mip == 0
                        else (
                            tc.create_variant_field_class_with_unsigned_integer_selector_field(
                                selector_field_location=tc.create_field_location(
                                    bt2.FieldLocationScope.EVENT_PAYLOAD,
                                    [
                                        n(
                                            "variant-with-unsigned-integer-selector-field-selector"
                                        )
                                    ],
                                ),
                                options=variant_with_unsigned_selector_field_options,
                            )
                        )
                    ),
                ),
                (
                    n("variant-with-signed-integer-selector-field-selector"),
                    variant_with_signed_selector_field_selector,
                ),
                (
                    n("variant-with-signed-integer-selector-field"),
                    (
                        tc.create_variant_field_class(
                            selector_fc=variant_with_signed_selector_field_selector,
                            options=variant_with_signed_selector_field_options,
                        )
                        if mip == 0
                        else (
                            tc.create_variant_field_class_with_signed_integer_selector_field(
                                selector_field_location=tc.create_field_location(
                                    bt2.FieldLocationScope.EVENT_PAYLOAD,
                                    [
                                        n(
                                            "variant-with-signed-integer-selector-field-selector"
                                        )
                                    ],
                                ),
                                options=variant_with_signed_selector_field_options,
                            )
                        )
                    ),
                ),
            )
        )

        if mip > 0:
            payload += (
                (
                    n("static-blob"),
                    tc.create_static_blob_field_class(
                        10, media_type="application/x-gameboy-rom"
                    ),
                ),
                (
                    n("dynamic-blob-without-length-field"),
                    tc.create_dynamic_blob_field_class(
                        media_type="application/x-shockwave-flash"
                    ),
                ),
                (
                    n("dynamic-blob-with-length-field-length"),
                    tc.create_unsigned_integer_field_class(8),
                ),
                (
                    n("dynamic-blob-with-length-field"),
                    tc.create_dynamic_blob_field_class(
                        length_field_location=tc.create_field_location(
                            bt2.FieldLocationScope.EVENT_PAYLOAD,
                            [n("dynamic-blob-with-length-field-length")],
                        ),
                        media_type="application/vnd.wordperfect",
                    ),
                ),
            )

        self._add_output_port(
            "out",
            _AllFieldsPortData(
                tc.create_stream_class().create_event_class(
                    payload_field_class=payload
                ),
                underscore_names,
            ),
        )
