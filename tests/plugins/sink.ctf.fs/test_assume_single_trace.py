# SPDX-FileCopyrightText: 2020-2025 EfficiOS Inc.
# SPDX-License-Identifier: MIT

# pyright: strict

import typing
import pathlib

import bt2
import pytest
import bt_tests_utils as btu


class _MyIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        port: bt2.UserComponentOutputPort,
    ):
        ec = typing.cast(bt2.EventClass, port.user_data)
        sc = ec.stream_class
        self._msgs = self._gen_msgs(
            ec, sc.trace_class().create_stream(sc, name="the-stream")
        )

    def _gen_msgs(self, ec: bt2.EventClass, stream: bt2.Stream):
        yield self._create_stream_beginning_message(stream)
        yield self._create_event_message(ec, stream)
        yield self._create_stream_end_message(stream)

    def __next__(self):
        return next(self._msgs)


class _MySrc(bt2.UserSourceComponent, message_iterator_class=_MyIter):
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
    sink_ctf_comp_cls: bt2.SinkComponentClassConst,
    tmp_path_factory: pytest.TempPathFactory,
) -> pathlib.Path:
    trace_dir = tmp_path_factory.mktemp("single-trace") / "the-trace"

    # Run conversion
    btu.convert(
        bt2.ComponentSpec(_MySrc),
        btu.SinkComponentSpec(
            sink_ctf_comp_cls,
            {
                "path": str(trace_dir),
                "assume-single-trace": True,
                "quiet": True,
                "ctf-version": "1",
            },
        ),
    )

    return trace_dir


def test_output_dir_structure(trace_dir: pathlib.Path):
    assert len(list(trace_dir.iterdir())) == 2
    assert (trace_dir / "metadata").is_file()
    assert (trace_dir / "the-stream").is_file()


def test_read_back(trace_dir: pathlib.Path):
    events = btu.tcmi_events(trace_dir)
    assert len(events) == 1
    assert events[0].name == "the-event"
