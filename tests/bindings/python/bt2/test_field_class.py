# SPDX-License-Identifier: GPL-2.0-only
# Copyright (C) 2019-2026 EfficiOS Inc.

import re
import functools

import bt2
import utils
import pytest


# Subclass must define:
#
# create_fc_func() fixture:
#     Returns a callable that accepts `*args` and `**kwargs` and returns
#     a fresh, valid, mutable field class.
#
#     The callable should capture any required fixtures (like `def_tc`)
#     in its closure.
#
# const_fc() fixture:
#     Returns a const field class for testing const-specific behavior.
#
#     Use utils.create_const_fc().
#
# Provides:
#
# • fc() fixture (calls your create_fc_func() fixture).
# • User attribute tests.
class _TestBase:
    @pytest.fixture
    def fc(self, create_fc_func):
        return create_fc_func()

    def test_create_def_not_none(self, fc):
        assert fc is not None

    def test_create_def_zero_user_attrs(self, fc):
        assert len(fc.user_attributes) == 0

    def test_create_user_attrs(self, create_fc_func):
        fc = create_fc_func(user_attributes={"salut": 23})
        assert fc.user_attributes == {"salut": 23}
        assert type(fc.user_attributes) is bt2.MapValue

    def test_const_user_attrs(self, const_fc):
        assert type(const_fc.user_attributes) is bt2.MapValueConst

    def test_create_invalid_user_attrs(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func(user_attributes=object())

    def test_create_invalid_user_attrs_value_type(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func(user_attributes=23)


class TestBool(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_bool_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = False

        return utils.create_const_fc(def_tc, fc, value_setter)


class TestBitArray(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return functools.partial(def_tc.create_bit_array_field_class, 17)

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = []

        return utils.create_const_fc(def_tc, fc, value_setter)

    def test_create_len_out_of_range(self, def_tc):
        with pytest.raises(ValueError):
            def_tc.create_bit_array_field_class(65)

    def test_create_len_zero(self, def_tc):
        with pytest.raises(ValueError):
            def_tc.create_bit_array_field_class(0)

    def test_create_len_invalid_type(self, def_tc):
        with pytest.raises(TypeError):
            def_tc.create_bit_array_field_class("lel")

    def test_len_prop(self, fc):
        assert fc.length == 17


# Bit array field class flags only exist with MIP ≥ 1.
@pytest.mark.mip_versions(min=1)
class TestBitArrayFlags:
    @pytest.fixture
    def flags_fc(self, def_tc):
        return def_tc.create_bit_array_field_class(
            17,
            flags=(
                ("a", bt2.UnsignedIntegerRangeSet([(0, 2), (8, 9)])),
                ("b", bt2.UnsignedIntegerRangeSet([(3, 3)])),
            ),
        )

    def test_flags(self, flags_fc):
        assert len(flags_fc) == 2
        assert list(flags_fc) == ["a", "b"]
        assert flags_fc["a"].label == "a"
        assert flags_fc["a"].ranges == bt2.UnsignedIntegerRangeSet([(0, 2), (8, 9)])
        assert type(flags_fc["a"].ranges) is bt2.UnsignedIntegerRangeSetConst
        assert flags_fc["b"].ranges == bt2.UnsignedIntegerRangeSet([(3, 3)])

    def test_flags_getitem_invalid_key(self, flags_fc):
        with pytest.raises(KeyError, match="'c'"):
            flags_fc["c"]

    def test_flags_get(self, flags_fc):
        utils.check_mapping_get(flags_fc, "a", "c")

    def test_const_flags_get(self, def_tc, flags_fc):
        def value_setter(field):
            field.value_as_integer = 0

        const_fc = utils.create_const_fc(def_tc, flags_fc, value_setter)
        utils.check_mapping_get(const_fc, "a", "c")

    def test_add_flag(self, flags_fc):
        flags_fc.add_flag("c", bt2.UnsignedIntegerRangeSet([(16, 16)]))
        assert list(flags_fc) == ["a", "b", "c"]
        assert flags_fc["c"].ranges == bt2.UnsignedIntegerRangeSet([(16, 16)])

    def test_iadd_flags(self, flags_fc):
        flags_fc += [
            ("c", bt2.UnsignedIntegerRangeSet([(4, 4)])),
            ("d", bt2.UnsignedIntegerRangeSet([(5, 6)])),
        ]
        assert list(flags_fc) == ["a", "b", "c", "d"]

    def test_add_flag_dup_label(self, flags_fc):
        with pytest.raises(ValueError, match="Duplicate flag label 'a'"):
            flags_fc.add_flag("a", bt2.UnsignedIntegerRangeSet([(4, 4)]))

    def test_add_flag_range_too_large(self, flags_fc):
        with pytest.raises(
            ValueError,
            match=re.escape(
                "Index range's bound (17) is too large for bit array length (17)"
            ),
        ):
            flags_fc.add_flag("c", bt2.UnsignedIntegerRangeSet([(4, 17)]))

    def test_add_flag_invalid_label_type(self, flags_fc):
        with pytest.raises(TypeError, match="'int' is not a 'str' object"):
            flags_fc.add_flag(23, bt2.UnsignedIntegerRangeSet([(4, 4)]))

    def test_add_flag_invalid_ranges_type(self, flags_fc):
        with pytest.raises(
            TypeError,
            match=re.escape(
                "'SignedIntegerRangeSet' is not a 'bt2.UnsignedIntegerRangeSetConst' object"
            ),
        ):
            flags_fc.add_flag("c", bt2.SignedIntegerRangeSet([(4, 4)]))

    def test_active_flags_for_value_as_integer(self, flags_fc):
        def labels(value):
            return [
                flag.label for flag in flags_fc.active_flags_for_value_as_integer(value)
            ]

        assert labels(0) == []
        assert labels(0b10) == ["a"]
        assert labels(0b1000) == ["b"]
        assert labels(0b1000000001) == ["a"]
        assert labels(0b1001) == ["a", "b"]
        assert labels(0b10000) == []

    def test_const_flags(self, def_tc, flags_fc):
        def value_setter(field):
            field.value_as_integer = 0

        const_fc = utils.create_const_fc(def_tc, flags_fc, value_setter)
        assert list(const_fc) == ["a", "b"]
        assert type(const_fc["a"]) is bt2.BitArrayFieldClassFlagConst
        assert [
            flag.label for flag in const_fc.active_flags_for_value_as_integer(0b1000)
        ] == ["b"]

    @pytest.mark.mip_versions(0)
    def test_flags_mip0(self, def_tc):
        with utils.raises_mip_unavail("Bit array field class flags", "≥ 1", def_tc):
            def_tc.create_bit_array_field_class(
                17, flags=[("a", bt2.UnsignedIntegerRangeSet([(0, 2)]))]
            )

        fc = def_tc.create_bit_array_field_class(17)

        with utils.raises_mip_unavail("Bit array field class flags", "≥ 1", fc):
            len(fc)

        with utils.raises_mip_unavail("Bit array field class flags", "≥ 1", fc):
            fc["a"]

        with utils.raises_mip_unavail("Bit array field class flags", "≥ 1", fc):
            list(fc)

        with utils.raises_mip_unavail("Bit array field class flags", "≥ 1", fc):
            fc.add_flag("a", bt2.UnsignedIntegerRangeSet([(0, 2)]))

        with utils.raises_mip_unavail("Bit array field class flags", "≥ 1", fc):
            fc.active_flags_for_value_as_integer(0)


# Subclass must satisfy the requirements of `_TestBase`.
class _TestInt(_TestBase):
    def test_create_def(self, fc):
        assert fc.field_value_range == 64
        assert fc.preferred_display_base == bt2.IntegerDisplayBase.DECIMAL

    def test_create_range(self, create_fc_func):
        assert create_fc_func(field_value_range=35).field_value_range == 35

    def test_create_range_positional(self, create_fc_func):
        assert create_fc_func(36).field_value_range == 36

    def test_create_invalid_range_type(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func("yes")

    def test_create_invalid_range_type_kwarg(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func(field_value_range="yes")

    def test_create_invalid_range_negative(self, create_fc_func):
        with pytest.raises(ValueError):
            create_fc_func(field_value_range=-2)

    def test_create_invalid_range_zero(self, create_fc_func):
        with pytest.raises(ValueError):
            create_fc_func(field_value_range=0)

    def test_create_base(self, create_fc_func):
        assert (
            create_fc_func(
                preferred_display_base=bt2.IntegerDisplayBase.HEXADECIMAL
            ).preferred_display_base
            == bt2.IntegerDisplayBase.HEXADECIMAL
        )

    def test_create_base_int(self, create_fc_func):
        assert (
            create_fc_func(preferred_display_base=16).preferred_display_base
            == bt2.IntegerDisplayBase.HEXADECIMAL
        )

    def test_create_invalid_base_type(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func(preferred_display_base="yes")

    def test_create_invalid_base_int_value(self, create_fc_func):
        with pytest.raises(ValueError, match="444 is not a valid IntegerDisplayBase"):
            create_fc_func(preferred_display_base=444)

    def test_create_full(self, create_fc_func):
        fc = create_fc_func(24, preferred_display_base=bt2.IntegerDisplayBase.OCTAL)
        assert fc.field_value_range == 24
        assert fc.preferred_display_base == bt2.IntegerDisplayBase.OCTAL


class TestSInt(_TestInt):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_signed_integer_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = -18

        return utils.create_const_fc(def_tc, fc, value_setter)


class TestUInt(_TestInt):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_unsigned_integer_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = 18

        return utils.create_const_fc(def_tc, fc, value_setter)


# Subclass must satisfy the requirements of `_TestInt` and define:
#
# `_MAPPING_TYPE` class attribute:
#     The mapping type for test_getitem() assertion.
#
# `_RANGE_SET_CONST_TYPE` class attribute:
#     The range set const type for test_getitem() assertion.
#
# `_FIND_BY_VALUE_VALUE` class attribute:
#     The value to use in test_find_by_value().
#
# ranges_1() fixture:
#     Returns the first range set.
#
# ranges_2() fixture:
#     Returns the second range set.
#
# ranges_3() fixture:
#     Returns the third range set.
#
# invalid_ranges() fixture:
#     Returns an invalid range set (wrong signedness).
class _TestEnum(_TestInt):
    _MAPPING_TYPE: type
    _RANGE_SET_CONST_TYPE: type
    _FIND_BY_VALUE_VALUE: int

    def test_create_from_invalid_type(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func("coucou")

    def test_add_mapping_simple(self, fc, ranges_1):
        fc.add_mapping("hello", ranges_1)
        mapping = fc["hello"]
        assert mapping.label == "hello"
        assert mapping.ranges == ranges_1

    def test_const_add_mapping(self, const_fc, ranges_1):
        with pytest.raises(AttributeError):
            const_fc.add_mapping("hello", ranges_1)

    def test_add_mapping_simple_kwargs(self, fc, ranges_1):
        fc.add_mapping(label="hello", ranges=ranges_1)
        mapping = fc["hello"]
        assert mapping.label == "hello"
        assert mapping.ranges == ranges_1

    def test_add_mapping_invalid_name(self, fc, ranges_1):
        with pytest.raises(TypeError):
            fc.add_mapping(17, ranges_1)

    def test_add_mapping_invalid_range(self, fc):
        with pytest.raises(TypeError):
            fc.add_mapping("allo", "meow")

    def test_add_mapping_dup_label(self, fc, ranges_1, ranges_2):
        with pytest.raises(ValueError):
            fc.add_mapping("a", ranges_1)
            fc.add_mapping("a", ranges_2)

    def test_add_mapping_invalid_ranges_signedness(self, fc, invalid_ranges):
        with pytest.raises(TypeError):
            fc.add_mapping("allo", invalid_ranges)

    def test_iadd(self, fc, ranges_1, ranges_2, ranges_3):
        fc.add_mapping("c", ranges_1)
        fc += [("d", ranges_2), ("e", ranges_3)]
        assert len(fc) == 3
        assert fc["c"].label == "c"
        assert fc["c"].ranges == ranges_1
        assert fc["d"].label == "d"
        assert fc["d"].ranges == ranges_2
        assert fc["e"].label == "e"
        assert fc["e"].ranges == ranges_3

    def test_const_iadd(self, const_fc, ranges_2, ranges_3):
        with pytest.raises(TypeError):
            const_fc += [("d", ranges_2), ("e", ranges_3)]

    def test_bool_op(self, fc, ranges_1):
        assert not fc
        fc.add_mapping("a", ranges_1)
        assert fc

    def test_len(self, fc, ranges_1, ranges_2, ranges_3):
        fc.add_mapping("a", ranges_1)
        fc.add_mapping("b", ranges_2)
        fc.add_mapping("c", ranges_3)
        assert len(fc) == 3

    def test_getitem(self, fc, ranges_1, ranges_2, ranges_3):
        fc.add_mapping("a", ranges_1)
        fc.add_mapping("b", ranges_2)
        fc.add_mapping("c", ranges_3)
        mapping = fc["a"]
        assert mapping.label == "a"
        assert mapping.ranges == ranges_1
        assert type(mapping) is self._MAPPING_TYPE
        assert type(mapping.ranges) is self._RANGE_SET_CONST_TYPE

    def test_getitem_nonexistent(self, fc):
        with pytest.raises(KeyError):
            fc["doesnotexist"]

    def test_get(self, fc, ranges_1):
        fc.add_mapping("a", ranges_1)
        utils.check_mapping_get(fc, "a", "doesnotexist")

    def test_const_get(self, def_tc, fc, ranges_1):
        def value_setter(field):
            field.value = 0

        fc.add_mapping("a", ranges_1)
        const_fc = utils.create_const_fc(def_tc, fc, value_setter)
        utils.check_mapping_get(const_fc, "a", "doesnotexist")

    def test_iter(self, fc, ranges_1, ranges_2, ranges_3):
        fc.add_mapping("a", ranges_1)
        fc.add_mapping("b", ranges_2)
        fc.add_mapping("c", ranges_3)
        assert sorted(fc) == ["a", "b", "c"]

    def test_find_by_value(self, fc, ranges_1, ranges_2, ranges_3):
        fc.add_mapping("a", ranges_1)
        fc.add_mapping("b", ranges_2)
        fc.add_mapping("c", ranges_3)
        assert {
            mapping.label
            for mapping in fc.mappings_for_value(self._FIND_BY_VALUE_VALUE)
        } == {
            "a",
            "c",
        }

    def test_find_by_value_none_found(self, fc, ranges_1):
        fc.add_mapping("a", ranges_1)
        assert fc.mappings_for_value(999999) == []


class TestUnsignedEnum(_TestEnum):
    _FIND_BY_VALUE_VALUE = 20

    _MAPPING_TYPE = bt2.UnsignedEnumerationFieldClassMappingConst
    _RANGE_SET_CONST_TYPE = bt2.UnsignedIntegerRangeSetConst

    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_unsigned_enumeration_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = 0

        return utils.create_const_fc(def_tc, fc, value_setter)

    @pytest.fixture
    def ranges_1(self):
        return bt2.UnsignedIntegerRangeSet([(1, 4), (18, 47)])

    @pytest.fixture
    def ranges_2(self):
        return bt2.UnsignedIntegerRangeSet([(5, 5)])

    @pytest.fixture
    def ranges_3(self):
        return bt2.UnsignedIntegerRangeSet([(8, 22), (48, 99)])

    @pytest.fixture
    def invalid_ranges(self):
        return bt2.SignedIntegerRangeSet([(-8, -5), (48, 1928)])


class TestSignedEnum(_TestEnum):
    _FIND_BY_VALUE_VALUE = -7

    _MAPPING_TYPE = bt2.SignedEnumerationFieldClassMappingConst
    _RANGE_SET_CONST_TYPE = bt2.SignedIntegerRangeSetConst

    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_signed_enumeration_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = 0

        return utils.create_const_fc(def_tc, fc, value_setter)

    @pytest.fixture
    def ranges_1(self):
        return bt2.SignedIntegerRangeSet([(-10, -4), (18, 47)])

    @pytest.fixture
    def ranges_2(self):
        return bt2.SignedIntegerRangeSet([(-3, -3)])

    @pytest.fixture
    def ranges_3(self):
        return bt2.SignedIntegerRangeSet([(-100, -1), (8, 16), (48, 99)])

    @pytest.fixture
    def invalid_ranges(self):
        return bt2.UnsignedIntegerRangeSet([(8, 16), (48, 99)])


class TestSingleReal(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_single_precision_real_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = -18.0

        return utils.create_const_fc(def_tc, fc, value_setter)


class TestDoubleReal(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_double_precision_real_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = -18.0

        return utils.create_const_fc(def_tc, fc, value_setter)


class TestStr(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_string_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = "chaine"

        return utils.create_const_fc(def_tc, fc, value_setter)


class TestStruct(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_structure_field_class

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = {}

        return utils.create_const_fc(def_tc, fc, value_setter)

    @pytest.fixture
    def int_fc(self, def_tc):
        return def_tc.create_signed_integer_field_class(32)

    def test_append_member(self, fc, int_fc):
        fc.append_member("int32", int_fc)
        assert fc["int32"].field_class.addr == int_fc.addr

    def test_append_member_kwargs(self, fc, int_fc):
        fc.append_member(name="int32", field_class=int_fc)
        assert fc["int32"].field_class.addr == int_fc.addr

    def test_append_member_invalid_name(self, def_tc, fc):
        sub_fc = def_tc.create_string_field_class()
        with pytest.raises(TypeError):
            fc.append_member(23, sub_fc)

    def test_append_member_invalid_fc(self, fc):
        with pytest.raises(TypeError):
            fc.append_member("yes", object())

    def test_append_member_dup_name(self, def_tc, fc):
        sub_fc_1 = def_tc.create_string_field_class()
        sub_fc_2 = def_tc.create_string_field_class()

        with pytest.raises(ValueError):
            fc.append_member("yes", sub_fc_1)
            fc.append_member("yes", sub_fc_2)

    def test_attr_fc(self, fc, int_fc):
        fc.append_member("int32", int_fc)
        assert type(fc["int32"].field_class) is bt2.SignedIntegerFieldClass

    def test_const_attr_fc(self, def_tc, fc, int_fc):
        def value_setter(field):
            field.value = {}

        fc.append_member("int32", int_fc)

        assert (
            type(utils.create_const_fc(def_tc, fc, value_setter)["int32"].field_class)
            is bt2.SignedIntegerFieldClassConst
        )

    def test_iadd(self, def_tc, fc):
        a_fc = def_tc.create_single_precision_real_field_class()
        b_fc = def_tc.create_signed_integer_field_class(17)
        fc.append_member("a_float", a_fc)
        fc.append_member("b_int", b_fc)
        c_fc = def_tc.create_string_field_class()
        d_fc = def_tc.create_signed_enumeration_field_class(field_value_range=32)
        e_fc = def_tc.create_structure_field_class()
        fc += [
            ("c_string", c_fc),
            ("d_enum", d_fc),
            ("e_struct", e_fc),
        ]
        assert fc["a_float"].field_class.addr == a_fc.addr
        assert fc["a_float"].name == "a_float"
        assert fc["b_int"].field_class.addr == b_fc.addr
        assert fc["b_int"].name == "b_int"
        assert fc["c_string"].field_class.addr == c_fc.addr
        assert fc["c_string"].name == "c_string"
        assert fc["d_enum"].field_class.addr == d_fc.addr
        assert fc["d_enum"].name == "d_enum"
        assert fc["e_struct"].field_class.addr == e_fc.addr
        assert fc["e_struct"].name == "e_struct"

    def test_const_iadd(self, def_tc, const_fc):
        a_fc = def_tc.create_single_precision_real_field_class()

        with pytest.raises(TypeError):
            const_fc += a_fc

    def test_bool_op(self, def_tc, fc):
        assert not fc
        fc.append_member("a", def_tc.create_string_field_class())
        assert fc

    def test_len(self, def_tc, fc):
        fc.append_member("a", def_tc.create_string_field_class())
        fc.append_member("b", def_tc.create_string_field_class())
        fc.append_member("c", def_tc.create_string_field_class())
        assert len(fc) == 3

    def test_getitem(self, def_tc, fc):
        b_fc = def_tc.create_string_field_class()
        fc.append_member("a", def_tc.create_signed_integer_field_class(32))
        fc.append_member("b", b_fc)
        fc.append_member("c", def_tc.create_single_precision_real_field_class())
        assert fc["b"].field_class.addr == b_fc.addr
        assert fc["b"].name == "b"

    def test_getitem_invalid_key_type(self, fc):
        with pytest.raises(TypeError):
            fc[0]

    def test_getitem_invalid_key(self, fc):
        with pytest.raises(KeyError):
            fc["no way"]

    def test_get(self, def_tc, fc):
        fc.append_member("a", def_tc.create_string_field_class())
        utils.check_mapping_get(fc, "a", "no way")

    def test_const_get(self, def_tc, fc):
        def value_setter(field):
            field["a"] = "salut"

        fc.append_member("a", def_tc.create_string_field_class())
        const_fc = utils.create_const_fc(def_tc, fc, value_setter)
        utils.check_mapping_get(const_fc, "a", "no way")

    def test_contains(self, def_tc, fc):
        assert "a" not in fc
        fc.append_member("a", def_tc.create_string_field_class())
        assert "a" in fc

    def test_iter(self, def_tc, fc):
        members = (
            ("a", def_tc.create_signed_integer_field_class(32)),
            ("b", def_tc.create_string_field_class()),
            ("c", def_tc.create_single_precision_real_field_class()),
        )

        for name, member_fc in members:
            fc.append_member(name, member_fc)

        for (name, member), test_member in zip(fc.items(), members):
            assert member.name == test_member[0]
            assert name == member.name
            assert member.field_class.addr == test_member[1].addr
            assert len(member.user_attributes) == 0

    def test_at_index(self, def_tc, fc):
        a_fc = def_tc.create_signed_integer_field_class(32)
        fc.append_member("c", def_tc.create_single_precision_real_field_class())
        fc.append_member("a", a_fc)
        fc.append_member("b", def_tc.create_string_field_class())
        member = fc.member_at_index(1)
        assert member.field_class.addr == a_fc.addr
        assert member.name == "a"

    def test_at_index_invalid(self, def_tc, fc):
        fc.append_member("c", def_tc.create_signed_integer_field_class(32))

        with pytest.raises(TypeError):
            fc.member_at_index("yes")

    def test_at_index_out_of_bounds(self, def_tc, fc):
        fc.append_member("c", def_tc.create_signed_integer_field_class(32))

        with pytest.raises(IndexError):
            fc.member_at_index(len(fc))

    def test_member_user_attrs(self, def_tc, fc):
        fc.append_member(
            "c",
            def_tc.create_string_field_class(),
            user_attributes={"salut": 23},
        )

        assert fc["c"].user_attributes == {"salut": 23}
        assert type(fc.user_attributes) is bt2.MapValue
        assert type(fc["c"].user_attributes) is bt2.MapValue

    def test_invalid_member_user_attrs(self, def_tc, fc):
        with pytest.raises(TypeError):
            fc.append_member(
                "c",
                def_tc.create_string_field_class(),
                user_attributes=object(),
            )

    def test_invalid_member_user_attrs_value_type(self, def_tc, fc):
        with pytest.raises(TypeError):
            fc.append_member(
                "c",
                def_tc.create_string_field_class(),
                user_attributes=23,
            )

    def test_const_member_fc(self, def_tc):
        def real_value_setter(field):
            field.value = {"real": 0}

        assert (
            type(
                utils.create_const_fc(
                    def_tc,
                    def_tc.create_structure_field_class(
                        members=(
                            ("real", def_tc.create_single_precision_real_field_class()),
                        )
                    ),
                    real_value_setter,
                )["real"].field_class
            )
            is bt2.SinglePrecisionRealFieldClassConst
        )

    def test_member_fc(self, def_tc):
        assert (
            type(
                def_tc.create_structure_field_class(
                    members=(
                        ("real", def_tc.create_single_precision_real_field_class()),
                    )
                )["real"].field_class
            )
            is bt2.SinglePrecisionRealFieldClass
        )


class TestStaticArray(_TestBase):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        def func(*args, **kwargs):
            return def_tc.create_static_array_field_class(
                def_tc.create_signed_integer_field_class(23), 45, *args, **kwargs
            )

        return func

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = [9] * 45

        return utils.create_const_fc(def_tc, fc, value_setter)

    @pytest.fixture
    def elem_fc(self, def_tc):
        return def_tc.create_signed_integer_field_class(23)

    def test_create_def(self, def_tc, elem_fc):
        fc = def_tc.create_static_array_field_class(elem_fc, 45)
        assert fc.element_field_class.addr == elem_fc.addr
        assert fc.length == 45
        assert len(fc.user_attributes) == 0

    def test_create_invalid_elem_fc(self, def_tc):
        with pytest.raises(TypeError):
            def_tc.create_static_array_field_class(object(), 45)

    def test_create_invalid_len(self, def_tc):
        with pytest.raises(ValueError):
            def_tc.create_static_array_field_class(
                def_tc.create_string_field_class(), -17
            )

    def test_create_invalid_len_type(self, def_tc):
        with pytest.raises(TypeError):
            def_tc.create_static_array_field_class(
                def_tc.create_string_field_class(), "the length"
            )

    def test_attr_elem_fc(self, fc):
        assert type(fc.element_field_class) is bt2.SignedIntegerFieldClass

    def test_const_attr_elem_fc(self, const_fc):
        assert type(const_fc.element_field_class) is bt2.SignedIntegerFieldClassConst


# Returns the location, within the packet context, of the `len` member
# (length field) of the structure field classes which the tests create
# (MIP ≥ 1 only).
def _len_loc(tc):
    assert tc.graph_mip_version >= 1
    return tc.create_field_location(
        bt2.FieldLocationScope.PACKET_CONTEXT, ["field", "len"]
    )


# Subclass must satisfy the requirements of `_TestBase`.
class _TestDynArray(_TestBase):
    @pytest.fixture
    def elem_fc(self, def_tc):
        return def_tc.create_signed_integer_field_class(23)

    def test_attr_elem_fc(self, fc):
        assert type(fc.element_field_class) is bt2.SignedIntegerFieldClass

    def test_const_attr_elem_fc(self, const_fc):
        assert type(const_fc.element_field_class) is bt2.SignedIntegerFieldClassConst


class TestDynArray(_TestDynArray):
    @pytest.fixture
    def create_fc_func(self, def_tc):
        def func(*args, **kwargs):
            return def_tc.create_dynamic_array_field_class(
                def_tc.create_signed_integer_field_class(23), *args, **kwargs
            )

        return func

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.value = []

        return utils.create_const_fc(def_tc, fc, value_setter)

    def test_create_def(self, def_tc, elem_fc):
        fc = def_tc.create_dynamic_array_field_class(elem_fc)
        assert fc.element_field_class.addr == elem_fc.addr
        assert len(fc.user_attributes) == 0

    def test_create_invalid_fc(self, def_tc):
        with pytest.raises(TypeError):
            def_tc.create_dynamic_array_field_class(object())


class TestDynArrayWithLenField(_TestDynArray):
    @pytest.fixture
    def len_fc(self, def_tc):
        return def_tc.create_unsigned_integer_field_class(12)

    # Returns a callable which creates a dynamic array field class with
    # a length field, passing `*args` and `**kwargs` after the length
    # field class argument (`None` with MIP ≥ 1).
    @pytest.fixture
    def create_fc_func(self, mip_version, def_tc, elem_fc, len_fc):
        def func(*args, **kwargs):
            if mip_version == 0:
                return def_tc.create_dynamic_array_field_class(
                    elem_fc, len_fc, *args, **kwargs
                )

            return def_tc.create_dynamic_array_field_class(
                elem_fc,
                None,
                *args,
                length_field_location=_len_loc(def_tc),
                **kwargs,
            )

        return func

    @pytest.fixture
    def const_fc(self, def_tc, fc, len_fc):
        def value_setter(field):
            field["len"] = 0
            field["dyn_array"] = []

        return utils.create_const_fc(
            def_tc,
            def_tc.create_structure_field_class(
                members=(("len", len_fc), ("dyn_array", fc))
            ),
            value_setter,
            field_name="field",
        )["dyn_array"].field_class

    def test_create_def(self, fc, elem_fc):
        assert fc.element_field_class.addr == elem_fc.addr
        assert len(fc.user_attributes) == 0

    @pytest.mark.mip_versions(0)
    def test_len_field_path(self, fc):
        assert fc.length_field_path is None

    @pytest.mark.mip_versions(min=1)
    def test_len_field_loc(self, fc):
        loc = fc.length_field_location
        assert type(loc) is bt2.FieldLocationConst
        assert loc.root_scope == bt2.FieldLocationScope.PACKET_CONTEXT
        assert list(loc) == ["field", "len"]

    @pytest.mark.mip_versions(min=1)
    def test_const_len_field_loc(self, const_fc):
        assert list(const_fc.length_field_location) == ["field", "len"]

    @pytest.mark.mip_versions(0)
    def test_len_field_loc_mip0(self, fc):
        with utils.raises_mip_unavail("Length field location", "≥ 1", fc):
            fc.length_field_location

    @pytest.mark.mip_versions(min=1)
    def test_len_field_path_mip_ge1(self, fc):
        with utils.raises_mip_unavail("Length field path", "0", fc):
            fc.length_field_path

    @pytest.fixture
    def fc_for_field_path_test(self, def_tc, elem_fc, len_fc):
        fc = def_tc.create_dynamic_array_field_class(elem_fc, len_fc)

        def_tc.create_stream_class(
            packet_context_field_class=def_tc.create_structure_field_class(
                members=(
                    ("foo", def_tc.create_single_precision_real_field_class()),
                    (
                        "inner_struct",
                        def_tc.create_static_array_field_class(
                            def_tc.create_structure_field_class(
                                members=(
                                    ("bar", def_tc.create_string_field_class()),
                                    ("baz", def_tc.create_string_field_class()),
                                    ("len", len_fc),
                                    ("dyn_array", fc),
                                )
                            ),
                            2,
                        ),
                    ),
                )
            ),
            supports_packets=True,
        )

        return fc

    @pytest.mark.mip_versions(0)
    def test_field_path_len(self, fc_for_field_path_test):
        assert len(fc_for_field_path_test.length_field_path) == 3

    @pytest.mark.mip_versions(0)
    def test_field_path_iter(self, fc_for_field_path_test):
        path_items = list(fc_for_field_path_test.length_field_path)
        assert len(path_items) == 3
        assert isinstance(path_items[0], bt2.IndexFieldPathItem)
        assert path_items[0].index == 1
        assert isinstance(path_items[1], bt2.CurrentArrayElementFieldPathItem)
        assert isinstance(path_items[2], bt2.IndexFieldPathItem)
        assert path_items[2].index == 2

    @pytest.mark.mip_versions(0)
    def test_field_path_root_scope(self, fc_for_field_path_test):
        assert (
            fc_for_field_path_test.length_field_path.root_scope
            == bt2.FieldPathScope.PACKET_CONTEXT
        )

    @pytest.mark.mip_versions(0)
    def test_create_invalid_len_type(self, def_tc):
        with pytest.raises(TypeError):
            def_tc.create_dynamic_array_field_class(
                def_tc.create_string_field_class(), 17
            )

    @pytest.mark.mip_versions(min=1)
    def test_create_invalid_len_loc_type(self, def_tc):
        with pytest.raises(
            TypeError, match=r"'int' is not a 'bt2\.FieldLocationConst' object"
        ):
            def_tc.create_dynamic_array_field_class(
                def_tc.create_string_field_class(), length_field_location=17
            )

    @pytest.mark.mip_versions(0)
    def test_create_len_loc_mip0(self, def_tc, len_fc):
        with utils.raises_mip_unsupported("length field location", def_tc):
            def_tc.create_dynamic_array_field_class(
                def_tc.create_string_field_class(),
                len_fc,
                length_field_location=object(),
            )

    @pytest.mark.mip_versions(min=1)
    def test_create_len_fc_mip_ge1(self, def_tc, len_fc):
        with utils.raises_mip_unsupported("length field class", def_tc):
            def_tc.create_dynamic_array_field_class(
                def_tc.create_string_field_class(), len_fc
            )


# Returns the location, within the packet context, of the `selecteux`
# member (selector field) of the structure field classes which the tests
# create (MIP ≥ 1 only).
def _sel_loc(tc):
    assert tc.graph_mip_version >= 1
    return tc.create_field_location(
        bt2.FieldLocationScope.PACKET_CONTEXT, ["field", "selecteux"]
    )


# Subclass must satisfy the requirements of `_TestBase` and define:
#
# deprecated_create_fc_func() fixture:
#     Returns a function which creates the field class under test
#     with the deprecated creation method.
#
# Provides:
#
# • `content_fc()` fixture (signed integer field class with
#   23-bit range).
#
# • Deprecation warning location and content field class tests.
class _TestOpt(_TestBase):
    @pytest.fixture
    def content_fc(self, def_tc):
        return def_tc.create_signed_integer_field_class(23)

    # The deprecation warning of the creation method must point to its
    # caller, not to the bindings.
    def test_create_deprecation_warning_location(self, deprecated_create_fc_func):
        with pytest.warns(DeprecationWarning) as record:
            deprecated_create_fc_func()

        assert [w.filename for w in record] == [__file__]

    def test_attr_fc(self, fc):
        assert type(fc.field_class) is bt2.SignedIntegerFieldClass

    def test_const_attr_fc(self, const_fc):
        assert type(const_fc.field_class) is bt2.SignedIntegerFieldClassConst


# Subclass must satisfy the requirements of `_TestOpt` and define:
#
# sel_fc() fixture:
#     Returns the selector field class.
#
# Provides:
#
# • const_fc() fixture.
# • Selector field location/path tests.
class _TestOptWithSel(_TestOpt):
    @pytest.fixture
    def const_fc(self, def_tc, fc, sel_fc):
        def value_setter(field):
            field["opt"].has_field = True
            field["opt"].value = 12

        return utils.create_const_fc(
            def_tc,
            def_tc.create_structure_field_class(
                members=(("selecteux", sel_fc), ("opt", fc))
            ),
            value_setter,
            field_name="field",
        )["opt"].field_class

    @pytest.mark.mip_versions(min=1)
    def test_sel_field_loc(self, fc):
        loc = fc.selector_field_location
        assert type(loc) is bt2.FieldLocationConst
        assert loc.root_scope == bt2.FieldLocationScope.PACKET_CONTEXT
        assert list(loc) == ["field", "selecteux"]

    @pytest.mark.mip_versions(min=1)
    def test_const_sel_field_loc(self, const_fc):
        assert list(const_fc.selector_field_location) == ["field", "selecteux"]

    @pytest.mark.mip_versions(0)
    def test_sel_field_loc_mip0(self, fc):
        with utils.raises_mip_unavail("Selector field location", "≥ 1", fc):
            fc.selector_field_location

    @pytest.mark.mip_versions(min=1)
    def test_sel_field_path_mip_ge1(self, fc):
        with utils.raises_mip_unavail("Selector field path", "0", fc):
            fc.selector_field_path


class TestOptWithoutSel(_TestOpt):
    @pytest.fixture
    def create_fc_func(self, def_tc, content_fc):
        return functools.partial(
            def_tc.create_option_field_class_without_selector_field, content_fc
        )

    @pytest.fixture
    def deprecated_create_fc_func(self, def_tc, content_fc):
        return functools.partial(
            def_tc.create_option_without_selector_field_class, content_fc
        )

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.has_field = True
            field.value = 12

        return utils.create_const_fc(def_tc, fc, value_setter)

    def test_create_def(self, fc, content_fc):
        assert fc.field_class.addr == content_fc.addr
        assert len(fc.user_attributes) == 0

    def test_create_invalid_fc(self, def_tc):
        with pytest.raises(TypeError):
            def_tc.create_option_field_class_without_selector_field(object())


class TestOptWithBoolSel(_TestOptWithSel):
    @pytest.fixture
    def sel_fc(self, def_tc):
        return def_tc.create_bool_field_class()

    # Returns a function which creates the field class under test with
    # `create_method`, passing the MIP-specific selector argument.
    def _create_fc_func(self, create_method, def_tc, mip_version, content_fc, sel_fc):
        if mip_version == 0:
            return functools.partial(create_method, content_fc, sel_fc)

        return functools.partial(
            create_method,
            content_fc,
            selector_field_location=_sel_loc(def_tc),
        )

    @pytest.fixture
    def create_fc_func(self, def_tc, mip_version, content_fc, sel_fc):
        return self._create_fc_func(
            def_tc.create_option_field_class_with_bool_selector_field,
            def_tc,
            mip_version,
            content_fc,
            sel_fc,
        )

    @pytest.fixture
    def deprecated_create_fc_func(self, def_tc, mip_version, content_fc, sel_fc):
        return self._create_fc_func(
            def_tc.create_option_with_bool_selector_field_class,
            def_tc,
            mip_version,
            content_fc,
            sel_fc,
        )

    def test_create_def(self, fc, content_fc):
        assert fc.field_class.addr == content_fc.addr
        assert not fc.selector_is_reversed
        assert len(fc.user_attributes) == 0

    def test_create_selector_is_reversed_wrong_type(self, create_fc_func):
        with pytest.raises(TypeError):
            create_fc_func(selector_is_reversed=23)

    @pytest.mark.mip_versions(0)
    def test_create_invalid_selector_type(self, def_tc, content_fc):
        with pytest.raises(TypeError):
            def_tc.create_option_field_class_with_bool_selector_field(content_fc, 17)

    @pytest.mark.mip_versions(min=1)
    def test_create_invalid_selector_loc_type(self, def_tc, content_fc):
        with pytest.raises(
            TypeError, match=r"'int' is not a 'bt2\.FieldLocationConst' object"
        ):
            def_tc.create_option_field_class_with_bool_selector_field(
                content_fc, selector_field_location=17
            )

    @pytest.mark.mip_versions(0)
    def test_create_selector_loc_mip0(self, def_tc, content_fc, sel_fc):
        with utils.raises_mip_unsupported("selector field location", def_tc):
            def_tc.create_option_field_class_with_bool_selector_field(
                content_fc, sel_fc, selector_field_location=object()
            )

    @pytest.mark.mip_versions(min=1)
    def test_create_selector_fc_mip_ge1(self, def_tc, content_fc, sel_fc):
        with utils.raises_mip_unsupported("selector field class", def_tc):
            def_tc.create_option_field_class_with_bool_selector_field(
                content_fc,
                sel_fc,
                selector_field_location=_sel_loc(def_tc),
            )

    def test_attr_selector_is_reversed(self, create_fc_func):
        assert create_fc_func(selector_is_reversed=True).selector_is_reversed

    def test_const_attr_selector_is_reversed(self, def_tc, create_fc_func, sel_fc):
        def value_setter(field):
            field["opt"].has_field = False

        assert utils.create_const_fc(
            def_tc,
            def_tc.create_structure_field_class(
                members=(
                    ("selecteux", sel_fc),
                    ("opt", create_fc_func(selector_is_reversed=True)),
                )
            ),
            value_setter,
            field_name="field",
        )["opt"].field_class.selector_is_reversed

    @pytest.fixture
    def fc_for_field_path_test(self, def_tc, content_fc, sel_fc):
        fc = def_tc.create_option_field_class_with_bool_selector_field(
            content_fc, sel_fc
        )

        def_tc.create_stream_class(
            packet_context_field_class=def_tc.create_structure_field_class(
                members=(
                    ("foo", def_tc.create_single_precision_real_field_class()),
                    (
                        "inner_opt",
                        def_tc.create_option_field_class_without_selector_field(
                            def_tc.create_structure_field_class(
                                members=(
                                    ("bar", def_tc.create_string_field_class()),
                                    ("baz", def_tc.create_string_field_class()),
                                    ("tag", sel_fc),
                                    ("opt", fc),
                                )
                            )
                        ),
                    ),
                )
            ),
            supports_packets=True,
        )

        return fc

    @pytest.mark.mip_versions(0)
    def test_field_path_len(self, fc_for_field_path_test):
        assert len(fc_for_field_path_test.selector_field_path) == 3

    @pytest.mark.mip_versions(0)
    def test_field_path_iter(self, fc_for_field_path_test):
        path_items = list(fc_for_field_path_test.selector_field_path)
        assert len(path_items) == 3
        assert isinstance(path_items[0], bt2.IndexFieldPathItem)
        assert path_items[0].index == 1
        assert isinstance(path_items[1], bt2.CurrentOptionContentFieldPathItem)
        assert isinstance(path_items[2], bt2.IndexFieldPathItem)
        assert path_items[2].index == 2

    @pytest.mark.mip_versions(0)
    def test_field_path_root_scope(self, fc_for_field_path_test):
        assert (
            fc_for_field_path_test.selector_field_path.root_scope
            == bt2.FieldPathScope.PACKET_CONTEXT
        )


# Subclass must satisfy the requirements of `_TestOptWithSel`
# and define:
#
# ranges() fixture:
#     Returns the ranges for the option field class.
#
# `_CONST_RANGES_TYPE` class attribute:
#     Expected type of the `ranges` property.
#
# mip1_create_func() fixture:
#     Returns the MIP 1 creation method of the trace class
#     (`create_option_field_class_with_{un,}signed_integer_selector_field`).
#
# Provides:
#
# • create_fc_func(), create_fc_with_ranges_func(), and
#   deprecated_create_fc_func() fixtures.
#
# • Common tests.
class _TestOptWithIntSel(_TestOptWithSel):
    _CONST_RANGES_TYPE: type

    # The deprecated creation method only supports MIP 0.
    @pytest.mark.mip_versions(0)
    def test_create_deprecation_warning_location(self, deprecated_create_fc_func):
        super().test_create_deprecation_warning_location(deprecated_create_fc_func)

    @pytest.fixture
    def create_fc_with_ranges_func(
        self, def_tc, mip_version, content_fc, sel_fc, mip1_create_func
    ):
        def func(ranges, *args, **kwargs):
            if mip_version == 0:
                return def_tc.create_option_field_class_with_integer_selector_field(
                    content_fc, sel_fc, ranges, *args, **kwargs
                )

            return mip1_create_func(
                content_fc, _sel_loc(def_tc), ranges, *args, **kwargs
            )

        return func

    @pytest.fixture
    def create_fc_func(self, create_fc_with_ranges_func, ranges):
        return functools.partial(create_fc_with_ranges_func, ranges)

    @pytest.fixture
    def deprecated_create_fc_func(self, def_tc, content_fc, sel_fc, ranges):
        return functools.partial(
            def_tc.create_option_with_integer_selector_field_class,
            content_fc,
            sel_fc,
            ranges,
        )

    def test_create_def(self, fc, content_fc, ranges):
        assert fc.field_class.addr == content_fc.addr
        assert fc.ranges == ranges
        assert len(fc.user_attributes) == 0

    def test_create_ranges_wrong_type(self, create_fc_with_ranges_func):
        with pytest.raises(TypeError):
            create_fc_with_ranges_func(23)

    def test_create_ranges_empty(self, create_fc_with_ranges_func, ranges):
        with pytest.raises(ValueError, match="integer range set is empty"):
            create_fc_with_ranges_func(type(ranges)())

    @pytest.mark.mip_versions(0)
    def test_create_invalid_sel_type(self, def_tc, content_fc, ranges):
        with pytest.raises(TypeError):
            def_tc.create_option_field_class_with_integer_selector_field(
                content_fc, 17, ranges
            )

    @pytest.mark.mip_versions(min=1)
    def test_create_invalid_sel_loc_type(self, mip1_create_func, content_fc, ranges):
        with pytest.raises(
            TypeError, match=r"'int' is not a 'bt2\.FieldLocationConst' object"
        ):
            mip1_create_func(content_fc, 17, ranges)

    @pytest.mark.mip_versions(0)
    def test_create_mip1_func_mip0(self, def_tc, mip1_create_func, content_fc, ranges):
        with utils.raises_mip_unavail(
            f"`TraceClass.{mip1_create_func.__name__}()`", "≥ 1", def_tc
        ):
            mip1_create_func(content_fc, object(), ranges)

    @pytest.mark.mip_versions(min=1)
    def test_create_mip0_func_mip_ge1(self, def_tc, content_fc, sel_fc, ranges):
        with utils.raises_mip_unavail(
            "`TraceClass.create_option_field_class_with_integer_selector_field()`",
            "0",
            def_tc,
        ):
            def_tc.create_option_field_class_with_integer_selector_field(
                content_fc, sel_fc, ranges
            )

    def test_attr_ranges(self, fc, ranges):
        assert fc.ranges == ranges
        assert type(fc.ranges) is self._CONST_RANGES_TYPE

    def test_const_attr_ranges(self, const_fc, ranges):
        assert const_fc.ranges == ranges
        assert type(const_fc.ranges) is self._CONST_RANGES_TYPE


class TestOptWithUIntSel(_TestOptWithIntSel):
    _CONST_RANGES_TYPE = bt2.UnsignedIntegerRangeSetConst

    @pytest.fixture
    def sel_fc(self, def_tc):
        return def_tc.create_unsigned_integer_field_class()

    @pytest.fixture
    def mip1_create_func(self, def_tc):
        return def_tc.create_option_field_class_with_unsigned_integer_selector_field

    @pytest.fixture
    def ranges(self):
        return bt2.UnsignedIntegerRangeSet([(1, 3), (18, 44)])


class TestOptWithSIntSel(_TestOptWithIntSel):
    _CONST_RANGES_TYPE = bt2.SignedIntegerRangeSetConst

    @pytest.fixture
    def sel_fc(self, def_tc):
        return def_tc.create_signed_integer_field_class()

    @pytest.fixture
    def mip1_create_func(self, def_tc):
        return def_tc.create_option_field_class_with_signed_integer_selector_field

    @pytest.fixture
    def ranges(self):
        return bt2.SignedIntegerRangeSet([(-10, -4), (18, 44)])


# Returns the key of the option named `name` at index `index` of the
# variant field class `fc`.
#
# With MIP 0, the keys of a variant field class are option names; with
# MIP ≥ 1, they're option indexes.
def _var_opt_key(fc: bt2.VariantFieldClassConst, name: str, index: int):
    return name if fc.graph_mip_version == 0 else index


# Subclass must satisfy the requirements of `_TestBase` and define:
#
# append_opt() fixture:
#     Returns a callable which appends an option to a variant field
#     class: `func(fc, name, opt_fc, index=0, **kwargs)`, where `index`
#     selects the ranges (variant field class with an integer selector).
#
# The const_fc() fixture of `_TestBase` must return a variant field
# class of which the option at index 0 contains a signed integer field
# class.
#
# Provides:
#
# • Common tests.
class _TestVar(_TestBase):
    def test_getitem_invalid_key_type(self, mip_version, fc):
        with pytest.raises(
            TypeError,
            match=(
                "'int' is not a 'str' object"
                if mip_version == 0
                else "'str' is not an 'int' object"
            ),
        ):
            fc[0 if mip_version == 0 else "zero"]

    def test_getitem_invalid_key(self, def_tc, fc, append_opt):
        append_opt(fc, "a", def_tc.create_string_field_class())

        for key in (_var_opt_key(fc, "no way", 1), _var_opt_key(fc, "", -1)):
            with pytest.raises(KeyError, match=re.escape(repr(key))):
                fc[key]

            assert key not in fc
            assert fc.get(key) is None

    def test_opt_with_name_invalid_type(self, fc):
        with pytest.raises(TypeError, match="'int' is not a 'str' object"):
            fc.option_with_name(23)

    def test_append_opt_invalid_name(self, def_tc, fc, append_opt):
        with pytest.raises(TypeError, match="'int' is not a 'str' object"):
            append_opt(fc, 23, def_tc.create_string_field_class())

    @pytest.mark.mip_versions(0)
    def test_append_opt_no_name_mip0(self, def_tc, fc, append_opt):
        with pytest.raises(TypeError, match="'NoneType' is not a 'str' object"):
            append_opt(fc, None, def_tc.create_string_field_class())

    @pytest.mark.mip_versions(min=1)
    def test_append_opt_no_name(self, def_tc, fc, append_opt):
        append_opt(fc, "a", def_tc.create_string_field_class())
        append_opt(fc, None, def_tc.create_string_field_class(), 1)
        assert fc[0].name == "a"
        assert fc[1].name is None
        assert fc.option_at_index(1).name is None

    def test_append_opt_invalid_fc(self, fc, append_opt):
        with pytest.raises(
            TypeError, match=r"'object' is not a 'bt2\.FieldClass' object"
        ):
            append_opt(fc, "yes", object())

    def test_append_opt_dup_name(self, def_tc, fc, append_opt):
        append_opt(fc, "yes", def_tc.create_string_field_class())

        with pytest.raises(ValueError, match="duplicate option name 'yes'"):
            append_opt(fc, "yes", def_tc.create_string_field_class(), 1)

    def test_bool_op(self, def_tc, fc, append_opt):
        assert not fc
        append_opt(fc, "a", def_tc.create_string_field_class())
        assert fc

    def test_len(self, def_tc, fc, append_opt):
        append_opt(fc, "a", def_tc.create_string_field_class(), 0)
        append_opt(fc, "b", def_tc.create_string_field_class(), 1)
        append_opt(fc, "c", def_tc.create_string_field_class(), 2)
        assert len(fc) == 3

    def test_get(self, def_tc, fc, append_opt):
        append_opt(fc, "a", def_tc.create_string_field_class())
        utils.check_mapping_get(
            fc, _var_opt_key(fc, "a", 0), _var_opt_key(fc, "no way", 1)
        )

    def test_const_get(self, const_fc):
        utils.check_mapping_get(
            const_fc,
            _var_opt_key(const_fc, const_fc.option_at_index(0).name, 0),
            _var_opt_key(const_fc, "no way", 1),
        )

    def test_getitem(self, def_tc, fc, append_opt):
        b_fc = def_tc.create_string_field_class()
        append_opt(fc, "a", def_tc.create_signed_integer_field_class(32), 0)
        append_opt(fc, "b", b_fc, 1)
        append_opt(fc, "c", def_tc.create_single_precision_real_field_class(), 2)
        opt = fc[_var_opt_key(fc, "b", 1)]
        assert opt.field_class.addr == b_fc.addr
        assert opt.name == "b"

    def test_contains(self, def_tc, fc, append_opt):
        assert _var_opt_key(fc, "a", 0) not in fc
        append_opt(fc, "a", def_tc.create_string_field_class())
        assert _var_opt_key(fc, "a", 0) in fc

    def test_iter(self, def_tc, fc, append_opt):
        opts = (
            ("a", def_tc.create_signed_integer_field_class(32)),
            ("b", def_tc.create_string_field_class()),
            ("c", def_tc.create_single_precision_real_field_class()),
        )

        for index, (name, opt_fc) in enumerate(opts):
            append_opt(fc, name, opt_fc, index)

        assert list(fc) == [
            _var_opt_key(fc, name, i) for i, (name, _) in enumerate(opts)
        ]

        for (_, opt), (name, opt_fc) in zip(fc.items(), opts):
            assert opt.name == name
            assert opt.field_class.addr == opt_fc.addr
            assert len(opt.user_attributes) == 0

    def test_at_index(self, def_tc, fc, append_opt):
        a_fc = def_tc.create_signed_integer_field_class(32)
        append_opt(fc, "c", def_tc.create_single_precision_real_field_class(), 0)
        append_opt(fc, "a", a_fc, 1)
        append_opt(fc, "b", def_tc.create_string_field_class(), 2)
        opt = fc.option_at_index(1)
        assert opt.field_class.addr == a_fc.addr
        assert opt.name == "a"

    def test_at_index_invalid(self, def_tc, fc, append_opt):
        append_opt(fc, "c", def_tc.create_signed_integer_field_class(32))

        with pytest.raises(TypeError, match="'str' is not an 'int' object"):
            fc.option_at_index("yes")

    def test_at_index_out_of_bounds(self, def_tc, fc, append_opt):
        append_opt(fc, "c", def_tc.create_signed_integer_field_class(32))

        with pytest.raises(IndexError):
            fc.option_at_index(len(fc))

    def test_opt_with_name(self, def_tc, fc, append_opt):
        a_fc = def_tc.create_signed_integer_field_class(32)
        append_opt(fc, "c", def_tc.create_single_precision_real_field_class(), 0)
        append_opt(fc, "a", a_fc, 1)
        append_opt(fc, "b", def_tc.create_string_field_class(), 2)
        assert fc.option_with_name("a").field_class.addr == a_fc.addr
        assert fc.option_with_name("a").name == "a"
        assert fc.option_with_name("bloup") is None

    def test_opt_fc(self, def_tc, fc, append_opt):
        append_opt(fc, "a", def_tc.create_signed_integer_field_class(32))
        assert type(fc.option_at_index(0).field_class) is bt2.SignedIntegerFieldClass

    def test_opt_const_fc(self, const_fc):
        assert (
            type(const_fc.option_at_index(0).field_class)
            is bt2.SignedIntegerFieldClassConst
        )

    def test_opt_user_attrs(self, def_tc, fc, append_opt):
        append_opt(fc, "a", def_tc.create_string_field_class(), 0)
        append_opt(
            fc,
            "c",
            def_tc.create_string_field_class(),
            1,
            user_attributes={"salut": 23},
        )

        assert len(fc.option_at_index(0).user_attributes) == 0
        opt_1 = fc.option_at_index(1)
        assert opt_1.user_attributes == {"salut": 23}
        assert type(opt_1.user_attributes) is bt2.MapValue

    def test_const_opt_user_attrs(self, const_fc):
        assert type(const_fc.option_at_index(0).user_attributes) is bt2.MapValueConst

    def test_invalid_opt_user_attrs(self, def_tc, fc, append_opt):
        with pytest.raises(
            TypeError, match="cannot create value object from 'object' object"
        ):
            append_opt(
                fc, "c", def_tc.create_string_field_class(), user_attributes=object()
            )

    def test_invalid_opt_user_attrs_value_type(self, def_tc, fc, append_opt):
        with pytest.raises(
            TypeError, match=r"'SignedIntegerValue' is not a 'bt2\.MapValue' object"
        ):
            append_opt(fc, "c", def_tc.create_string_field_class(), user_attributes=23)


class TestVarWithoutSel(_TestVar):
    @pytest.fixture
    def create_fc_func(self, mip_version, def_tc):
        if mip_version == 0:
            return def_tc.create_variant_field_class

        return def_tc.create_variant_field_class_without_selector_field

    @pytest.fixture
    def append_opt(self):
        def func(fc, name, opt_fc, index=0, **kwargs):
            fc.append_option(name, opt_fc, **kwargs)

        return func

    @pytest.fixture
    def const_fc(self, def_tc, fc):
        def value_setter(field):
            field.selected_option_index = 0
            field.value = 12

        fc.append_option("int32", def_tc.create_signed_integer_field_class(32))
        return utils.create_const_fc(def_tc, fc, value_setter)

    def test_append_opt(self, def_tc, fc):
        int_fc = def_tc.create_signed_integer_field_class(32)
        fc.append_option("int32", int_fc)
        assert fc[_var_opt_key(fc, "int32", 0)].field_class.addr == int_fc.addr

    def test_append_opt_kwargs(self, def_tc, fc):
        int_fc = def_tc.create_signed_integer_field_class(32)
        fc.append_option(name="int32", field_class=int_fc)
        assert fc[_var_opt_key(fc, "int32", 0)].field_class.addr == int_fc.addr

    def test_iadd(self, def_tc, fc):
        a_fc = def_tc.create_single_precision_real_field_class()
        b_fc = def_tc.create_signed_integer_field_class(17)
        fc.append_option("a_float", a_fc)
        fc.append_option("b_int", b_fc)
        c_fc = def_tc.create_string_field_class()
        d_fc = def_tc.create_signed_enumeration_field_class(field_value_range=32)
        e_fc = def_tc.create_structure_field_class()
        fc += [
            ("c_string", c_fc),
            ("d_enum", d_fc),
            ("e_struct", e_fc),
        ]

        for index, (name, opt_fc) in enumerate(
            (
                ("a_float", a_fc),
                ("b_int", b_fc),
                ("c_string", c_fc),
                ("d_enum", d_fc),
                ("e_struct", e_fc),
            )
        ):
            opt = fc[_var_opt_key(fc, name, index)]
            assert opt.field_class.addr == opt_fc.addr
            assert opt.name == name

    def test_const_iadd(self, def_tc, const_fc):
        a_fc = def_tc.create_single_precision_real_field_class()

        with pytest.raises(TypeError):
            const_fc += a_fc

    @pytest.mark.mip_versions(0)
    def test_create_mip1_func_mip0(self, def_tc):
        with utils.raises_mip_unavail(
            "Variant without selector field location", "≥ 1", def_tc
        ):
            def_tc.create_variant_field_class_without_selector_field()

    @pytest.mark.mip_versions(min=1)
    def test_create_mip0_func_mip_ge1(self, def_tc):
        with utils.raises_mip_unavail(
            "`TraceClass.create_variant_field_class()`", "0", def_tc
        ):
            def_tc.create_variant_field_class()


# Subclass must provide:
#
# sel_fc() fixture:
#     Returns the selector field class.
#
# mip1_create_func() fixture:
#     Returns the MIP 1 creation method of the trace class
#     (`create_variant_field_class_with_{un,}signed_integer_selector_field`).
#
# ranges_1() fixture:
# ranges_2() fixture:
# ranges_3() fixture:
#     Return range sets for tests.
#
# invalid_ranges() fixture:
#     Returns an invalid range set (wrong signedness).
#
# Provides:
#
# • create_fc_func() fixture.
#
# • append_opt() fixture.
#
# • const_fc() fixture.
#
# • Append/__iadd__() tests with ranges.
#
# • Selector field path and location tests.
class _TestVarWithIntSel(_TestVar):
    @pytest.fixture
    def create_fc_func(self, mip_version, def_tc, sel_fc, mip1_create_func):
        if mip_version == 0:
            return functools.partial(
                def_tc.create_variant_field_class, selector_fc=sel_fc
            )

        return functools.partial(mip1_create_func, _sel_loc(def_tc))

    @pytest.fixture
    def append_opt(self, ranges_1, ranges_2, ranges_3):
        def func(fc, name, opt_fc, index=0, **kwargs):
            fc.append_option(
                name, opt_fc, (ranges_1, ranges_2, ranges_3)[index], **kwargs
            )

        return func

    @pytest.fixture
    def const_fc(self, def_tc, fc, sel_fc, ranges_1):
        def value_setter(field):
            field["variant"].selected_option_index = 0
            field["variant"] = 12

        fc.append_option("a", def_tc.create_signed_integer_field_class(32), ranges_1)
        struct_fc = def_tc.create_structure_field_class(
            members=(("selecteux", sel_fc),)
        )
        struct_fc.append_member("variant", fc)
        return utils.create_const_fc(
            def_tc, struct_fc, value_setter, field_name="field"
        )["variant"].field_class

    def test_append_opt(self, def_tc, fc, ranges_1):
        str_fc = def_tc.create_string_field_class()
        fc.append_option("str", str_fc, ranges_1)
        opt = fc[_var_opt_key(fc, "str", 0)]
        assert opt.field_class.addr == str_fc.addr
        assert opt.name == "str"
        assert opt.ranges.addr == ranges_1.addr

    def test_const_append(self, def_tc, const_fc, ranges_1):
        str_fc = def_tc.create_string_field_class()

        with pytest.raises(AttributeError):
            const_fc.append_option("str", str_fc, ranges_1)

    def test_append_opt_kwargs(self, def_tc, fc, ranges_1):
        int_fc = def_tc.create_signed_integer_field_class(32)
        fc.append_option(name="int32", field_class=int_fc, ranges=ranges_1)
        opt = fc[_var_opt_key(fc, "int32", 0)]
        assert opt.field_class.addr == int_fc.addr
        assert opt.name == "int32"
        assert opt.ranges.addr == ranges_1.addr

    def test_append_opt_invalid_ranges_signedness(
        self, def_tc, fc, ranges_1, invalid_ranges
    ):
        sub_fc = def_tc.create_string_field_class()

        with pytest.raises(
            TypeError,
            match=rf"'{type(invalid_ranges).__name__}' is not a 'bt2\.{type(ranges_1).__name__}Const' object",
        ):
            fc.append_option("str", sub_fc, invalid_ranges)

    def test_append_opt_invalid_ranges(self, def_tc, fc, ranges_1):
        sub_fc = def_tc.create_string_field_class()
        with pytest.raises(
            TypeError,
            match=rf"'str' is not a 'bt2\.{type(ranges_1).__name__}Const' object",
        ):
            fc.append_option("yes", sub_fc, "lel")

    def test_iadd(self, def_tc, fc, ranges_1, ranges_2, ranges_3):
        a_fc = def_tc.create_single_precision_real_field_class()
        fc.append_option("a_float", a_fc, ranges_1)
        c_fc = def_tc.create_string_field_class()
        d_fc = def_tc.create_signed_enumeration_field_class(field_value_range=32)
        fc += [
            ("c_string", c_fc, ranges_2),
            ("d_enum", d_fc, ranges_3),
        ]

        for index, (name, opt_fc, ranges) in enumerate(
            (
                ("a_float", a_fc, ranges_1),
                ("c_string", c_fc, ranges_2),
                ("d_enum", d_fc, ranges_3),
            )
        ):
            opt = fc[_var_opt_key(fc, name, index)]
            assert opt.field_class.addr == opt_fc.addr
            assert opt.name == name
            assert opt.ranges == ranges

    def test_const_iadd(self, def_tc, const_fc, ranges_1):
        a_fc = def_tc.create_single_precision_real_field_class()

        with pytest.raises(
            TypeError,
            match=rf"unsupported operand type\(s\) for \+=: '{type(const_fc).__name__}' and 'list'",
        ):
            const_fc += [("a_float", a_fc, ranges_1)]

    def test_opt_ranges(self, def_tc, fc, ranges_1, ranges_2, ranges_3):
        fc.append_option("a", def_tc.create_signed_integer_field_class(32), ranges_1)
        fc.append_option("b", def_tc.create_string_field_class(), ranges_2)
        fc.append_option(
            "c", def_tc.create_single_precision_real_field_class(), ranges_3
        )
        assert fc.option_at_index(1).ranges.addr == ranges_2.addr
        assert fc.option_with_name("b").ranges.addr == ranges_2.addr
        assert fc[_var_opt_key(fc, "b", 1)].ranges.addr == ranges_2.addr

        for (_, opt), ranges in zip(fc.items(), (ranges_1, ranges_2, ranges_3)):
            assert opt.ranges.addr == ranges.addr

    @pytest.mark.mip_versions(min=1)
    def test_sel_field_loc(self, fc):
        loc = fc.selector_field_location
        assert type(loc) is bt2.FieldLocationConst
        assert loc.root_scope == bt2.FieldLocationScope.PACKET_CONTEXT
        assert list(loc) == ["field", "selecteux"]

    @pytest.mark.mip_versions(min=1)
    def test_const_sel_field_loc(self, const_fc):
        assert list(const_fc.selector_field_location) == ["field", "selecteux"]

    @pytest.mark.mip_versions(0)
    def test_sel_field_loc_mip0(self, fc):
        with utils.raises_mip_unavail("Selector field location", "≥ 1", fc):
            fc.selector_field_location

    @pytest.mark.mip_versions(min=1)
    def test_sel_field_path_mip_ge1(self, fc):
        with utils.raises_mip_unavail("Selector field path", "0", fc):
            fc.selector_field_path

    @pytest.mark.mip_versions(min=1)
    def test_create_invalid_sel_loc_type(self, mip1_create_func):
        with pytest.raises(
            TypeError, match=r"'int' is not a 'bt2\.FieldLocationConst' object"
        ):
            mip1_create_func(17)

    @pytest.mark.mip_versions(0)
    def test_create_mip1_func_mip0(self, def_tc, mip1_create_func):
        with utils.raises_mip_unavail(
            "Variant with selector field location", "≥ 1", def_tc
        ):
            mip1_create_func(object())

    @pytest.mark.mip_versions(min=1)
    def test_create_mip0_func_mip_ge1(self, def_tc, sel_fc):
        with utils.raises_mip_unavail(
            "`TraceClass.create_variant_field_class()`", "0", def_tc
        ):
            def_tc.create_variant_field_class(selector_fc=sel_fc)

    @pytest.mark.mip_versions(min=1)
    def test_create_with_options(self, def_tc, mip1_create_func, ranges_1, ranges_2):
        a_fc = def_tc.create_string_field_class()
        fc = mip1_create_func(
            _sel_loc(def_tc),
            options=(
                ("a", a_fc, ranges_1),
                (
                    None,
                    def_tc.create_signed_integer_field_class(32),
                    ranges_2,
                    {"salut": 23},
                ),
            ),
        )
        assert len(fc) == 2
        assert fc[0].name == "a"
        assert fc[0].field_class.addr == a_fc.addr
        assert fc[1].name is None
        assert fc[1].ranges.addr == ranges_2.addr
        assert fc[1].user_attributes == {"salut": 23}

    @pytest.fixture
    def fc_for_field_path_test(self, def_tc, fc, sel_fc, ranges_1, ranges_2, ranges_3):
        fc.append_option(
            "a", def_tc.create_single_precision_real_field_class(), ranges_1
        )
        fc.append_option("b", def_tc.create_signed_integer_field_class(21), ranges_2)
        fc.append_option("c", def_tc.create_unsigned_integer_field_class(34), ranges_3)

        def_tc.create_stream_class(
            supports_packets=True,
            packet_context_field_class=def_tc.create_structure_field_class(
                members=(
                    ("foo", def_tc.create_single_precision_real_field_class()),
                    (
                        "inner_struct",
                        def_tc.create_static_array_field_class(
                            def_tc.create_structure_field_class(
                                members=(
                                    ("selector", sel_fc),
                                    ("bar", def_tc.create_string_field_class()),
                                    ("baz", def_tc.create_string_field_class()),
                                    ("variant", fc),
                                )
                            ),
                            2,
                        ),
                    ),
                )
            ),
        )

        return fc

    @pytest.mark.mip_versions(0)
    def test_sel_field_path_len(self, fc_for_field_path_test):
        assert len(fc_for_field_path_test.selector_field_path) == 3

    @pytest.mark.mip_versions(0)
    def test_sel_field_path_iter(self, fc_for_field_path_test):
        path_items = list(fc_for_field_path_test.selector_field_path)
        assert len(path_items) == 3
        assert isinstance(path_items[0], bt2.IndexFieldPathItem)
        assert path_items[0].index == 1
        assert isinstance(path_items[1], bt2.CurrentArrayElementFieldPathItem)
        assert isinstance(path_items[2], bt2.IndexFieldPathItem)
        assert path_items[2].index == 0

    @pytest.mark.mip_versions(0)
    def test_sel_field_path_root_scope(self, fc_for_field_path_test):
        assert (
            fc_for_field_path_test.selector_field_path.root_scope
            == bt2.FieldPathScope.PACKET_CONTEXT
        )


class TestVarWithUIntSel(_TestVarWithIntSel):
    @pytest.fixture
    def sel_fc(self, def_tc):
        return def_tc.create_unsigned_integer_field_class()

    @pytest.fixture
    def mip1_create_func(self, def_tc):
        return def_tc.create_variant_field_class_with_unsigned_integer_selector_field

    @pytest.fixture
    def ranges_1(self):
        return bt2.UnsignedIntegerRangeSet([(1, 4), (18, 47)])

    @pytest.fixture
    def ranges_2(self):
        return bt2.UnsignedIntegerRangeSet([(5, 5)])

    @pytest.fixture
    def ranges_3(self):
        return bt2.UnsignedIntegerRangeSet([(8, 16), (48, 99)])

    @pytest.fixture
    def invalid_ranges(self):
        return bt2.SignedIntegerRangeSet([(-8, 16), (48, 99)])


class TestVarWithSIntSel(_TestVarWithIntSel):
    @pytest.fixture
    def sel_fc(self, def_tc):
        return def_tc.create_signed_integer_field_class()

    @pytest.fixture
    def mip1_create_func(self, def_tc):
        return def_tc.create_variant_field_class_with_signed_integer_selector_field

    @pytest.fixture
    def ranges_1(self):
        return bt2.SignedIntegerRangeSet([(-10, -4), (18, 47)])

    @pytest.fixture
    def ranges_2(self):
        return bt2.SignedIntegerRangeSet([(-3, -3)])

    @pytest.fixture
    def ranges_3(self):
        return bt2.SignedIntegerRangeSet([(8, 16), (48, 99)])

    @pytest.fixture
    def invalid_ranges(self):
        return bt2.UnsignedIntegerRangeSet([(8, 16), (48, 99)])


# Subclass must define:
#
# create_fc_func() fixture:
#     See `_TestBase`.
#
# const_fc_func() fixture:
#     Returns a callable which, given a BLOB field class, returns its
#     const version.
#
# `_FC_TYPE` and `_CONST_FC_TYPE` class attributes:
#     The expected (const) BLOB field class type.
#
# Provides:
#
# • const_fc() fixture (calls your const_fc_func() fixture).
# • Common BLOB field class tests.
#
# BLOB field classes only exist with MIP ≥ 1.
@pytest.mark.mip_versions(min=1)
class _TestBlob(_TestBase):
    _FC_TYPE: type
    _CONST_FC_TYPE: type

    def test_type(self, fc):
        assert type(fc) is self._FC_TYPE

    def test_const_type(self, const_fc):
        assert type(const_fc) is self._CONST_FC_TYPE

    def test_create_def_media_type(self, fc):
        assert fc.media_type == "application/octet-stream"

    def test_media_type(self, create_fc_func):
        assert create_fc_func(media_type="image/png").media_type == "image/png"

    def test_const_media_type(self, create_fc_func, const_fc_func):
        assert const_fc_func(create_fc_func(media_type="image/png")).media_type == (
            "image/png"
        )

    def test_create_invalid_media_type_type(self, create_fc_func):
        with pytest.raises(TypeError, match="'int' is not a 'str' object"):
            create_fc_func(media_type=23)

    @pytest.fixture
    def const_fc(self, fc, const_fc_func):
        return const_fc_func(fc)


class TestStaticBlob(_TestBlob):
    _FC_TYPE = bt2.StaticBlobFieldClass
    _CONST_FC_TYPE = bt2.StaticBlobFieldClassConst

    @pytest.fixture
    def create_fc_func(self, def_tc):
        return functools.partial(def_tc.create_static_blob_field_class, 5)

    @pytest.fixture
    def const_fc_func(self, def_tc):
        def func(fc):
            def value_setter(field):
                field.data = b"salut"

            return utils.create_const_fc(def_tc, fc, value_setter)

        return func

    def test_len(self, fc):
        assert fc.length == 5

    def test_const_len(self, const_fc):
        assert const_fc.length == 5

    def test_create_invalid_len_type(self, def_tc):
        with pytest.raises(TypeError, match="'str' is not an 'int' object"):
            def_tc.create_static_blob_field_class("lel")

    @pytest.mark.mip_versions(0)
    def test_create_mip0(self, def_tc):
        with utils.raises_mip_unavail("Static BLOB field class", "≥ 1", def_tc):
            def_tc.create_static_blob_field_class(5)


class TestDynBlob(_TestBlob):
    _FC_TYPE = bt2.DynamicBlobFieldClass
    _CONST_FC_TYPE = bt2.DynamicBlobFieldClassConst

    @pytest.fixture
    def create_fc_func(self, def_tc):
        return def_tc.create_dynamic_blob_field_class

    @pytest.fixture
    def const_fc_func(self, def_tc):
        def func(fc):
            def value_setter(field):
                field.length = 3
                field.data = b"mdr"

            return utils.create_const_fc(def_tc, fc, value_setter)

        return func

    @pytest.mark.mip_versions(0)
    def test_create_mip0(self, def_tc):
        with utils.raises_mip_unavail("Dynamic BLOB field class", "≥ 1", def_tc):
            def_tc.create_dynamic_blob_field_class()


class TestDynBlobWithLenField(_TestBlob):
    _FC_TYPE = bt2.DynamicBlobFieldClassWithLengthField
    _CONST_FC_TYPE = bt2.DynamicBlobFieldClassWithLengthFieldConst

    @pytest.fixture
    def create_fc_func(self, def_tc):
        return functools.partial(
            def_tc.create_dynamic_blob_field_class, _len_loc(def_tc)
        )

    @pytest.fixture
    def const_fc_func(self, def_tc):
        def func(fc):
            def value_setter(field):
                field["len"] = 0

            return utils.create_const_fc(
                def_tc,
                def_tc.create_structure_field_class(
                    members=(
                        ("len", def_tc.create_unsigned_integer_field_class(8)),
                        ("blob", fc),
                    )
                ),
                value_setter,
                field_name="field",
            )["blob"].field_class

        return func

    def test_len_field_loc(self, fc):
        loc = fc.length_field_location
        assert type(loc) is bt2.FieldLocationConst
        assert loc.root_scope == bt2.FieldLocationScope.PACKET_CONTEXT
        assert list(loc) == ["field", "len"]

    def test_const_len_field_loc(self, const_fc):
        assert list(const_fc.length_field_location) == ["field", "len"]

    def test_create_invalid_len_loc_type(self, def_tc):
        with pytest.raises(
            TypeError, match=r"'int' is not a 'bt2\.FieldLocationConst' object"
        ):
            def_tc.create_dynamic_blob_field_class(17)


# Field locations only exist with MIP ≥ 1.
@pytest.mark.mip_versions(min=1)
class TestFieldLocation:
    def test_create(self, def_tc):
        loc = def_tc.create_field_location(
            bt2.FieldLocationScope.EVENT_PAYLOAD, ["a", "b", "c"]
        )
        assert type(loc) is bt2.FieldLocationConst
        assert loc.root_scope == bt2.FieldLocationScope.EVENT_PAYLOAD
        assert len(loc) == 3
        assert list(loc) == ["a", "b", "c"]
        assert loc[1] == "b"

    @pytest.mark.parametrize("scope", list(bt2.FieldLocationScope))
    def test_root_scope(self, def_tc, scope):
        assert def_tc.create_field_location(scope, ["a"]).root_scope == scope

    def test_getitem_out_of_range(self, def_tc):
        loc = def_tc.create_field_location(bt2.FieldLocationScope.EVENT_PAYLOAD, ["a"])

        with pytest.raises(
            IndexError, match="field location object index is out of range"
        ):
            loc[1]

    def test_create_invalid_scope_type(self, def_tc):
        with pytest.raises(
            TypeError, match=r"'int' is not a 'bt2\.FieldLocationScope' object"
        ):
            def_tc.create_field_location(23, ["a"])

    def test_create_invalid_items_type(self, def_tc):
        with pytest.raises(TypeError, match="'tuple' is not a 'list' object"):
            def_tc.create_field_location(bt2.FieldLocationScope.EVENT_PAYLOAD, ("a",))

    def test_create_invalid_item_type(self, def_tc):
        with pytest.raises(TypeError, match="'int' is not a 'str' object"):
            def_tc.create_field_location(
                bt2.FieldLocationScope.EVENT_PAYLOAD, ["a", 23]
            )

    def test_create_empty_items(self, def_tc):
        with pytest.raises(ValueError, match="`items` must not be empty"):
            def_tc.create_field_location(bt2.FieldLocationScope.EVENT_PAYLOAD, [])

    @pytest.mark.mip_versions(0)
    def test_create_mip0(self, def_tc):
        with utils.raises_mip_unavail("Field location", "≥ 1", def_tc):
            def_tc.create_field_location(bt2.FieldLocationScope.EVENT_PAYLOAD, ["a"])
