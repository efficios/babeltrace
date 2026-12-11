# SPDX-FileCopyrightText: 2019-2026 Philippe Proulx <pproulx@efficios.com>
# SPDX-License-Identifier: MIT

# pyright: strict, reportPrivateUsage=false

import abc
import enum
import time
import socket
import struct
import logging
import pathlib
import datetime
import functools
import itertools
import contextlib
import collections
from typing import (
    Set,
    Dict,
    List,
    Type,
    Deque,
    Union,
    TypeVar,
    Callable,
    ClassVar,
    Iterable,
    Optional,
    Sequence,
    Generator,
    NamedTuple,
)

_logger = logging.getLogger(__name__)


# The constructor of a class which a test may not instantiate requires
# `_KEY`, which only this module may use.
class _Key:
    pass


_KEY = _Key()


def _check_key(obj: object, key: _Key) -> None:
    if key is not _KEY:
        raise TypeError(f"Cannot instantiate `{type(obj).__name__}` directly")


# Immutable object of which the representation shows the fields, with
# only the size of a `bytes` one which is longer than 255 bytes.
class _Record:
    @staticmethod
    def _field_repr(val: object) -> str:
        if isinstance(val, bytes) and len(val) > 255:
            return f"<{len(val)} bytes>"

        return repr(val)

    def __repr__(self) -> str:
        fields = ", ".join(
            f"{name[1:]}={_Record._field_repr(val)}" for name, val in vars(self).items()
        )

        return f"{type(self).__name__}({fields})"


class Cmd(_Record):
    # Value of `enum lttng_viewer_command` (each concrete class sets it)
    TYPE_ID: ClassVar[int]

    # Payload structure (each concrete class sets it)
    _PAYLOAD_STRUCT: ClassVar[struct.Struct]

    def __init__(self, key: _Key):
        _check_key(self, key)

    # Creates a command from its payload `data`.
    @classmethod
    def from_data(cls, key: _Key, data: bytes) -> "Cmd":
        return cls(key, *cls._PAYLOAD_STRUCT.unpack(data))


class ConnectCmd(Cmd):
    TYPE_ID = 1
    _PAYLOAD_STRUCT = struct.Struct("!QIII")

    class ConnType(enum.IntEnum):
        CMD = 1
        MSG = 2

    def __init__(
        self,
        key: _Key,
        viewer_session_id: int,
        major: int,
        minor: int,
        conn_type: int,
    ):
        _check_key(self, key)
        self._viewer_session_id = viewer_session_id
        self._major = major
        self._minor = minor
        self._conn_type = conn_type

    @property
    def viewer_session_id(self) -> int:
        return self._viewer_session_id

    @property
    def major(self) -> int:
        return self._major

    @property
    def minor(self) -> int:
        return self._minor

    @property
    def conn_type(self) -> int:
        return self._conn_type


class ListSessionsCmd(Cmd):
    TYPE_ID = 2
    _PAYLOAD_STRUCT = struct.Struct("!")


class AttachSessionCmd(Cmd):
    TYPE_ID = 3
    _PAYLOAD_STRUCT = struct.Struct("!QQI")

    class Status(enum.IntEnum):
        OK = 1
        ALREADY = 2
        UNKNOWN = 3
        NOT_LIVE = 4
        SEEK_ERROR = 5
        NO_SESSION = 6

    class SeekType(enum.IntEnum):
        BEGIN = 1
        LAST = 2

    def __init__(self, key: _Key, session_id: int, offset: int, seek_type: int):
        _check_key(self, key)
        self._session_id = session_id
        self._offset = offset
        self._seek_type = seek_type

    @property
    def session_id(self) -> int:
        return self._session_id

    @property
    def offset(self) -> int:
        return self._offset

    @property
    def seek_type(self) -> int:
        return self._seek_type


class GetNextIndexCmd(Cmd):
    TYPE_ID = 4
    _PAYLOAD_STRUCT = struct.Struct("!Q")

    class Status(enum.IntEnum):
        OK = 1
        RETRY = 2
        HUP = 3
        ERROR = 4
        INACTIVE = 5
        EOF = 6

    def __init__(self, key: _Key, stream_id: int):
        _check_key(self, key)
        self._stream_id = stream_id

    @property
    def stream_id(self) -> int:
        return self._stream_id


class GetPktCmd(Cmd):
    TYPE_ID = 5
    _PAYLOAD_STRUCT = struct.Struct("!QQI")

    class Status(enum.IntEnum):
        OK = 1
        RETRY = 2
        ERROR = 3
        EOF = 4

    def __init__(self, key: _Key, stream_id: int, offset: int, size: int):
        _check_key(self, key)
        self._stream_id = stream_id
        self._offset = offset
        self._size = size

    @property
    def stream_id(self) -> int:
        return self._stream_id

    @property
    def offset(self) -> int:
        return self._offset

    @property
    def size(self) -> int:
        return self._size


class GetMetadataCmd(Cmd):
    TYPE_ID = 6
    _PAYLOAD_STRUCT = struct.Struct("!Q")

    class Status(enum.IntEnum):
        OK = 1
        NO_NEW = 2
        ERROR = 3

    def __init__(self, key: _Key, stream_id: int):
        _check_key(self, key)
        self._stream_id = stream_id

    @property
    def stream_id(self) -> int:
        return self._stream_id


class GetNewStreamsCmd(Cmd):
    TYPE_ID = 7
    _PAYLOAD_STRUCT = struct.Struct("!Q")

    class Status(enum.IntEnum):
        OK = 1
        NO_NEW = 2
        ERROR = 3
        HUP = 4

    def __init__(self, key: _Key, session_id: int):
        _check_key(self, key)
        self._session_id = session_id

    @property
    def session_id(self) -> int:
        return self._session_id


class CreateSessionCmd(Cmd):
    TYPE_ID = 8
    _PAYLOAD_STRUCT = struct.Struct("!")

    class Status(enum.IntEnum):
        OK = 1
        ERROR = 2


class DetachSessionCmd(Cmd):
    TYPE_ID = 9
    _PAYLOAD_STRUCT = struct.Struct("!Q")

    class Status(enum.IntEnum):
        OK = 1
        UNKNOWN = 2
        ERROR = 3

    def __init__(self, key: _Key, session_id: int):
        _check_key(self, key)
        self._session_id = session_id

    @property
    def session_id(self) -> int:
        return self._session_id


_DEFAULT_LIVE_TIMER_PERIOD = datetime.timedelta(microseconds=1)


def _to_bytes(val: Union[str, bytes]) -> bytes:
    return val.encode() if isinstance(val, str) else val


class TraceFmt(enum.IntEnum):
    CTF_1_8 = 0
    CTF_2 = 1


class SessionInfo(_Record):
    def __init__(
        self,
        hostname: Union[str, bytes],
        name: Union[str, bytes],
        id: int = 0,
        live_timer_period: datetime.timedelta = _DEFAULT_LIVE_TIMER_PERIOD,
        client_count: int = 0,
        stream_count: int = 0,
        trace_fmt: int = TraceFmt.CTF_1_8,
    ):
        self._hostname = _to_bytes(hostname)
        self._name = _to_bytes(name)
        self._id = id
        self._live_timer_period = live_timer_period
        self._client_count = client_count
        self._stream_count = stream_count
        self._trace_fmt = trace_fmt

    @property
    def hostname(self) -> bytes:
        return self._hostname

    @property
    def name(self) -> bytes:
        return self._name

    @property
    def id(self) -> int:
        return self._id

    @property
    def live_timer_period(self) -> datetime.timedelta:
        return self._live_timer_period

    @property
    def client_count(self) -> int:
        return self._client_count

    @property
    def stream_count(self) -> int:
        return self._stream_count

    @property
    def trace_fmt(self) -> int:
        return self._trace_fmt

    def encode(self, minor_version: int) -> bytes:
        common = struct.pack(
            "!QIII",
            self._id,
            self._live_timer_period // datetime.timedelta(microseconds=1),
            self._client_count,
            self._stream_count,
        )

        if minor_version < 15:
            return common + struct.pack("64s255s", self._hostname, self._name)

        return (
            common
            + struct.pack("!III", len(self._hostname), len(self._name), self._trace_fmt)
            + self._hostname
            + self._name
        )


class StreamInfo(_Record):
    def __init__(
        self,
        id: int,
        trace_id: int,
        is_metadata: int,
        path: Union[bytes, pathlib.Path],
        chan_name: Union[str, bytes],
    ):
        self._id = id
        self._trace_id = trace_id
        self._is_metadata = is_metadata
        self._path = path if isinstance(path, bytes) else str(path).encode()
        self._chan_name = _to_bytes(chan_name)

    @property
    def id(self) -> int:
        return self._id

    @property
    def trace_id(self) -> int:
        return self._trace_id

    @property
    def is_metadata(self) -> int:
        return self._is_metadata

    @property
    def path(self) -> bytes:
        return self._path

    @property
    def chan_name(self) -> bytes:
        return self._chan_name

    def encode(self) -> bytes:
        return struct.pack(
            "!QQI4096s255s",
            self._id,
            self._trace_id,
            self._is_metadata,
            self._path,
            self._chan_name,
        )


class Reply(_Record, abc.ABC):
    # Encodes this reply for a connection using the protocol minor
    # version `minor_version`.
    @abc.abstractmethod
    def encode(self, minor_version: int) -> bytes: ...


class ConnectReply(Reply):
    def __init__(
        self,
        viewer_session_id: int,
        major: int,
        minor: int,
        conn_type: int = ConnectCmd.ConnType.MSG,
    ):
        self._viewer_session_id = viewer_session_id
        self._major = major
        self._minor = minor
        self._conn_type = conn_type

    @property
    def viewer_session_id(self) -> int:
        return self._viewer_session_id

    @property
    def major(self) -> int:
        return self._major

    @property
    def minor(self) -> int:
        return self._minor

    @property
    def conn_type(self) -> int:
        return self._conn_type

    def encode(self, minor_version: int) -> bytes:
        return struct.pack(
            "!QIII", self._viewer_session_id, self._major, self._minor, self._conn_type
        )


class ListSessionsReply(Reply):
    def __init__(self, session_infos: Sequence[SessionInfo]):
        self._session_infos = tuple(session_infos)

    @property
    def session_infos(self) -> Sequence[SessionInfo]:
        return self._session_infos

    def encode(self, minor_version: int) -> bytes:
        return struct.pack("!I", len(self._session_infos)) + b"".join(
            info.encode(minor_version) for info in self._session_infos
        )


class _StreamInfosReply(Reply):
    def __init__(self, status: int, stream_infos: Sequence[StreamInfo] = ()):
        self._status = status
        self._stream_infos = tuple(stream_infos)

    @property
    def status(self) -> int:
        return self._status

    @property
    def stream_infos(self) -> Sequence[StreamInfo]:
        return self._stream_infos

    def encode(self, minor_version: int) -> bytes:
        return struct.pack("!II", self._status, len(self._stream_infos)) + b"".join(
            info.encode() for info in self._stream_infos
        )


class AttachSessionReply(_StreamInfosReply):
    pass


class GetNewStreamsReply(_StreamInfosReply):
    pass


class Flag(enum.IntEnum):
    NEW_METADATA = 1
    NEW_STREAM = 2


def _flags_to_int(flags: Union[int, Iterable[Flag]]) -> int:
    if isinstance(flags, int):
        return flags

    return functools.reduce(lambda val, flag: val | flag, flags, 0)


class GetNextIndexReply(Reply):
    def __init__(
        self,
        status: int,
        offset_in_data_stream_bytes: int = 0,
        pkt_total_size_bits: int = 0,
        pkt_content_size_bits: int = 0,
        begin_ts: int = 0,
        end_ts: int = 0,
        disc_event_record_count: int = 0,
        stream_class_id: int = 0,
        flags: Union[int, Iterable[Flag]] = 0,
    ):
        self._status = status
        self._offset_in_data_stream_bytes = offset_in_data_stream_bytes
        self._pkt_total_size_bits = pkt_total_size_bits
        self._pkt_content_size_bits = pkt_content_size_bits
        self._begin_ts = begin_ts
        self._end_ts = end_ts
        self._disc_event_record_count = disc_event_record_count
        self._stream_class_id = stream_class_id
        self._flags = _flags_to_int(flags)

    @property
    def status(self) -> int:
        return self._status

    @property
    def offset_in_data_stream_bytes(self) -> int:
        return self._offset_in_data_stream_bytes

    @property
    def pkt_total_size_bits(self) -> int:
        return self._pkt_total_size_bits

    @property
    def pkt_content_size_bits(self) -> int:
        return self._pkt_content_size_bits

    @property
    def begin_ts(self) -> int:
        return self._begin_ts

    @property
    def end_ts(self) -> int:
        return self._end_ts

    @property
    def disc_event_record_count(self) -> int:
        return self._disc_event_record_count

    @property
    def stream_class_id(self) -> int:
        return self._stream_class_id

    @property
    def flags(self) -> int:
        return self._flags

    def encode(self, minor_version: int) -> bytes:
        return struct.pack(
            "!QQQQQQQII",
            self._offset_in_data_stream_bytes,
            self._pkt_total_size_bits,
            self._pkt_content_size_bits,
            self._begin_ts,
            self._end_ts,
            self._disc_event_record_count,
            self._stream_class_id,
            self._status,
            self._flags,
        )


class GetPktReply(Reply):
    def __init__(
        self, status: int, data: bytes = b"", flags: Union[int, Iterable[Flag]] = 0
    ):
        self._status = status
        self._data = data
        self._flags = _flags_to_int(flags)

    @property
    def status(self) -> int:
        return self._status

    @property
    def data(self) -> bytes:
        return self._data

    @property
    def flags(self) -> int:
        return self._flags

    def encode(self, minor_version: int) -> bytes:
        return (
            struct.pack("!III", self._status, len(self._data), self._flags) + self._data
        )


class GetMetadataReply(Reply):
    def __init__(self, status: int, data: bytes = b""):
        self._status = status
        self._data = data

    @property
    def status(self) -> int:
        return self._status

    @property
    def data(self) -> bytes:
        return self._data

    def encode(self, minor_version: int) -> bytes:
        return struct.pack("!QI", len(self._data), self._status) + self._data


class _StatusReply(Reply):
    def __init__(self, status: int):
        self._status = status

    @property
    def status(self) -> int:
        return self._status

    def encode(self, minor_version: int) -> bytes:
        return struct.pack("!I", self._status)


class CreateSessionReply(_StatusReply):
    pass


class DetachSessionReply(_StatusReply):
    pass


# A packet or a beacon, which is what a "get next index" command gets
# from a data stream.
#
# The fields after `status` are the first ones
# of `struct lttng_viewer_index`.
class _IndexReplyItem(NamedTuple):
    status: int
    offset_in_data_stream_bytes: int = 0
    pkt_total_size_bits: int = 0
    pkt_content_size_bits: int = 0
    begin_ts: int = 0
    end_ts: int = 0
    disc_event_record_count: int = 0
    stream_class_id: int = 0


class MetadataStream:
    def __init__(self, key: _Key, info: StreamInfo, init_chunk: bytes):
        _check_key(self, key)
        self._info = info

        # Each item is a chunk (the data of one "get metadata" reply)
        self._queue: Deque[bytes] = collections.deque([init_chunk])

    @property
    def info(self) -> StreamInfo:
        return self._info

    # Another chunk must follow an empty one; otherwise, the client gets
    # length 0, asks again, gets "no new metadata", and goes on without
    # the metadata it needs.
    def push(self, chunk: bytes) -> None:
        self._queue.append(chunk)

        _logger.info(
            f"Pushed metadata chunk: stream-id={self._info.id}, size={len(chunk)}"
        )


class DataStream:
    def __init__(self, key: _Key, trace: "Trace", path: pathlib.Path, id: int):
        _check_key(self, key)
        index = DataStream._read_index(path.parent / "index" / f"{path.name}.idx")
        assert index, f"The index of `{path}` is empty"
        self._trace = trace

        self._info = StreamInfo(
            id,
            trace.metadata_stream.info.trace_id,
            0,
            path,
            path.name.rpartition("_")[0],
        )

        # Each item is what one "get next index" command gets
        self._queue: Deque[_IndexReplyItem] = collections.deque()

        self._is_ended = False
        self._path = path
        self._stream_class_id = index[0].stream_class_id
        self._held_pkts = iter(index)

    # Returns the packets of the LTTng index file `path`.
    @staticmethod
    def _read_index(path: pathlib.Path) -> List[_IndexReplyItem]:
        data = path.read_bytes()
        magic, _, _, entry_size = struct.unpack_from(">IIII", data)
        assert magic == 0xC1F1DCC1

        pkts = [
            _IndexReplyItem(
                GetNextIndexCmd.Status.OK,
                *struct.unpack_from(">QQQQQQQ", data, offset),
            )
            for offset in range(16, len(data), entry_size)
        ]

        _logger.info(f"Read index: path=`{path}`, pkt-count={len(pkts)}")
        return pkts

    @property
    def info(self) -> StreamInfo:
        return self._info

    # Makes the next `count` packets available, or all the remaining
    # ones if `count` is `None`.
    def add_pkts(self, count: Optional[int] = None) -> None:
        pkts = list(itertools.islice(self._held_pkts, count))
        self._queue.extend(pkts)

        _logger.info(
            f"Made packets available: stream-id={self._info.id}, count={len(pkts)}"
        )

    # Adds an inactivity beacon.
    def add_beacon(self, ts: int) -> None:
        self._queue.append(
            _IndexReplyItem(
                GetNextIndexCmd.Status.INACTIVE,
                end_ts=ts,
                stream_class_id=self._stream_class_id,
            )
        )

        _logger.info(f"Added beacon: stream-id={self._info.id}, ts={ts}")

    # Makes the stream hang up once the client has read everything.
    def end(self) -> None:
        self._is_ended = True
        _logger.info(f"Ended data stream: stream-id={self._info.id}")

    # Returns the bytes which a "get packet" command gets.
    def read(self, offset: int, size: int) -> bytes:
        with self._path.open("rb") as f:
            f.seek(offset)
            return f.read(size)


class Trace:
    def __init__(
        self,
        key: _Key,
        session: "Session",
        trace_dir: pathlib.Path,
        hold: bool,
        init_metadata_chunk: Optional[bytes],
    ):
        _check_key(self, key)
        relayd = session._relayd
        metadata_path = trace_dir / "metadata"

        init_chunk = (
            metadata_path.read_bytes()
            if init_metadata_chunk is None
            else init_metadata_chunk
        )

        metadata_stream_id = next(relayd._stream_ids)
        self._session = session

        self._fmt = (
            TraceFmt.CTF_2 if init_chunk.startswith(b"\x1e") else TraceFmt.CTF_1_8
        )

        self._metadata_stream = MetadataStream(
            _KEY,
            StreamInfo(
                metadata_stream_id,
                metadata_stream_id * 1000,
                1,
                metadata_path,
                "metadata",
            ),
            init_chunk,
        )

        relayd._metadata_streams[metadata_stream_id] = self._metadata_stream

        # Data stream file name to data stream
        self._data_streams: Dict[str, DataStream] = {}

        # Whether or not the client knows the streams
        self._is_announced = False

        _logger.info(
            f"Adding trace: session-id={session._id}, dir=`{trace_dir}`, "
            f"hold={hold}, fmt={self._fmt.name}, "
            f"metadata-stream-id={metadata_stream_id}, "
            f"init-metadata-chunk-size={len(init_chunk)}"
        )

        for path in sorted(trace_dir.iterdir()):
            if (
                not path.is_file()
                or path.name == "metadata"
                or path.name.startswith(".")
            ):
                continue

            stream = DataStream(_KEY, self, path, next(relayd._stream_ids))

            _logger.info(
                f"Adding data stream: stream-id={stream.info.id}, name=`{path.name}`"
            )

            if not hold:
                stream.add_pkts()
                stream.end()

            self._data_streams[path.name] = stream
            relayd._data_streams[stream.info.id] = stream

    @property
    def metadata_stream(self) -> MetadataStream:
        return self._metadata_stream

    def data_stream(self, name: str) -> DataStream:
        return self._data_streams[name]


class Session:
    def __init__(
        self,
        key: _Key,
        relayd: "FauxRelayd",
        id: int,
        name: str,
        hostname: str,
        live_timer_period: datetime.timedelta,
        client_count: int,
    ):
        _check_key(self, key)
        self._relayd = relayd
        self._id = id
        self._name = name
        self._hostname = hostname
        self._live_timer_period = live_timer_period
        self._client_count = client_count
        self._traces: List[Trace] = []

    # Adds the trace of the directory `trace_dir`.
    #
    # With `hold`, no packet is available and the data streams aren't
    # ended (see DataStream.add_pkts() and DataStream.end()). Otherwise,
    # all the packets are available and the data streams are ended.
    #
    # The first metadata chunk is `init_metadata_chunk`, or the whole
    # `metadata` file if it's `None`.
    def add_trace(
        self,
        trace_dir: pathlib.Path,
        hold: bool = False,
        init_metadata_chunk: Optional[bytes] = None,
    ) -> Trace:
        self._traces.append(Trace(_KEY, self, trace_dir, hold, init_metadata_chunk))
        return self._traces[-1]

    @property
    def info(self) -> SessionInfo:
        return SessionInfo(
            self._hostname,
            self._name,
            self._id,
            self._live_timer_period,
            self._client_count,
            sum(len(trace._data_streams) + 1 for trace in self._traces),
            self._traces[0]._fmt if self._traces else TraceFmt.CTF_1_8,
        )

    # URL to attach to this session.
    @property
    def url(self) -> str:
        return f"{self._relayd.base_url}/host/{self._hostname}/{self._name}"


class _Disconnected(Exception):
    pass


# Maximum duration of FauxRelayd.accept(), of any wait for a command,
# and of any period of a Conn.serve*() call during which the client gets
# nothing new.
CLIENT_TIMEOUT = datetime.timedelta(seconds=10)


# What FauxRelayd.accept() yields.
class Conn:
    def __init__(self, key: _Key, relayd: "FauxRelayd", sock: socket.socket):
        _check_key(self, key)
        self._relayd = relayd
        self._sock = sock
        self._minor_version = 0
        self._pending_cmd: Optional[Cmd] = None
        self._cmds: List[Cmd] = []

    # Command which is waiting for its reply, or `None`.
    @property
    def pending_cmd(self) -> Optional[Cmd]:
        return self._pending_cmd

    # All the commands received so far, in order.
    @property
    def cmds(self) -> Sequence[Cmd]:
        return self._cmds

    # Returns the hexadecimal form of the first 16 bytes of `data`,
    # followed with `…` if there are more.
    @staticmethod
    def _hex_str(data: bytes) -> str:
        return data[:16].hex() + ("…" if len(data) > 16 else "")

    # Receives exactly `size` bytes.
    def _recv_raw(self, size: int) -> bytes:
        data = bytearray()
        _logger.debug(f"Receiving raw data: size={size}")

        while len(data) < size:
            try:
                chunk = self._sock.recv(size - len(data))
            except ConnectionError as exc:
                raise _Disconnected("Client disconnected") from exc

            if not chunk:
                raise _Disconnected("Client disconnected")

            if _logger.isEnabledFor(logging.DEBUG):
                _logger.debug(
                    f"Received raw data: size={len(chunk)}, data={Conn._hex_str(chunk)}"
                )

            data += chunk

        return bytes(data)

    _CMD_TYPE_TO_CLS: Dict[int, Type[Cmd]] = {
        cls.TYPE_ID: cls
        for cls in (
            ConnectCmd,
            ListSessionsCmd,
            AttachSessionCmd,
            GetNextIndexCmd,
            GetPktCmd,
            GetMetadataCmd,
            GetNewStreamsCmd,
            CreateSessionCmd,
            DetachSessionCmd,
        )
    }

    # `struct lttng_viewer_cmd`
    _CMD_HEADER_STRUCT = struct.Struct("!QII")

    def _recv_cmd(self) -> Cmd:
        _logger.debug("Waiting for a command")

        payload_size, cmd_type, version = Conn._CMD_HEADER_STRUCT.unpack(
            self._recv_raw(Conn._CMD_HEADER_STRUCT.size)
        )

        _logger.debug(
            f"Received command header: payload-size={payload_size}, "
            f"type={cmd_type}, version={version}"
        )

        cmd_cls = Conn._CMD_TYPE_TO_CLS.get(cmd_type)
        assert cmd_cls is not None, f"Unknown command type {cmd_type}"

        assert payload_size == cmd_cls._PAYLOAD_STRUCT.size, (
            f"Unexpected `{cmd_cls.__name__}` payload size {payload_size} "
            f"(expecting {cmd_cls._PAYLOAD_STRUCT.size})"
        )

        self._pending_cmd = cmd_cls.from_data(_KEY, self._recv_raw(payload_size))
        self._cmds.append(self._pending_cmd)
        _logger.info(f"Received command: {self._pending_cmd!r}")
        return self._pending_cmd

    # Marks the traces of `session` as announced and returns the infos
    # of the streams of the ones which weren't.
    @staticmethod
    def _announce(session: Session) -> List[StreamInfo]:
        infos: List[StreamInfo] = []

        for trace in session._traces:
            if not trace._is_announced:
                trace._is_announced = True
                infos.append(trace.metadata_stream.info)
                infos += (stream.info for stream in trace._data_streams.values())

        return infos

    # Creates the reply of the model to `cmd`.
    def _create_reply(self, cmd: Cmd) -> Reply:
        relayd = self._relayd

        if isinstance(cmd, ConnectCmd):
            return ConnectReply(23, 2, min(relayd.max_minor_version, cmd.minor))

        if isinstance(cmd, ListSessionsCmd):
            return ListSessionsReply(
                sorted(
                    (session.info for session in relayd._sessions),
                    key=lambda info: info.name,
                )
            )

        if isinstance(cmd, AttachSessionCmd):
            return AttachSessionReply(
                AttachSessionCmd.Status.OK,
                self._announce(relayd._sessions[cmd.session_id]),
            )

        if isinstance(cmd, GetNextIndexCmd):
            stream = relayd._data_streams[cmd.stream_id]
            flags: Set[Flag] = set()

            if stream._trace.metadata_stream._queue:
                flags.add(Flag.NEW_METADATA)

            if not all(trace._is_announced for trace in stream._trace._session._traces):
                flags.add(Flag.NEW_STREAM)

            if stream._queue:
                return GetNextIndexReply(*stream._queue.popleft(), flags)

            return GetNextIndexReply(
                GetNextIndexCmd.Status.HUP
                if stream._is_ended
                else GetNextIndexCmd.Status.RETRY,
                flags=flags,
            )

        if isinstance(cmd, GetPktCmd):
            stream = relayd._data_streams[cmd.stream_id]

            if stream._trace.metadata_stream._queue:
                return GetPktReply(GetPktCmd.Status.ERROR, flags=Flag.NEW_METADATA)

            return GetPktReply(
                GetPktCmd.Status.OK,
                stream.read(
                    cmd.offset,
                    (
                        cmd.size
                        if relayd.max_get_pkt_reply_size is None
                        else min(cmd.size, relayd.max_get_pkt_reply_size)
                    ),
                ),
            )

        if isinstance(cmd, GetMetadataCmd):
            queue = relayd._metadata_streams[cmd.stream_id]._queue

            if queue:
                return GetMetadataReply(GetMetadataCmd.Status.OK, queue.popleft())

            return GetMetadataReply(GetMetadataCmd.Status.NO_NEW)

        if isinstance(cmd, GetNewStreamsCmd):
            session = relayd._sessions[cmd.session_id]
            infos = self._announce(session)

            if infos:
                status = GetNewStreamsCmd.Status.OK
            elif session._traces and all(
                stream._is_ended and not stream._queue
                for trace in session._traces
                for stream in trace._data_streams.values()
            ):
                status = GetNewStreamsCmd.Status.HUP
            else:
                status = GetNewStreamsCmd.Status.NO_NEW

            return GetNewStreamsReply(status, infos)

        if isinstance(cmd, CreateSessionCmd):
            return CreateSessionReply(CreateSessionCmd.Status.OK)

        return DetachSessionReply(DetachSessionCmd.Status.OK)

    # Whether or not `reply` gives the client something which it
    # didn't have.
    @staticmethod
    def _is_progress(reply: Reply) -> bool:
        if isinstance(reply, GetNextIndexReply):
            return reply.status in (
                GetNextIndexCmd.Status.OK,
                GetNextIndexCmd.Status.INACTIVE,
            )

        if isinstance(reply, GetPktReply):
            return reply.status == GetPktCmd.Status.OK

        if isinstance(reply, GetMetadataReply):
            return reply.status == GetMetadataCmd.Status.OK

        if isinstance(reply, _StreamInfosReply):
            return len(reply.stream_infos) > 0

        return False

    _CmdT = TypeVar("_CmdT", bound=Cmd)

    # Answers commands from the model, starting with the pending one if
    # any, until stop_cmd() returns a command for a received command.
    #
    # Returns what stop_cmd() returned, which stays unanswered.
    def _serve_until(self, stop_cmd: Callable[[Cmd], Optional[_CmdT]]) -> _CmdT:
        deadline = time.monotonic() + CLIENT_TIMEOUT.total_seconds()

        while True:
            # A client which keeps polling never makes a receive
            # time out.
            if time.monotonic() > deadline:
                _logger.error(
                    f"Client got nothing new for {CLIENT_TIMEOUT}: "
                    f"pending-cmd={self._pending_cmd!r}"
                )

                raise TimeoutError(f"Client got nothing new for {CLIENT_TIMEOUT}")

            if self._pending_cmd is not None:
                reply = self._create_reply(self._pending_cmd)

                if Conn._is_progress(reply):
                    deadline = time.monotonic() + CLIENT_TIMEOUT.total_seconds()

                self.send_reply(reply)

            cmd = stop_cmd(self._recv_cmd())

            if cmd is not None:
                _logger.info("Stopped serving: the last command stays unanswered")
                return cmd

    # Answers commands from the model until the client disconnects.
    def serve(self) -> None:
        _logger.info("Serving until the client disconnects")

        try:
            self._serve_until(lambda _: None)
        except _Disconnected:
            _logger.info("Client disconnected")

    # Answers commands from the model until the client sends a
    # `cmd_cls` command.
    #
    # Returns that command which stays unanswered.
    def serve_until(self, cmd_cls: Type[_CmdT]) -> _CmdT:
        _logger.info(f"Serving until a `{cmd_cls.__name__}` command")

        return self._serve_until(lambda cmd: cmd if isinstance(cmd, cmd_cls) else None)

    # Answers commands from the model until the client asks for the
    # next index of a data stream which has none available and isn't
    # ended, that is, until the model would answer "retry".
    #
    # The client can't go further at this point. Other data streams may
    # still have packets or beacons available, but the client won't ask
    # for them as long as that data stream has none.
    #
    # Returns that command which stays unanswered, so that the client
    # doesn't get any "retry" reply.
    def serve_until_caught_up(self) -> GetNextIndexCmd:
        _logger.info("Serving until the client has caught up")

        def stop_cmd(cmd: Cmd) -> Optional[GetNextIndexCmd]:
            if not isinstance(cmd, GetNextIndexCmd):
                return None

            stream = self._relayd._data_streams[cmd.stream_id]

            if stream._queue or stream._is_ended:
                return None

            return cmd

        return self._serve_until(stop_cmd)

    def _send_raw(self, data: bytes) -> None:
        if _logger.isEnabledFor(logging.DEBUG):
            _logger.debug(
                f"Sending raw data: size={len(data)}, data={Conn._hex_str(data)}"
            )

        try:
            self._sock.sendall(data)
        except ConnectionError as exc:
            raise _Disconnected("Client disconnected") from exc

        self._pending_cmd = None

    # Sends `reply` instead of what the model would answer.
    def send_reply(self, reply: Reply) -> None:
        if isinstance(reply, ConnectReply):
            self._minor_version = reply.minor

        _logger.info(f"Sending reply: {reply!r}")
        self._send_raw(reply.encode(self._minor_version))

    # Sends raw bytes instead of a reply.
    def send_raw(self, data: bytes) -> None:
        _logger.info(f"Sending raw data instead of a reply: size={len(data)}")
        self._send_raw(data)

    # Drops the connection.
    def close(self) -> None:
        _logger.info("Dropping connection")
        self._sock.close()


# Faux relay daemon, listening on the port `port`, or on an OS-assigned
# one if it's `None`, as soon as it exists.
#
# What a client has read belongs to the model, not to its connection,
# so that only one client may attach to the sessions of a given faux
# relay daemon.
class FauxRelayd:
    def __init__(self, port: Optional[int] = None):
        self._max_minor_version = 10
        self._max_get_pkt_reply_size: Optional[int] = None
        self._sessions: List[Session] = []
        self._stream_ids = itertools.count()
        self._metadata_streams: Dict[int, MetadataStream] = {}
        self._data_streams: Dict[int, DataStream] = {}
        self._sock = socket.socket()
        self._sock.settimeout(CLIENT_TIMEOUT.total_seconds())
        self._sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._sock.bind(("localhost", 0 if port is None else port))
        self._sock.listen()
        _logger.info(f"Faux relay daemon now listening: url={self.base_url}")

    # Highest protocol minor version to accept.
    @property
    def max_minor_version(self) -> int:
        return self._max_minor_version

    @max_minor_version.setter
    def max_minor_version(self, max_minor_version: int) -> None:
        _logger.info(
            f"Updating maximum minor version: old={self._max_minor_version}, "
            f"new={max_minor_version}"
        )

        self._max_minor_version = max_minor_version

    # Maximum data size of a "get packet" reply, or `None` for no limit.
    @property
    def max_get_pkt_reply_size(self) -> Optional[int]:
        return self._max_get_pkt_reply_size

    @max_get_pkt_reply_size.setter
    def max_get_pkt_reply_size(self, max_get_pkt_reply_size: Optional[int]) -> None:
        _logger.info(
            'Updating maximum "get packet" reply data size: '
            f"old={self._max_get_pkt_reply_size}, new={max_get_pkt_reply_size}"
        )

        self._max_get_pkt_reply_size = max_get_pkt_reply_size

    # Adds a session having one trace per directory of `trace_dirs`
    # (see Session.add_trace()).
    #
    # Two sessions may share a name which is how a multi-domain session
    # looks from the relay daemon.
    def add_session(
        self,
        name: str,
        trace_dirs: Iterable[pathlib.Path] = (),
        hostname: str = "hostname",
        live_timer_period: datetime.timedelta = _DEFAULT_LIVE_TIMER_PERIOD,
        client_count: int = 0,
    ) -> Session:
        session = Session(
            _KEY,
            self,
            len(self._sessions),
            name,
            hostname,
            live_timer_period,
            client_count,
        )
        self._sessions.append(session)

        _logger.info(
            f"Added session: id={session._id}, name=`{name}`, hostname=`{hostname}`"
        )

        for trace_dir in trace_dirs:
            session.add_trace(trace_dir)

        return session

    # Data stream having the ID `stream_id`, for example the one of a
    # command which a Conn.serve_until() call returns.
    def data_stream(self, stream_id: int) -> DataStream:
        return self._data_streams[stream_id]

    @property
    def base_url(self) -> str:
        return f"net://localhost:{self._sock.getsockname()[1]}"

    # Waits for a client and yields its connection, closing it on exit.
    @contextlib.contextmanager
    def accept(self) -> Generator[Conn, None, None]:
        assert not any(
            trace._is_announced
            for session in self._sessions
            for trace in session._traces
        ), "Multiple attaching clients aren't supported"

        _logger.info("Waiting for a client")
        sock, addr = self._sock.accept()
        _logger.info(f"Client connected: addr={addr[0]}:{addr[1]}")
        sock.settimeout(CLIENT_TIMEOUT.total_seconds())

        with sock:
            yield Conn(_KEY, self, sock)

    def close(self) -> None:
        _logger.info("Closing faux relay daemon")
        self._sock.close()
