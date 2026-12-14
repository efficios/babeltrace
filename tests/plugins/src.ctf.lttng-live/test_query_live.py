# SPDX-FileCopyrightText: 2025 EfficiOS, Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import bt2
import pytest
import faux_relayd
import bt_tests_utils as btu
import lttng_live_client
from lttng_live_test_utils import BadV215SessionListReplyCase


@pytest.mark.parametrize(
    "query_name",
    [
        "sessions",
        "babeltrace.support-info",
    ],
)
def test_no_params(live_comp_cls: bt2.SourceComponentClassConst, query_name: str):
    with btu.raises_bt2_error_with_causes(
        "top-level is not a map value", first_only=True
    ):
        bt2.QueryExecutor(live_comp_cls, query_name).query()


# Query the session list from a relay that returns a bad session list.
#
# See bad_v215_session_list_reply_case() for the various cases.
def test_list_sessions_bad_reply(
    relayd: faux_relayd.FauxRelayd,
    client: lttng_live_client.Client,
    bad_v215_session_list_reply_case: BadV215SessionListReplyCase,
):
    relayd.max_minor_version = 15
    client.start_sessions_query(relayd.base_url)

    with relayd.accept() as conn:
        conn.serve_until(faux_relayd.ListSessionsCmd)

        conn.send_reply(
            faux_relayd.ListSessionsReply(
                [bad_v215_session_list_reply_case.session_info]
            )
        )

        conn.serve()

    assert client.has_error_cause(bad_v215_session_list_reply_case.expected_msg)
