# SPDX-FileCopyrightText: 2020-2025 EfficiOS Inc.
# SPDX-License-Identifier: GPL-2.0-only

# pyright: strict

import typing
import pathlib

import bt2
import pytest
import bt_tests_utils as btu


class _MsgIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        ec = typing.cast(bt2.EventClass, port.user_data)
        sc = ec.stream_class
        trace = sc.trace_class()

        # Make two streams with the same name, to verify the stream file
        # names are de-duplicated properly. Make one with the name
        # `metadata` to verify the resulting data file is not named
        # `metadata`.
        stream_1 = trace.create_stream(sc, name="the-stream")
        stream_2 = trace.create_stream(sc, name="the-stream")
        stream_3 = trace.create_stream(sc, name="metadata")

        # Create messages
        self._msgs = self._gen_msgs(ec, stream_1, stream_2, stream_3)

    def _gen_msgs(
        self,
        ec: bt2.EventClass,
        stream_1: bt2.Stream,
        stream_2: bt2.Stream,
        stream_3: bt2.Stream,
    ):
        yield self._create_stream_beginning_message(stream_1)
        yield self._create_stream_beginning_message(stream_2)
        yield self._create_stream_beginning_message(stream_3)
        yield self._create_event_message(ec, stream_1)
        yield self._create_event_message(ec, stream_2)
        yield self._create_event_message(ec, stream_3)
        yield self._create_stream_end_message(stream_1)
        yield self._create_stream_end_message(stream_2)
        yield self._create_stream_end_message(stream_3)

    def __next__(self):
        return next(self._msgs)


class _Src(bt2.UserSourceComponent, message_iterator_class=_MsgIter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        self._add_output_port(
            "out",
            user_data=self._create_trace_class()
            .create_stream_class()
            .create_event_class(name="the-event"),
        )


@pytest.fixture(scope="module")
def trace_dir(
    tmp_path_factory: pytest.TempPathFactory,
    sink_ctf_comp_cls: bt2.SinkComponentClassConst,
) -> pathlib.Path:
    output_dir = tmp_path_factory.mktemp("stream-names")

    btu.convert(
        bt2.ComponentSpec(_Src),
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {"path": str(output_dir), "quiet": True, "ctf-version": "1"},
        ),
    )

    return output_dir / "trace"


def test_output_file_count(trace_dir: pathlib.Path):
    assert len(list(trace_dir.iterdir())) == 4


def test_metadata_file_exists(trace_dir: pathlib.Path):
    assert (trace_dir / "metadata").is_file()


def test_metadata_0_file_exists(trace_dir: pathlib.Path):
    assert (trace_dir / "metadata-0").is_file()


def test_the_stream_file_exists(trace_dir: pathlib.Path):
    assert (trace_dir / "the-stream").is_file()


def test_the_stream_0_file_exists(trace_dir: pathlib.Path):
    assert (trace_dir / "the-stream-0").is_file()


def test_read_back(trace_dir: pathlib.Path):
    events = btu.tcmi_events(trace_dir)
    assert len(events) == 3
    assert all(e.name == "the-event" for e in events)
