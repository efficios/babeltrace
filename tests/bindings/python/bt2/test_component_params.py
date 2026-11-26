# SPDX-License-Identifier: GPL-2.0-only
# Copyright (C) 2026 EfficiOS Inc.

# pyright: strict

# Tests of the component parameters which the `bt2` APIs taking
# component parameters accept or reject: they must all accept and
# reject the same ones.

import types
import datetime
from typing import List, Union, Callable

import bt2
import pytest
import bt_tests_utils as btu


class _DummySink(bt2.UserSinkComponent):
    def _user_consume(self):
        pass


# Passes the component parameters `params` to bt2.Graph.add_component()
# and returns the parameters which the component receives.
def _use_params_graph(params: bt2.ComponentParams):
    received_params: List[bt2.MapValueConst] = []

    class MySink(bt2.UserSinkComponent):
        def __init__(
            self,
            config: bt2.UserSinkComponentConfiguration,
            params: bt2.MapValueConst,
            obj: object,
        ):
            received_params.append(params)

        def _user_consume(self):
            pass

    bt2.Graph().add_component(MySink, "sink", params)
    assert len(received_params) == 1
    return received_params.pop()


# API taking component parameters.
class _ParamsUser:
    def __init__(
        self,
        use: Callable[[bt2.ComponentParams], object],
        none_result: object,
    ):
        self._use = use
        self._none_result = none_result

    # Passes the component parameters `params` to the API and returns
    # the resulting parameters.
    def use(self, params: bt2.ComponentParams):
        return self._use(params)

    # Resulting parameters when passing `None`.
    @property
    def none_result(self):
        return self._none_result


@pytest.fixture(
    params=[
        "comp-descr",
        "comp-spec",
        "comp-spec-name",
        "comp-spec-src-name",
        "comp-spec-flt-name",
        "auto-comp-spec",
        "graph",
    ]
)
def params_user(
    request: pytest.FixtureRequest, dmesg_comp_cls: bt2.SourceComponentClassConst
) -> _ParamsUser:
    if request.param == "comp-descr":
        return _ParamsUser(
            lambda params: bt2.ComponentDescriptor(_DummySink, params).params, None
        )
    elif request.param == "comp-spec":
        return _ParamsUser(
            lambda params: bt2.ComponentSpec(dmesg_comp_cls, params).params, None
        )
    elif request.param == "comp-spec-name":
        return _ParamsUser(
            lambda params: (
                bt2.ComponentSpec.from_named_plugin_and_component_class(
                    "text", "dmesg", params
                ).params
            ),
            None,
        )
    elif request.param == "comp-spec-src-name":
        return _ParamsUser(
            lambda params: (
                bt2.ComponentSpec.from_named_plugin_and_source_component_class(
                    "text", "dmesg", params
                ).params
            ),
            None,
        )
    elif request.param == "comp-spec-flt-name":
        return _ParamsUser(
            lambda params: (
                bt2.ComponentSpec.from_named_plugin_and_filter_component_class(
                    "utils", "muxer", params
                ).params
            ),
            None,
        )
    elif request.param == "auto-comp-spec":
        return _ParamsUser(
            lambda params: bt2.AutoSourceComponentSpec("some-input", params).params,
            None,
        )
    else:
        # A component always receives a map value: an empty one if the
        # parameters are `None`.
        assert request.param == "graph"
        return _ParamsUser(_use_params_graph, {})


@pytest.mark.parametrize(
    "create_params",
    [
        pytest.param(lambda: {"salut": 23}, id="dict"),
        pytest.param(lambda: types.MappingProxyType({"salut": 23}), id="mapping"),
        pytest.param(lambda: bt2.MapValue({"salut": 23}), id="map-value"),
        pytest.param(
            lambda: btu.create_const_value({"salut": 23}), id="const-map-value"
        ),
    ],
)
def test_valid(
    params_user: _ParamsUser, create_params: Callable[[], bt2.ComponentParams]
):
    assert params_user.use(create_params()) == {"salut": 23}


def test_none(params_user: _ParamsUser):
    assert params_user.use(None) == params_user.none_result


@pytest.mark.parametrize(
    ["params", "type_name"],
    [
        pytest.param(23, "int", id="int"),
        pytest.param([1, 2], "list", id="list"),
        pytest.param(bt2.ArrayValue([1, 2]), "ArrayValue", id="array-value"),
    ],
)
def test_not_map(params_user: _ParamsUser, params: object, type_name: str):
    with pytest.raises(
        TypeError, match=f"'{type_name}' is not a mapping or a map value object"
    ):
        params_user.use(params)  # pyright: ignore[reportArgumentType]


@pytest.mark.parametrize(
    ["params", "type_name"],
    [
        pytest.param(datetime.datetime.now(), "datetime", id="datetime"),
        pytest.param(object(), "object", id="object"),
    ],
)
def test_not_convertible(params_user: _ParamsUser, params: object, type_name: str):
    with pytest.raises(
        TypeError, match=f"cannot create value object from '{type_name}' object"
    ):
        params_user.use(params)  # pyright: ignore[reportArgumentType]


class _DummySrc(
    bt2.UserSourceComponent, message_iterator_class=bt2.UserMessageIterator
):
    pass


class _DummyFlt(
    bt2.UserFilterComponent, message_iterator_class=bt2.UserMessageIterator
):
    pass


# Source or filter component spec.
_SourceOrFilterCompSpec = Union[bt2.SourceComponentSpec, bt2.FilterComponentSpec]

# Creates a component spec from a source component class fixture.
_CreateSrcCompSpec = Callable[[bt2.SourceComponentClassConst], _SourceOrFilterCompSpec]

# Creates a component spec from a filter component class fixture.
_CreateFltCompSpec = Callable[[bt2.FilterComponentClassConst], _SourceOrFilterCompSpec]


def _src_comp_spec_param(create_comp_spec: _CreateSrcCompSpec, id: str):
    return pytest.param(create_comp_spec, id=id)


def _flt_comp_spec_param(create_comp_spec: _CreateFltCompSpec, id: str):
    return pytest.param(create_comp_spec, id=id)


# A component spec also accepts a string as its parameters when its
# component class is a source component class: the string becomes the
# single element of the `inputs` parameter.
@pytest.mark.parametrize(
    "create_comp_spec",
    [
        _src_comp_spec_param(
            lambda comp_cls: bt2.ComponentSpec(comp_cls, "a path"), "object"
        ),
        _src_comp_spec_param(
            lambda comp_cls: bt2.ComponentSpec(_DummySrc, "a path"), "user"
        ),
        _src_comp_spec_param(
            lambda comp_cls: bt2.ComponentSpec.from_named_plugin_and_component_class(
                "text", "dmesg", "a path"
            ),
            "name",
        ),
        _src_comp_spec_param(
            lambda comp_cls: (
                bt2.ComponentSpec.from_named_plugin_and_source_component_class(
                    "text", "dmesg", "a path"
                )
            ),
            "src-name",
        ),
    ],
)
def test_src_comp_spec_str(
    dmesg_comp_cls: bt2.SourceComponentClassConst,
    create_comp_spec: _CreateSrcCompSpec,
):
    assert create_comp_spec(dmesg_comp_cls).params == {"inputs": ["a path"]}


@pytest.mark.parametrize(
    "create_comp_spec",
    [
        _flt_comp_spec_param(
            lambda comp_cls: bt2.ComponentSpec(  # pyright: ignore[reportCallIssue]
                comp_cls,
                "a path",  # pyright: ignore[reportArgumentType]
            ),
            "object",
        ),
        _flt_comp_spec_param(
            lambda comp_cls: bt2.ComponentSpec(  # pyright: ignore[reportCallIssue]
                _DummyFlt,
                "a path",  # pyright: ignore[reportArgumentType]
            ),
            "user",
        ),
        _flt_comp_spec_param(
            lambda comp_cls: bt2.ComponentSpec.from_named_plugin_and_component_class(
                "utils", "muxer", "a path"
            ),
            "name",
        ),
        _flt_comp_spec_param(
            lambda comp_cls: (
                bt2.ComponentSpec.from_named_plugin_and_filter_component_class(
                    "utils",
                    "muxer",
                    "a path",  # pyright: ignore[reportArgumentType]
                )
            ),
            "flt-name",
        ),
    ],
)
def test_flt_comp_spec_str(
    muxer_comp_cls: bt2.FilterComponentClassConst,
    create_comp_spec: _CreateFltCompSpec,
):
    with pytest.raises(
        TypeError,
        match="a string `params` is only valid with a source component class",
    ):
        create_comp_spec(muxer_comp_cls)
