# SPDX-FileCopyrightText: 2025 Philippe Proulx <pproulx@efficios.com>
# SPDX-License-Identifier: MIT

# pyright: strict, reportMissingTypeStubs=false

import os
import sys
import enum
import json
import time
import shlex
import atexit
import shutil
import typing
import logging
import pathlib
import platform
import tempfile
import textwrap
import itertools
import contextlib
import subprocess
from typing import (
    Any,
    Dict,
    List,
    Tuple,
    Union,
    Iterable,
    Optional,
    Generator,
    NamedTuple,
    overload,
)

import bt2
import pytest
import moultipart

_logger = logging.getLogger(__name__)


# Returns the resolved path of the existing directory which the
# environment variable `name` contains.
#
# Sourcing `tests/utils/env.sh` sets all the environment variables
# which this module needs.
def _dir_from_env_var(name: str) -> pathlib.Path:
    val = os.environ.get(name)

    if not val:
        raise ImportError(
            f"`{name}` environment variable isn't set: source `tests/utils/env.sh` first"
        )

    path = pathlib.Path(val).resolve()

    if not path.is_dir():
        raise ImportError(
            f"`{name}` environment variable value `{val}` isn't an existing directory"
        )

    return path


# `tests` source directory
SRC_TESTS_DIR = _dir_from_env_var("BT_TESTS_SRCDIR")

# Root source directory (contains the `tests` source directory)
SRC_ROOT_DIR = SRC_TESTS_DIR.parent

# `tests` build directory
BUILD_TESTS_DIR = _dir_from_env_var("BT_TESTS_BUILDDIR")

# Root build directory (contains the `tests` build directory)
BUILD_ROOT_DIR = BUILD_TESTS_DIR.parent

# Common test data directory
COMMON_DATA_DIR = SRC_TESTS_DIR / "common-data"

# CTF trace directory
CTF_TRACES_DIR = COMMON_DATA_DIR / "ctf-traces"

# Path of the built `babeltrace2` CLI, without any `.exe` suffix (run()
# adds it on Windows).
CLI_PATH = BUILD_ROOT_DIR / "src/cli/babeltrace2"


# Valid combination of major CTF version and MIP version.
class CtfMipCombo(NamedTuple):
    # Major CTF version (1 or 2)
    ctf_version: int

    # MIP version
    mip_version: int

    # Test ID of this combination (for example, `ctf-1.8-mip-0`)
    @property
    def id(self) -> str:
        return f"ctf-{'1.8' if self.ctf_version == 1 else '2'}-mip-{self.mip_version}"


# Valid CTF/MIP combinations: CTF 1.8 with any MIP version, or CTF 2
# with MIP 1 only.
CTF_MIP_COMBOS = [CtfMipCombo(1, 0), CtfMipCombo(1, 1), CtfMipCombo(2, 1)]

# `CTF_MIP_COMBOS` as pytest parameters with their IDs.
#
# Typical usage:
#
#     @pytest.mark.parametrize(["ctf_version", "mip_version"], btu.CTF_MIP_PARAMS)
CTF_MIP_PARAMS = [pytest.param(*combo, id=combo.id) for combo in CTF_MIP_COMBOS]


class OsType(enum.Enum):
    # MinGW (Windows)
    MINGW = "mingw"

    # macOS
    DARWIN = "darwin"

    # Linux
    LINUX = "linux"

    # Cygwin (Windows)
    CYGWIN = "cygwin"

    # Anything else
    UNSUPPORTED = "unsupported"


# Returns the normalized OS type.
def os_type() -> OsType:
    system = platform.system().lower()

    if system.startswith("mingw") or "windows" in system:
        return OsType.MINGW
    elif system.startswith("cygwin"):
        return OsType.CYGWIN
    elif "darwin" in system:
        return OsType.DARWIN
    elif "linux" in system:
        return OsType.LINUX
    else:
        return OsType.UNSUPPORTED


# Returns the directory containing the source file `source_file`.
#
# Typical usage:
#
#     this_src_dir(__file__)
def this_src_dir(source_file: Union[pathlib.Path, str]) -> pathlib.Path:
    return pathlib.Path(source_file).resolve().parent


# Returns the build directory equivalent to the source directory
# containing the source file `source_file`.
#
# Typical usage:
#
#     this_build_dir(__file__)
#
# For example, if `source_file` is `tests/meow/mix/test_lel.py` within
# `SRC_ROOT_DIR`, then this function returns `tests/meow/mix`
# within `BUILD_ROOT_DIR`.
def this_build_dir(source_file: Union[pathlib.Path, str]) -> pathlib.Path:
    return BUILD_ROOT_DIR / this_src_dir(source_file).relative_to(SRC_ROOT_DIR)


# Returns the executable file path from `path`, appending `.exe`
# on MinGW if not already present.
def exe_path(path: pathlib.Path) -> pathlib.Path:
    if os_type() == OsType.MINGW and not path.name.endswith(".exe"):
        return path.with_suffix(f"{path.suffix}.exe")

    return path


# Returns the shared library file path from `path`, appending `.dll`
# on MinGW and Cygwin, or `.so` on other platforms.
def shared_lib_path(path: pathlib.Path) -> pathlib.Path:
    if os_type() in (OsType.MINGW, OsType.CYGWIN):
        return path.with_suffix(f"{path.suffix}.dll")
    else:
        return path.with_suffix(f"{path.suffix}.so")


# Returns `path` as a string with forward slashes only so that it
# compares equal to a path which a component normalized on Windows.
def posix_path_str(path: Union[str, pathlib.Path]) -> str:
    return str(path).replace("\\", "/")


# Cached set of standard plugins, loaded lazily and only once
# by plugin_set().
_plugin_set: Optional[bt2.PluginSet] = None


# Returns the cached set of standard plugins, loading it lazily (and
# only once) with bt2.find_plugins() on the first call.
#
# Pass the result to any `bt2.TraceCollectionMessageIterator` or other
# TCMI interface accepting a `plugin_set` parameter to avoid reloading
# the standard plugins on each call.
def plugin_set() -> bt2.PluginSet:
    global _plugin_set

    if _plugin_set is None:
        _logger.info("Loading standard plugins with bt2.find_plugins()")
        _plugin_set = bt2.find_plugins(find_in_user_dir=False, find_in_sys_dir=False)

        if _plugin_set is None:
            raise RuntimeError("cannot find any plugin")

    return _plugin_set


# Cached set of test utility plugins (from `tests/utils/python`), loaded
# lazily and only once by _test_utils_plugin_set().
_test_utils_plugin_set_cache: Optional[bt2.PluginSet] = None


# Returns the cached set of test utility plugins, loading it lazily (and
# only once) with bt2.find_plugins_in_path() on the first call.
#
# `tests/utils/python` isn't part of `BABELTRACE_PLUGIN_PATH` (see
# `utils/env.sh`): otherwise, each `babeltrace2` CLI run would load the
# Python plugin provider only to find those plugins.
def _test_utils_plugin_set() -> bt2.PluginSet:
    global _test_utils_plugin_set_cache

    if _test_utils_plugin_set_cache is None:
        path = this_src_dir(__file__)
        _logger.info(f"Loading test utility plugins from `{path}`")
        _test_utils_plugin_set_cache = bt2.find_plugins_in_path(str(path))

        if _test_utils_plugin_set_cache is None:
            raise RuntimeError(f"cannot find any plugin in `{path}`")

    return _test_utils_plugin_set_cache


# Returns the standard or test utility plugin named `name`, or `None` if
# there's no such plugin.
#
# Unlike bt2.find_plugin(), this function loads the plugins lazily (and
# only once) through plugin_set() and _test_utils_plugin_set(), getting
# `name` from the cached sets instead of reloading the plugins on
# each call.
def _find_plugin_by_name(name: str) -> Optional[bt2.Plugin]:
    for plugin in plugin_set():
        if plugin.name == name:
            return plugin

    for plugin in _test_utils_plugin_set():
        if plugin.name == name:
            return plugin


# Returns whether or not the standard or test utility plugin named
# `name` is available.
def plugin_is_available(name: str) -> bool:
    return _find_plugin_by_name(name) is not None


# Returns the standard or test utility plugin named `name`.
#
# The plugin must exist.
def plugin_by_name(name: str) -> bt2.Plugin:
    plugin = _find_plugin_by_name(name)
    assert plugin is not None, f"cannot find `{name}` plugin"
    return plugin


# Returns a const value object wrapping `raw_val`, a raw value or a
# value object.
#
# The returned object is what a query method returns, as seen by the
# querier.
def create_const_value(raw_val: Any) -> Optional[bt2.ValueConst]:
    class MySink(bt2.UserSinkComponent):
        def _user_consume(self):
            pass

        @classmethod
        def _user_query(
            cls,
            priv_query_exec: bt2.PrivateQueryExecutor,
            obj: str,
            params: Optional[bt2.MapValueConst],
            method_obj: object,
        ):
            return {"my_value": raw_val}

    res = bt2.QueryExecutor(MySink, "obj", None).query()
    assert isinstance(res, bt2.MapValueConst)
    return res["my_value"]


# Logs a command to be run.
def _log_run_cmd(
    env: Dict[str, str],
    exec_path: pathlib.Path,
    args: List[str],
    extra_env: Optional[Dict[str, str]],
) -> None:
    env_vars_to_log = {
        "ASAN_OPTIONS",
        "BABELTRACE_DISABLE_STD_PLUGIN_DIRS",
        "BABELTRACE_PLUGIN_PATH",
        "BABELTRACE_PLUGIN_PROVIDER_PATH",
        "BT_TESTS_BUILDDIR",
        "BT_TESTS_PYTHON_BIN",
        "BT_TESTS_PYTHON_CONFIG_BIN",
        "BT_TESTS_SRCDIR",
        "DYLD_LIBRARY_PATH",
        "LD_LIBRARY_PATH",
        "LD_PRELOAD",
        "LIBBABELTRACE2_DISABLE_STD_PLUGIN_PROVIDER_DIRS",
        "PYTHONPATH",
        "BABELTRACE_TERM_COLOR",
        "NO_COLOR",
    }

    # Collect all environment variables to log
    env_to_log: Dict[str, str] = {}

    for var_name in env_vars_to_log:
        if var_name in env:
            env_to_log[var_name] = env[var_name]

    if extra_env is not None:
        for var_name, var_val in extra_env.items():
            if var_name not in env_vars_to_log:
                env_to_log[var_name] = var_val

    # Build command parts, sorting environment variables by name
    cmd_parts: List[str] = []

    for var_name in sorted(env_to_log.keys()):
        cmd_parts.append(f"{var_name}={shlex.quote(env_to_log[var_name])}")

    cmd_parts.append(shlex.quote(str(exec_path)))
    cmd_parts.extend(shlex.quote(arg) for arg in args)

    # Log
    _logger.info(f"Running: {' '.join(cmd_parts)}")


# Like subprocess.run(), but always captures the standard streams.
#
# `exec_path` is the path to the executable to use: don't include it in
# `args`. This function automatically adds the `.exe` suffix on Windows
# if `windows_safe` is `True`.
#
# This function adds the `extra_env` environment dictionary to the
# current environment before running the subprocess.
#
# `check` and `timeout` are subprocess.run() parameters.
def run(
    exec_path: pathlib.Path,
    args: List[str],
    check: bool = False,
    timeout: Optional[float] = None,
    windows_safe: bool = True,
    extra_env: Optional[Dict[str, str]] = None,
) -> "subprocess.CompletedProcess[str]":
    # Add `.exe` suffix on Windows (MinGW)
    if windows_safe:
        exec_path = exe_path(exec_path)

    env = os.environ.copy()

    # Strip `NO_COLOR` so that the subprocess (the `babeltrace2` CLI, a
    # Catch2 test binary, and the rest) doesn't honor it: tests need
    # deterministic output regardless of the user's terminal preference.
    #
    # `os.environ` itself is left intact, therefore pytest's own
    # terminal writer keeps honoring the user's preference.
    env.pop("NO_COLOR", None)

    if extra_env is not None:
        env.update(extra_env)

    _log_run_cmd(env, exec_path, args, extra_env)

    try:
        res = subprocess.run(
            [str(exec_path)] + args,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            env=env,
            timeout=timeout,
            encoding="utf-8",
        )
    except subprocess.TimeoutExpired as exc:
        if exc.stderr is not None:
            sys.stderr.write(exc.stderr.decode("utf-8"))

        raise

    # Write captured standard error so that pytest includes it in the
    # test report on failure.
    sys.stderr.write(res.stderr)

    if check:
        res.check_returncode()

    _logger.info(f"  Exit status: {res.returncode}")
    return res


# Parses `params`, a string of `NAME=VAL` lines, into a component
# initialization parameter dictionary suitable for convert() and
# similar functions.
#
# If `params` starts with `{`, then this function decodes it as a JSON
# object and returns the result as is.
#
# Otherwise, each line which isn't empty and doesn't start with `#`
# (comment) must have the form `NAME=VAL`, where `VAL` is one of:
#
# `yes` or `no`:
#     A boolean.
#
# A string which parses as an integer with int():
#     An integer.
#
# Anything else:
#     A plain string.
def params_from_part(params: str) -> Dict[str, Any]:
    params = params.strip()

    if params.startswith("{"):
        return json.loads(params)

    result: Dict[str, Any] = {}

    for line in params.splitlines():
        line = line.strip()

        if not line or line.startswith("#"):
            continue

        name, sep, val = line.partition("=")
        assert sep == "="
        name = name.strip()
        val = val.strip()

        if val == "yes":
            result[name] = True
        elif val == "no":
            result[name] = False
        else:
            try:
                result[name] = int(val)
            except ValueError:
                result[name] = val

    return result


# Any component type
_AnyCompT = Union[
    bt2.GenericSourceComponentConst,
    bt2.GenericFilterComponentConst,
    bt2.GenericSinkComponentConst,
]

# Any component class type (user class or wrapper)
_AnyCompClsT = Union[
    bt2.AnySourceComponentClass,
    bt2.AnyFilterComponentClass,
    bt2.AnySinkComponentClass,
]


# Sink component specification to be used with convert().
#
# Similar to `bt2.ComponentSpec` but for sink component classes.
class SinkComponentSpec:
    def __init__(
        self,
        component_class: bt2.AnySinkComponentClass,
        params: bt2.ComponentParams = None,
        obj: object = None,
        logging_level: Optional[bt2.LoggingLevel] = None,
    ):
        self._component_class = component_class
        params_value = bt2.create_value(params)
        assert params_value is None or isinstance(params_value, bt2.MapValue)
        self._params = params_value
        self._obj = obj
        self._logging_level = (
            logging_level if logging_level is not None else bt2.LoggingLevel.NONE
        )

    @property
    def component_class(
        self,
    ) -> bt2.AnySinkComponentClass:
        return self._component_class

    @property
    def params(self) -> Optional[bt2.MapValue]:
        return self._params

    @property
    def obj(self) -> object:
        return self._obj

    @property
    def logging_level(self) -> bt2.LoggingLevel:
        return self._logging_level


# Any component spec.
_AnyComponentSpec = Union[
    bt2.SourceComponentSpec, bt2.FilterComponentSpec, SinkComponentSpec
]


# Returns a string representation of a component class spec for logging.
def _fmt_comp_cls_spec(comp_cls: _AnyCompClsT) -> str:
    # Determine the component type prefix
    if isinstance(comp_cls, bt2.SourceComponentClassConst) or (
        isinstance(comp_cls, type) and issubclass(comp_cls, bt2.UserSourceComponent)
    ):
        type_prefix = "src"
    elif isinstance(comp_cls, bt2.FilterComponentClassConst) or (
        isinstance(comp_cls, type) and issubclass(comp_cls, bt2.UserFilterComponent)
    ):
        type_prefix = "flt"
    else:
        assert isinstance(comp_cls, bt2.SinkComponentClassConst) or (
            isinstance(comp_cls, type) and issubclass(comp_cls, bt2.UserSinkComponent)
        )
        type_prefix = "sink"

    return f"{type_prefix}.?.{comp_cls.name}"


# Returns a string representation of a component spec for logging.
def _log_comp_spec(comp_spec: _AnyComponentSpec, indent: int):
    ind = " " * indent
    _logger.info("%s`%s`:", ind, _fmt_comp_cls_spec(comp_spec.component_class))
    _logger.info("%s  Params: %r", ind, comp_spec.params)


# Returns a unique component name for a component class and the updated
# next suffix.
#
# `all_comps` is a list of all components created so far.
#
# `next_suffix` is the next suffix to use if a name collision occurs.
def _get_unique_comp_name(
    comp_cls: _AnyCompClsT,
    all_comps: List[_AnyCompT],
    next_suffix: int,
) -> Tuple[str, int]:
    name = comp_cls.name

    if name in [comp.name for comp in all_comps]:
        name += f"-{next_suffix}"
        next_suffix += 1

    return name, next_suffix


@overload
def _create_comp(
    graph: bt2.Graph,
    comp_spec: bt2.SourceComponentSpec,
    all_comps: List[_AnyCompT],
    next_suffix: int,
) -> Tuple[bt2.GenericSourceComponentConst, int]: ...


@overload
def _create_comp(
    graph: bt2.Graph,
    comp_spec: bt2.FilterComponentSpec,
    all_comps: List[_AnyCompT],
    next_suffix: int,
) -> Tuple[bt2.GenericFilterComponentConst, int]: ...


@overload
def _create_comp(
    graph: bt2.Graph,
    comp_spec: SinkComponentSpec,
    all_comps: List[_AnyCompT],
    next_suffix: int,
) -> Tuple[bt2.GenericSinkComponentConst, int]: ...


# Creates a component from a component spec.
#
# `all_comps` is a list of all components created so far.
#
# `next_suffix` is the next suffix to use if a name collision occurs.
#
# Returns the created component and the updated next suffix.
def _create_comp(
    graph: bt2.Graph,
    comp_spec: _AnyComponentSpec,
    all_comps: List[_AnyCompT],
    next_suffix: int,
) -> Tuple[_AnyCompT, int]:
    comp_cls = comp_spec.component_class
    comp_name, next_suffix = _get_unique_comp_name(comp_cls, all_comps, next_suffix)
    _logger.info(
        f"  Instantiating `{_fmt_comp_cls_spec(comp_cls)}` as component `{comp_name}`"
    )
    comp = graph.add_component(
        comp_cls,
        comp_name,
        comp_spec.params,
        comp_spec.obj,
        comp_spec.logging_level,
    )
    all_comps.append(comp)
    return comp, next_suffix


# Returns the next free input port of an `flt.utils.muxer` component.
def _get_free_muxer_input_port(
    muxer_comp: bt2.GenericFilterComponentConst,
) -> Optional[bt2.InputPortConst]:
    for port in muxer_comp.input_ports.values():
        if not port.is_connected:
            return port


# Logs and connects ports.
def _connect_ports(
    graph: bt2.Graph,
    out_port: bt2.OutputPortConst,
    out_comp: _AnyCompT,
    in_port: bt2.InputPortConst,
    in_comp: _AnyCompT,
) -> None:
    _logger.info(
        f"  Connecting ports: `{out_port.name}` of `{out_comp.name}` → `{in_port.name}` of `{in_comp.name}`"
    )
    graph.connect_ports(out_port, in_port)


# Returns whether or not `path` is the path of an `.mctf` file.
def _is_mctf_path(path: Union[str, pathlib.Path]) -> bool:
    return pathlib.Path(path).suffix == ".mctf"


# Materializes the `.mctf` file `mctf_path` (see materialize_mctf()) and
# returns the path of the trace directory.
def _mctf_trace_dir(mctf_path: Union[str, pathlib.Path]) -> pathlib.Path:
    trace_dir = materialize_mctf(mctf_path).path
    _logger.info(f"  Using `{trace_dir}` for `.mctf` file `{mctf_path}`")
    return trace_dir


# Returns the equivalent of the component spec `spec` in which any
# element of the `inputs` array parameter which is the path of a `.mctf`
# file is replaced with the path of its materialized trace directory
# (see materialize_mctf()).
#
# Returns `spec` itself if no such element exists.
def _materialize_mctf_comp_spec_inputs(
    spec: bt2.SourceComponentSpec,
) -> bt2.SourceComponentSpec:
    params = spec.params

    if not isinstance(params, bt2.MapValueConst):
        return spec

    inputs = params.get("inputs")

    if not isinstance(inputs, bt2.ArrayValueConst):
        return spec

    is_mctf_input = [
        isinstance(elem, bt2.StringValueConst) and _is_mctf_path(str(elem))
        for elem in inputs
    ]

    if not any(is_mctf_input):
        return spec

    new_params: Dict[str, Any] = dict(params)

    new_params["inputs"] = [
        str(_mctf_trace_dir(str(elem))) if is_mctf else elem
        for elem, is_mctf in zip(inputs, is_mctf_input)
    ]

    return bt2.ComponentSpec(
        spec.component_class,
        new_params,
        spec.obj,
        spec.logging_level,
    )


# Returns the equivalent of the source component spec `spec` in which
# the paths of `.mctf` files are replaced with the paths of their
# materialized trace directories (see materialize_mctf()).
#
# Depending on the type of `spec`:
#
# `str` or `pathlib.Path`:
#     The path of a `.mctf` file becomes the path of its
#     trace directory.
#
# `bt2.AutoSourceComponentSpec`:
#     An input which is the path of a `.mctf` file becomes the path of
#     its trace directory.
#
# `bt2.ComponentSpec`:
#     See _materialize_mctf_comp_spec_inputs().
#
# Returns `spec` itself if it doesn't refer to any `.mctf` file.
def _materialize_mctf_src_comp_spec(
    spec: Union[
        str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec
    ],
) -> Union[str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec]:
    if isinstance(spec, (str, pathlib.Path)):
        if _is_mctf_path(spec):
            return _mctf_trace_dir(spec)
    elif isinstance(spec, bt2.AutoSourceComponentSpec):
        if _is_mctf_path(spec.input):
            return bt2.AutoSourceComponentSpec(
                str(_mctf_trace_dir(spec.input)),
                spec.params,
                spec.obj,
                spec.logging_level,
            )
    else:
        return _materialize_mctf_comp_spec_inputs(spec)

    return spec


# Returns the source component specs `src_component_specs` (a single
# spec or an iterable of specs) as a list in which the paths of `.mctf`
# files are replaced with the paths of their materialized trace
# directories (see _materialize_mctf_src_comp_spec()).
def _materialize_mctf_src_comp_specs(
    src_component_specs: Union[
        str,
        pathlib.Path,
        bt2.AutoSourceComponentSpec,
        bt2.SourceComponentSpec,
        Iterable[
            Union[
                str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec
            ]
        ],
    ],
) -> List[
    Union[str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec]
]:
    if isinstance(
        src_component_specs,
        (str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.ComponentSpec),
    ):
        src_component_specs = [src_component_specs]

    return [_materialize_mctf_src_comp_spec(spec) for spec in src_component_specs]


# Runs a graph to completion with the given component specifications.
#
# Similar to `bt2.TraceCollectionMessageIterator`, but:
#
# • Not an iterator (runs to completion).
# • Accepts a single sink component spec.
# • No stream intersection feature.
# • No `flt.utils.trimmer` feature.
# • No custom plugin set.
#
# `src_component_specs` and `flt_component_specs` are like
# their bt2.TraceCollectionMessageIterator.__init__() equivalent.
#
# This function replaces the paths of `.mctf` files within the source
# component specs with the paths of their materialized trace
# directories (see _materialize_mctf_src_comp_specs()).
def convert(
    src_component_specs: Union[
        str,
        pathlib.Path,
        bt2.AutoSourceComponentSpec,
        bt2.SourceComponentSpec,
        Iterable[
            Union[
                str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec
            ]
        ],
    ],
    sink_component_spec: SinkComponentSpec,
    flt_component_specs: Optional[
        Union[bt2.FilterComponentSpec, Iterable[bt2.FilterComponentSpec]]
    ] = None,
    mip_version: Optional[int] = None,
) -> None:
    _logger.info("btu.convert():")

    src_component_specs = _materialize_mctf_src_comp_specs(src_component_specs)

    # Convert strings and paths to `AutoSourceComponentSpec`
    src_component_specs = [
        (
            bt2.AutoSourceComponentSpec(spec)
            if isinstance(spec, (str, pathlib.Path))
            else spec
        )
        for spec in src_component_specs
    ]

    # Normalize `flt_component_specs` to a list
    if isinstance(flt_component_specs, bt2.ComponentSpec):
        flt_component_specs = [flt_component_specs]

    if flt_component_specs is None:
        flt_component_specs = []

    # Combine all source component specs
    all_src_component_specs = [
        spec for spec in src_component_specs if type(spec) is bt2.ComponentSpec
    ] + bt2.source_component_specs_from_auto_source_component_specs(
        [
            spec
            for spec in src_component_specs
            if type(spec) is bt2.AutoSourceComponentSpec
        ],
        plugin_set(),
    )

    # Validate filter component specs and convert to list
    flt_component_specs = list(flt_component_specs)

    for comp_spec in flt_component_specs:
        assert isinstance(comp_spec, bt2.ComponentSpec)

    # Log source component specs
    _logger.info(f"  Source component specs ({len(all_src_component_specs)})")

    for comp_spec in all_src_component_specs:
        _log_comp_spec(comp_spec, 4)

    # Log filter component specs
    _logger.info(f"  Filter component specs ({len(flt_component_specs)})")

    for comp_spec in flt_component_specs:
        _log_comp_spec(comp_spec, 4)

    # Log sink component spec
    _logger.info("  Sink component spec:")
    _log_comp_spec(sink_component_spec, 4)

    # State for unique component naming
    next_suffix = 1
    all_comps: List[_AnyCompT] = []

    # Compute greatest operative MIP version if not provided
    if mip_version is None:
        _logger.info("  Computing greatest operative MIP version")
        descriptors: List[bt2.ComponentDescriptor] = []

        for comp_spec in itertools.chain(
            all_src_component_specs, flt_component_specs, [sink_component_spec]
        ):
            descriptors.append(
                bt2.ComponentDescriptor(
                    comp_spec.component_class,
                    comp_spec.params,
                )
            )

        mip_version = bt2.get_greatest_operative_mip_version(descriptors)

        if mip_version is None:
            raise RuntimeError("failed to find an operative MIP version")

    # Build graph
    _logger.info(f"  Creating graph with MIP {mip_version}")
    graph = bt2.Graph(mip_version)

    # Create muxer
    _logger.info("  Instantiating `flt.utils.muxer` as component `muxer`")
    muxer_comp = graph.add_component(
        plugin_by_name("utils").filter_component_classes["muxer"], "muxer"
    )
    all_comps.append(muxer_comp)

    # Track the last output port and its component in the chain
    last_out_port = muxer_comp.output_ports["out"]
    last_out_comp = muxer_comp

    # Create filter components (chained)
    for comp_spec in flt_component_specs:
        flt_comp, next_suffix = _create_comp(graph, comp_spec, all_comps, next_suffix)
        out_port = list(flt_comp.output_ports.values())[0]
        in_port = list(flt_comp.input_ports.values())[0]
        _connect_ports(graph, last_out_port, last_out_comp, in_port, flt_comp)
        last_out_port = out_port
        last_out_comp = flt_comp

    # Create source components
    src_comps: List[bt2.GenericSourceComponentConst] = []

    for comp_spec in all_src_component_specs:
        src_comp, next_suffix = _create_comp(graph, comp_spec, all_comps, next_suffix)
        src_comps.append(src_comp)

    # Connect source output ports to muxer input ports
    for src_comp in src_comps:
        for out_port in src_comp.output_ports.values():
            muxer_in_port = _get_free_muxer_input_port(muxer_comp)
            assert muxer_in_port is not None
            _connect_ports(graph, out_port, src_comp, muxer_in_port, muxer_comp)

    # Create sink component and connect it
    sink_comp, next_suffix = _create_comp(
        graph, sink_component_spec, all_comps, next_suffix
    )
    sink_in_port = list(sink_comp.input_ports.values())[0]
    _connect_ports(graph, last_out_port, last_out_comp, sink_in_port, sink_comp)

    # Run graph to completion, retrying on `bt2.TryAgain` (like the
    # CLI does).
    _logger.info("  Running graph")

    while True:
        try:
            graph.run()
            break
        except bt2.TryAgain:
            _logger.debug("  Got `bt2.TryAgain`: sleeping 0.1 s")
            time.sleep(0.1)

    _logger.info("  Graph completed")


# Asserts that the output `output` matches the expectation `expect`,
# both stripped of leading/trailing whitespace.
#
# `expect` is either:
#
# • A `pathlib.Path` object (expectation file path).
# • A string (dedented before comparison).
#
# If `expect` is a path, `output` doesn't match it, and the
# `BT_TESTS_WRITE_EXPECTED` environment variable is `1`, then this
# function writes `output` to the expectation file before failing.
def assert_output_matches(output: str, expect: Union[pathlib.Path, str]) -> None:
    output = output.strip()

    if isinstance(expect, pathlib.Path):
        expected = expect.read_text(encoding="utf-8").strip()
    else:
        expected = textwrap.dedent(expect).strip()

    if (
        output != expected
        and isinstance(expect, pathlib.Path)
        and os.environ.get("BT_TESTS_WRITE_EXPECTED") == "1"
    ):
        expect.write_text(f"{output}\n", encoding="utf-8")

    assert output == expected


if typing.TYPE_CHECKING:
    # `typing.TypedDict` requires Python 3.8, which only static type
    # checkers may assume.

    # Initialization parameters of a `sink.text.details` component,
    # except `color` and `path`.
    DetailsParams = typing.TypedDict(
        "DetailsParams",
        {
            "compact": bool,
            "with-data": bool,
            "with-metadata": bool,
            "with-stream-class-name": bool,
            "with-stream-class-namespace": bool,
            "with-stream-name": bool,
            "with-time": bool,
            "with-trace-name": bool,
            "with-uid": bool,
            "with-uuid": bool,
        },
        total=False,
    )


# Runs a graph with `sink.text.details` using convert() and returns the
# output of this component, stripped of leading/trailing whitespace.
#
# `src_component_specs` and `flt_component_specs` are like
# their convert() equivalent.
#
# The `sink.text.details` component receives its `color` initialization
# parameter set to `never`.
#
# `details_params` is an optional dictionary of initialization
# parameters to pass to the `sink.text.details` component.
#
# `mip_version` is like its convert() equivalent.
def convert_sink_text_details(
    src_component_specs: Union[
        str,
        pathlib.Path,
        bt2.AutoSourceComponentSpec,
        bt2.SourceComponentSpec,
        Iterable[
            Union[
                str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec
            ]
        ],
    ],
    flt_component_specs: Optional[
        Union[bt2.FilterComponentSpec, Iterable[bt2.FilterComponentSpec]]
    ] = None,
    details_params: Optional["DetailsParams"] = None,
    mip_version: Optional[int] = None,
) -> str:
    if details_params is None:
        details_params = {}

    with tempfile.TemporaryDirectory(prefix="bt-test-sink.text.details-") as temp_dir:
        # Output file path
        temp_path = pathlib.Path(temp_dir) / "output.txt"

        # Add the path to the details params
        full_params: Dict[str, Any] = {**details_params}
        full_params["path"] = str(temp_path)
        full_params["color"] = "never"

        # Create sink component spec
        sink_spec = SinkComponentSpec(
            plugin_by_name("text").sink_component_classes["details"], full_params
        )

        # Run the conversion
        convert(
            src_component_specs,
            sink_spec,
            flt_component_specs,
            mip_version=mip_version,
        )

        # Read the output
        return temp_path.read_text(encoding="utf-8").strip()


# Runs a graph with `sink.text.details` using
# convert_sink_text_details() and compares the output to the expectation
# `expect`.
#
# `src_component_specs`, `flt_component_specs`, `details_params`, and
# `mip_version` are like their convert_sink_text_details() equivalent.
#
# `expect` is like its assert_output_matches() equivalent.
#
# The `sink.text.details` component receives its `color` initialization
# parameter set to `never`, therefore the expectation string must not
# contain terminal color codes.
#
# This function asserts that the output matches the expectation with
# assert_output_matches().
def convert_sink_text_details_test(
    src_component_specs: Union[
        str,
        pathlib.Path,
        bt2.AutoSourceComponentSpec,
        bt2.SourceComponentSpec,
        Iterable[
            Union[
                str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec
            ]
        ],
    ],
    expect: Union[pathlib.Path, str],
    flt_component_specs: Optional[
        Union[bt2.FilterComponentSpec, Iterable[bt2.FilterComponentSpec]]
    ] = None,
    details_params: Optional["DetailsParams"] = None,
    mip_version: Optional[int] = None,
) -> None:
    assert_output_matches(
        convert_sink_text_details(
            src_component_specs, flt_component_specs, details_params, mip_version
        ),
        expect,
    )


# Result of materialize_mctf().
class MaterializedMctf(NamedTuple):
    # Materialized CTF trace directory
    path: pathlib.Path

    # Non-CTF parts of the `.mctf` file (see mctf.generate()), keyed by
    # header info
    non_ctf_parts: Dict[str, moultipart.Part]


# Base directory of materialized `.mctf` files (see
# set_mctf_cache_dir()).
_mctf_cache_dir: Optional[pathlib.Path] = None

# Materialized `.mctf` files, keyed by absolute `.mctf` file path.
_mctf_cache: Dict[pathlib.Path, MaterializedMctf] = {}

# Counter to create a unique subdirectory of `_mctf_cache_dir` per
# materialized `.mctf` file.
_mctf_counter = itertools.count()


# Sets the base directory in which materialize_mctf() materializes
# `.mctf` files to `path`, clearing the cache.
#
# Without a call to this function, materialize_mctf() creates a
# temporary base directory on first use and removes it at exit.
def set_mctf_cache_dir(path: pathlib.Path) -> None:
    global _mctf_cache_dir

    _mctf_cache_dir = path
    _mctf_cache.clear()


# Returns the base directory of materialized `.mctf` files, creating a
# temporary one if needed.
def _effective_mctf_cache_dir() -> pathlib.Path:
    global _mctf_cache_dir

    if _mctf_cache_dir is None:
        _mctf_cache_dir = pathlib.Path(tempfile.mkdtemp(prefix="bt-tests-mctf-cache-"))
        atexit.register(shutil.rmtree, _mctf_cache_dir, ignore_errors=True)

    return _mctf_cache_dir


# Materializes the `.mctf` file `path` into a CTF trace directory and
# returns a `MaterializedMctf` named tuple.
#
# The materialized trace directory is `BASE/N/STEM`, where `BASE` is
# the base directory (see set_mctf_cache_dir()), `N` is unique to
# `path`, and `STEM` is the stem of `path`, therefore the parent
# directory of the trace directory contains only this trace.
#
# Materializes a given `.mctf` file only once per base directory.
def materialize_mctf(path: Union[str, pathlib.Path]) -> MaterializedMctf:
    import mctf

    abs_path = pathlib.Path(path).resolve()

    assert abs_path.is_file() and abs_path.suffix == ".mctf", (
        f"`{path}` isn't a `.mctf` file"
    )

    if abs_path in _mctf_cache:
        return _mctf_cache[abs_path]

    out_dir = _effective_mctf_cache_dir() / f"{next(_mctf_counter):08d}" / abs_path.stem
    _logger.info(f"Materializing `.mctf` file `{abs_path}` to `{out_dir}`")
    non_ctf_parts = mctf.generate(abs_path, out_dir, False)
    _mctf_cache[abs_path] = MaterializedMctf(path=out_dir, non_ctf_parts=non_ctf_parts)
    return _mctf_cache[abs_path]


# Builds a `bt2.TraceCollectionMessageIterator` with
# `src_component_specs` and `flt_component_specs`, collects all the
# event messages until the end, and returns the list.
#
# Like with convert(), `src_component_specs` may contain paths of
# `.mctf` files (see _materialize_mctf_src_comp_specs()).
def tcmi_events(
    src_component_specs: Union[
        str,
        pathlib.Path,
        bt2.AutoSourceComponentSpec,
        bt2.SourceComponentSpec,
        Iterable[
            Union[
                str, pathlib.Path, bt2.AutoSourceComponentSpec, bt2.SourceComponentSpec
            ]
        ],
    ],
    flt_component_specs: Union[
        None, bt2.FilterComponentSpec, Iterable[bt2.FilterComponentSpec]
    ] = None,
) -> List[bt2.EventConst]:
    _logger.info("btu.tcmi_events():")

    msgs = bt2.TraceCollectionMessageIterator(
        _materialize_mctf_src_comp_specs(src_component_specs),
        flt_component_specs,
        plugin_set=plugin_set(),
    )

    return [m.event for m in msgs if isinstance(m, bt2.EventMessageConst)]


# Returns whether or not the time zone database of GLib has the time
# zone identifier `tz_id`.
#
# Like GLib:
#
# On Windows:
#     Looks for the time zone `tz_id` (for example,
#     `Eastern Standard Time`) within the registry.
#
# Otherwise:
#     Looks for the `tz_id` file (for example, `America/Toronto`) within
#     the `TZDIR` directory, if set, or within `/usr/share/zoneinfo`
#     otherwise.
def zoneinfo_has(tz_id: str) -> bool:
    if sys.platform == "win32":
        import winreg

        try:
            with winreg.OpenKey(
                winreg.HKEY_LOCAL_MACHINE,
                f"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones\\{tz_id}",
            ):
                return True
        except OSError:
            return False

    tzdir = os.environ.get("TZDIR") or "/usr/share/zoneinfo"
    return (pathlib.Path(tzdir) / tz_id).is_file()


# Returns a pytest mark which skips a test unless the time zone database
# has all the time zone identifiers `tz_ids`.
def needs_zoneinfo(*tz_ids: str) -> pytest.MarkDecorator:
    return pytest.mark.skipif(
        not all(zoneinfo_has(tz_id) for tz_id in tz_ids),
        reason=f"time zone database lacks {', '.join(tz_ids)}",
    )


# Returns a context manager which expects (through pytest.raises()) its
# body to raise a `bt2.Error` exception of which, for each message of
# `expected_msgs`, at least one error cause message contains it.
#
# If `first_only` is true, then only considers the first error cause
# (index 0, most specific) of the exception.
#
# The context manager yields the `pytest.ExceptionInfo` object of the
# expected exception.
@contextlib.contextmanager
def raises_bt2_error_with_causes(
    *expected_msgs: str,
    first_only: bool = False,
) -> Generator[pytest.ExceptionInfo[bt2.Error], None, None]:
    __tracebackhide__ = True

    with pytest.raises(bt2.Error) as exc_info:
        yield exc_info

    msgs = [cause.message for cause in exc_info.value]
    searched_msgs = msgs[:1] if first_only else msgs

    for expected_msg in expected_msgs:
        if not any(expected_msg in msg for msg in searched_msgs):
            what = (
                "First error cause message doesn't contain"
                if first_only
                else "No error cause message contains"
            )
            pytest.fail(f"{what} `{expected_msg}`: causes={msgs}")


_ClassFixtureRetT = typing.TypeVar("_ClassFixtureRetT")


# Decorator which makes the method `func` a class-scoped fixture.
#
# Name the first parameter of `func` `cls` and only use it to access
# class attributes, because its value depends on the pytest version:
#
# Before pytest 9.1:
#     A test class instance.
#
#     Those pytest versions don't support class method fixtures.
#
# pytest 9.1 and later:
#     The test class.
#
#     Those pytest versions deprecate instance method fixtures: a
#     class-scoped fixture must be a class method.
#
# Typical usage:
#
#     @btu.class_fixture
#     def raw_val(cls):
#         ...
def class_fixture(
    func: typing.Callable[..., _ClassFixtureRetT],
) -> typing.Callable[..., _ClassFixtureRetT]:
    if pytest.version_tuple >= (9, 1):
        return pytest.fixture(scope="class")(typing.cast(Any, classmethod(func)))

    return pytest.fixture(scope="class")(func)
