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


# Returns the MIP versions with which to run the test of `metafunc`.
#
# Without a `mip_versions` marker, those are all the MIP versions.
#
# Otherwise, the closest `mip_versions` marker restricts them:
#
# Positional arguments:
#     Only those MIP versions.
#
# `min` keyword argument:
#     Only the MIP versions greater than or equal to this one.
#
# `max` keyword argument:
#     Only the MIP versions less than or equal to this one.
#
# For example:
#
#     @pytest.mark.mip_versions(0)
#     @pytest.mark.mip_versions(min=1)
#     @pytest.mark.mip_versions(max=1)
#     @pytest.mark.mip_versions(0, 1)
#
# Each MIP version of the marker must be a supported one, and at least
# one MIP version must remain.
def _test_mip_versions(metafunc: pytest.Metafunc) -> typing.List[int]:
    import utils

    versions = utils.mip_versions
    marker = metafunc.definition.get_closest_marker("mip_versions")

    if marker is None:
        return versions

    unknown_kwargs = set(marker.kwargs) - {"min", "max"}

    assert not unknown_kwargs, (
        f"Unknown `mip_versions` marker keyword arguments: {', '.join(sorted(unknown_kwargs))}"
    )

    for v in list(marker.args) + list(marker.kwargs.values()):
        assert v in utils.mip_versions, (
            f"Invalid MIP version in `mip_versions` marker: {v}"
        )

    if marker.args:
        versions = [v for v in versions if v in marker.args]

    min_version = marker.kwargs.get("min")

    if min_version is not None:
        versions = [v for v in versions if v >= min_version]

    max_version = marker.kwargs.get("max")

    if max_version is not None:
        versions = [v for v in versions if v <= max_version]

    assert versions, "No MIP version remains after applying the `mip_versions` marker"
    return versions


# Parametrizes the `mip_version` fixture of each test which uses it,
# directly or not, with the MIP versions of _test_mip_versions().
def pytest_generate_tests(metafunc: pytest.Metafunc):
    if "mip_version" not in metafunc.fixturenames:
        return

    versions = _test_mip_versions(metafunc)
    metafunc.parametrize(
        "mip_version",
        versions,
        ids=[f"mip-{v}" for v in versions],
        indirect=True,
    )


# MIP version of the test (see pytest_generate_tests()).
@pytest.fixture
def mip_version(request) -> int:
    return request.param


# Fresh, default trace class with the MIP version of the test.
@pytest.fixture
def def_tc(mip_version: int) -> bt2.TraceClass:
    import utils

    return utils.create_tc(mip_version)
