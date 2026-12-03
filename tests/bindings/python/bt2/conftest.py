# SPDX-License-Identifier: GPL-2.0-only
# Copyright (C) 2026 EfficiOS Inc.

import typing

import bt2
import pytest


@pytest.fixture
def stream_beginning_msg() -> bt2.StreamBeginningMessage:
    import utils

    return typing.cast(bt2.StreamBeginningMessage, utils.stream_beginning_msg())


@pytest.fixture
def const_stream_beginning_msg() -> bt2.StreamBeginningMessageConst:
    import utils

    return typing.cast(
        bt2.StreamBeginningMessageConst, utils.const_stream_beginning_msg()
    )


@pytest.fixture
def stream_end_msg() -> bt2.StreamEndMessage:
    import utils

    return typing.cast(bt2.StreamEndMessage, utils.stream_end_msg())


@pytest.fixture
def pkt_beginning_msg() -> bt2.PacketBeginningMessage:
    import utils

    return typing.cast(bt2.PacketBeginningMessage, utils.pkt_beginning_msg())


@pytest.fixture
def const_pkt_beginning_msg() -> bt2.PacketBeginningMessageConst:
    import utils

    return typing.cast(bt2.PacketBeginningMessageConst, utils.const_pkt_beginning_msg())


@pytest.fixture
def pkt_end_msg() -> bt2.PacketEndMessage:
    import utils

    return typing.cast(bt2.PacketEndMessage, utils.pkt_end_msg())


@pytest.fixture
def ev_msg() -> bt2.EventMessage:
    import utils

    return typing.cast(bt2.EventMessage, utils.ev_msg())


@pytest.fixture
def const_ev_msg() -> bt2.EventMessageConst:
    import utils

    return typing.cast(bt2.EventMessageConst, utils.const_ev_msg())


# Fresh, default trace class.
@pytest.fixture
def def_tc() -> bt2.TraceClass:
    import utils

    return utils.def_tc()
