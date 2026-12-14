# SPDX-FileCopyrightText: 2017 Julien Desfossez <jdesfossez@efficios.com>
# SPDX-FileCopyrightText: 2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import re
import typing

import pytest
import bt_tests_utils as btu
import bt_tests_cli_utils as btu_cli


# Counts the number of non-empty lines in `stdout`.
def _count_output_lines(stdout: str):
    if not stdout.strip():
        return 0

    return len(stdout.strip().split("\n"))


# Environment variables to make the local time zone EST (UTC-05:00).
#
# See <https://www.gnu.org/software/libc/manual/html_node/TZ-Variable.html>
# to learn more.
_EST_ENV = {"TZ": "EST5"}


# Runs the CLI on the `wk-heartbeat-u` trace with the additional
# arguments `cli_args` and returns the number of printed events.
def _trimmed_event_count(
    cli_args: typing.List[str], extra_env: typing.Optional[typing.Dict[str, str]] = None
):
    result = btu_cli.run_cli(
        [btu.CTF_TRACES_DIR / "1/succeed/wk-heartbeat-u"] + cli_args,
        check=True,
        extra_env=extra_env,
    )
    return _count_output_lines(result.stdout)


_BEGIN = "48:17.587029529"
_END = "48:17.588680018"


# `--begin` or `--end` time (see the tests below).
class _TimePair(typing.NamedTuple):
    # GMT hour
    hour: int

    # Minutes, seconds, and fractional part (`_BEGIN` or `_END`)
    rest: str


# Trims with `--begin` and/or `--end`, relative (time only) or absolute
# (date and time), with either the GMT or the EST time zone, or with the
# time zone of `--ts-tz` (which overrides the local time zone, EST).
#
# `--trimmer-ts-format=auto` and `--trimmer-ts-format=date-time` accept
# such times and don't change their time zone.
#
# `begin` and `end` are `_TimePair` objects.
@pytest.mark.parametrize("absolute", [False, True], ids=["relative", "absolute"])
@pytest.mark.parametrize(
    ["tz_args", "tz_env", "hour_offset"],
    [
        pytest.param(["--clock-gmt"], None, 0, id="gmt"),
        pytest.param([], _EST_ENV, -5, id="est"),
        pytest.param(["--ts-tz=local"], _EST_ENV, -5, id="ts-tz-local"),
        pytest.param(["--ts-tz=utc"], _EST_ENV, 0, id="ts-tz-utc"),
        pytest.param(["--ts-tz", "-04:00"], _EST_ENV, -4, id="ts-tz-neg-offset"),
        pytest.param(["--ts-tz=+02:00"], _EST_ENV, 2, id="ts-tz-pos-offset"),
        pytest.param(
            ["--ts-tz=America/Toronto"],
            _EST_ENV,
            -4,
            marks=btu.needs_zoneinfo("America/Toronto"),
            id="ts-tz-id",
        ),
        pytest.param(
            ["--trimmer-ts-format=auto"], _EST_ENV, -5, id="trimmer-ts-format-auto"
        ),
        pytest.param(
            ["--trimmer-ts-format=date-time"],
            _EST_ENV,
            -5,
            id="trimmer-ts-format-date-time",
        ),
        pytest.param(
            ["--trimmer-ts-format=date-time", "--ts-tz=+02:00"],
            _EST_ENV,
            2,
            id="trimmer-ts-format-date-time-ts-tz",
        ),
    ],
)
@pytest.mark.parametrize(
    ["expected_event_count", "begin", "end"],
    [
        pytest.param(18, _TimePair(17, _BEGIN), None, id="begin"),
        pytest.param(9, None, _TimePair(17, _END), id="end"),
        pytest.param(7, _TimePair(17, _BEGIN), _TimePair(17, _END), id="begin-and-end"),
        pytest.param(0, _TimePair(18, _BEGIN), None, id="begin-out-of-range"),
        pytest.param(0, None, _TimePair(16, _END), id="end-out-of-range"),
    ],
)
def test_trimmer_range(
    absolute: bool,
    tz_args: typing.List[str],
    tz_env: typing.Optional[typing.Dict[str, str]],
    hour_offset: int,
    expected_event_count: int,
    begin: typing.Optional[_TimePair],
    end: typing.Optional[_TimePair],
):
    def fmt_time(time: _TimePair):
        text = f"{time.hour + hour_offset:02}:{time.rest}"
        return "2012-10-29 " + text if absolute else text

    cli_args = list(tz_args)

    if begin is not None:
        cli_args += ["--begin", fmt_time(begin)]

    if end is not None:
        cli_args += ["--end", fmt_time(end)]

    assert _trimmed_event_count(cli_args, tz_env) == expected_event_count


# Trims with RFC 3339 `--begin` and/or `--end` times, of which the UTC
# offset makes the time zone (`--clock-gmt`, EST, `--ts-tz`) irrelevant,
# possibly requiring this format with `--trimmer-ts-format`.
#
# `begin` and `end` are `_TimePair` objects.
@pytest.mark.parametrize(
    ["tz_args", "tz_env"],
    [
        pytest.param(["--clock-gmt"], None, id="gmt"),
        pytest.param([], _EST_ENV, id="est"),
        pytest.param(["--ts-tz=+02:00"], _EST_ENV, id="ts-tz"),
        pytest.param(
            ["--trimmer-ts-format=rfc-3339"], _EST_ENV, id="trimmer-ts-format"
        ),
        pytest.param(
            ["--trimmer-ts-format=rfc-3339", "--ts-tz=+02:00"],
            _EST_ENV,
            id="trimmer-ts-format-ts-tz",
        ),
    ],
)
@pytest.mark.parametrize(
    ["offset", "hour_offset"],
    [
        pytest.param("Z", 0, id="z"),
        pytest.param("z", 0, id="lowercase-z"),
        pytest.param("+00:00", 0, id="pos-zero"),
        pytest.param("-00:00", 0, id="neg-zero"),
        pytest.param("-04:00", -4, id="neg"),
        pytest.param("+09:00", 9, id="pos-next-day"),
    ],
)
@pytest.mark.parametrize(
    ["expected_event_count", "begin", "end"],
    [
        pytest.param(18, _TimePair(17, _BEGIN), None, id="begin"),
        pytest.param(9, None, _TimePair(17, _END), id="end"),
        pytest.param(7, _TimePair(17, _BEGIN), _TimePair(17, _END), id="begin-and-end"),
        pytest.param(0, _TimePair(18, _BEGIN), None, id="begin-out-of-range"),
        pytest.param(0, None, _TimePair(16, _END), id="end-out-of-range"),
    ],
)
def test_trimmer_rfc_3339(
    tz_args: typing.List[str],
    tz_env: typing.Optional[typing.Dict[str, str]],
    offset: str,
    hour_offset: int,
    expected_event_count: int,
    begin: typing.Optional[_TimePair],
    end: typing.Optional[_TimePair],
):
    def fmt_time(time: _TimePair):
        hour = time.hour + hour_offset
        day = 29 + hour // 24
        return f"2012-10-{day:02}T{hour % 24:02}:{time.rest}{offset}"

    cli_args = list(tz_args)

    if begin is not None:
        cli_args += ["--begin", fmt_time(begin)]

    if end is not None:
        cli_args += ["--end", fmt_time(end)]

    assert _trimmed_event_count(cli_args, tz_env) == expected_event_count


# Trims with RFC 3339 times with `--timerange`.
@pytest.mark.parametrize("brackets", [False, True], ids=["no-brackets", "brackets"])
def test_trimmer_rfc_3339_timerange(brackets: bool):
    arg = f"2012-10-29T13:{_BEGIN}-04:00,2012-10-29T17:{_END}Z"

    if brackets:
        arg = f"[{arg}]"

    assert _trimmed_event_count(["--timerange", arg], _EST_ENV) == 7


# Returns the line timestamps of `stdout` (between `[` and `]` at the
# beginning of each line).
def _line_timestamps(stdout: str):
    return re.findall(r"^\[([^]]+)\]", stdout, re.MULTILINE)


# Trims with `--begin` and `--end` times which an implicit
# `sink.text.pretty` component prints with the timestamp format options
# `fmt_args` and with the time zone options `tz_args` (`--ts-tz` or
# `--clock-gmt`), which also apply to the implicit
# `filter.utils.trimmer` component.
#
# `--pretty-ts-format` and `--clock-gmt` are mutually exclusive.
@pytest.mark.parametrize(
    ["fmt_args", "tz_args"],
    [
        pytest.param(fmt_args, tz_args, id=f"{fmt_id}-{tz_id}")
        for fmt_id, fmt_args in [
            ("time", []),
            ("date-time", ["--pretty-ts-format=date-time"]),
            ("rfc-3339", ["--pretty-ts-format=rfc-3339"]),
        ]
        for tz_id, tz_args in [
            ("ts-tz-local", ["--ts-tz=local"]),
            ("ts-tz-utc", ["--ts-tz=utc"]),
            ("ts-tz-neg-offset", ["--ts-tz=-04:00"]),
            ("ts-tz-pos-offset", ["--ts-tz=+09:00"]),
            ("clock-gmt", ["--clock-gmt"]),
        ]
        if not (fmt_args and tz_args == ["--clock-gmt"])
    ],
)
def test_trimmer_from_pretty(fmt_args: typing.List[str], tz_args: typing.List[str]):
    _check_trimmer_from_pretty(fmt_args + tz_args)


# Like test_trimmer_from_pretty(), but also requiring the format
# `trimmer_ts_format` of the `--begin` and `--end` times with
# `--trimmer-ts-format`.
@pytest.mark.parametrize(
    ["args", "trimmer_ts_format"],
    [
        pytest.param([], "date-time", id="time"),
        pytest.param(
            ["--pretty-ts-format=date-time", "--ts-tz=+09:00"],
            "date-time",
            id="date-time-ts-tz",
        ),
        pytest.param(["--pretty-ts-format=rfc-3339"], "rfc-3339", id="rfc-3339"),
        pytest.param(
            ["--pretty-ts-format=rfc-3339", "--ts-tz=+09:00"],
            "rfc-3339",
            id="rfc-3339-ts-tz",
        ),
        pytest.param(
            ["--pretty-ts-format=seconds-from-origin"],
            "seconds-from-origin",
            id="seconds-from-origin",
        ),
    ],
)
def test_trimmer_from_pretty_trimmer_ts_format(
    args: typing.List[str], trimmer_ts_format: str
):
    _check_trimmer_from_pretty(
        args,
        ["--trimmer-ts-format=" + trimmer_ts_format],
    )


# Checks that trimming with `--begin` and `--end` times which an
# implicit `sink.text.pretty` component prints, both with the additional
# arguments `args`, keeps the expected lines.
#
# `trim_args` are additional arguments for the trimming run only.
def _check_trimmer_from_pretty(
    args: typing.List[str], trim_args: typing.Sequence[str] = ()
):
    trace_args = [
        btu.CTF_TRACES_DIR / "1/succeed/wk-heartbeat-u",
        *args,
    ]
    all_ts = _line_timestamps(
        btu_cli.run_cli(trace_args, check=True, extra_env=_EST_ENV).stdout
    )
    begin = all_ts[5]
    end = all_ts[12]
    trimmed_ts = _line_timestamps(
        btu_cli.run_cli(
            trace_args + list(trim_args) + ["--begin", begin, "--end", end],
            check=True,
            extra_env=_EST_ENV,
        ).stdout
    )

    # Same time zone and width: comparing strings compares times
    assert trimmed_ts == [ts for ts in all_ts if begin <= ts <= end]
    assert trimmed_ts[0] == begin
    assert trimmed_ts[-1] == end


# Makes sure that, with a `--pretty-ts-format` type to which the time
# zone doesn't apply, `--ts-tz` still applies to the implicit
# `filter.utils.trimmer` component.
#
# 13:48:17.588 at UTC-04:00 is 12:48:17.588 EST (see
# test_trimmer_formats()).
@pytest.mark.parametrize("fmt", ["cycles", "seconds-from-origin", "metar"])
def test_trimmer_ts_tz_with_pretty_ts_format_without_tz(fmt: str):
    assert (
        _trimmed_event_count(
            [
                f"--pretty-ts-format={fmt}",
                "--ts-tz=-04:00",
                "--begin=2012-10-29 13:48:17.588",
            ],
            _EST_ENV,
        )
        == 13
    )


# Makes sure `--ts-tz` reaches the implicit `filter.utils.trimmer`
# component, even without an implicit `sink.text.pretty` component.
def test_trimmer_ts_tz_invalid():
    result = btu_cli.run_cli(
        [
            btu.CTF_TRACES_DIR / "1/succeed/wk-heartbeat-u",
            "--output-format=dummy",
            "--ts-tz=+25:00",
            "--begin=17:48",
        ],
        check=False,
        extra_env={"BABELTRACE_FLT_UTILS_TRIMMER_LOG_LEVEL": "E"},
    )
    assert result.returncode != 0
    assert "Invalid `tz` entry of `ts-format` parameter" in result.stderr


# Makes sure the implicit `filter.utils.trimmer` component refuses a
# `--begin` time which doesn't have the format of `--trimmer-ts-format`.
@pytest.mark.parametrize(
    ["ts_format", "begin"],
    [
        pytest.param("date-time", "2012-10-29T17:48:17Z", id="date-time-rfc-3339"),
        pytest.param("date-time", "1351532897", id="date-time-sec"),
        pytest.param("seconds-from-origin", "17:48:17", id="sec-time"),
        pytest.param("seconds-from-origin", "2012-10-29 17:48:17", id="sec-date-time"),
        pytest.param("rfc-3339", "2012-10-29 17:48:17", id="rfc-3339-date-time"),
        pytest.param("rfc-3339", "1351532897", id="rfc-3339-sec"),
    ],
)
def test_trimmer_ts_format_mismatch(ts_format: str, begin: str):
    result = btu_cli.run_cli(
        [
            btu.CTF_TRACES_DIR / "1/succeed/wk-heartbeat-u",
            "--output-format=dummy",
            "--trimmer-ts-format=" + ts_format,
            "--begin=" + begin,
        ],
        check=False,
        extra_env={"BABELTRACE_FLT_UTILS_TRIMMER_LOG_LEVEL": "E"},
    )
    assert result.returncode != 0
    assert (
        f"Invalid `{ts_format}` format (`type` entry of `ts-format` parameter)"
        in result.stderr
    )


# Various format tests (using EST timezone). We sometimes apply a clock
# offset to make the events of the trace span two different seconds or
# minutes.
@pytest.mark.parametrize(
    ["expected_event_count", "cli_args"],
    [
        pytest.param(
            13,
            ["--begin=2012-10-29 12:48:17.588"],
            id="date-time-format-partial-nanosecond-precision",
        ),
        pytest.param(
            11,
            ["--clock-offset-ns=411282268", "--begin=2012-10-29 12:48:18"],
            id="date-time-format-second-precision",
        ),
        pytest.param(
            11,
            [
                "--clock-offset=42",
                "--clock-offset-ns=411282268",
                "--begin=2012-10-29 12:49",
            ],
            id="date-time-format-minute-precision",
        ),
        pytest.param(
            11,
            ["--begin=1351532897.588717732"],
            id="seconds-from-origin-format-nanosecond-precision",
        ),
        pytest.param(
            11,
            ["--begin=1351532897.58871773"],
            id="seconds-from-origin-format-partial-nanosecond-precision",
        ),
        pytest.param(
            11,
            ["--clock-offset-ns=411282268", "--begin=1351532898"],
            id="seconds-from-origin-format-second-precision",
        ),
    ],
)
def test_trimmer_formats(expected_event_count: int, cli_args: typing.List[str]):
    assert _trimmed_event_count(cli_args, _EST_ENV) == expected_event_count


@pytest.mark.parametrize(
    "cli_args",
    [
        pytest.param(
            ["--begin=2012-10-29 12:48:17.1231231231"],
            id="date-time-format-too-many-nanosecond-digits",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:48:17."],
            id="date-time-format-missing-nanoseconds",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:48:123"],
            id="date-time-format-seconds-with-too-many-digits",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:48:1"],
            id="date-time-format-seconds-with-missing-digit",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:489:17"],
            id="date-time-format-minutes-with-too-many-digits",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:4:17"],
            id="date-time-format-minutes-with-missing-digit",
        ),
        pytest.param(
            ["--begin=2012-10-29 123:48:17"],
            id="date-time-format-hours-with-too-many-digits",
        ),
        pytest.param(
            ["--begin=2012-10-29 2:48:17"],
            id="date-time-format-hours-with-missing-digit",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:48:"],
            id="date-time-format-missing-seconds",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:"],
            id="date-time-format-missing-minutes-1",
        ),
        pytest.param(
            ["--begin=2012-10-29 12"],
            id="date-time-format-missing-minutes-2",
        ),
        pytest.param(
            ["--begin=2012-10-29 "],
            id="date-time-format-missing-time",
        ),
        pytest.param(
            ["--begin=2012-10-291"],
            id="date-time-format-day-with-too-many-digits",
        ),
        pytest.param(
            ["--begin=2012-10-2"],
            id="date-time-format-day-with-missing-digit",
        ),
        pytest.param(
            ["--begin=2012-101-29"],
            id="date-time-format-month-with-too-many-digits",
        ),
        pytest.param(
            ["--begin=2012-1-29"],
            id="date-time-format-month-with-missing-digit",
        ),
        pytest.param(
            ["--begin=20121-10-29"],
            id="date-time-format-year-with-too-many-digits",
        ),
        pytest.param(
            ["--begin=12-10-29"],
            id="date-time-format-year-with-missing-digits",
        ),
        pytest.param(
            ["--begin=2012-10-"],
            id="date-time-format-missing-day-1",
        ),
        pytest.param(
            ["--begin=2012-10"],
            id="date-time-format-missing-day-2",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17.1231231231Z"],
            id="rfc-3339-format-too-many-nanosecond-digits",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17.Z"],
            id="rfc-3339-format-missing-nanoseconds",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48Z"],
            id="rfc-3339-format-missing-seconds",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17"],
            id="rfc-3339-format-missing-offset",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17+0400"],
            id="rfc-3339-format-offset-missing-colon",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17+04"],
            id="rfc-3339-format-offset-missing-minutes",
        ),
        pytest.param(
            ["--begin=1351532898.1231231231"],
            id="seconds-from-origin-format-too-many-nanosecond-digits",
        ),
        pytest.param(
            ["--begin=1351532898."],
            id="seconds-from-origin-format-missing-nanoseconds",
        ),
    ],
)
def test_trimmer_failure(cli_args: typing.List[str]):
    result = btu_cli.run_cli(
        [btu.CTF_TRACES_DIR / "1/succeed/wk-heartbeat-u"] + cli_args,
        check=False,
        extra_env={**_EST_ENV, "BABELTRACE_FLT_UTILS_TRIMMER_LOG_LEVEL": "E"},
    )
    assert result.returncode != 0
    assert _count_output_lines(result.stdout) == 0
    assert result.stderr, "Nothing on standard error"
    assert "Invalid date/time format" in result.stderr


@pytest.mark.parametrize(
    "cli_args,expected_msg",
    [
        pytest.param(["--begin=2012-00-29"], "Invalid date", id="month-zero"),
        pytest.param(["--begin=2012-13-29"], "Invalid date", id="month-too-large"),
        pytest.param(["--begin=2012-10-00"], "Invalid date", id="day-zero"),
        pytest.param(["--begin=2012-10-32"], "Invalid date", id="day-too-large"),
        pytest.param(["--begin=2012-04-31"], "Invalid date", id="april-31"),
        pytest.param(
            ["--begin=2013-02-29 12:48:17"],
            "Invalid date",
            id="february-29-common-year",
        ),
        pytest.param(
            ["--begin=2012-10-29 24:48:17"],
            "Invalid time of day",
            id="date-time-hour-too-large",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:60:17"],
            "Invalid time of day",
            id="date-time-minute-too-large",
        ),
        pytest.param(
            ["--begin=2012-10-29 12:48:61"],
            "Invalid time of day",
            id="date-time-second-too-large",
        ),
        pytest.param(
            ["--begin=2013-02-29T12:48:17Z"],
            "Invalid date",
            id="rfc-3339-february-29-common-year",
        ),
        pytest.param(
            ["--begin=2012-10-29T24:48:17Z"],
            "Invalid time of day",
            id="rfc-3339-hour-too-large",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17+24:00"],
            "Invalid UTC offset",
            id="rfc-3339-offset-hour-too-large",
        ),
        pytest.param(
            ["--begin=2012-10-29T12:48:17-04:60"],
            "Invalid UTC offset",
            id="rfc-3339-offset-minute-too-large",
        ),
        pytest.param(
            ["--begin=9999-12-31T23:59:59Z"],
            "Date/time is out of range",
            id="rfc-3339-out-of-range",
        ),
        pytest.param(
            ["--begin=24:48:17"], "Invalid time of day", id="time-of-day-hour-too-large"
        ),
        pytest.param(
            ["--begin=12:60"], "Invalid time of day", id="time-of-day-minute-too-large"
        ),
    ],
)
def test_trimmer_out_of_range(cli_args: typing.List[str], expected_msg: str):
    result = btu_cli.run_cli(
        [btu.CTF_TRACES_DIR / "1/succeed/wk-heartbeat-u"] + cli_args,
        check=False,
        extra_env={**_EST_ENV, "BABELTRACE_FLT_UTILS_TRIMMER_LOG_LEVEL": "E"},
    )
    assert result.returncode != 0
    assert _count_output_lines(result.stdout) == 0
    assert expected_msg in result.stderr
