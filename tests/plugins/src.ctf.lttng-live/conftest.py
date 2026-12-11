# SPDX-FileCopyrightText: 2025-2026 Philippe Proulx <pproulx@efficios.com>
# SPDX-License-Identifier: MIT

# pyright: strict, reportMissingTypeStubs=false

import typing

import bt2
import pytest
import faux_relayd
import bt_tests_utils as btu
import lttng_live_client
from lttng_live_server import LttngLiveServerProcess


@pytest.fixture(scope="module")
def live_comp_cls() -> bt2.SourceComponentClassConst:
    return btu.plugin_by_name("ctf").source_component_classes["lttng-live"]


# A case for the validation of a session within a v2.15 protocol session
# list reply: the server options making it announce a bogus session
# (zero or oversized hostname/name length, unknown trace format), paired
# with the error message substring the client is expected to produce
# when rejecting it.
#
# `session_info` is the same bogus session for a faux relay daemon
# test to send.
class _BadV215SessionListReplyCase(typing.NamedTuple):
    server_options: typing.Dict[str, int]
    session_info: faux_relayd.SessionInfo
    expected_msg: str


@pytest.fixture(
    params=[
        pytest.param(
            _BadV215SessionListReplyCase(
                {"override_hostname_len": 0},
                faux_relayd.SessionInfo(b"", "trace-with-index"),
                "Session hostname length is zero",
            ),
            id="hostname-zero",
        ),
        pytest.param(
            _BadV215SessionListReplyCase(
                {"override_hostname_len": 64 * 1024 + 1},
                faux_relayd.SessionInfo(b"A" * (64 * 1024 + 1), "trace-with-index"),
                "Session hostname length is greater than arbitrary max",
            ),
            id="hostname-too-long",
        ),
        pytest.param(
            _BadV215SessionListReplyCase(
                {"override_session_name_len": 0},
                faux_relayd.SessionInfo("hostname", b""),
                "Session name length is zero",
            ),
            id="session-name-zero",
        ),
        pytest.param(
            _BadV215SessionListReplyCase(
                {"override_session_name_len": 64 * 1024 + 1},
                faux_relayd.SessionInfo("hostname", b"A" * (64 * 1024 + 1)),
                "Session name length is greater than arbitrary max",
            ),
            id="session-name-too-long",
        ),
        pytest.param(
            _BadV215SessionListReplyCase(
                {"override_trace_format": 1337},
                faux_relayd.SessionInfo("hostname", "trace-with-index", trace_fmt=1337),
                "Unknown trace format in session (v2.15 protocol): trace-format=1337",
            ),
            id="unknown-trace-format",
        ),
    ]
)
def bad_v215_session_list_reply_case(
    request: pytest.FixtureRequest,
) -> _BadV215SessionListReplyCase:
    return request.param


# Factory fixture: call it like
# LttngLiveServerProcess.from_config_file() to create and start a faux
# LTTng live server process.
#
# A server which you create this way is waited for (up to 10 seconds)
# and closed when the test ends.
@pytest.fixture
def start_lttng_live_server() -> typing.Iterator[
    typing.Callable[..., LttngLiveServerProcess]
]:
    server: typing.Optional[LttngLiveServerProcess] = None

    def start(*args: typing.Any, **kwargs: typing.Any) -> LttngLiveServerProcess:
        nonlocal server

        assert server is None, "only one server per test is supported"
        server = LttngLiveServerProcess.from_config_file(*args, **kwargs)
        server.start()
        return server

    yield start

    if server is not None:
        server.wait(timeout=10)

        if server.is_alive:
            # Server might still be alive if the test errored out
            # without cleanly closing the connection: just close it.
            server.close()


# Faux relay daemon, already listening, which the test drives.
@pytest.fixture
def relayd() -> typing.Iterator[faux_relayd.FauxRelayd]:
    relayd = faux_relayd.FauxRelayd()
    yield relayd
    relayd.close()


# Babeltrace side of the test.
#
# The test must call start_graph() or start_sessions_query() before
# FauxRelayd.accept() since it has a single thread.
#
# A leftover child process is killed when the test ends.
@pytest.fixture
def client() -> typing.Iterator[lttng_live_client.Client]:
    client = lttng_live_client.Client()
    yield client
    client.close()
