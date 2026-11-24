# SPDX-FileCopyrightText: 2026 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict, reportPrivateUsage=false

# Tests of `sink.text.pretty` using the common CTF traces of
# `tests/common-data/ctf-traces`.

import re
import pathlib
from typing import Any, Dict, List, Union, Optional

import bt2
import pytest
import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


# Returns a test case parameter set of which the ID is `mctf_name`.
def _param(
    mctf_name: str,
    ctf_version: int,
    expected: Union[str, List[str]],
    params: Optional[Dict[str, Any]] = None,
):
    return pytest.param(mctf_name, ctf_version, expected, params or {}, id=mctf_name)


# Materializes the common trace `mctf_name` and returns its directory.
def _materialize_common_mctf(ctf_version: int, mctf_name: str) -> pathlib.Path:
    return btu.materialize_mctf(
        btu.CTF_TRACES_DIR / str(ctf_version) / "succeed" / f"{mctf_name}.mctf"
    ).path


# Tests that a `sink.text.pretty` component, given the initialization
# parameters `params` (merged on top of `color=never` and the output
# file path), writes the lines `expected` (leading and trailing
# whitespaces of the whole output stripped) for the trace `mctf_name`.
@pytest.mark.parametrize(
    ["mctf_name", "ctf_version", "expected", "params"],
    [
        _param(
            "bit-array-field-flags-many-active",
            2,
            [
                'e: { v = 0xC8 { "alpha", "mu", "zeta" } }',
            ],
        ),
        _param(
            "bit-array-field-flags-multi-bit-range",
            2,
            [
                'e: { v = 0x8 { "alpha" } }',
            ],
        ),
        _param(
            "bit-array-field-flags-none-active",
            2,
            [
                "e: { v = 0x1 }",
            ],
        ),
        _param(
            "bit-array-field-flags-overlapping-ranges",
            2,
            [
                'e: { v = 0x4 { "alpha", "beta" } }',
            ],
        ),
        _param(
            "bit-array-field-flags-single-active",
            2,
            [
                'e: { v = 0x8 { "zeta" } }',
            ],
        ),
        _param(
            "bit-array-field-no-flags",
            2,
            [
                "e: { v = 0xAB }",
            ],
        ),
        _param(
            "bool-false",
            2,
            [
                "e: { v = false }",
            ],
        ),
        _param(
            "bool-true",
            2,
            [
                "e: { v = true }",
            ],
        ),
        _param(
            "dyn-array-field-empty",
            1,
            [
                "e: { len = 0, v = [ ] }",
            ],
        ),
        _param(
            "dyn-array-field-with-len",
            1,
            [
                "e: { len = 3, v = [ [0] = 1, [1] = 2, [2] = 3 ] }",
            ],
        ),
        _param(
            "dyn-blob-field-empty",
            2,
            [
                "e: { len = 0, b = { } }",
            ],
        ),
        _param(
            "dyn-blob-field-with-len",
            2,
            [
                "e: { len = 3, b = { de ad be } }",
            ],
        ),
        _param(
            "event-class-ids-sparse-ctf-1",
            1,
            [
                "uint64-max: { v = 1 }",
                "zero: { v = 2 }",
                "two-pow-32: { v = 3 }",
                "five: { v = 4 }",
                "int64-max: { v = 5 }",
                "uint64-max: { v = 6 }",
            ],
        ),
        _param(
            "event-class-ids-sparse-ctf-2",
            2,
            [
                "uint64-max: { v = 1 }",
                "zero: { v = 2 }",
                "two-pow-32: { v = 3 }",
                "five: { v = 4 }",
                "int64-max: { v = 5 }",
                "uint64-max: { v = 6 }",
            ],
        ),
        _param(
            "event-info-emf-uri",
            1,
            [
                "http://example.com/event e: { v = 0xAB }",
            ],
            {
                "field-emf": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-alert",
            1,
            [
                "TRACE_ALERT (1) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-crit",
            1,
            [
                "TRACE_CRIT (2) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-function",
            1,
            [
                "TRACE_DEBUG_FUNCTION (12) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-line",
            1,
            [
                "TRACE_DEBUG_LINE (13) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-module",
            1,
            [
                "TRACE_DEBUG_MODULE (10) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-process",
            1,
            [
                "TRACE_DEBUG_PROCESS (9) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-program",
            1,
            [
                "TRACE_DEBUG_PROGRAM (8) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-system",
            1,
            [
                "TRACE_DEBUG_SYSTEM (7) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug-unit",
            1,
            [
                "TRACE_DEBUG_UNIT (11) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-debug",
            1,
            [
                "TRACE_DEBUG (14) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-emerg",
            1,
            [
                "TRACE_EMERG (0) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-err",
            1,
            [
                "TRACE_ERR (3) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-info",
            1,
            [
                "TRACE_INFO (6) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-notice",
            1,
            [
                "TRACE_NOTICE (5) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-loglevel-trace-warning",
            1,
            [
                "TRACE_WARNING (4) e: { v = 0xAB }",
            ],
            {
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-trace-name",
            1,
            [
                "mytrace e: { v = 0xAB }",
            ],
            {
                "field-trace": True,
                "field-trace:hostname": False,
            },
        ),
        _param(
            "event-info-unknown-name",
            2,
            [
                "<unknown>: { v = 0xAB }",
            ],
        ),
        _param(
            "event-info-verbose-combo",
            1,
            [
                "trace = myhost, trace:hostname = myhost, loglevel = TRACE_WARNING (4), name = e, { v = 0xAB }",
            ],
            {
                "name-header": True,
                "field-trace": True,
                "field-trace:hostname": True,
                "field-loglevel": True,
            },
        ),
        _param(
            "event-info-verbose-minimal",
            1,
            [
                "name = e, event.fields = { v = 0xAB }",
            ],
            {
                "name-default": "show",
            },
        ),
        _param(
            "field-names-def",
            1,
            [
                "e: { c = 9 }, { a = 42, arr = [ [0] = 1, [1] = 2, [2] = 3 ] }",
            ],
        ),
        _param(
            "field-names-hide-all",
            1,
            [
                "e: { 9 }, { 42, [ 1, 2, 3 ] }",
            ],
            {
                "name-default": "hide",
            },
        ),
        _param(
            "field-names-hide-then-show-payload",
            1,
            [
                "e: { 9 }, { a = 42, arr = [ [0] = 1, [1] = 2, [2] = 3 ] }",
            ],
            {
                "name-default": "hide",
                "name-payload": True,
            },
        ),
        _param(
            "field-names-no-context",
            1,
            [
                "e: { 9 }, { a = 42, arr = [ [0] = 1, [1] = 2, [2] = 3 ] }",
            ],
            {
                "name-context": False,
            },
        ),
        _param(
            "field-names-no-payload",
            1,
            [
                "e: { c = 9 }, { 42, [ 1, 2, 3 ] }",
            ],
            {
                "name-payload": False,
            },
        ),
        _param(
            "option-field-bool-sel-disabled",
            2,
            [
                "e: { sel = false, opt = <none> }",
            ],
        ),
        _param(
            "option-field-bool-sel-enabled",
            2,
            [
                "e: { sel = true, opt = { 0xAB } }",
            ],
        ),
        _param(
            "option-field-sint-sel",
            2,
            [
                "e: { sel = -3, opt = { 0xAB } }",
            ],
        ),
        _param(
            "option-field-uint-sel",
            2,
            [
                "e: { sel = 5, opt = { 0xAB } }",
            ],
        ),
        _param(
            "real-field-double-0.0",
            1,
            [
                "e: { v = 0 }",
            ],
        ),
        _param(
            "real-field-double-1.5",
            1,
            [
                "e: { v = 1.5 }",
            ],
        ),
        _param(
            "real-field-double-1234.5",
            1,
            [
                "e: { v = 1234.5 }",
            ],
        ),
        _param(
            "real-field-double-neg-3.25",
            1,
            [
                "e: { v = -3.25 }",
            ],
        ),
        _param(
            "real-field-single-0.0",
            1,
            [
                "e: { v = 0 }",
            ],
        ),
        _param(
            "real-field-single-1.5",
            1,
            [
                "e: { v = 1.5 }",
            ],
        ),
        _param(
            "real-field-single-100.5",
            1,
            [
                "e: { v = 100.5 }",
            ],
        ),
        _param(
            "real-field-single-neg-3.25",
            1,
            [
                "e: { v = -3.25 }",
            ],
        ),
        _param(
            "scopes-all-four-named",
            1,
            [
                "e: stream.packet.context = { pc = 1 }, stream.event.context = { cc = 2 }, event.context = { sc = 3 }, event.fields = { v = 4 }",
            ],
            {
                "name-scope": True,
            },
        ),
        _param(
            "scopes-common-only",
            1,
            [
                "e: stream.event.context = { cc = 2 }",
            ],
            {
                "name-scope": True,
            },
        ),
        _param(
            "scopes-payload-only",
            1,
            [
                "e: event.fields = { v = 4 }",
            ],
            {
                "name-scope": True,
            },
        ),
        _param(
            "scopes-pkt-and-payload-no-names",
            1,
            [
                "e: { pc = 1 }, { v = 4 }",
            ],
        ),
        _param(
            "scopes-pkt-only",
            1,
            [
                "e: stream.packet.context = { pc = 1 }",
            ],
            {
                "name-scope": True,
            },
        ),
        _param(
            "scopes-spec-only",
            1,
            [
                "e: event.context = { sc = 3 }",
            ],
            {
                "name-scope": True,
            },
        ),
        _param(
            "senum-field-bit-flag-neg",
            1,
            [
                "with_enum: { enum_field = ( <unknown> : container = -1 ) }",
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "senum-field-neg",
            1,
            [
                'with_enum: { enum_field = ( "negative" : container = -1 ) }',
                'with_enum: { enum_field = ( "rangeNegative" : container = -6 ) }',
                "with_enum: { enum_field = ( <unknown> : container = -7 ) }",
                'with_enum: { enum_field = ( "zero" : container = 0 ) }',
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "senum-field-normal",
            1,
            [
                'with_enum: { enum_field = ( "single" : container = 1 ) }',
                'with_enum: { enum_field = ( "range" : container = 7 ) }',
                'with_enum: { enum_field = ( { "range", "single3" } : container = 4 ) }',
                "with_enum: { enum_field = ( <unknown> : container = 21 ) }",
                "with_enum: { enum_field = ( <unknown> : container = 12 ) }",
                "with_enum: { enum_field = ( <unknown> : container = 0 ) }",
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "senum-field-unknown",
            1,
            [
                "e: { v = ( <unknown> : container = 5 ) }",
            ],
        ),
        _param(
            "senum-field",
            1,
            [
                'e: { v = ( "NEG" : container = -1 ) }',
            ],
        ),
        _param(
            "sint-field-bin-w5-0b11111",
            1,
            [
                "e: { v = 0b11111, pad = 0 }",
            ],
        ),
        _param(
            "sint-field-dec-w32-neg-2147483648",
            1,
            [
                "e: { v = -2147483648 }",
            ],
        ),
        _param(
            "sint-field-dec-w64-9223372036854775807",
            1,
            [
                "e: { v = 9223372036854775807 }",
            ],
        ),
        _param(
            "sint-field-dec-w64-neg-9223372036854775808",
            1,
            [
                "e: { v = -9223372036854775808 }",
            ],
        ),
        _param(
            "sint-field-dec-w8-neg-1",
            1,
            [
                "e: { v = -1 }",
            ],
        ),
        _param(
            "sint-field-hex-w64-0xffffffffffffffff",
            1,
            [
                "e: { v = 0xFFFFFFFFFFFFFFFF }",
            ],
        ),
        _param(
            "sint-field-hex-w8-0xff",
            1,
            [
                "e: { v = 0xFF }",
            ],
        ),
        _param(
            "static-array-field-empty",
            1,
            [
                "e: { v = [ ], after = 42 }",
            ],
        ),
        _param(
            "static-array-field",
            1,
            [
                "e: { v = [ [0] = 1, [1] = 2, [2] = 3 ] }",
            ],
        ),
        _param(
            "static-blob-field-empty",
            2,
            [
                "e: { b = { }, tail = 42 }",
            ],
        ),
        _param(
            "static-blob-field",
            2,
            [
                "e: { b = { de ad be ef } }",
            ],
        ),
        _param(
            "str-field-empty",
            1,
            [
                'e: { v = "" }',
            ],
        ),
        _param(
            "str-field-esc-a",
            1,
            [
                r'e: { v = "\a" }',
            ],
        ),
        _param(
            "str-field-esc-b",
            1,
            [
                r'e: { v = "\b" }',
            ],
        ),
        _param(
            "str-field-esc-backslash",
            1,
            [
                r'e: { v = "\\" }',
            ],
        ),
        _param(
            "str-field-esc-double-quote",
            1,
            [
                r'e: { v = "\"" }',
            ],
        ),
        _param(
            "str-field-esc-e",
            1,
            [
                r'e: { v = "\e" }',
            ],
        ),
        _param(
            "str-field-esc-f",
            1,
            [
                r'e: { v = "\f" }',
            ],
        ),
        _param(
            "str-field-esc-hex-01",
            1,
            [
                r'e: { v = "\x01" }',
            ],
        ),
        _param(
            "str-field-esc-hex-7f",
            1,
            [
                r'e: { v = "\x7f" }',
            ],
        ),
        _param(
            "str-field-esc-mixed",
            1,
            [
                r'e: { v = "a\nb\tc\\d" }',
            ],
        ),
        _param(
            "str-field-esc-n",
            1,
            [
                r'e: { v = "\n" }',
            ],
        ),
        _param(
            "str-field-esc-question-mark",
            1,
            [
                r'e: { v = "\?" }',
            ],
        ),
        _param(
            "str-field-esc-r",
            1,
            [
                r'e: { v = "\r" }',
            ],
        ),
        _param(
            "str-field-esc-single-quote",
            1,
            [
                'e: { v = "\\\'" }',
            ],
        ),
        _param(
            "str-field-esc-t",
            1,
            [
                r'e: { v = "\t" }',
            ],
        ),
        _param(
            "str-field-esc-v",
            1,
            [
                r'e: { v = "\v" }',
            ],
        ),
        _param(
            "str-field-hello",
            1,
            [
                'e: { v = "hello" }',
            ],
        ),
        _param(
            "struct-field-empty",
            1,
            [
                "e: { a = 1, empty = { }, b = 2 }",
            ],
        ),
        _param(
            "struct-field-nested",
            1,
            [
                "e: { a = 1, inner = { b = 2, inner2 = { c = 3 }, d = 4 }, x = 5 }",
            ],
        ),
        _param(
            "trace-env-all-defs",
            1,
            [
                "h1:ls:(1234) e: { v = 0xAB }",
            ],
        ),
        _param(
            "trace-env-all-show",
            1,
            [
                "h1:kernel:ls:(1234) e: { v = 0xAB }",
            ],
            {
                "field-default": "show",
                "field-trace": False,
            },
        ),
        _param(
            "trace-env-domain-only",
            1,
            [
                "kernel e: { v = 0xAB }",
            ],
            {
                "field-default": "hide",
                "field-trace:domain": True,
            },
        ),
        _param(
            "trace-env-hostname-only",
            1,
            [
                "h1 e: { v = 0xAB }",
            ],
            {
                "field-default": "hide",
                "field-trace:hostname": True,
            },
        ),
        _param(
            "trace-env-missing",
            1,
            [
                "e: { v = 0xAB }",
            ],
            {
                "field-default": "hide",
                "field-trace:hostname": True,
            },
        ),
        _param(
            "trace-env-procname-only",
            1,
            [
                "ls e: { v = 0xAB }",
            ],
            {
                "field-default": "hide",
                "field-trace:procname": True,
            },
        ),
        _param(
            "trace-env-vpid-only",
            1,
            [
                "(1234) e: { v = 0xAB }",
            ],
            {
                "field-default": "hide",
                "field-trace:vpid": True,
            },
        ),
        _param(
            "ts-cycles",
            1,
            [
                "[00000000000000012345] (+????????????) e: { v = 0xAB }",
            ],
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "ts-delta-two-events-cycles",
            1,
            [
                "[00000000000000000000] (+????????????) e: { v = 0xAB }",
                "[00000000000000012345] (+000000012345) e: { v = 0xAB }",
            ],
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "ts-delta-two-events",
            1,
            [
                "[0.000000000] (+?.?????????) e: { v = 0xAB }",
                "[2.000000000] (+2.000000000) e: { v = 0xAB }",
            ],
            {
                "clock-seconds": True,
            },
        ),
        _param(
            "ts-fmt-cycles",
            1,
            [
                "[00000000000587654321] (+????????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "cycles",
                },
            },
        ),
        _param(
            "ts-fmt-date-time-offset",
            1,
            [
                "[2012-10-30 02:48:17.587654321] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "date-time",
                    "tz": "+09:00",
                },
            },
        ),
        _param(
            "ts-fmt-date-time-utc",
            1,
            [
                "[2012-10-29 17:48:17.587654321] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "date-time",
                    "tz": "utc",
                },
            },
        ),
        _param(
            "ts-fmt-secs-from-origin",
            1,
            [
                "[1351532897.587654321] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "seconds-from-origin",
                },
            },
        ),
        _param(
            "ts-fmt-time-offset",
            1,
            [
                "[13:18:17.587654321] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "time",
                    "tz": "-04:30",
                },
            },
        ),
        _param(
            "ts-fmt-time-utc",
            1,
            [
                "[17:48:17.587654321] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "time",
                    "tz": "utc",
                },
            },
        ),
        _param(
            "ts-fmt-tz-only",
            1,
            [
                "[17:48:17.587654321] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "tz": "utc",
                },
            },
        ),
        _param(
            "ts-metar-month-change",
            1,
            [
                "[312359Z] e: { v = 0xAB }",
                "[010000Z] e: { v = 0xAB }",
                "[291748Z] e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "metar",
                },
                "no-delta": True,
            },
        ),
        _param(
            "ts-metar-neg",
            1,
            [
                "[-1.500000000] e: { v = 0xAB }",
                "[-0.500000000] e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "metar",
                },
                "no-delta": True,
            },
        ),
        _param(
            "ts-metar-verbose",
            1,
            [
                "timestamp = 291748Z, delta = +?.?????????, name = e, { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "metar",
                },
                "name-header": True,
            },
        ),
        _param(
            "ts-metar",
            1,
            [
                "[291748Z] (+?.?????????) e: { v = 0xAB }",
                "[291753Z] (+324.535802468) e: { v = 0xAB }",
                "[291807Z] (+797.876543211) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "metar",
                },
            },
        ),
        _param(
            "ts-neg-two-events",
            1,
            [
                "[-1.500000000] e: { v = 0xAB }",
                "[-1.000000000] e: { v = 0xAB }",
                "[-0.500000000] e: { v = 0xAB }",
            ],
            {
                "clock-gmt": True,
                "no-delta": True,
            },
        ),
        _param(
            "ts-no-delta",
            1,
            [
                "[0.000000000] e: { v = 0xAB }",
                "[2.000000000] e: { v = 0xAB }",
            ],
            {
                "clock-seconds": True,
                "no-delta": True,
            },
        ),
        _param(
            "ts-rfc-3339-dst-fall",
            1,
            [
                "[2012-11-04T01:30:00.000000000-04:00] (+?.?????????) e: { v = 0xAB }",
                "[2012-11-04T01:30:00.000000000-05:00] (+3600.000000000) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "EST5EDT,M3.2.0,M11.1.0",
                },
            },
        ),
        _param(
            "ts-rfc-3339-dst-spring",
            1,
            [
                "[2012-03-11T01:59:59.999999999-05:00] (+?.?????????) e: { v = 0xAB }",
                "[2012-03-11T03:00:00.000000000-04:00] (+0.000000001) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "EST5EDT,M3.2.0,M11.1.0",
                },
            },
        ),
        _param(
            "ts-rfc-3339-epoch-offset-neg",
            1,
            [
                "[1969-12-31T19:00:00.000000000-05:00] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "-05:00",
                },
            },
        ),
        _param(
            "ts-rfc-3339-epoch",
            1,
            [
                "[1970-01-01T00:00:00.000000000Z] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "utc",
                },
            },
        ),
        _param(
            "ts-rfc-3339-neg",
            1,
            [
                "[-1.500000000] e: { v = 0xAB }",
                "[-0.500000000] e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "utc",
                },
                "no-delta": True,
            },
        ),
        _param(
            "ts-rfc-3339-offset-max",
            1,
            [
                "[2012-10-30T17:47:17.587654321+23:59] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "+23:59",
                },
            },
        ),
        _param(
            "ts-rfc-3339-offset-neg",
            1,
            [
                "[2012-10-29T13:48:17.587654321-04:00] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "-04:00",
                },
            },
        ),
        _param(
            "ts-rfc-3339-offset-next-day",
            1,
            [
                "[2012-10-30T02:48:17.587654321+09:00] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "+09:00",
                },
            },
        ),
        _param(
            "ts-rfc-3339-offset-pos",
            1,
            [
                "[2012-10-29T23:18:17.587654321+05:30] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "+05:30",
                },
            },
        ),
        _param(
            "ts-rfc-3339-offset-prev-day",
            1,
            [
                "[2012-10-28T17:49:17.587654321-23:59] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "-23:59",
                },
            },
        ),
        _param(
            "ts-rfc-3339-offset-zero",
            1,
            [
                "[2012-10-29T17:48:17.587654321+00:00] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "+00:00",
                },
            },
        ),
        _param(
            "ts-rfc-3339-utc",
            1,
            [
                "[2012-10-29T17:48:17.587654321Z] (+?.?????????) e: { v = 0xAB }",
                "[2012-10-30T00:00:00.000000000Z] (+22302.412345679) e: { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "utc",
                },
            },
        ),
        _param(
            "ts-rfc-3339-verbose",
            1,
            [
                "timestamp = 2012-10-29T23:18:17.587654321+05:30, delta = +?.?????????, name = e, { v = 0xAB }",
            ],
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "+05:30",
                },
                "name-header": True,
            },
        ),
        _param(
            "ts-secs-from-origin",
            1,
            [
                "[1.500000000] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "clock-seconds": True,
            },
        ),
        _param(
            "ts-secs-neg",
            1,
            [
                "[-1.500000000] e: { v = 0xAB }",
                "[-1.000000000] e: { v = 0xAB }",
                "[-0.500000000] e: { v = 0xAB }",
            ],
            {
                "clock-seconds": True,
                "no-delta": True,
            },
        ),
        _param(
            "ts-utc-date-time",
            1,
            [
                "[1970-01-01 00:00:01.234567890] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "clock-gmt": True,
                "clock-date": True,
            },
        ),
        _param(
            "ts-utc-time",
            1,
            [
                "[00:00:00.000000000] (+?.?????????) e: { v = 0xAB }",
            ],
            {
                "clock-gmt": True,
            },
        ),
        _param(
            "ts-verbose-header",
            1,
            [
                "timestamp = 0.000000000, delta = +?.?????????, name = e, { v = 0xAB }",
            ],
            {
                "name-header": True,
                "clock-seconds": True,
            },
        ),
        _param(
            "uenum-field-1-label",
            1,
            [
                'e: { v = ( "C" : container = 3 ) }',
            ],
        ),
        _param(
            "uenum-field-2-labels",
            1,
            [
                'e: { v = ( { "ALPHA", "BETA" } : container = 7 ) }',
            ],
        ),
        _param(
            "uenum-field-bit-flag",
            1,
            [
                'with_enum: { enum_field = ( "bit1" : container = 2 ) }',
                'with_enum: { enum_field = ( "bit3" | "bit4" : container = 12 ) }',
                "with_enum: { enum_field = ( <unknown> : container = 68 ) }",
                'with_enum: { enum_field = ( { "bit0", "bit0bis" } : container = 1 ) }',
                'with_enum: { enum_field = ( { "bit0", "bit0bis" } | "bit1" : container = 3 ) }',
                'with_enum: { enum_field = ( "bit5" | "bit5" : container = 48 ) }',
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "uenum-field-mixed-bits-begin",
            1,
            [
                'with_enum: { enum_field = ( "bit0" | "bit1" | "bit2" | "bit3" | "bit4" : container = 31 ) }',
                'with_enum: { enum_field = ( "range" : container = 36 ) }',
                'with_enum: { enum_field = ( "singleValue" : container = 45 ) }',
                "with_enum: { enum_field = ( <unknown> : container = 46 ) }",
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "uenum-field-mixed-bits-end",
            1,
            [
                'with_enum: { enum_field = ( "bit4" : container = 16 ) }',
                'with_enum: { enum_field = ( "val1" | "bit4" : container = 17 ) }',
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "uenum-field-normal",
            1,
            [
                'with_enum: { enum_field = ( "single" : container = 1 ) }',
                'with_enum: { enum_field = ( "range" : container = 7 ) }',
                'with_enum: { enum_field = ( { "range", "single3" } : container = 4 ) }',
                "with_enum: { enum_field = ( <unknown> : container = 21 ) }",
                "with_enum: { enum_field = ( <unknown> : container = 12 ) }",
                "with_enum: { enum_field = ( <unknown> : container = 0 ) }",
            ],
            {
                "print-enum-flags": True,
            },
        ),
        _param(
            "uenum-field-unknown",
            1,
            [
                "e: { v = ( <unknown> : container = 42 ) }",
            ],
        ),
        _param(
            "uint-field-bin-w1-0b0",
            1,
            [
                "e: { v = 0b0, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-bin-w1-0b1",
            1,
            [
                "e: { v = 0b1, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-bin-w13-0b1101010111100",
            1,
            [
                "e: { v = 0b1101010111100, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-bin-w5-0b11010",
            1,
            [
                "e: { v = 0b11010, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-bin-w64-5",
            1,
            [
                "e: { v = 0b0000000000000000000000000000000000000000000000000000000000000101 }",
            ],
        ),
        _param(
            "uint-field-bin-w8-0b10100101",
            1,
            [
                "e: { v = 0b10100101 }",
            ],
        ),
        _param(
            "uint-field-dec-w64-18446744073709551615",
            1,
            [
                "e: { v = 18446744073709551615 }",
            ],
        ),
        _param(
            "uint-field-dec-w8-165",
            1,
            [
                "e: { v = 165 }",
            ],
        ),
        _param(
            "uint-field-hex-w1-0x1",
            1,
            [
                "e: { v = 0x1, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-hex-w13-0x1abc",
            1,
            [
                "e: { v = 0x1ABC, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-hex-w4-0xa",
            1,
            [
                "e: { v = 0xA, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-hex-w5-0x1f",
            1,
            [
                "e: { v = 0x1F, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-hex-w64-0xdeadbeefcafebabe",
            1,
            [
                "e: { v = 0xDEADBEEFCAFEBABE }",
            ],
        ),
        _param(
            "uint-field-hex-w8-0xff",
            1,
            [
                "e: { v = 0xFF }",
            ],
        ),
        _param(
            "uint-field-oct-w1-01",
            1,
            [
                "e: { v = 01, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-oct-w3-07",
            1,
            [
                "e: { v = 07, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-oct-w4-017",
            1,
            [
                "e: { v = 017, pad = 0 }",
            ],
        ),
        _param(
            "uint-field-oct-w7-0177",
            1,
            [
                "e: { v = 0177, pad = 0 }",
            ],
        ),
        _param(
            "variant-field-sint-sel",
            2,
            [
                "e: { sel = 0, v = { 42 } }",
            ],
        ),
        _param(
            "variant-field-uint-sel",
            2,
            [
                'e: { sel = 1, v = { "hello" } }',
            ],
        ),
    ],
)
def test_output(
    src_ctf_comp_cls: bt2._SourceComponentClassConst,
    pretty_comp_cls: bt2._SinkComponentClassConst,
    tmp_path: pathlib.Path,
    mctf_name: str,
    ctf_version: int,
    expected: List[str],
    params: Dict[str, Any],
):
    trace_dir = _materialize_common_mctf(ctf_version, mctf_name)
    out_path = tmp_path / "output.txt"
    btu.convert(
        bt2.ComponentSpec(src_ctf_comp_cls, params={"inputs": [str(trace_dir)]}),
        btu.SinkComponentSpec(
            pretty_comp_cls, {"color": "never", "path": str(out_path), **params}
        ),
    )

    assert out_path.read_text(encoding="utf-8").strip().splitlines() == expected


# Tests that a `sink.text.pretty` component, given the initialization
# parameters `params` (merged on top of `color=never`) and running with
# the warning log level, writes to the standard error contents which
# fully match the regular expression `expected_re` (leading and
# trailing whitespaces of the whole standard error stripped) for the
# trace `mctf_name`.
@pytest.mark.parametrize(
    ["mctf_name", "ctf_version", "expected_re", "params"],
    [
        _param(
            "disc-events-clk-count-1",
            2,
            r'WARNING: Tracer discarded 1 event between \[00000000000000000020\] and \[00000000000000000040\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-events-clk-count-many",
            2,
            r'WARNING: Tracer discarded 5 events between \[00000000000000000020\] and \[00000000000000000040\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-events-metar",
            2,
            r'WARNING: Tracer discarded 1 event between \[010000Z\] and \[010000Z\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "ts-format": {
                    "type": "metar",
                },
            },
        ),
        _param(
            "disc-events-no-clk",
            2,
            r'WARNING: Tracer discarded 3 events \(unknown time range\) in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
        ),
        _param(
            "disc-events-no-uid",
            2,
            r'WARNING: Tracer discarded 2 events between \[00000000000000000020\] and \[00000000000000000040\] in trace "the-trace" \(no UID\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-events-no-uuid",
            1,
            r'WARNING: Tracer discarded 1 event \(unknown time range\) in trace "the-trace" \(no UID\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
        ),
        _param(
            "disc-events-rfc-3339-utc",
            2,
            r'WARNING: Tracer discarded 1 event between \[1970-01-01T00:00:00\.000000020Z\] and \[1970-01-01T00:00:00\.000000040Z\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "ts-format": {
                    "type": "rfc-3339",
                    "tz": "utc",
                },
            },
        ),
        _param(
            "disc-events-utc-date-time",
            2,
            r'WARNING: Tracer discarded 1 event between \[1970-01-01 00:00:00\.000000020\] and \[1970-01-01 00:00:00\.000000040\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-gmt": True,
                "clock-date": True,
            },
        ),
        _param(
            "disc-events-utc-time",
            2,
            r'WARNING: Tracer discarded 1 event between \[00:00:00\.000000020\] and \[00:00:00\.000000040\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-gmt": True,
            },
        ),
        _param(
            "disc-events-uuid",
            1,
            r'WARNING: Tracer discarded 4 events between \[00000000000000000020\] and \[00000000000000000040\] in trace "the-trace" \(UID: deadbeef-cafe-babe-1234-1234567890ab\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-pkts-clk-count-1",
            2,
            r'WARNING: Tracer discarded 1 packet between \[00000000000000000020\] and \[00000000000000000030\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-pkts-clk-count-many",
            2,
            r'WARNING: Tracer discarded 4 packets between \[00000000000000000020\] and \[00000000000000000030\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-pkts-no-clk",
            2,
            r'WARNING: Tracer discarded 2 packets \(unknown time range\) in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
        ),
        _param(
            "disc-pkts-no-uid",
            2,
            r'WARNING: Tracer discarded 2 packets between \[00000000000000000020\] and \[00000000000000000030\] in trace "the-trace" \(no UID\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "disc-pkts-no-uuid",
            1,
            r'WARNING: Tracer discarded 1 packet \(unknown time range\) in trace "the-trace" \(no UID\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
        ),
        _param(
            "disc-pkts-utc-date-time",
            2,
            r'WARNING: Tracer discarded 1 packet between \[1970-01-01 00:00:00\.000000020\] and \[1970-01-01 00:00:00\.000000030\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-gmt": True,
                "clock-date": True,
            },
        ),
        _param(
            "disc-pkts-utc-time",
            2,
            r'WARNING: Tracer discarded 1 packet between \[00:00:00\.000000020\] and \[00:00:00\.000000030\] in trace "the-trace" \(UID: the-uid\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-gmt": True,
            },
        ),
        _param(
            "disc-pkts-uuid",
            1,
            r'WARNING: Tracer discarded 3 packets between \[00000000000000000020\] and \[00000000000000000030\] in trace "the-trace" \(UID: deadbeef-cafe-babe-1234-1234567890ab\) within stream "[^"]+" \(stream class ID: 0, stream ID: 0\)\.',
            {
                "clock-cycles": True,
            },
        ),
        _param(
            "warn-neg-ts",
            1,
            '.+?Falling back to seconds from origin format for negative timestamp: ts-s=-1, ts-ns=500000000, comp-name="[^"]+"',
            {
                "clock-gmt": True,
            },
        ),
    ],
)
def test_stderr(
    mctf_name: str,
    ctf_version: int,
    expected_re: str,
    params: Dict[str, Any],
):
    trace_dir = _materialize_common_mctf(ctf_version, mctf_name)
    actual_stderr = btu_cli.run_cli(
        [
            "-c",
            "src.ctf.fs",
            btu_cli.CliParams({"inputs": [str(trace_dir)], "trace-name": "the-trace"}),
            "-c",
            "sink.text.pretty",
            "--log-level=W",
            btu_cli.CliParams({"color": "never", **params}),
        ],
        check=True,
    ).stderr.strip()

    assert re.fullmatch(expected_re, actual_stderr), actual_stderr
