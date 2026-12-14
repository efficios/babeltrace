# SPDX-FileCopyrightText: 2024-2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

import enum
import uuid
import typing

import bt2
import pytest


# The types of messages a test source iterator is instructed to send.
class _MsgType(enum.Enum):
    # Send stream beginning and stream end messages
    STREAM = 1

    # Send a message iterator inactivity message
    MSG_ITER_INACTIVITY = 2


# Function which creates and returns a clock class from a component,
# or returns `None` (no clock class).
_CreateClkClsFunc = typing.Callable[
    [bt2.UserComponent], typing.Optional[bt2.ClockClass]
]


def _create_no_clk_cls(comp: bt2.UserComponent):
    return None


# Message types of the messages of the two sources of a test.
class _MsgTypeCombo(typing.NamedTuple):
    # Message type of the first source
    msg_type_1: _MsgType

    # Message type of the second source
    msg_type_2: _MsgType

    # Test ID part
    id: str


# Returns whether or not a test combination is valid.
def _is_valid_combo(
    create_clk_cls_func_1: _CreateClkClsFunc,
    create_clk_cls_func_2: _CreateClkClsFunc,
    msg_types: _MsgTypeCombo,
):
    # It's not possible to create message iterator inactivity messages
    # without a clock class. Exclude those cases.
    if (
        msg_types.msg_type_1 == _MsgType.MSG_ITER_INACTIVITY
        and create_clk_cls_func_1 is _create_no_clk_cls
    ):
        return False

    if (
        msg_types.msg_type_2 == _MsgType.MSG_ITER_INACTIVITY
        and create_clk_cls_func_2 is _create_no_clk_cls
    ):
        return False

    # The test scenarios depend on the message with the first clock
    # class going through the muxer first.
    #
    # Between a message with a clock snapshot and a message without a
    # clock snapshot, the muxer always picks the message without a clock
    # snapshot first.
    #
    # Message iterator inactivity messages always have a clock snapshot.
    # Therefore, if:
    #
    # First message:
    #     A message iterator inactivity message (always has a
    #     clock snapshot).
    #
    # Second message:
    #     Doesn't have a clock class (never has a clock snapshot).
    #
    # Then there's no way for the first message to go through first.
    #
    # Exclude those cases.
    return not (
        msg_types.msg_type_1 == _MsgType.MSG_ITER_INACTIVITY
        and create_clk_cls_func_2 is _create_no_clk_cls
    )


# User data of the output port of a `_TestSource` component (also the
# Python object of the component).
class _PortData(typing.NamedTuple):
    # Function which creates the clock class of the stream class
    create_clk_cls_func: _CreateClkClsFunc

    # Type of the message to create
    msg_type: _MsgType

    # Value of the default clock snapshot of the message
    clock_snapshot: typing.Optional[int]


class _TestSourceIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        port_data = typing.cast(_PortData, port.user_data)
        self._msgs = self._gen_msgs(
            port_data.create_clk_cls_func, port_data.msg_type, port_data.clock_snapshot
        )

    def _gen_msgs(
        self,
        create_clk_cls_func: _CreateClkClsFunc,
        msg_type: _MsgType,
        clock_snapshot: typing.Optional[int],
    ):
        clk_cls = create_clk_cls_func(self._component)

        if msg_type == _MsgType.STREAM:
            tc = self._component._create_trace_class()
            sc = tc.create_stream_class(default_clock_class=clk_cls)
            stream = tc().create_stream(sc)

            if clock_snapshot is not None:
                yield self._create_stream_beginning_message(stream, clock_snapshot)
            else:
                yield self._create_stream_beginning_message(stream)

            yield self._create_stream_end_message(stream)
        elif msg_type == _MsgType.MSG_ITER_INACTIVITY:
            assert clk_cls is not None
            assert clock_snapshot is not None
            yield self._create_message_iterator_inactivity_message(
                clk_cls, clock_snapshot
            )

    def __next__(self):
        return next(self._msgs)


class _TestSource(bt2.UserSourceComponent, message_iterator_class=_TestSourceIter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        self._add_output_port("out", obj)


# Runs a graph with two sources connected to a muxer, then to a
# dummy sink.
#
# Returns a `bt2.Error` instance if an error occurred, or
# `None` otherwise.
def _run_graph(
    create_clk_cls_func_1: _CreateClkClsFunc,
    create_clk_cls_func_2: _CreateClkClsFunc,
    msg_type_1: _MsgType,
    msg_type_2: _MsgType,
    mip_version: int,
    muxer_comp_cls: bt2.FilterComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
):
    graph = bt2.Graph(mip_version)

    # The test scenarios depend on the message with the first clock
    # class going through the muxer first. Between a message with a
    # clock snapshot and a message without a clock snapshot, the muxer
    # always picks the message without a clock snapshot first.
    #
    # Therefore, for the first message, only set a clock snapshot when
    # absolutely necessary, that is when the message type is "message
    # iterator inactivity".
    #
    # For the second message, always set a clock snapshot when possible,
    # that is when a clock class is defined for that message.
    clock_snapshot_1 = 10 if msg_type_1 == _MsgType.MSG_ITER_INACTIVITY else None
    clock_snapshot_2 = 20 if create_clk_cls_func_2 is not _create_no_clk_cls else None
    src_comp1 = graph.add_component(
        _TestSource,
        "source-1",
        obj=_PortData(create_clk_cls_func_1, msg_type_1, clock_snapshot_1),
    )
    src_comp2 = graph.add_component(
        _TestSource,
        "source-2",
        obj=_PortData(create_clk_cls_func_2, msg_type_2, clock_snapshot_2),
    )

    # Add muxer component
    muxer_comp = graph.add_component(muxer_comp_cls, "the-muxer")

    # Add dummy sink component
    sink_comp = graph.add_component(dummy_comp_cls, "the-sink")

    # Connect ports
    graph.connect_ports(src_comp1.output_ports["out"], muxer_comp.input_ports["in0"])
    graph.connect_ports(src_comp2.output_ports["out"], muxer_comp.input_ports["in1"])
    graph.connect_ports(muxer_comp.output_ports["out"], sink_comp.input_ports["in"])

    # Run the graph
    try:
        graph.run()
    except bt2.Error as e:
        return e


def _run_succeed_test(
    create_clk_cls_func: _CreateClkClsFunc,
    mip_version: int,
    msg_type_1: _MsgType,
    msg_type_2: _MsgType,
    muxer_comp_cls: bt2.FilterComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
):
    error = _run_graph(
        create_clk_cls_func,
        create_clk_cls_func,
        msg_type_1,
        msg_type_2,
        mip_version,
        muxer_comp_cls,
        dummy_comp_cls,
    )

    assert error is None, f"Unexpected error: {error}"


# Clock class creation functions
def _create_unix_epoch_origin_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class()


def _create_unknown_origin_uuid_a_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(
        origin_is_unix_epoch=False,
        uuid=uuid.UUID("f00aaf65-ebec-4eeb-85b2-fc255cf1aa8a"),
    )


def _create_unknown_origin_uuid_b_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(
        origin_is_unix_epoch=False,
        uuid=uuid.UUID("03482981-a77b-4d7b-94c4-592bf9e91785"),
    )


def _create_unknown_origin_no_uuid_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(origin_is_unix_epoch=False)


def _create_known_origin_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(
        origin=bt2.ClockOrigin("ze-origin-ns", "ze-origin-name", "ze-origin-uid")
    )


def _create_unknown_origin_identity_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(
        origin=bt2.unknown_clock_origin,
        namespace="ze-ns",
        name="ze-name",
        uid="ze-uid",
    )


def _create_unknown_origin_no_identity_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(origin=bt2.unknown_clock_origin)


def _create_unknown_origin_different_identity_clk_cls(comp: bt2.UserComponent):
    return comp._create_clock_class(
        origin=bt2.unknown_clock_origin,
        namespace="another-ns",
        name="another-name",
        uid="another-uid",
    )


# All the combinations of message types
_MSG_TYPE_COMBOS = [
    _MsgTypeCombo(_MsgType.STREAM, _MsgType.STREAM, "stream-stream"),
    _MsgTypeCombo(_MsgType.STREAM, _MsgType.MSG_ITER_INACTIVITY, "stream-inactivity"),
    _MsgTypeCombo(_MsgType.MSG_ITER_INACTIVITY, _MsgType.STREAM, "inactivity-stream"),
    _MsgTypeCombo(
        _MsgType.MSG_ITER_INACTIVITY,
        _MsgType.MSG_ITER_INACTIVITY,
        "inactivity-inactivity",
    ),
]


# Clock class case of test_compat_clk_classes(): both sources use
# the same clock class creation function.
class _CompatClkClsCase(typing.NamedTuple):
    # Clock class creation function of both sources
    create_clk_cls_func: _CreateClkClsFunc

    # MIP version of the graph
    mip_version: int

    # Test ID part
    id: str


# Clock class case of test_incompat_clk_classes().
class _IncompatClkClsCase(typing.NamedTuple):
    # Clock class creation function of the first source
    create_clk_cls_func_1: _CreateClkClsFunc

    # Clock class creation function of the second source
    create_clk_cls_func_2: _CreateClkClsFunc

    # MIP version of the graph
    mip_version: int

    # Expected beginning of the message of the error cause
    expected_cause_msg: str

    # Test ID part
    id: str


# Returns the valid combinations, as pytest.param() objects, of the
# cases `cases` and `_MSG_TYPE_COMBOS`.
def _compat_combo_params(cases: typing.List[_CompatClkClsCase]):
    return [
        pytest.param(
            case.create_clk_cls_func,
            case.mip_version,
            msg_types.msg_type_1,
            msg_types.msg_type_2,
            id=f"{msg_types.id}-{case.id}",
        )
        for msg_types in _MSG_TYPE_COMBOS
        for case in cases
        if _is_valid_combo(
            case.create_clk_cls_func, case.create_clk_cls_func, msg_types
        )
    ]


# Returns the valid combinations, as pytest.param() objects, of the
# cases `cases` and `_MSG_TYPE_COMBOS`.
def _incompat_combo_params(cases: typing.List[_IncompatClkClsCase]):
    return [
        pytest.param(
            case.create_clk_cls_func_1,
            case.create_clk_cls_func_2,
            case.mip_version,
            case.expected_cause_msg,
            msg_types.msg_type_1,
            msg_types.msg_type_2,
            id=f"{msg_types.id}-{case.id}",
        )
        for msg_types in _MSG_TYPE_COMBOS
        for case in cases
        if _is_valid_combo(
            case.create_clk_cls_func_1, case.create_clk_cls_func_2, msg_types
        )
    ]


@pytest.mark.parametrize(
    ["create_clk_cls_func", "mip_version", "msg_type_1", "msg_type_2"],
    _compat_combo_params(
        [
            _CompatClkClsCase(_create_no_clk_cls, 0, "no-clk-cls-mip-0"),
            _CompatClkClsCase(_create_no_clk_cls, 1, "no-clk-cls-mip-1"),
            _CompatClkClsCase(
                _create_unix_epoch_origin_clk_cls, 0, "unix-epoch-origin-mip-0"
            ),
            _CompatClkClsCase(
                _create_unknown_origin_uuid_a_clk_cls,
                0,
                "unknown-origin-same-uuid-mip-0",
            ),
            _CompatClkClsCase(_create_known_origin_clk_cls, 1, "known-origin-mip-1"),
            _CompatClkClsCase(
                _create_unknown_origin_identity_clk_cls,
                1,
                "unknown-origin-same-identity-mip-1",
            ),
        ]
    ),
)
def test_compat_clk_classes(
    create_clk_cls_func: _CreateClkClsFunc,
    mip_version: int,
    msg_type_1: _MsgType,
    msg_type_2: _MsgType,
    muxer_comp_cls: bt2.FilterComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
):
    _run_succeed_test(
        create_clk_cls_func,
        mip_version,
        msg_type_1,
        msg_type_2,
        muxer_comp_cls,
        dummy_comp_cls,
    )


# For the "same clock class instance" test, we need a special approach
# that creates a single clock class and reuses it.
_shared_clk_cls: typing.Optional[bt2.ClockClass] = None


def _create_unknown_origin_unknown_identity_shared_clk_cls(comp: bt2.UserComponent):
    global _shared_clk_cls

    if _shared_clk_cls is None:
        _shared_clk_cls = comp._create_clock_class(origin_is_unix_epoch=False)

    return _shared_clk_cls


_MIP_VERSIONS = [pytest.param(0, id="mip-0"), pytest.param(1, id="mip-1")]


@pytest.mark.parametrize("mip_version", _MIP_VERSIONS)
@pytest.mark.parametrize(
    ["msg_type_1", "msg_type_2"],
    [pytest.param(c.msg_type_1, c.msg_type_2, id=c.id) for c in _MSG_TYPE_COMBOS],
)
def test_compat_clk_classes_same_instance(
    mip_version: int,
    msg_type_1: _MsgType,
    msg_type_2: _MsgType,
    muxer_comp_cls: bt2.FilterComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
):
    global _shared_clk_cls

    _shared_clk_cls = None
    _run_succeed_test(
        _create_unknown_origin_unknown_identity_shared_clk_cls,
        mip_version,
        msg_type_1,
        msg_type_2,
        muxer_comp_cls,
        dummy_comp_cls,
    )


@pytest.mark.parametrize(
    [
        "create_clk_cls_func_1",
        "create_clk_cls_func_2",
        "mip_version",
        "expected_cause_msg",
        "msg_type_1",
        "msg_type_2",
    ],
    _incompat_combo_params(
        [
            # No clock class followed by clock class (both MIP versions)
            _IncompatClkClsCase(
                _create_no_clk_cls,
                _create_unix_epoch_origin_clk_cls,
                0,
                "Expecting no clock class, got one",
                "no-clk-cls-then-clk-cls-mip-0",
            ),
            _IncompatClkClsCase(
                _create_no_clk_cls,
                _create_unix_epoch_origin_clk_cls,
                1,
                "Expecting no clock class, got one",
                "no-clk-cls-then-clk-cls-mip-1",
            ),
            # MIP 0: Unix epoch origin errors
            _IncompatClkClsCase(
                _create_unix_epoch_origin_clk_cls,
                _create_no_clk_cls,
                0,
                "Expecting a clock class with a Unix epoch origin, got none",
                "unix-epoch-then-no-clk-cls-mip-0",
            ),
            _IncompatClkClsCase(
                _create_unix_epoch_origin_clk_cls,
                _create_unknown_origin_no_uuid_clk_cls,
                0,
                "Expecting a clock class with a Unix epoch origin, got one with an unknown origin",
                "unix-epoch-then-unknown-origin-mip-0",
            ),
            # MIP 0: Unknown origin with UUID errors
            _IncompatClkClsCase(
                _create_unknown_origin_uuid_a_clk_cls,
                _create_no_clk_cls,
                0,
                "Expecting a clock class with an unknown origin and a specific UUID, got none",
                "unknown-origin-uuid-then-no-clk-cls-mip-0",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_uuid_a_clk_cls,
                _create_unix_epoch_origin_clk_cls,
                0,
                "Expecting a clock class with an unknown origin and a specific UUID, got one with a Unix epoch origin",
                "unknown-origin-uuid-then-unix-epoch-mip-0",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_uuid_a_clk_cls,
                _create_unknown_origin_no_uuid_clk_cls,
                0,
                "Expecting a clock class with an unknown origin and a specific UUID, got one without a UUID",
                "unknown-origin-uuid-then-no-uuid-mip-0",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_uuid_a_clk_cls,
                _create_unknown_origin_uuid_b_clk_cls,
                0,
                "Expecting a clock class with an unknown origin and a specific UUID, got one with a different UUID",
                "unknown-origin-uuid-then-different-uuid-mip-0",
            ),
            # MIP 0: Unknown origin without UUID errors
            _IncompatClkClsCase(
                _create_unknown_origin_no_uuid_clk_cls,
                _create_no_clk_cls,
                0,
                "Expecting a clock class, got none",
                "unknown-origin-no-uuid-then-no-clk-cls-mip-0",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_no_uuid_clk_cls,
                _create_unknown_origin_no_uuid_clk_cls,
                0,
                "Unexpected clock class",
                "unknown-origin-no-uuid-then-different-clk-cls-mip-0",
            ),
            # MIP 1: Known origin errors
            _IncompatClkClsCase(
                _create_unix_epoch_origin_clk_cls,
                _create_no_clk_cls,
                1,
                "Expecting a clock class with a known origin, got none",
                "known-origin-then-no-clk-cls-mip-1",
            ),
            _IncompatClkClsCase(
                _create_unix_epoch_origin_clk_cls,
                _create_unknown_origin_no_identity_clk_cls,
                1,
                "Expecting a clock class with a known origin, got one with an unknown origin",
                "known-origin-then-unknown-origin-mip-1",
            ),
            # MIP 1: Unknown origin with identity errors
            _IncompatClkClsCase(
                _create_unknown_origin_identity_clk_cls,
                _create_no_clk_cls,
                1,
                "Expecting a clock class with an unknown origin and a specific identity, got none",
                "unknown-origin-identity-then-no-clk-cls-mip-1",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_identity_clk_cls,
                _create_unix_epoch_origin_clk_cls,
                1,
                "Expecting a clock class with an unknown origin and a specific identity, got one with a known origin",
                "unknown-origin-identity-then-known-origin-mip-1",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_identity_clk_cls,
                _create_unknown_origin_no_identity_clk_cls,
                1,
                "Expecting a clock class with an unknown origin and a specific identity, got one without identity",
                "unknown-origin-identity-then-no-identity-mip-1",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_identity_clk_cls,
                _create_unknown_origin_different_identity_clk_cls,
                1,
                "Expecting a clock class with an unknown origin and a specific identity, got one with a different identity",
                "unknown-origin-identity-then-different-identity-mip-1",
            ),
            # MIP 1: Unknown origin without identity errors
            _IncompatClkClsCase(
                _create_unknown_origin_no_identity_clk_cls,
                _create_no_clk_cls,
                1,
                "Expecting a clock class, got none",
                "unknown-origin-no-identity-then-no-clk-cls-mip-1",
            ),
            _IncompatClkClsCase(
                _create_unknown_origin_no_identity_clk_cls,
                _create_unknown_origin_no_identity_clk_cls,
                1,
                "Unexpected clock class",
                "unknown-origin-no-identity-then-different-clk-cls-mip-1",
            ),
        ]
    ),
)
def test_incompat_clk_classes(
    create_clk_cls_func_1: _CreateClkClsFunc,
    create_clk_cls_func_2: _CreateClkClsFunc,
    mip_version: int,
    expected_cause_msg: str,
    msg_type_1: _MsgType,
    msg_type_2: _MsgType,
    muxer_comp_cls: bt2.FilterComponentClassConst,
    dummy_comp_cls: bt2.SinkComponentClassConst,
):
    error = _run_graph(
        create_clk_cls_func_1,
        create_clk_cls_func_2,
        msg_type_1,
        msg_type_2,
        mip_version,
        muxer_comp_cls,
        dummy_comp_cls,
    )

    assert error is not None, "Expected an error but none was raised"
    assert len(error) > 0

    cause = error[0]

    assert cause.message.startswith(expected_cause_msg), (
        f"Cause message mismatch: expected `{expected_cause_msg}`, got `{cause.message}`"
    )

    assert isinstance(cause, bt2.MessageIteratorErrorCause)
    assert cause.component_name == "the-muxer"
