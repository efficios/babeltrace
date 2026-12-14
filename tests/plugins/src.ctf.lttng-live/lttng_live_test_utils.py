# SPDX-FileCopyrightText: 2026 EfficiOS, Inc.
# SPDX-License-Identifier: MIT

# pyright: strict

import typing

import faux_relayd


# A case for the validation of a session within a v2.15 protocol session
# list reply: a bogus session (zero or oversized hostname/name length,
# unknown trace format) to announce, paired with the error message
# substring the client is expected to produce when rejecting it.
class BadV215SessionListReplyCase(typing.NamedTuple):
    session_info: faux_relayd.SessionInfo
    expected_msg: str
