# SPDX-FileCopyrightText: 2019-2025 Philippe Proulx <pproulx@efficios.com>
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import re
import typing
import pathlib
from typing import Tuple

import pytest
import faux_relayd
import bt_tests_utils as btu
import lttng_live_client
from lttng_live_test_utils import BadV215SessionListReplyCase

_TEST_DATA_DIR = btu.this_src_dir(__file__)


# Test the basic listing of sessions.
#
# Ensure that a multi-domain trace is seen as a single session.
@pytest.mark.parametrize(
    ["multi_domains_dir", "max_minor_version", "expected_sessions"],
    [
        pytest.param(
            btu.CTF_TRACES_DIR / "1/succeed/multi-domains",
            4,
            [
                {
                    "target-hostname": "hostname",
                    "session-name": "multi-domains",
                    "timer-us": 1,
                    "stream-count": 10,
                    "client-count": 0,
                    "trace-format": "ctf-1.8",
                },
                {
                    "target-hostname": "hostname",
                    "session-name": "trace-with-index",
                    "timer-us": 1,
                    "stream-count": 5,
                    "client-count": 0,
                    "trace-format": "ctf-1.8",
                },
            ],
            id="v2.4-protocol",
        ),
        pytest.param(
            btu.CTF_TRACES_DIR / "2/succeed/multi-domains",
            15,
            [
                {
                    "target-hostname": "hostname",
                    "session-name": "multi-domains",
                    "timer-us": 1,
                    "stream-count": 10,
                    "client-count": 0,
                    "trace-format": "ctf-2.0",
                },
                {
                    "target-hostname": "hostname",
                    "session-name": "trace-with-index",
                    "timer-us": 1,
                    "stream-count": 5,
                    "client-count": 0,
                    "trace-format": "ctf-1.8",
                },
            ],
            id="v2.15-protocol",
        ),
    ],
)
def test_list_sessions(
    relayd: faux_relayd.FauxRelayd,
    client: lttng_live_client.Client,
    multi_domains_dir: pathlib.Path,
    max_minor_version: int,
    expected_sessions: typing.List[typing.Dict[str, typing.Union[str, int]]],
):
    relayd.max_minor_version = max_minor_version
    urls: typing.Dict[str, str] = {}

    for name, trace_dir in (
        ("multi-domains", multi_domains_dir / "ust"),
        ("multi-domains", multi_domains_dir / "kernel"),
        ("trace-with-index", btu.CTF_TRACES_DIR / "1/succeed/trace-with-index"),
    ):
        urls[name] = relayd.add_session(name, [trace_dir]).url

    client.start_sessions_query(relayd.base_url)

    with relayd.accept() as conn:
        conn.serve()

    assert client.res == [
        {**session, "url": urls[str(session["session-name"])]}
        for session in expected_sessions
    ]


# Attach and consume data from various sessions.
#
# `trace_dirs` are relative to `btu.CTF_TRACES_DIR`.
@pytest.mark.parametrize(
    [
        "session_name",
        "trace_dirs",
        "expected_file",
        "mip_version",
        "max_minor_version",
        "max_get_pkt_reply_size",
    ],
    [
        # Attach and consume data from a multi-packet UST session with
        # no discarded event records.
        pytest.param(
            "trace-with-index",
            ["1/succeed/trace-with-index"],
            "cli-base.expect",
            0,
            4,
            None,
            id="base-v2.4",
        ),
        # Like `base-v2.4`, but with the v2.15 protocol.
        pytest.param(
            "trace-with-index",
            ["2/succeed/trace-with-index"],
            "cli-base-2.15.expect",
            None,
            15,
            None,
            id="base-v2.15",
        ),
        # Attach and consume data from a multi-domain session with
        # discarded event records.
        pytest.param(
            "multi-domains",
            ["1/succeed/multi-domains/kernel", "1/succeed/multi-domains/ust"],
            "cli-multi-domains.expect",
            0,
            4,
            None,
            id="multi-domains-v2.4",
        ),
        # Like `multi-domains-v2.4`, but with the v2.15 protocol.
        pytest.param(
            "multi-domains",
            ["2/succeed/multi-domains/kernel", "2/succeed/multi-domains/ust"],
            "cli-multi-domains-2.15.expect",
            None,
            15,
            None,
            id="multi-domains-v2.15",
        ),
        # Attach and consume data from a multi-packet UST session with
        # no discarded event records.
        #
        # Enforce a server side limit on the stream data requests size.
        #
        # Ensure that Babeltrace respects the returned size and that
        # many requests per packet works as expected.
        #
        # The packet size of the test trace is 4 KiB. Limit requests
        # to 1 kiB.
        pytest.param(
            "trace-with-index",
            ["1/succeed/trace-with-index"],
            "cli-base.expect",
            0,
            4,
            1024,
            id="rate-limited",
        ),
    ],
)
def test_attach(
    relayd: faux_relayd.FauxRelayd,
    client: lttng_live_client.Client,
    session_name: str,
    trace_dirs: typing.List[str],
    expected_file: str,
    mip_version: typing.Optional[int],
    max_minor_version: int,
    max_get_pkt_reply_size: typing.Optional[int],
):
    relayd.max_minor_version = max_minor_version
    relayd.max_get_pkt_reply_size = max_get_pkt_reply_size

    # One session per trace, which is how a multi-domain session looks
    # from the relay daemon.
    sessions = [
        relayd.add_session(session_name, [btu.CTF_TRACES_DIR / trace_dir])
        for trace_dir in trace_dirs
    ]

    # Same-named sessions share a URL
    client.start_graph(sessions[0].url, mip_version)

    with relayd.accept() as conn:
        conn.serve()

    btu.assert_output_matches(client.output, _TEST_DATA_DIR / expected_file)


# Attach and consume data from a multi-packet trace with discarded
# packets and emit an inactivity beacon during the discarded packets
# period.
#
#     | pkt seq:0 |<-------discarded packets------>| pkt seq:8 |
#     0          20                                121       140
#
# This test was introduced to cover the following bug:
#
# When reading this type of trace locally, the CTF source is expected to
# introduce a "discarded packets" message between packets 0 and 8. The
# timestamps of this message are [pkt0.end_ts, pkt8.begin_ts].
#
# In the context of an LTTng live source, the tracer could report an
# inactivity period during the interval of the "discarded packets"
# message. Those messages eventually translate into a "message iterator
# inactivity" message with a timestamp set at the end of the inactivity
# period.
#
# If the tracer reports an inactivity period that ends at a point
# between pkt0 and pkt7 (resulting in a "message iterator inactivity"
# message), the LTTng live source could send a "discarded packets"
# message that starts before the preceding "message iterator inactivity"
# message. This would break the monotonicity constraint of the graph.
def test_inactivity_discarded_packet(
    relayd: faux_relayd.FauxRelayd, client: lttng_live_client.Client
):
    relayd.max_minor_version = 4
    session = relayd.add_session("7-lost-between-2-with-index")

    stream = session.add_trace(
        btu.CTF_TRACES_DIR / "1/packet-seq-num/7-lost-between-2-with-index",
        hold=True,
    ).data_stream("stream_0")

    stream.add_pkts(1)
    stream.add_beacon(80)
    stream.add_pkts()
    stream.end()
    client.start_graph(session.url, mip_version=0)

    with relayd.accept() as conn:
        conn.serve()

    btu.assert_output_matches(
        client.output, _TEST_DATA_DIR / "inactivity-discarded-packet.expect"
    )


# Returns the metadata text `metadata` cut in two parts, the second one
# starting with the `event` block having the name `name`.
def _split_metadata_before_event_cls(metadata: bytes, name: str) -> Tuple[bytes, bytes]:
    match = re.search(
        rb'^event \{\s*name = "' + re.escape(name.encode()) + rb'";',
        metadata,
        re.MULTILINE,
    )

    assert match is not None, f"No `{name}` event block in the metadata"
    return metadata[: match.start()], metadata[match.start() :]


# Attach to a session having a single trace of which the metadata comes
# in two parts, the second one with the "new metadata" flag of the index
# reply of the second packet, and assert the output matches `expect`.
#
# The relay daemon first replies to a "get metadata" command with the
# OK status and an empty chunk, like it does when the tracing session
# was cleared (`lttng clear`) but the metadata isn't available yet. The
# client must then ask for metadata again.
def _attach_split_metadata(
    relayd: faux_relayd.FauxRelayd,
    client: lttng_live_client.Client,
    trace_dir: pathlib.Path,
    event_name: str,
    expect: pathlib.Path,
):
    relayd.max_minor_version = 4

    first_part, second_part = _split_metadata_before_event_cls(
        (trace_dir / "metadata").read_bytes(), event_name
    )

    session = relayd.add_session(trace_dir.name)
    trace = session.add_trace(trace_dir, hold=True, init_metadata_chunk=first_part)
    stream = trace.data_stream("channel0_0")
    stream.add_pkts(1)
    client.start_graph(session.url, mip_version=0)

    with relayd.accept() as conn:
        # The client has the first metadata part and the first packet
        conn.serve_until_caught_up()

        # The relay daemon doesn't have the new metadata yet
        trace.metadata_stream.push(b"")
        trace.metadata_stream.push(second_part)

        # The second packet, of which the index reply carries the "new
        # metadata" flag, then a hang up.
        stream.add_pkts()
        stream.end()
        conn.serve()

    btu.assert_output_matches(client.output, expect)


# Consume a metadata stream sent in two parts.
def test_split_metadata(
    relayd: faux_relayd.FauxRelayd, client: lttng_live_client.Client
):
    _attach_split_metadata(
        relayd,
        client,
        btu.CTF_TRACES_DIR / "1/live/split-metadata",
        "my_app:signe_de_pia$$e_2",
        _TEST_DATA_DIR / "split-metadata.expect",
    )


# Compare the `sink.text.details` output of `src.ctf.fs` and
# `src.ctf.lttng-live` to ensure that the trace is parsed the same way.
#
# Do the same with the session swapped on the relay daemon side. This
# validates that ordering is consistent between live and `src.ctf.fs`.
@pytest.mark.parametrize(
    "domains",
    [
        pytest.param(["kernel", "ust"], id="normal-order"),
        pytest.param(["ust", "kernel"], id="inverse-order"),
    ],
)
def test_compare_to_ctf_fs(
    relayd: faux_relayd.FauxRelayd,
    client: lttng_live_client.Client,
    domains: typing.List[str],
):
    details_params: btu.DetailsParams = {
        "with-trace-name": False,
        "with-stream-name": False,
    }
    trace_dir = btu.CTF_TRACES_DIR / "1/succeed/multi-domains"

    # Get expected output from `src.ctf.fs`
    expected = btu.convert_sink_text_details(
        trace_dir, details_params=details_params, mip_version=0
    )

    relayd.max_minor_version = 4

    # One session per domain, which is how a multi-domain session looks
    # from the relay daemon
    sessions = [
        relayd.add_session("multi-domains", [trace_dir / domain]) for domain in domains
    ]

    # Same-named sessions share a URL
    client.start_graph(sessions[0].url, 0, details_params)

    with relayd.accept() as conn:
        conn.serve()

    btu.assert_output_matches(client.output, expected)


# Split metadata, where the new metadata requires additional stored
# value slots in CTF message iterators.
def test_stored_values(
    relayd: faux_relayd.FauxRelayd, client: lttng_live_client.Client
):
    _attach_split_metadata(
        relayd,
        client,
        btu.materialize_mctf(btu.CTF_TRACES_DIR / "1/live/stored-values.mctf").path,
        "event2",
        _TEST_DATA_DIR / "stored-values.expect",
    )


# Announce a new stream while an existing stream is inactive.
#
# This requires the LTTng live consumer to check for new announced
# streams when it receives inactivity beacons.
def test_new_stream_during_inactivity(
    relayd: faux_relayd.FauxRelayd, client: lttng_live_client.Client
):
    mctf_dir = btu.CTF_TRACES_DIR / "1/live/new-streams"

    first_trace_dir, second_trace_dir = (
        btu.materialize_mctf(mctf_dir / f"{name}.mctf").path
        for name in ("first-trace", "second-trace")
    )

    relayd.max_minor_version = 4
    session = relayd.add_session("new-streams")

    first_stream = session.add_trace(first_trace_dir, hold=True).data_stream(
        "first_trace_stream_0"
    )

    first_stream.add_pkts()
    first_stream.add_beacon(40)
    first_stream.add_beacon(50)
    client.start_graph(session.url, mip_version=0)

    with relayd.accept() as conn:
        # The client has both packets and both beacons
        conn.serve_until_caught_up()

        # The second trace shows up while the first stream is inactive
        session.add_trace(second_trace_dir)
        first_stream.add_beacon(85)

        # Fails if the client doesn't ask for the new streams
        conn.serve_until(faux_relayd.GetNewStreamsCmd)

        for ts in (100, 120, 200):
            first_stream.add_beacon(ts)

        first_stream.end()
        conn.serve()

    btu.assert_output_matches(client.output, _TEST_DATA_DIR / "new-streams.expect")


# Test that the component correctly handles invalid metadata sent by
# the relay.
def test_invalid_metadata(
    relayd: faux_relayd.FauxRelayd, client: lttng_live_client.Client
):
    relayd.max_minor_version = 4

    session = relayd.add_session(
        "invalid-metadata", [btu.CTF_TRACES_DIR / "1/live/invalid-metadata"]
    )

    client.start_graph(session.url)

    with relayd.accept() as conn:
        conn.serve()

    assert client.has_error_cause("At line 12 in metadata stream: syntax error")
    assert client.has_error_cause('token="perchaude"')


# Connect to a relay that returns a bad session list.
#
# See bad_v215_session_list_reply_case() for the various cases.
def test_attach_bad_session_list_reply(
    relayd: faux_relayd.FauxRelayd,
    client: lttng_live_client.Client,
    bad_v215_session_list_reply_case: BadV215SessionListReplyCase,
):
    relayd.max_minor_version = 15
    session = relayd.add_session("trace-with-index")
    client.start_graph(session.url)

    with relayd.accept() as conn:
        conn.serve_until(faux_relayd.ListSessionsCmd)

        conn.send_reply(
            faux_relayd.ListSessionsReply(
                [bad_v215_session_list_reply_case.session_info]
            )
        )

        conn.serve()

    assert client.has_error_cause(bad_v215_session_list_reply_case.expected_msg)


# Attach to a session on a relay that over-delivers data packet bytes:
# it announces (and sends) more bytes than the client requested.
def test_data_packet_len_too_large(
    relayd: faux_relayd.FauxRelayd, client: lttng_live_client.Client
):
    relayd.max_minor_version = 4

    session = relayd.add_session(
        "trace-with-index", [btu.CTF_TRACES_DIR / "1/succeed/trace-with-index"]
    )

    client.start_graph(session.url)

    with relayd.accept() as conn:
        cmd = conn.serve_until(faux_relayd.GetPktCmd)

        conn.send_reply(
            faux_relayd.GetPktReply(
                faux_relayd.GetPktCmd.Status.OK,
                relayd.data_stream(cmd.stream_id).read(cmd.offset, cmd.size)
                + b"A" * 64,
            )
        )

        conn.serve()

    assert client.has_error_cause("Invalid data packet length from relay daemon")
