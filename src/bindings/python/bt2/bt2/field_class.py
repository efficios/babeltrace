# SPDX-License-Identifier: MIT
#
# Copyright (c) 2017 Philippe Proulx <pproulx@efficios.com>

import enum
import typing
import collections.abc

from bt2 import utils as bt2_utils
from bt2 import value as bt2_value
from bt2 import object as bt2_object
from bt2 import native_bt
from bt2 import field_path as bt2_field_path
from bt2 import field_location as bt2_field_location
from bt2 import user_attributes as bt2_user_attrs
from bt2 import integer_range_set as bt2_integer_range_set


def _obj_type_from_field_class_ptr_template(type_map, ptr):
    return type_map[native_bt.field_class_get_type(ptr)]


def _obj_type_from_field_class_ptr(ptr) -> "FieldClass":
    return _obj_type_from_field_class_ptr_template(_FIELD_CLASS_TYPE_TO_OBJ, ptr)


def _create_field_class_from_ptr(ptr):
    return _obj_type_from_field_class_ptr(ptr)._create_from_ptr(ptr)


def _create_field_class_from_ptr_and_get_ref_template(type_map, ptr):
    return _obj_type_from_field_class_ptr_template(
        type_map, ptr
    )._create_from_ptr_and_get_ref(ptr)


def _create_field_class_from_ptr_and_get_ref(ptr):
    return _create_field_class_from_ptr_and_get_ref_template(
        _FIELD_CLASS_TYPE_TO_OBJ, ptr
    )


def _create_field_class_from_const_ptr_and_get_ref(ptr):
    return _create_field_class_from_ptr_and_get_ref_template(
        _FIELD_CLASS_TYPE_TO_CONST_OBJ, ptr
    )


class IntegerDisplayBase(enum.IntEnum):
    BINARY = native_bt.FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_BINARY
    OCTAL = native_bt.FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_OCTAL
    DECIMAL = native_bt.FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_DECIMAL
    HEXADECIMAL = native_bt.FIELD_CLASS_INTEGER_PREFERRED_DISPLAY_BASE_HEXADECIMAL


class FieldClassConst(bt2_object._SharedObject, bt2_user_attrs._WithUserAttrsConst):
    @staticmethod
    def _get_ref(ptr):
        native_bt.field_class_get_ref(ptr)

    @staticmethod
    def _put_ref(ptr):
        native_bt.field_class_put_ref(ptr)

    @staticmethod
    def _borrow_user_attributes_ptr(ptr):
        return native_bt.field_class_borrow_user_attributes_const(ptr)

    @property
    def graph_mip_version(self) -> int:
        return native_bt.field_class_get_graph_mip_version(self._ptr)


class FieldClass(bt2_user_attrs._WithUserAttrs, FieldClassConst):
    @staticmethod
    def _borrow_user_attributes_ptr(ptr):
        return native_bt.field_class_borrow_user_attributes(ptr)

    @staticmethod
    def _set_user_attributes_ptr(obj_ptr, value_ptr):
        native_bt.field_class_set_user_attributes(obj_ptr, value_ptr)


class BoolFieldClassConst(FieldClassConst):
    _NAME = "Const boolean"


class BoolFieldClass(BoolFieldClassConst, FieldClass):
    _NAME = "Boolean"


class BitArrayFieldClassFlagConst(bt2_object._NoPublicInit):
    def _init(self, ptr):
        self._label = native_bt.field_class_bit_array_flag_get_label(ptr)
        self._ranges = bt2_integer_range_set.UnsignedIntegerRangeSetConst._create_from_ptr_and_get_ref(
            native_bt.field_class_bit_array_flag_borrow_index_ranges_const(ptr)
        )

    @property
    def label(self) -> str:
        return self._label

    @property
    def ranges(self) -> bt2_integer_range_set.UnsignedIntegerRangeSetConst:
        return self._ranges


class BitArrayFieldClassConst(
    FieldClassConst, typing.Mapping[str, BitArrayFieldClassFlagConst]
):
    _NAME = "Const bit array"

    @property
    def length(self) -> int:
        return native_bt.field_class_bit_array_get_length(self._ptr)

    def active_flags_for_value_as_integer(
        self, value_as_integer: int
    ) -> typing.List[BitArrayFieldClassFlagConst]:
        bt2_utils._check_mip_ge(self, "Bit array field class flags", 1)
        bt2_utils._check_uint64(value_as_integer)
        labels = (
            native_bt.field_class_bit_array_get_active_flag_labels_for_value_as_integer(
                self._ptr, value_as_integer
            )
        )
        return [self[label] for label in labels]

    def __len__(self) -> int:
        bt2_utils._check_mip_ge(self, "Bit array field class flags", 1)
        return native_bt.field_class_bit_array_get_flag_count(self._ptr)

    def __iter__(self) -> typing.Iterator[str]:
        bt2_utils._check_mip_ge(self, "Bit array field class flags", 1)

        for idx in range(len(self)):
            yield native_bt.field_class_bit_array_flag_get_label(
                native_bt.field_class_bit_array_borrow_flag_by_index_const(
                    self._ptr, idx
                )
            )

    def __getitem__(self, label: str) -> BitArrayFieldClassFlagConst:
        bt2_utils._check_mip_ge(self, "Bit array field class flags", 1)
        bt2_utils._check_str(label)
        flag_ptr = native_bt.field_class_bit_array_borrow_flag_by_label_const(
            self._ptr, label
        )

        if flag_ptr is None:
            raise KeyError(label)

        return BitArrayFieldClassFlagConst._create(flag_ptr)


class BitArrayFieldClass(BitArrayFieldClassConst, FieldClass):
    _NAME = "Bit array"

    def add_flag(
        self,
        label: str,
        index_ranges: bt2_integer_range_set.UnsignedIntegerRangeSetConst,
    ):
        bt2_utils._check_mip_ge(self, "Bit array field class flags", 1)
        bt2_utils._check_str(label)
        bt2_utils._check_type(
            index_ranges, bt2_integer_range_set.UnsignedIntegerRangeSetConst
        )

        if label in self:
            raise ValueError(f"Duplicate flag label '{label}'")

        for rng in index_ranges:
            if rng.upper >= self.length:
                raise ValueError(
                    f"Index range's bound ({rng.upper}) is too large for bit array length ({self.length})"
                )

        bt2_utils._handle_func_status(
            native_bt.field_class_bit_array_add_flag(
                self._ptr, label, index_ranges._ptr
            )
        )

    def __iadd__(
        self,
        mappings: typing.Iterable[
            typing.Tuple[str, bt2_integer_range_set.UnsignedIntegerRangeSetConst]
        ],
    ) -> "BitArrayFieldClass":
        for label, ranges in mappings:
            self.add_flag(label, ranges)

        return self


class IntegerFieldClassConst(FieldClassConst):
    @property
    def field_value_range(self) -> int:
        return native_bt.field_class_integer_get_field_value_range(self._ptr)

    @property
    def preferred_display_base(self) -> IntegerDisplayBase:
        return IntegerDisplayBase(
            native_bt.field_class_integer_get_preferred_display_base(self._ptr)
        )


class IntegerFieldClass(FieldClass, IntegerFieldClassConst):
    def _set_field_value_range(self, size):
        bt2_utils._check_int(size)

        if size < 1 or size > 64:
            raise ValueError(f"Value is outside valid range [1, 64] ({size})")

        native_bt.field_class_integer_set_field_value_range(self._ptr, size)

    def _set_preferred_display_base(self, base: IntegerDisplayBase):
        if isinstance(base, int):
            base = IntegerDisplayBase(base)

        bt2_utils._check_type(base, IntegerDisplayBase)
        native_bt.field_class_integer_set_preferred_display_base(self._ptr, base.value)


class UnsignedIntegerFieldClassConst(IntegerFieldClassConst, FieldClassConst):
    _NAME = "Const unsigned integer"


class UnsignedIntegerFieldClass(
    UnsignedIntegerFieldClassConst, IntegerFieldClass, FieldClass
):
    _NAME = "Unsigned integer"


class SignedIntegerFieldClassConst(IntegerFieldClassConst, FieldClassConst):
    _NAME = "Const signed integer"


class SignedIntegerFieldClass(
    SignedIntegerFieldClassConst, IntegerFieldClass, FieldClass
):
    _NAME = "Signed integer"


class RealFieldClassConst(FieldClassConst):
    pass


class SinglePrecisionRealFieldClassConst(RealFieldClassConst):
    _NAME = "Const single-precision real"


class DoublePrecisionRealFieldClassConst(RealFieldClassConst):
    _NAME = "Const double-precision real"


class RealFieldClass(FieldClass, RealFieldClassConst):
    pass


class SinglePrecisionRealFieldClass(RealFieldClass):
    _NAME = "Single-precision real"


class DoublePrecisionRealFieldClass(RealFieldClass):
    _NAME = "Double-precision real"


# an enumeration field class mapping does not have a reference count, so
# we copy the properties here to avoid eventual memory access errors.
class EnumerationFieldClassMappingConst(bt2_object._NoPublicInit):
    def _init(self, mapping_ptr):
        self._label = native_bt.field_class_enumeration_mapping_get_label(
            self._as_enumeration_field_class_mapping_ptr(mapping_ptr)
        )
        self._ranges = self._range_set_pycls._create_from_ptr_and_get_ref(
            self._mapping_borrow_ranges_ptr(mapping_ptr)
        )

    @property
    def label(self) -> str:
        return self._label

    @property
    def ranges(self) -> bt2_integer_range_set.IntegerRangeSetConst:
        return self._ranges


class UnsignedEnumerationFieldClassMappingConst(EnumerationFieldClassMappingConst):
    _range_set_pycls = bt2_integer_range_set.UnsignedIntegerRangeSetConst
    _as_enumeration_field_class_mapping_ptr = staticmethod(
        native_bt.field_class_enumeration_unsigned_mapping_as_mapping_const
    )
    _mapping_borrow_ranges_ptr = staticmethod(
        native_bt.field_class_enumeration_unsigned_mapping_borrow_ranges_const
    )


class SignedEnumerationFieldClassMappingConst(EnumerationFieldClassMappingConst):
    _range_set_pycls = bt2_integer_range_set.SignedIntegerRangeSetConst
    _as_enumeration_field_class_mapping_ptr = staticmethod(
        native_bt.field_class_enumeration_signed_mapping_as_mapping_const
    )
    _mapping_borrow_ranges_ptr = staticmethod(
        native_bt.field_class_enumeration_signed_mapping_borrow_ranges_const
    )


class EnumerationFieldClassConst(
    IntegerFieldClassConst, typing.Mapping[str, EnumerationFieldClassMappingConst]
):
    def __len__(self) -> int:
        return native_bt.field_class_enumeration_get_mapping_count(self._ptr)

    def mappings_for_value(
        self, value: int
    ) -> typing.List[EnumerationFieldClassMappingConst]:
        self._check_int_type(value)

        labels = self._get_mapping_labels_for_value(self._ptr, value)
        return [self[label] for label in labels]

    def __iter__(self) -> typing.Iterator[str]:
        for idx in range(len(self)):
            yield self._mapping_pycls._create(
                self._borrow_mapping_ptr_by_index(self._ptr, idx)
            ).label

    def __getitem__(self, label: str) -> EnumerationFieldClassMappingConst:
        bt2_utils._check_str(label)
        mapping_ptr = self._borrow_mapping_ptr_by_label(self._ptr, label)

        if mapping_ptr is None:
            raise KeyError(label)

        return self._mapping_pycls._create(mapping_ptr)


class EnumerationFieldClass(EnumerationFieldClassConst, IntegerFieldClass):
    def _add_mapping(
        self, label: str, ranges: bt2_integer_range_set.IntegerRangeSetConst
    ):
        bt2_utils._check_str(label)
        bt2_utils._check_type(ranges, self._range_set_pycls)

        if label in self:
            raise ValueError(f"duplicate mapping label '{label}'")

        bt2_utils._handle_func_status(
            self._add_mapping_ptr(self._ptr, label, ranges._ptr),
            "cannot add mapping to enumeration field class object",
        )

    def _iadd(
        self,
        mappings: typing.Iterable[
            typing.Tuple[str, bt2_integer_range_set.IntegerRangeSetConst]
        ],
    ) -> "EnumerationFieldClass":
        for label, ranges in mappings:
            self.add_mapping(label, ranges)

        return self


class UnsignedEnumerationFieldClassConst(
    EnumerationFieldClassConst, UnsignedIntegerFieldClassConst
):
    _NAME = "Const unsigned enumeration"
    _borrow_mapping_ptr_by_label = staticmethod(
        native_bt.field_class_enumeration_unsigned_borrow_mapping_by_label_const
    )
    _borrow_mapping_ptr_by_index = staticmethod(
        native_bt.field_class_enumeration_unsigned_borrow_mapping_by_index_const
    )
    _mapping_pycls = property(lambda _: UnsignedEnumerationFieldClassMappingConst)
    _get_mapping_labels_for_value = staticmethod(
        native_bt.field_class_enumeration_unsigned_get_mapping_labels_for_value
    )
    _check_int_type = staticmethod(bt2_utils._check_uint64)


class UnsignedEnumerationFieldClass(
    UnsignedEnumerationFieldClassConst,
    EnumerationFieldClass,
    UnsignedIntegerFieldClass,
):
    _NAME = "Unsigned enumeration"
    _range_set_pycls = bt2_integer_range_set.UnsignedIntegerRangeSet
    _add_mapping_ptr = staticmethod(
        native_bt.field_class_enumeration_unsigned_add_mapping
    )

    def add_mapping(
        self, label: str, ranges: bt2_integer_range_set.UnsignedIntegerRangeSetConst
    ):
        self._add_mapping(label, ranges)

    def __iadd__(
        self,
        mappings: typing.Iterable[
            typing.Tuple[str, bt2_integer_range_set.UnsignedIntegerRangeSetConst]
        ],
    ) -> "UnsignedEnumerationFieldClass":
        for label, ranges in mappings:
            self.add_mapping(label, ranges)

        return self


class SignedEnumerationFieldClassConst(
    EnumerationFieldClassConst, SignedIntegerFieldClassConst
):
    _NAME = "Const signed enumeration"
    _borrow_mapping_ptr_by_label = staticmethod(
        native_bt.field_class_enumeration_signed_borrow_mapping_by_label_const
    )
    _borrow_mapping_ptr_by_index = staticmethod(
        native_bt.field_class_enumeration_signed_borrow_mapping_by_index_const
    )
    _mapping_pycls = property(lambda _: SignedEnumerationFieldClassMappingConst)
    _get_mapping_labels_for_value = staticmethod(
        native_bt.field_class_enumeration_signed_get_mapping_labels_for_value
    )
    _check_int_type = staticmethod(bt2_utils._check_int64)


class SignedEnumerationFieldClass(
    SignedEnumerationFieldClassConst, EnumerationFieldClass, SignedIntegerFieldClass
):
    _NAME = "Signed enumeration"
    _range_set_pycls = bt2_integer_range_set.SignedIntegerRangeSet
    _add_mapping_ptr = staticmethod(
        native_bt.field_class_enumeration_signed_add_mapping
    )

    def add_mapping(
        self, label: str, ranges: bt2_integer_range_set.SignedIntegerRangeSetConst
    ):
        self._add_mapping(label, ranges)

    def __iadd__(
        self,
        mappings: typing.Iterable[
            typing.Tuple[str, bt2_integer_range_set.SignedIntegerRangeSetConst]
        ],
    ) -> "SignedEnumerationFieldClass":
        for label, ranges in mappings:
            self.add_mapping(label, ranges)

        return self


class StringFieldClassConst(FieldClassConst):
    _NAME = "Const string"


class StringFieldClass(StringFieldClassConst, FieldClass):
    _NAME = "String"


class StructureFieldClassMemberConst(
    bt2_object._NoPublicInit, bt2_user_attrs._WithUserAttrsConst
):
    @property
    def _ptr(self):
        return self._member_ptr

    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_const_ptr_and_get_ref
    )
    _borrow_field_class_ptr = staticmethod(
        native_bt.field_class_structure_member_borrow_field_class_const
    )

    @staticmethod
    def _borrow_user_attributes_ptr(ptr):
        return native_bt.field_class_structure_member_borrow_user_attributes_const(ptr)

    def _init(self, owning_struct_fc, member_ptr):
        # this field class owns the member; keeping it here maintains
        # the member alive as members are not shared objects
        self._owning_struct_fc = owning_struct_fc
        self._member_ptr = member_ptr

    @property
    def name(self) -> str:
        return native_bt.field_class_structure_member_get_name(self._member_ptr)

    @property
    def field_class(self) -> FieldClassConst:
        return self._create_field_class_from_ptr_and_get_ref(
            self._borrow_field_class_ptr(self._member_ptr)
        )


class StructureFieldClassMember(
    bt2_user_attrs._WithUserAttrs, StructureFieldClassMemberConst
):
    _borrow_field_class_ptr = staticmethod(
        native_bt.field_class_structure_member_borrow_field_class
    )

    @staticmethod
    def _borrow_user_attributes_ptr(ptr):
        return native_bt.field_class_structure_member_borrow_user_attributes(ptr)

    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_ptr_and_get_ref
    )

    @staticmethod
    def _set_user_attributes_ptr(obj_ptr, value_ptr):
        native_bt.field_class_structure_member_set_user_attributes(obj_ptr, value_ptr)


class StructureFieldClassConst(
    FieldClassConst, typing.Mapping[str, StructureFieldClassMemberConst]
):
    _NAME = "Const structure"
    _borrow_member_ptr_by_index = staticmethod(
        native_bt.field_class_structure_borrow_member_by_index_const
    )
    _borrow_member_ptr_by_name = staticmethod(
        native_bt.field_class_structure_borrow_member_by_name_const
    )

    def __len__(self) -> int:
        return native_bt.field_class_structure_get_member_count(self._ptr)

    def _getitem(self, key: str):
        if not isinstance(key, str):
            raise TypeError(
                f"key must be a 'str' object, got '{key.__class__.__name__}'"
            )

        member_ptr = self._borrow_member_ptr_by_name(self._ptr, key)

        if member_ptr is None:
            raise KeyError(key)

        return member_ptr

    def __getitem__(self, key: str) -> StructureFieldClassMemberConst:
        return StructureFieldClassMemberConst._create(self, self._getitem(key))

    def __iter__(self) -> typing.Iterator[str]:
        for idx in range(len(self)):
            yield native_bt.field_class_structure_member_get_name(
                self._borrow_member_ptr_by_index(self._ptr, idx)
            )

    def _member_at_index(self, index: int):
        bt2_utils._check_uint64(index)

        if index >= len(self):
            raise IndexError

        return self._borrow_member_ptr_by_index(self._ptr, index)

    def member_at_index(self, index: int) -> StructureFieldClassMemberConst:
        return StructureFieldClassMemberConst._create(
            self, self._member_at_index(index)
        )


class StructureFieldClass(StructureFieldClassConst, FieldClass):
    _NAME = "Structure"
    _borrow_member_ptr_by_index = staticmethod(
        native_bt.field_class_structure_borrow_member_by_index
    )
    _borrow_member_ptr_by_name = staticmethod(
        native_bt.field_class_structure_borrow_member_by_name
    )

    def __getitem__(self, key: str) -> StructureFieldClassMember:
        return StructureFieldClassMember._create(self, self._getitem(key))

    def member_at_index(self, index: int) -> StructureFieldClassMember:
        return StructureFieldClassMember._create(self, self._member_at_index(index))

    def append_member(
        self,
        name: str,
        field_class: FieldClass,
        user_attributes: typing.Optional[bt2_value.ConvertibleToMapValue] = None,
    ):
        bt2_utils._check_str(name)
        bt2_utils._check_type(field_class, FieldClass)

        if name in self:
            raise ValueError(f"duplicate member name '{name}'")

        # check now that user attributes are valid
        user_attributes_value = bt2_value.create_value(user_attributes)

        bt2_utils._handle_func_status(
            native_bt.field_class_structure_append_member(
                self._ptr, name, field_class._ptr
            ),
            "cannot append member to structure field class object",
        )

        if user_attributes is not None:
            self[name]._set_user_attributes(user_attributes_value)

    def __iadd__(
        self,
        members: typing.Iterable[
            typing.Union[
                typing.Tuple[str, FieldClass],
                typing.Tuple[
                    str,
                    FieldClass,
                    typing.Optional[bt2_value.MapValueConst],
                ],
            ]
        ],
    ) -> "StructureFieldClass":
        for member in members:
            if len(member) == 2:
                name, field_class = member
                user_attributes = None
            elif len(member) == 3:
                name, field_class, user_attributes = member
            else:
                raise ValueError(f"invalid member tuple length: {len(member)}")

            self.append_member(name, field_class, user_attributes)

        return self


class OptionFieldClassConst(FieldClassConst):
    _NAME = "Const option"
    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_const_ptr_and_get_ref
    )
    _borrow_field_class_ptr = staticmethod(
        native_bt.field_class_option_borrow_field_class_const
    )

    @property
    def field_class(self) -> FieldClassConst:
        elem_fc_ptr = self._borrow_field_class_ptr(self._ptr)
        return self._create_field_class_from_ptr_and_get_ref(elem_fc_ptr)


class OptionFieldClassWithSelectorFieldConst(OptionFieldClassConst):
    _NAME = "Const option (with selector)"

    @property
    def selector_field_path(self) -> typing.Optional[bt2_field_path.FieldPathConst]:
        bt2_utils._check_mip_eq(self, "Selector field path", 0)

        ptr = native_bt.field_class_option_with_selector_field_borrow_selector_field_path_const(
            self._ptr
        )
        if ptr is None:
            return

        return bt2_field_path.FieldPathConst._create_from_ptr_and_get_ref(ptr)

    @property
    def selector_field_location(self) -> bt2_field_location.FieldLocationConst:
        bt2_utils._check_mip_ge(self, "Selector field location", 1)

        return bt2_field_location.FieldLocationConst._create_from_ptr_and_get_ref(
            native_bt.field_class_option_with_selector_field_borrow_selector_field_location_const(
                self._ptr
            )
        )


OptionWithSelectorFieldClassConst = OptionFieldClassWithSelectorFieldConst


class OptionFieldClassWithBoolSelectorFieldConst(
    OptionFieldClassWithSelectorFieldConst
):
    _NAME = "Const option (with boolean selector)"

    @property
    def selector_is_reversed(self) -> bool:
        return bool(
            native_bt.field_class_option_with_selector_field_bool_selector_is_reversed(
                self._ptr
            )
        )


OptionWithBoolSelectorFieldClassConst = OptionFieldClassWithBoolSelectorFieldConst


class OptionFieldClassWithIntegerSelectorFieldConst(
    OptionFieldClassWithSelectorFieldConst
):
    _NAME = "Const option (with integer selector)"

    @property
    def ranges(self) -> bt2_integer_range_set.IntegerRangeSetConst:
        return self._range_set_pycls._create_from_ptr_and_get_ref(
            self._borrow_selector_ranges_ptr(self._ptr)
        )


OptionWithIntegerSelectorFieldClassConst = OptionFieldClassWithIntegerSelectorFieldConst


class OptionFieldClassWithUnsignedIntegerSelectorFieldConst(
    OptionFieldClassWithIntegerSelectorFieldConst
):
    _NAME = "Const option (with unsigned integer selector)"
    _range_set_pycls = bt2_integer_range_set.UnsignedIntegerRangeSetConst
    _borrow_selector_ranges_ptr = staticmethod(
        native_bt.field_class_option_with_selector_field_integer_unsigned_borrow_selector_ranges_const
    )


OptionWithUnsignedIntegerSelectorFieldClassConst = (
    OptionFieldClassWithUnsignedIntegerSelectorFieldConst
)


class OptionFieldClassWithSignedIntegerSelectorFieldConst(
    OptionFieldClassWithIntegerSelectorFieldConst
):
    _NAME = "Const option (with signed integer selector)"
    _range_set_pycls = bt2_integer_range_set.SignedIntegerRangeSetConst
    _borrow_selector_ranges_ptr = staticmethod(
        native_bt.field_class_option_with_selector_field_integer_signed_borrow_selector_ranges_const
    )


OptionWithSignedIntegerSelectorFieldClassConst = (
    OptionFieldClassWithSignedIntegerSelectorFieldConst
)


class OptionFieldClass(OptionFieldClassConst, FieldClass):
    _NAME = "Option"
    _borrow_field_class_ptr = staticmethod(
        native_bt.field_class_option_borrow_field_class
    )
    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_ptr_and_get_ref
    )


class OptionFieldClassWithSelectorField(
    OptionFieldClassWithSelectorFieldConst, OptionFieldClass
):
    _NAME = "Option (with selector)"


OptionWithSelectorFieldClass = OptionFieldClassWithSelectorField


class OptionFieldClassWithBoolSelectorField(
    OptionFieldClassWithBoolSelectorFieldConst, OptionFieldClassWithSelectorField
):
    _NAME = "Option (with boolean selector)"

    def _set_selector_is_reversed(self, selector_is_reversed):
        bt2_utils._check_bool(selector_is_reversed)
        native_bt.field_class_option_with_selector_field_bool_set_selector_is_reversed(
            self._ptr, selector_is_reversed
        )


OptionWithBoolSelectorFieldClass = OptionFieldClassWithBoolSelectorField


class OptionFieldClassWithIntegerSelectorField(
    OptionFieldClassWithIntegerSelectorFieldConst, OptionFieldClassWithSelectorField
):
    _NAME = "Option (with integer selector)"


OptionWithIntegerSelectorFieldClass = OptionFieldClassWithIntegerSelectorField


class OptionFieldClassWithUnsignedIntegerSelectorField(
    OptionFieldClassWithUnsignedIntegerSelectorFieldConst,
    OptionFieldClassWithIntegerSelectorField,
):
    _NAME = "Option (with unsigned integer selector)"


OptionWithUnsignedIntegerSelectorFieldClass = (
    OptionFieldClassWithUnsignedIntegerSelectorField
)


class OptionFieldClassWithSignedIntegerSelectorField(
    OptionFieldClassWithSignedIntegerSelectorFieldConst,
    OptionFieldClassWithIntegerSelectorField,
):
    _NAME = "Option (with signed integer selector)"


OptionWithSignedIntegerSelectorFieldClass = (
    OptionFieldClassWithSignedIntegerSelectorField
)


class VariantFieldClassOptionConst(
    bt2_object._NoPublicInit, bt2_user_attrs._WithUserAttrsConst
):
    @property
    def _ptr(self):
        return self._opt_ptr

    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_const_ptr_and_get_ref
    )
    _borrow_field_class_ptr = staticmethod(
        native_bt.field_class_variant_option_borrow_field_class_const
    )

    @staticmethod
    def _borrow_user_attributes_ptr(ptr):
        return native_bt.field_class_variant_option_borrow_user_attributes_const(ptr)

    def _init(self, owning_var_fc, ptr):
        # this field class owns the option; keeping it here maintains
        # the option alive as options are not shared objects
        self._owning_var_fc = owning_var_fc
        self._opt_ptr = ptr

    @property
    def name(self) -> typing.Optional[str]:
        return native_bt.field_class_variant_option_get_name(self._opt_ptr)

    @property
    def field_class(self) -> FieldClassConst:
        return self._create_field_class_from_ptr_and_get_ref(
            self._borrow_field_class_ptr(self._opt_ptr)
        )


class VariantFieldClassOption(
    bt2_user_attrs._WithUserAttrs, VariantFieldClassOptionConst
):
    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_ptr_and_get_ref
    )
    _borrow_field_class_ptr = staticmethod(
        native_bt.field_class_variant_option_borrow_field_class
    )

    @staticmethod
    def _borrow_user_attributes_ptr(ptr):
        return native_bt.field_class_variant_option_borrow_user_attributes(ptr)

    @staticmethod
    def _set_user_attributes_ptr(obj_ptr, value_ptr):
        native_bt.field_class_variant_option_set_user_attributes(obj_ptr, value_ptr)


class VariantFieldClassWithIntegerSelectorFieldOptionConst(
    VariantFieldClassOptionConst
):
    # `ptr` is a variant field class option with an integer selector
    # field (specific option).
    def _init(self, owning_var_fc, ptr):
        self._spec_ptr = ptr
        super()._init(owning_var_fc, self._as_option_ptr(ptr))

    @property
    def ranges(self) -> bt2_integer_range_set.IntegerRangeSetConst:
        return self._range_set_pycls._create_from_ptr_and_get_ref(
            self._borrow_ranges_ptr(self._spec_ptr)
        )


class VariantFieldClassWithIntegerSelectorFieldOption(
    VariantFieldClassWithIntegerSelectorFieldOptionConst, VariantFieldClassOption
):
    pass


class VariantFieldClassWithSignedIntegerSelectorFieldOptionConst(
    VariantFieldClassWithIntegerSelectorFieldOptionConst
):
    _as_option_ptr = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_signed_option_as_option_const
    )
    _borrow_ranges_ptr = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_signed_option_borrow_ranges_const
    )
    _range_set_pycls = bt2_integer_range_set.SignedIntegerRangeSetConst


class VariantFieldClassWithSignedIntegerSelectorFieldOption(
    VariantFieldClassWithSignedIntegerSelectorFieldOptionConst,
    VariantFieldClassWithIntegerSelectorFieldOption,
):
    pass


class VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst(
    VariantFieldClassWithIntegerSelectorFieldOptionConst
):
    _as_option_ptr = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_unsigned_option_as_option_const
    )
    _borrow_ranges_ptr = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_unsigned_option_borrow_ranges_const
    )
    _range_set_pycls = bt2_integer_range_set.UnsignedIntegerRangeSetConst


class VariantFieldClassWithUnsignedIntegerSelectorFieldOption(
    VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst,
    VariantFieldClassWithIntegerSelectorFieldOption,
):
    pass


class VariantFieldClassConst(
    FieldClassConst,
    typing.Mapping[typing.Union[str, int], VariantFieldClassOptionConst],
):
    _NAME = "Const variant"
    _borrow_option_ptr_by_name = staticmethod(
        native_bt.field_class_variant_borrow_option_by_name_const
    )
    _borrow_option_ptr_by_index = staticmethod(
        native_bt.field_class_variant_borrow_option_by_index_const
    )

    @staticmethod
    def _as_option_ptr(opt_ptr):
        return opt_ptr

    def __len__(self) -> int:
        return native_bt.field_class_variant_get_option_count(self._ptr)

    def _getitem(self, key: typing.Union[str, int]):
        if self.graph_mip_version == 0:
            key = bt2_utils._check_str(key)
            opt = self._option_with_name(key)

            if opt is None:
                raise KeyError(key)

            return opt
        else:
            key = bt2_utils._check_int(key)

            if key < 0 or key >= len(self):
                raise KeyError(key)

            return self._option_at_index(key)

    def __getitem__(self, key: typing.Union[str, int]) -> VariantFieldClassOptionConst:
        return VariantFieldClassOptionConst._create(self, self._getitem(key))

    def __iter__(
        self,
    ) -> typing.Iterator[typing.Union[str, int]]:
        for idx in range(len(self)):
            yield (
                native_bt.field_class_variant_option_get_name(
                    self._as_option_ptr(
                        self._borrow_option_ptr_by_index(self._ptr, idx)
                    )
                )
                if self.graph_mip_version == 0
                else idx
            )

    def _option_at_index(self, index: int):
        bt2_utils._check_uint64(index)

        if index >= len(self):
            raise IndexError

        return self._borrow_option_ptr_by_index(self._ptr, index)

    def option_at_index(self, index: int) -> VariantFieldClassOptionConst:
        return VariantFieldClassOptionConst._create(self, self._option_at_index(index))

    def _option_with_name(self, name: str):
        bt2_utils._check_str(name)
        return self._borrow_option_ptr_by_name(self._ptr, name)

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassOptionConst]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassOptionConst._create(self, opt_ptr)


class VariantFieldClass(VariantFieldClassConst, FieldClass, collections.abc.Mapping):
    _NAME = "Variant"
    _borrow_option_ptr_by_name = staticmethod(
        native_bt.field_class_variant_borrow_option_by_name
    )
    _borrow_option_ptr_by_index = staticmethod(
        native_bt.field_class_variant_borrow_option_by_index
    )
    _variant_option_pycls = VariantFieldClassOption

    def __getitem__(self, key: typing.Union[str, int]) -> VariantFieldClassOption:
        return VariantFieldClassOption._create(self, self._getitem(key))

    def option_at_index(self, index: int) -> VariantFieldClassOption:
        return VariantFieldClassOption._create(self, self._option_at_index(index))

    def option_with_name(self, name: str) -> typing.Optional[VariantFieldClassOption]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassOption._create(self, opt_ptr)


class VariantFieldClassWithoutSelectorFieldConst(VariantFieldClassConst):
    _NAME = "Const variant (without selector)"


VariantFieldClassWithoutSelectorConst = VariantFieldClassWithoutSelectorFieldConst


class VariantFieldClassWithoutSelectorField(
    VariantFieldClassWithoutSelectorFieldConst, VariantFieldClass
):
    _NAME = "Variant (without selector)"

    def append_option(
        self,
        name: typing.Optional[str],
        field_class: FieldClass,
        user_attributes: typing.Optional[bt2_value.ConvertibleToMapValue] = None,
    ):
        # Name is mandatory in MIP 0
        if self.graph_mip_version == 0 or name is not None:
            bt2_utils._check_str(name)

        bt2_utils._check_type(field_class, FieldClass)

        if name is not None and self._option_with_name(name) is not None:
            raise ValueError(f"duplicate option name '{name}'")

        # check now that user attributes are valid
        user_attributes_value = bt2_value.create_value(user_attributes)

        bt2_utils._handle_func_status(
            native_bt.field_class_variant_without_selector_append_option(
                self._ptr, name, field_class._ptr
            ),
            "cannot append option to variant field class object",
        )

        if user_attributes is not None:
            self.option_at_index(len(self) - 1)._set_user_attributes(
                user_attributes_value
            )

    def __iadd__(
        self,
        options: typing.Iterable[
            typing.Union[
                typing.Tuple[typing.Optional[str], FieldClass],
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    typing.Optional[bt2_value.MapValueConst],
                ],
            ]
        ],
    ) -> "VariantFieldClassWithoutSelectorField":
        for option in options:
            if len(option) == 2:
                name, field_class = option
                user_attributes = None
            elif len(option) == 3:
                name, field_class, user_attributes = option
            else:
                raise ValueError(f"invalid option tuple length: {len(option)}")

            self.append_option(name, field_class, user_attributes)

        return self


VariantFieldClassWithoutSelector = VariantFieldClassWithoutSelectorField


class VariantFieldClassWithIntegerSelectorFieldConst(VariantFieldClassConst):
    _NAME = "Const variant (with selector)"

    def __getitem__(
        self, key: typing.Union[str, int]
    ) -> VariantFieldClassWithIntegerSelectorFieldOptionConst:
        return VariantFieldClassWithIntegerSelectorFieldOptionConst._create(
            self, self._getitem(key)
        )

    def option_at_index(
        self, index: int
    ) -> VariantFieldClassWithIntegerSelectorFieldOptionConst:
        return VariantFieldClassWithIntegerSelectorFieldOptionConst._create(
            self, self._option_at_index(index)
        )

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassWithIntegerSelectorFieldOptionConst]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassWithIntegerSelectorFieldOptionConst._create(
            self, opt_ptr
        )

    @property
    def selector_field_path(self) -> typing.Optional[bt2_field_path.FieldPathConst]:
        bt2_utils._check_mip_eq(self, "Selector field path", 0)

        ptr = native_bt.field_class_variant_with_selector_field_borrow_selector_field_path_const(
            self._ptr
        )

        if ptr is None:
            return

        return bt2_field_path.FieldPathConst._create_from_ptr_and_get_ref(ptr)

    @property
    def selector_field_location(self) -> bt2_field_location.FieldLocationConst:
        bt2_utils._check_mip_ge(self, "Selector field location", 1)

        return bt2_field_location.FieldLocationConst._create_from_ptr_and_get_ref(
            native_bt.field_class_variant_with_selector_field_borrow_selector_field_location_const(
                self._ptr
            )
        )


VariantFieldClassWithIntegerSelectorConst = (
    VariantFieldClassWithIntegerSelectorFieldConst
)


class VariantFieldClassWithIntegerSelectorField(
    VariantFieldClassWithIntegerSelectorFieldConst, VariantFieldClass
):
    _NAME = "Variant (with selector)"

    def __getitem__(
        self, key: typing.Union[str, int]
    ) -> VariantFieldClassWithIntegerSelectorFieldOption:
        return VariantFieldClassWithIntegerSelectorFieldOption._create(
            self, self._getitem(key)
        )

    def option_at_index(
        self, index: int
    ) -> VariantFieldClassWithIntegerSelectorFieldOption:
        return VariantFieldClassWithIntegerSelectorFieldOption._create(
            self, self._option_at_index(index)
        )

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassWithIntegerSelectorFieldOption]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassWithIntegerSelectorFieldOption._create(self, opt_ptr)

    def _append_option(
        self,
        name: typing.Optional[str],
        field_class: FieldClass,
        ranges: bt2_integer_range_set.IntegerRangeSetConst,
        user_attributes: typing.Optional[bt2_value.ConvertibleToMapValue] = None,
    ):
        # Name is mandatory in MIP 0
        if self.graph_mip_version == 0 or name is not None:
            bt2_utils._check_str(name)

        bt2_utils._check_type(field_class, FieldClass)
        bt2_utils._check_type(ranges, self._variant_option_pycls._range_set_pycls)

        if name is not None and self._option_with_name(name) is not None:
            raise ValueError(f"duplicate option name '{name}'")

        if len(ranges) == 0:
            raise ValueError("range set is empty")

        # check now that user attributes are valid
        user_attributes_value = bt2_value.create_value(user_attributes)

        # TODO: check overlaps (precondition of self._append_option())

        bt2_utils._handle_func_status(
            self._append_option_ptr(self._ptr, name, field_class._ptr, ranges._ptr),
            "cannot append option to variant field class object",
        )

        if user_attributes is not None:
            self.option_at_index(len(self) - 1)._set_user_attributes(
                user_attributes_value
            )

    def _iadd(
        self,
        options: typing.Iterable[
            typing.Union[
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    bt2_integer_range_set.IntegerRangeSetConst,
                ],
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    bt2_integer_range_set.IntegerRangeSetConst,
                    typing.Optional[bt2_value.MapValueConst],
                ],
            ],
        ],
    ):
        for option in options:
            if len(option) == 3:
                name, field_class, ranges = option
                user_attributes = None
            elif len(option) == 4:
                name, field_class, ranges, user_attributes = option
            else:
                raise ValueError(f"invalid option tuple length: {len(option)}")

            self.append_option(name, field_class, ranges, user_attributes)

        return self


VariantFieldClassWithIntegerSelector = VariantFieldClassWithIntegerSelectorField


class VariantFieldClassWithUnsignedIntegerSelectorFieldConst(
    VariantFieldClassWithIntegerSelectorFieldConst
):
    _NAME = "Const variant (with unsigned integer selector)"
    _variant_option_pycls = VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst
    _borrow_option_ptr_by_name = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_unsigned_borrow_option_by_name_const
    )
    _borrow_option_ptr_by_index = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_unsigned_borrow_option_by_index_const
    )
    _as_option_ptr = staticmethod(
        VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst._as_option_ptr
    )

    def __getitem__(
        self, key: typing.Union[str, int]
    ) -> VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst:
        return VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst._create(
            self, self._getitem(key)
        )

    def option_at_index(
        self, index: int
    ) -> VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst:
        return VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst._create(
            self, self._option_at_index(index)
        )

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst._create(
            self, opt_ptr
        )


VariantFieldClassWithUnsignedIntegerSelectorConst = (
    VariantFieldClassWithUnsignedIntegerSelectorFieldConst
)


class VariantFieldClassWithUnsignedIntegerSelectorField(
    VariantFieldClassWithUnsignedIntegerSelectorFieldConst,
    VariantFieldClassWithIntegerSelectorField,
):
    _NAME = "Variant (with unsigned integer selector)"
    _variant_option_pycls = VariantFieldClassWithUnsignedIntegerSelectorFieldOption
    _as_option_ptr = staticmethod(_variant_option_pycls._as_option_ptr)
    _append_option_ptr = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_unsigned_append_option
    )

    def __getitem__(
        self, key: typing.Union[str, int]
    ) -> VariantFieldClassWithUnsignedIntegerSelectorFieldOption:
        return VariantFieldClassWithUnsignedIntegerSelectorFieldOption._create(
            self, self._getitem(key)
        )

    def option_at_index(
        self, index: int
    ) -> VariantFieldClassWithUnsignedIntegerSelectorFieldOption:
        return VariantFieldClassWithUnsignedIntegerSelectorFieldOption._create(
            self, self._option_at_index(index)
        )

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassWithUnsignedIntegerSelectorFieldOption]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassWithUnsignedIntegerSelectorFieldOption._create(
            self, opt_ptr
        )

    def append_option(
        self,
        name: typing.Optional[str],
        field_class: FieldClass,
        ranges: bt2_integer_range_set.UnsignedIntegerRangeSetConst,
        user_attributes: typing.Optional[bt2_value.ConvertibleToMapValue] = None,
    ):
        return self._append_option(name, field_class, ranges, user_attributes)

    def __iadd__(
        self,
        options: typing.Iterable[
            typing.Union[
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    bt2_integer_range_set.UnsignedIntegerRangeSetConst,
                ],
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    bt2_integer_range_set.UnsignedIntegerRangeSetConst,
                    typing.Optional[bt2_value.MapValueConst],
                ],
            ],
        ],
    ):
        return self._iadd(options)


VariantFieldClassWithUnsignedIntegerSelector = (
    VariantFieldClassWithUnsignedIntegerSelectorField
)


class VariantFieldClassWithSignedIntegerSelectorFieldConst(
    VariantFieldClassWithIntegerSelectorFieldConst
):
    _NAME = "Const variant (with signed integer selector)"
    _variant_option_pycls = VariantFieldClassWithSignedIntegerSelectorFieldOptionConst
    _borrow_option_ptr_by_name = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_signed_borrow_option_by_name_const
    )
    _borrow_option_ptr_by_index = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_signed_borrow_option_by_index_const
    )
    _as_option_ptr = staticmethod(
        VariantFieldClassWithSignedIntegerSelectorFieldOptionConst._as_option_ptr
    )

    def __getitem__(
        self, key: typing.Union[str, int]
    ) -> VariantFieldClassWithSignedIntegerSelectorFieldOptionConst:
        return VariantFieldClassWithSignedIntegerSelectorFieldOptionConst._create(
            self, self._getitem(key)
        )

    def option_at_index(
        self, index: int
    ) -> VariantFieldClassWithSignedIntegerSelectorFieldOptionConst:
        return VariantFieldClassWithSignedIntegerSelectorFieldOptionConst._create(
            self, self._option_at_index(index)
        )

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassWithSignedIntegerSelectorFieldOptionConst]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassWithSignedIntegerSelectorFieldOptionConst._create(
            self, opt_ptr
        )


VariantFieldClassWithSignedIntegerSelectorConst = (
    VariantFieldClassWithSignedIntegerSelectorFieldConst
)


class VariantFieldClassWithSignedIntegerSelectorField(
    VariantFieldClassWithSignedIntegerSelectorFieldConst,
    VariantFieldClassWithIntegerSelectorField,
):
    _NAME = "Variant (with signed integer selector)"
    _variant_option_pycls = VariantFieldClassWithSignedIntegerSelectorFieldOption
    _as_option_ptr = staticmethod(_variant_option_pycls._as_option_ptr)
    _append_option_ptr = staticmethod(
        native_bt.field_class_variant_with_selector_field_integer_signed_append_option
    )

    def __getitem__(
        self, key: typing.Union[str, int]
    ) -> VariantFieldClassWithSignedIntegerSelectorFieldOption:
        return VariantFieldClassWithSignedIntegerSelectorFieldOption._create(
            self, self._getitem(key)
        )

    def option_at_index(
        self, index: int
    ) -> VariantFieldClassWithSignedIntegerSelectorFieldOption:
        return VariantFieldClassWithSignedIntegerSelectorFieldOption._create(
            self, self._option_at_index(index)
        )

    def option_with_name(
        self, name: str
    ) -> typing.Optional[VariantFieldClassWithSignedIntegerSelectorFieldOption]:
        opt_ptr = self._option_with_name(name)

        if opt_ptr is None:
            return None

        return VariantFieldClassWithSignedIntegerSelectorFieldOption._create(
            self, opt_ptr
        )

    def append_option(
        self,
        name: typing.Optional[str],
        field_class: FieldClass,
        ranges: bt2_integer_range_set.SignedIntegerRangeSetConst,
        user_attributes: typing.Optional[bt2_value.ConvertibleToMapValue] = None,
    ):
        return self._append_option(name, field_class, ranges, user_attributes)

    def __iadd__(
        self,
        options: typing.Iterable[
            typing.Union[
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    bt2_integer_range_set.SignedIntegerRangeSetConst,
                ],
                typing.Tuple[
                    typing.Optional[str],
                    FieldClass,
                    bt2_integer_range_set.SignedIntegerRangeSetConst,
                    typing.Optional[bt2_value.MapValueConst],
                ],
            ],
        ],
    ):
        return self._iadd(options)


VariantFieldClassWithSignedIntegerSelector = (
    VariantFieldClassWithSignedIntegerSelectorField
)


class ArrayFieldClassConst(FieldClassConst):
    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_const_ptr_and_get_ref
    )
    _borrow_element_field_class = staticmethod(
        native_bt.field_class_array_borrow_element_field_class_const
    )

    @property
    def element_field_class(self) -> FieldClassConst:
        elem_fc_ptr = self._borrow_element_field_class(self._ptr)
        return self._create_field_class_from_ptr_and_get_ref(elem_fc_ptr)


class ArrayFieldClass(ArrayFieldClassConst, FieldClass):
    _create_field_class_from_ptr_and_get_ref = staticmethod(
        _create_field_class_from_ptr_and_get_ref
    )
    _borrow_element_field_class = staticmethod(
        native_bt.field_class_array_borrow_element_field_class
    )


class StaticArrayFieldClassConst(ArrayFieldClassConst):
    _NAME = "Const static array"

    @property
    def length(self) -> int:
        return native_bt.field_class_array_static_get_length(self._ptr)


class StaticArrayFieldClass(StaticArrayFieldClassConst, ArrayFieldClass):
    _NAME = "Static array"


class DynamicArrayFieldClassConst(ArrayFieldClassConst):
    _NAME = "Const dynamic array"


class DynamicArrayFieldClassWithLengthFieldConst(DynamicArrayFieldClassConst):
    _NAME = "Const dynamic array (with length field)"

    @property
    def length_field_path(self) -> typing.Optional[bt2_field_path.FieldPathConst]:
        bt2_utils._check_mip_eq(self, "Length field path", 0)

        ptr = native_bt.field_class_array_dynamic_with_length_field_borrow_length_field_path_const(
            self._ptr
        )
        if ptr is None:
            return

        return bt2_field_path.FieldPathConst._create_from_ptr_and_get_ref(ptr)

    @property
    def length_field_location(self) -> bt2_field_location.FieldLocationConst:
        bt2_utils._check_mip_ge(self, "Length field location", 1)

        return bt2_field_location.FieldLocationConst._create_from_ptr_and_get_ref(
            native_bt.field_class_array_dynamic_with_length_field_borrow_length_field_location_const(
                self._ptr
            )
        )


DynamicArrayWithLengthFieldFieldClassConst = DynamicArrayFieldClassWithLengthFieldConst


class DynamicArrayFieldClass(DynamicArrayFieldClassConst, ArrayFieldClass):
    _NAME = "Dynamic array"


class DynamicArrayFieldClassWithLengthField(
    DynamicArrayFieldClassWithLengthFieldConst, DynamicArrayFieldClass
):
    _NAME = "Dynamic array (with length field)"


DynamicArrayWithLengthFieldFieldClass = DynamicArrayFieldClassWithLengthField


class BlobFieldClassConst(FieldClassConst):
    @property
    def media_type(self) -> str:
        return native_bt.field_class_blob_get_media_type(self._ptr)


class BlobFieldClass(BlobFieldClassConst, FieldClass):
    def _set_media_type(self, media_type: str):
        bt2_utils._check_str(media_type)
        bt2_utils._handle_func_status(
            native_bt.field_class_blob_set_media_type(self._ptr, media_type)
        )


class StaticBlobFieldClassConst(BlobFieldClassConst):
    @property
    def length(self) -> int:
        return native_bt.field_class_blob_static_get_length(self._ptr)


class StaticBlobFieldClass(StaticBlobFieldClassConst, BlobFieldClass):
    pass


class DynamicBlobFieldClassConst(BlobFieldClassConst):
    pass


class DynamicBlobFieldClass(DynamicBlobFieldClassConst, BlobFieldClass):
    pass


class DynamicBlobFieldClassWithLengthFieldConst(DynamicBlobFieldClassConst):
    @property
    def length_field_location(self) -> bt2_field_location.FieldLocationConst:
        return bt2_field_location.FieldLocationConst._create_from_ptr_and_get_ref(
            native_bt.field_class_blob_dynamic_with_length_field_borrow_length_field_location_const(
                self._ptr
            )
        )


class DynamicBlobFieldClassWithLengthField(
    DynamicBlobFieldClassWithLengthFieldConst, DynamicBlobFieldClass
):
    pass


_FIELD_CLASS_TYPE_TO_CONST_OBJ = {
    native_bt.FIELD_CLASS_TYPE_BOOL: BoolFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_BIT_ARRAY: BitArrayFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_UNSIGNED_INTEGER: UnsignedIntegerFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_SIGNED_INTEGER: SignedIntegerFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL: SinglePrecisionRealFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL: DoublePrecisionRealFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION: UnsignedEnumerationFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_SIGNED_ENUMERATION: SignedEnumerationFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_STRING: StringFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_STRUCTURE: StructureFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_STATIC_ARRAY: StaticArrayFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD: DynamicArrayFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD: DynamicArrayFieldClassWithLengthFieldConst,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD: OptionFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD: OptionFieldClassWithBoolSelectorFieldConst,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD: OptionFieldClassWithUnsignedIntegerSelectorFieldConst,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD: OptionFieldClassWithSignedIntegerSelectorFieldConst,
    native_bt.FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD: VariantFieldClassWithoutSelectorConst,
    native_bt.FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD: VariantFieldClassWithUnsignedIntegerSelectorConst,
    native_bt.FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD: VariantFieldClassWithSignedIntegerSelectorConst,
    native_bt.FIELD_CLASS_TYPE_STATIC_BLOB: StaticBlobFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD: DynamicBlobFieldClassConst,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD: DynamicBlobFieldClassWithLengthFieldConst,
}

_FIELD_CLASS_TYPE_TO_OBJ = {
    native_bt.FIELD_CLASS_TYPE_BOOL: BoolFieldClass,
    native_bt.FIELD_CLASS_TYPE_BIT_ARRAY: BitArrayFieldClass,
    native_bt.FIELD_CLASS_TYPE_UNSIGNED_INTEGER: UnsignedIntegerFieldClass,
    native_bt.FIELD_CLASS_TYPE_SIGNED_INTEGER: SignedIntegerFieldClass,
    native_bt.FIELD_CLASS_TYPE_SINGLE_PRECISION_REAL: SinglePrecisionRealFieldClass,
    native_bt.FIELD_CLASS_TYPE_DOUBLE_PRECISION_REAL: DoublePrecisionRealFieldClass,
    native_bt.FIELD_CLASS_TYPE_UNSIGNED_ENUMERATION: UnsignedEnumerationFieldClass,
    native_bt.FIELD_CLASS_TYPE_SIGNED_ENUMERATION: SignedEnumerationFieldClass,
    native_bt.FIELD_CLASS_TYPE_STRING: StringFieldClass,
    native_bt.FIELD_CLASS_TYPE_STRUCTURE: StructureFieldClass,
    native_bt.FIELD_CLASS_TYPE_STATIC_ARRAY: StaticArrayFieldClass,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITHOUT_LENGTH_FIELD: DynamicArrayFieldClass,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_ARRAY_WITH_LENGTH_FIELD: DynamicArrayFieldClassWithLengthField,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITHOUT_SELECTOR_FIELD: OptionFieldClass,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITH_BOOL_SELECTOR_FIELD: OptionFieldClassWithBoolSelectorField,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD: OptionFieldClassWithUnsignedIntegerSelectorField,
    native_bt.FIELD_CLASS_TYPE_OPTION_WITH_SIGNED_INTEGER_SELECTOR_FIELD: OptionFieldClassWithSignedIntegerSelectorField,
    native_bt.FIELD_CLASS_TYPE_VARIANT_WITHOUT_SELECTOR_FIELD: VariantFieldClassWithoutSelector,
    native_bt.FIELD_CLASS_TYPE_VARIANT_WITH_UNSIGNED_INTEGER_SELECTOR_FIELD: VariantFieldClassWithUnsignedIntegerSelector,
    native_bt.FIELD_CLASS_TYPE_VARIANT_WITH_SIGNED_INTEGER_SELECTOR_FIELD: VariantFieldClassWithSignedIntegerSelector,
    native_bt.FIELD_CLASS_TYPE_STATIC_BLOB: StaticBlobFieldClass,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITHOUT_LENGTH_FIELD: DynamicBlobFieldClass,
    native_bt.FIELD_CLASS_TYPE_DYNAMIC_BLOB_WITH_LENGTH_FIELD: DynamicBlobFieldClassWithLengthField,
}
