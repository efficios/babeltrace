# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import enum
import typing
import pathlib

import bt2
import pytest
import bt_tests_utils as btu


# Kind of the option field class of the event payload of `_Src` below.
class _Mode(enum.Enum):
    # Option field class without a selector field.
    NO_SEL = "no-sel"

    # Option field class with a boolean selector field.
    BOOL_SEL = "bool-sel"

    # Option field class with a reversed boolean selector field.
    REVERSED_BOOL_SEL = "reversed-bool-sel"


# Content of the option field of each event which a `_Src` message
# iterator emits, in order (`None` means that the option field has
# no field).
_CONTENTS = [171, None, 205]

_SourceObjType = _Mode
_PortUserDataType = bt2._EventClass


class _Iter(bt2._UserMessageIterator):
    def __init__(
        self,
        config: bt2._MessageIteratorConfiguration,
        port: bt2._UserComponentOutputPort,
    ):
        ec = typing.cast(_PortUserDataType, port.user_data)
        self._msgs = self._gen_msgs(
            ec, ec.stream_class.trace_class().create_stream(ec.stream_class)
        )

    def _gen_msgs(
        self, ec: bt2._EventClass, stream: bt2._Stream
    ) -> typing.Iterator[bt2._Message]:
        payload_fc = ec.payload_field_class
        assert payload_fc
        opt_fc = payload_fc["opt"].field_class
        sel_is_reversed = (
            isinstance(opt_fc, bt2._OptionWithBoolSelectorFieldClassConst)
            and opt_fc.selector_is_reversed
        )

        yield self._create_stream_beginning_message(stream)

        for content in _CONTENTS:
            msg = self._create_event_message(ec, stream)
            payload = msg.event.payload_field
            assert payload

            if "sel" in payload:
                payload["sel"] = (content is None) == sel_is_reversed

            if content is None:
                opt_field = payload["opt"]
                assert isinstance(opt_field, bt2._OptionField)
                opt_field.has_field = False
            else:
                payload["opt"] = content

            yield msg

        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


# Test source component class.
#
# The payload of the single event class is a structure having an option
# field class member named `opt` of which the content is an 8-bit
# unsigned integer field class.
#
# The initialization object (`obj`) is a `_Mode` member controlling the
# kind of this option field class. If it has a selector field, then it's
# the `sel` member of the payload, just before `opt`.
#
# The message iterator emits one event per item of `_CONTENTS`.
class _Src(bt2._UserSourceComponent, message_iterator_class=_Iter):
    def __init__(
        self,
        config: bt2._UserSourceComponentConfiguration,
        params: bt2._ComponentParams,
        obj: _SourceObjType,
    ):
        tc = self._create_trace_class()
        payload_fc = tc.create_structure_field_class()
        content_fc = tc.create_unsigned_integer_field_class(8)
        mode: _Mode = obj

        if mode == _Mode.NO_SEL:
            opt_fc = tc.create_option_field_class_without_selector_field(content_fc)
        else:
            assert mode in (_Mode.BOOL_SEL, _Mode.REVERSED_BOOL_SEL)
            sel_fc = tc.create_bool_field_class()
            payload_fc.append_member("sel", sel_fc)
            opt_fc = tc.create_option_field_class_with_bool_selector_field(
                content_fc,
                selector_is_reversed=mode == _Mode.REVERSED_BOOL_SEL,
                selector_fc=sel_fc if self._graph_mip_version == 0 else None,
                selector_field_location=(
                    tc.create_field_location(
                        bt2.FieldLocationScope.EVENT_PAYLOAD, ["sel"]
                    )
                    if self._graph_mip_version > 0
                    else None
                ),
            )

        payload_fc.append_member("opt", opt_fc)
        sc = tc.create_stream_class()
        ec = sc.create_event_class(payload_field_class=payload_fc)
        user_data: _PortUserDataType = ec
        self._add_output_port("out", user_data=user_data)

    @staticmethod
    def _user_get_supported_mip_versions(
        params: bt2._ComponentParams, obj: object, log_level: bt2.LoggingLevel
    ):
        return [0, 1]


def _check_ctf_1_8_event(
    event: bt2._EventConst, mode: _Mode, expected_val: typing.Optional[int]
):
    payload_field = event.payload_field
    assert payload_field

    # CTF 1.8 has no option field class: `sink.ctf.fs` writes a variant
    # field class, where an empty structure represents "no field". It
    # generates an 8-bit enumeration tag just before.
    tag_field = payload_field["__opt_tag"]
    assert type(tag_field) is bt2._UnsignedEnumerationFieldConst
    assert tag_field == (0 if expected_val is None else 1)

    opt_field = payload_field["opt"]
    assert isinstance(opt_field, bt2._VariantFieldConst)
    field = opt_field.selected_option

    if expected_val is None:
        assert type(field) is bt2._StructureFieldConst
        assert len(field) == 0
    else:
        assert type(field) is bt2._UnsignedIntegerFieldConst
        assert field == expected_val

    # CTF 1.8 has no boolean field class: `sink.ctf.fs` writes the
    # original selector, if any, as an 8-bit unsigned integer field
    # class.
    sel_field = payload_field.get("sel")

    if mode == _Mode.NO_SEL:
        assert sel_field is None
    else:
        assert type(sel_field) is bt2._UnsignedIntegerFieldConst
        assert sel_field == int(
            (expected_val is None) == (mode == _Mode.REVERSED_BOOL_SEL)
        )


def _check_ctf_2_event(
    event: bt2._EventConst, mode: _Mode, expected_val: typing.Optional[int]
):
    payload_field = event.payload_field
    assert payload_field
    opt_field = payload_field["opt"]

    # Verify exact type of optional field. Even when the source
    # produces an optional field without a selector, the sink writes
    # an option field with a generated bool selector.
    assert type(opt_field) is bt2._OptionFieldWithBoolSelectorFieldConst
    assert opt_field == expected_val

    # The original selector field of a reversed option field class
    # remains an ordinary boolean field.
    if mode == _Mode.REVERSED_BOOL_SEL:
        sel_field = payload_field["sel"]
        assert type(sel_field) is bt2._BoolFieldConst
        assert sel_field == (expected_val is None)


# A `src.ctf.fs` component can read the trace which a `sink.ctf.fs`
# component writes as CTF `ctf_version` from the messages of a `_Src`
# component, and the option fields have the expected contents.
@pytest.mark.parametrize("mode", [pytest.param(mode, id=mode.value) for mode in _Mode])
@pytest.mark.parametrize(
    "ctf_version", [pytest.param(v, id=f"ctf-{v}") for v in ("1.8", "2")]
)
def test_read_back(
    sink_ctf_comp_cls: bt2._SinkComponentClassConst,
    tmp_path: pathlib.Path,
    ctf_version: str,
    mode: _Mode,
):
    trace_dir = tmp_path / "the-trace"
    source_obj: _SourceObjType = mode
    btu.convert(
        bt2.ComponentSpec(_Src, obj=source_obj),
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {
                "path": str(trace_dir),
                "assume-single-trace": True,
                "quiet": True,
                "ctf-version": ctf_version,
            },
        ),
    )

    for event, expected_val in zip(btu.tcmi_events(trace_dir), _CONTENTS):
        if ctf_version == "1.8":
            _check_ctf_1_8_event(event, mode, expected_val)
        else:
            _check_ctf_2_event(event, mode, expected_val)
