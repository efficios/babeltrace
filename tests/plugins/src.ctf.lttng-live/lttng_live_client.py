# SPDX-FileCopyrightText: 2026 Philippe Proulx <pproulx@efficios.com>
# SPDX-License-Identifier: MIT

# pyright: strict, reportMissingTypeStubs=false

import shutil
import signal
import typing
import logging
import pathlib
import tempfile
import functools
import contextlib
import multiprocessing
import multiprocessing.process
import multiprocessing.connection
from typing import Any, Dict, List, Callable, Optional, Sequence, NamedTuple

import bt2
import faux_relayd
import bt_tests_utils as btu

_logger = logging.getLogger(__name__)

# Context of the child processes: prioritize the `fork` start method,
# if available, for speed.
_mp_ctx = multiprocessing.get_context(
    "fork" if "fork" in multiprocessing.get_all_start_methods() else None
)


# What the child process sent (see Client._proc_target()).
class _Res(NamedTuple):
    val: Any
    error_causes: Optional[List[str]]


# The child process ended abnormally or its graph or query failed while
# its output or result was expected.
class Error(Exception):
    pass


# Babeltrace side of an LTTng live test.
#
# start_graph() and start_sessions_query() start a child process
# because `bt2` keeps the GIL while a graph or a query runs, which
# would block the faux relay daemon of the same thread.
#
# Call start_graph() or start_sessions_query() before
# FauxRelayd.accept() since the latter blocks until a client connects.
#
# A client only starts one child process. Call close() when you're done
# with it.
class Client:
    def __init__(self) -> None:
        self._proc: Optional[multiprocessing.process.BaseProcess] = None
        self._res_reader: Optional[multiprocessing.connection.Connection] = None
        self._res: Optional[_Res] = None

        # Directory of the `sink.text.details` output file (see
        # start_graph())
        self._output_dir: Optional[pathlib.Path] = None

        # Whether or not the user waited for the child process to end
        self._has_waited = False

    @staticmethod
    def _find_live_comp_cls() -> bt2.SourceComponentClassConst:
        return btu.plugin_by_name("ctf").source_component_classes["lttng-live"]

    # Returns the plain Python equivalent of the value object `val`.
    @staticmethod
    def _to_plain_py(val: Optional[bt2.ValueConst]) -> Any:
        if val is None:
            return None

        if isinstance(val, bt2.BoolValueConst):
            return bool(val)

        if isinstance(val, bt2.IntegerValueConst):
            return int(val)

        if isinstance(val, bt2.RealValueConst):
            return float(val)

        if isinstance(val, bt2.StringValueConst):
            return str(val)

        if isinstance(val, bt2.ArrayValueConst):
            return [Client._to_plain_py(elem) for elem in val]

        assert isinstance(val, bt2.MapValueConst)
        return {key: Client._to_plain_py(elem) for key, elem in val.items()}

    # Runs a graph from `src.ctf.lttng-live`, attached to `url`, to
    # `sink.text.details`, writing to `output_path`, and returns what
    # the latter wrote.
    #
    # This runs in the child process.
    @staticmethod
    def _run_graph(
        url: str,
        mip_version: Optional[int],
        details_params: Optional["btu.DetailsParams"],
        output_path: pathlib.Path,
    ) -> str:
        sink_params: Dict[str, Any] = {
            **(details_params or {}),
            "path": str(output_path),
            "color": "never",
        }

        btu.convert(
            bt2.ComponentSpec(
                Client._find_live_comp_cls(),
                {
                    "inputs": [url],
                    # End when the session is done instead of trying to
                    # attach again forever (the default).
                    "session-not-found-action": "end",
                },
            ),
            btu.SinkComponentSpec(
                btu.plugin_by_name("text").sink_component_classes["details"],
                sink_params,
            ),
            mip_version=mip_version,
        )

        return output_path.read_text(encoding="utf-8").strip()

    # Runs a `sessions` query on the relay daemon at `url` and returns
    # its result as plain Python values.
    #
    # This runs in the child process.
    @staticmethod
    def _run_sessions_query(url: str) -> Any:
        return Client._to_plain_py(
            bt2.QueryExecutor(
                Client._find_live_comp_cls(), "sessions", {"url": url}
            ).query()
        )

    # Target of the child process.
    #
    # Calls `job` and sends one of the following pairs through
    # `res_writer`:
    #
    # `job` returns:
    #     What `job` returns and `None`.
    #
    # `job` raises `bt2.Error`:
    #     `None` and the messages of the causes of the exception.
    #
    # `job` must be picklable, and what it returns must only contain
    # plain Python values because a `bt2` object can't be pickled.
    @staticmethod
    def _proc_target(
        job: Callable[[], Any],
        res_writer: multiprocessing.connection.Connection,
    ) -> None:
        try:
            res = (job(), None)
        except bt2.Error as exc:
            causes = typing.cast(Sequence[bt2.ErrorCause], exc)
            res = (None, [cause.message for cause in causes])

        res_writer.send(res)

    # Starts the child process which runs `job`.
    def _start_child_proc(self, job: Callable[[], Any]) -> None:
        assert self._proc is None, "The child process is already started"
        self._res_reader, res_writer = _mp_ctx.Pipe(False)

        self._proc = _mp_ctx.Process(
            target=Client._proc_target, args=(job, res_writer), daemon=True
        )

        self._proc.start()

        # The child process now has the only writing end, so that the
        # reading end reaches the end of the stream when it ends.
        res_writer.close()

        _logger.info(f"Started child process: pid={self._proc.pid}")

    # Starts a child process which runs a graph from
    # `src.ctf.lttng-live`, attached to `url` with the
    # `session-not-found-action` parameter set to `end`,
    # to `sink.text.details`.
    #
    # `mip_version` and `details_params` are like their
    # btu.convert_sink_text_details() equivalent.
    #
    # Returns immediately. Read the `output` or `error_causes` property
    # to wait for the child process to end.
    def start_graph(
        self,
        url: str,
        mip_version: Optional[int] = None,
        details_params: Optional["btu.DetailsParams"] = None,
    ) -> None:
        _logger.info(
            f"Starting child process to run a graph: url=`{url}`, "
            f"mip-version={mip_version}, details-params={details_params}"
        )

        # Not btu.convert_sink_text_details(): when the graph fails, the
        # exception keeps it, and therefore the open output file, alive
        # while that function removes its temporary directory, which
        # fails on Windows.
        #
        # close() removes this directory once the child process ended.
        self._output_dir = pathlib.Path(
            tempfile.mkdtemp(prefix="bt-test-lttng-live-client-")
        )

        self._start_child_proc(
            functools.partial(
                Client._run_graph,
                url,
                mip_version,
                details_params,
                self._output_dir / "output.txt",
            )
        )

    # Starts a child process which runs a `sessions` query on the relay
    # daemon at `url`.
    #
    # Returns immediately.
    #
    # Read the `res` or `error_causes` property to wait for the child
    # process to end.
    def start_sessions_query(self, url: str) -> None:
        _logger.info(f"Starting child process to run a `sessions` query: url=`{url}`")
        self._start_child_proc(functools.partial(Client._run_sessions_query, url))

    # Terminates the child process and waits for it to end.
    def _kill(self) -> None:
        assert self._proc is not None
        self._proc.terminate()
        self._proc.join()

    # How the child process ended.
    @property
    def _exit_descr(self) -> str:
        assert self._proc is not None
        exit_code = self._proc.exitcode
        assert exit_code is not None

        if exit_code >= 0:
            return f"exit status {exit_code}"

        try:
            return f"killed by {signal.Signals(-exit_code).name}"
        except ValueError:
            return f"killed by signal {-exit_code}"

    # Waits for the child process to end and returns its result.
    #
    # Raises `TimeoutError`, after having killed the child process, if
    # it doesn't end within `faux_relayd.CLIENT_TIMEOUT`.
    #
    # Raises `Error` if the child process ended abnormally.
    def _wait_for_res(self) -> _Res:
        __tracebackhide__ = True

        if self._res is not None:
            return self._res

        assert self._proc is not None and self._res_reader is not None, (
            "The child process isn't started"
        )

        self._has_waited = True
        timeout = faux_relayd.CLIENT_TIMEOUT.total_seconds()
        res: Optional[_Res] = None

        # Read the result before joining the process, so that a big one
        # can't block it.
        #
        # The reading end is also ready when the process ended without
        # sending anything.
        if self._res_reader.poll(timeout):
            with contextlib.suppress(EOFError, OSError):
                res = _Res(*self._res_reader.recv())

            self._proc.join(timeout)

        if self._proc.is_alive():
            msg = f"Child process didn't end within {faux_relayd.CLIENT_TIMEOUT}"
            _logger.error(msg)
            self._kill()
            raise TimeoutError(msg)

        if res is None or self._proc.exitcode != 0:
            raise Error(f"Child process ended abnormally: {self._exit_descr}")

        _logger.info(f"Child process ended: error-causes={res.error_causes}")
        self._res = res
        return res

    # Waits for the child process to end and returns what its
    # job returned.
    #
    # Raises what _wait_for_res() raises, and `Error` if the job failed.
    def _wait_for_val(self) -> Any:
        __tracebackhide__ = True
        res = self._wait_for_res()

        if res.error_causes is not None:
            raise Error(
                "Client failed with the following error causes:\n\n"
                + "\n".join(f"  {cause}" for cause in res.error_causes)
            )

        return res.val

    # What `sink.text.details` wrote.
    #
    # Waits for the child process to end.
    #
    # Raises `TimeoutError` if it doesn't end in time and `Error` if it
    # ended abnormally or if the graph failed.
    @property
    def output(self) -> str:
        __tracebackhide__ = True
        output = self._wait_for_val()
        assert isinstance(output, str), "The client didn't run a graph"
        return output

    # Query result as plain Python values.
    #
    # Waits for the child process to end.
    #
    # Raises `TimeoutError` if it doesn't end in time and `Error` if it
    # ended abnormally or if the query failed.
    @property
    def res(self) -> Any:
        __tracebackhide__ = True
        return self._wait_for_val()

    # Messages of the error causes of the failed graph or query, or an
    # empty list if it succeeded.
    #
    # Waits for the child process to end.
    #
    # Raises `TimeoutError` if it doesn't end in time, and `Error` if it
    # ended abnormally.
    @property
    def error_causes(self) -> List[str]:
        __tracebackhide__ = True
        return self._wait_for_res().error_causes or []

    # Whether or not at least one error cause message contains `msg`.
    #
    # Waits and raises like the `error_causes` property.
    def has_error_cause(self, msg: str) -> bool:
        __tracebackhide__ = True
        return any(msg in cause for cause in self.error_causes)

    # Kills the child process if it's still running.
    def close(self) -> None:
        if self._proc is not None:
            if self._proc.is_alive():
                _logger.warning("Killing leftover child process")
                self._kill()
            elif not self._has_waited and self._proc.exitcode != 0:
                # The user didn't learn it from _wait_for_res()
                _logger.error(f"Child process ended abnormally: {self._exit_descr}")

            assert self._res_reader is not None
            self._res_reader.close()

        if self._output_dir is not None:
            shutil.rmtree(self._output_dir)
