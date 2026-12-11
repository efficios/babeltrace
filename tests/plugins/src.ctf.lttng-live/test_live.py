# SPDX-FileCopyrightText: 2019-2025 Philippe Proulx <pproulx@efficios.com>
# SPDX-License-Identifier: GPL-2.0-only

import re
import pathlib
import tempfile
from typing import Tuple

import bt2
import mctf
import pytest
import bt_tests_utils as btu

_TEST_DATA_DIR = btu.this_src_dir(__file__)


# Attach to a live session, output with `sink.text.details`, and assert
# the output matches `expect`.
#
# `expect` is a `pathlib.Path` (expectation file) or a string.
#
# Used by most tests below to consume trace data from the faux server.
def _convert_attach(
    live_comp_cls,
    session_url,
    expect,
    mip_version=None,
    details_params=None,
):
    btu.convert_sink_text_details_test(
        bt2.ComponentSpec(
            live_comp_cls,
            {
                "inputs": [session_url],
                # End when the session is done instead of trying to
                # reconnect indefinitely (the default).
                "session-not-found-action": "end",
            },
        ),
        expect,
        details_params=details_params,
        mip_version=mip_version,
    )


# Attach to a live session with the `src_params` source parameters,
# expecting the graph to fail with an error containing each string of
# `expected_msgs`.
#
# Closes `server` before asserting anything.
def _convert_attach_expect_error(
    live_comp_cls,
    dummy_comp_cls,
    server,
    src_params,
    *expected_msgs,
):
    with btu.raises_bt2_error_with_causes(*expected_msgs):
        try:
            btu.convert(
                bt2.ComponentSpec(live_comp_cls, src_params),
                btu.SinkComponentSpec(dummy_comp_cls),
            )
        finally:
            # Close server now to avoid waiting for the timeout since
            # the client didn't disconnect cleanly.
            server.close()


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
    relayd,
    client,
    multi_domains_dir,
    max_minor_version,
    expected_sessions,
):
    relayd.max_minor_version = max_minor_version
    urls = {}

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
        {**session, "url": urls[session["session-name"]]}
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
    relayd,
    client,
    session_name,
    trace_dirs,
    expected_file,
    mip_version,
    max_minor_version,
    max_get_pkt_reply_size,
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
def test_inactivity_discarded_packet(relayd, client):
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
def _attach_split_metadata(relayd, client, trace_dir, event_name, expect):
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
def test_split_metadata(relayd, client):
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
    "session_config",
    [
        pytest.param("multi-domains.json", id="normal-order"),
        pytest.param("multi-domains-inverse.json", id="inverse-order"),
    ],
)
def test_compare_to_ctf_fs(
    live_comp_cls,
    details_comp_cls,
    start_lttng_live_server,
    session_config,
):
    details_params = {"with-trace-name": False, "with-stream-name": False}

    # Get expected output from `src.ctf.fs` by writing to a temp file
    with tempfile.TemporaryDirectory() as temp_dir:
        output_path = pathlib.Path(temp_dir) / "output.txt"

        btu.convert(
            btu.CTF_TRACES_DIR / "1/succeed/multi-domains",
            btu.SinkComponentSpec(
                details_comp_cls,
                {"path": str(output_path), "color": "never", **details_params},
            ),
            mip_version=0,
        )

        expected = output_path.read_text(encoding="utf-8")

    server = start_lttng_live_server(
        _TEST_DATA_DIR / session_config,
        trace_path_prefix=btu.CTF_TRACES_DIR,
        max_minor_version=4,
    )
    _convert_attach(
        live_comp_cls,
        server.session_url("multi-domains"),
        expected,
        0,
        details_params,
    )


# Split metadata, where the new metadata requires additional stored
# value slots in CTF message iterators.
def test_stored_values(
    live_comp_cls,
    start_lttng_live_server,
):
    # btu.materialize_mctf() materializes into
    # `<cache>/<N>/stored-values/`, therefore the parent directory is a
    # valid prefix containing just one session.
    server = start_lttng_live_server(
        _TEST_DATA_DIR / "stored-values.json",
        trace_path_prefix=btu.materialize_mctf(
            btu.CTF_TRACES_DIR / "1/live/stored-values.mctf"
        ).path.parent,
        max_minor_version=4,
    )
    _convert_attach(
        live_comp_cls,
        server.session_url("stored-values"),
        _TEST_DATA_DIR / "stored-values.expect",
        0,
    )


# Announce a new stream while an existing stream is inactive.
#
# This requires the LTTng live consumer to check for new announced
# streams when it receives inactivity beacons.
def test_new_stream_during_inactivity(live_comp_cls, start_lttng_live_server, tmp_path):
    # Generate test traces from `.mctf` files.
    #
    # Session name must appear in trace paths, hence the `new-streams`
    # subdirectory.
    mctf.generate(
        btu.CTF_TRACES_DIR / "1/live/new-streams/first-trace.mctf",
        tmp_path / "new-streams/first-trace",
        False,
    )
    mctf.generate(
        btu.CTF_TRACES_DIR / "1/live/new-streams/second-trace.mctf",
        tmp_path / "new-streams/second-trace",
        False,
    )

    server = start_lttng_live_server(
        _TEST_DATA_DIR / "new-streams.json",
        trace_path_prefix=tmp_path / "new-streams",
        max_minor_version=4,
    )
    _convert_attach(
        live_comp_cls,
        server.session_url("new-streams"),
        _TEST_DATA_DIR / "new-streams.expect",
        0,
    )


# Test that the component correctly handles invalid metadata sent by
# the relay.
def test_invalid_metadata(
    live_comp_cls,
    dummy_comp_cls,
    start_lttng_live_server,
):
    server = start_lttng_live_server(
        _TEST_DATA_DIR / "invalid-metadata.json",
        trace_path_prefix=btu.CTF_TRACES_DIR,
        max_minor_version=4,
    )
    _convert_attach_expect_error(
        live_comp_cls,
        dummy_comp_cls,
        server,
        {
            "inputs": [server.session_url("invalid-metadata")],
            "session-not-found-action": "end",
        },
        "At line 12 in metadata stream: syntax error",
        'token="perchaude"',
    )


# Connect to a relay that returns a bad session list.
# See `bad_v215_session_list_reply_case()` for the various cases.
def test_attach_bad_session_list_reply(
    live_comp_cls,
    dummy_comp_cls,
    start_lttng_live_server,
    bad_v215_session_list_reply_case,
):
    server = start_lttng_live_server(
        _TEST_DATA_DIR / "base.json",
        trace_path_prefix=btu.CTF_TRACES_DIR,
        max_minor_version=15,
        **bad_v215_session_list_reply_case.server_options,
    )
    _convert_attach_expect_error(
        live_comp_cls,
        dummy_comp_cls,
        server,
        {"inputs": [server.session_url("trace-with-index")]},
        bad_v215_session_list_reply_case.expected_msg,
    )


# Attach to a session on a relay that over-delivers data packet bytes:
# it announces (and sends) more bytes than the client requested.
def test_data_packet_len_too_large(
    live_comp_cls,
    dummy_comp_cls,
    start_lttng_live_server,
):
    server = start_lttng_live_server(
        _TEST_DATA_DIR / "base.json",
        trace_path_prefix=btu.CTF_TRACES_DIR,
        extra_data_response_len=64,
        max_minor_version=4,
    )
    _convert_attach_expect_error(
        live_comp_cls,
        dummy_comp_cls,
        server,
        {"inputs": [server.session_url("trace-with-index")]},
        "Invalid data packet length from relay daemon",
    )
