# SPDX-License-Identifier: GPL-2.0-only
# Copyright (C) 2019-2026 EfficiOS Inc.

import bt2
import utils
import pytest


@pytest.fixture
def sc(def_tc):
    return def_tc.create_stream_class(assigns_automatic_event_class_id=True)


# Creates an event class of the stream class `sc` with `ec_kwargs`,
# makes an event message of this event class go through a graph, and
# returns the (const) class of the event of this message.
def _create_const_ec(sc, **ec_kwargs):
    tc = sc.trace_class
    ec = sc.create_event_class(**ec_kwargs)

    class MyIter(bt2.UserMessageIterator):
        def __init__(self, config, self_port_output):
            self._msgs = self._gen_msgs(ec, tc().create_stream(sc))

        def _gen_msgs(self, ec, stream):
            yield self._create_stream_beginning_message(stream)
            yield self._create_event_message(ec, stream)

        def __next__(self):
            return next(self._msgs)

    class MySrc(bt2.UserSourceComponent, message_iterator_class=MyIter):
        def __init__(self, config, params, obj):
            self._add_output_port("out", params)

    graph = bt2.Graph(tc.graph_mip_version)
    src_comp = graph.add_component(MySrc, "my_source", None)
    msg_iter = utils.TestOutputPortMessageIterator(graph, src_comp.output_ports["out"])

    # Ignore first message (stream beginning)
    next(msg_iter)
    ec = next(msg_iter).event.cls
    assert type(ec) is bt2.EventClassConst
    return ec


@pytest.fixture
def const_ec(def_tc, sc):
    return _create_const_ec(
        sc,
        payload_field_class=def_tc.create_structure_field_class(),
        specific_context_field_class=def_tc.create_structure_field_class(),
    )


def test_create_def(sc, mip_version):
    ec = sc.create_event_class()
    assert type(ec) is bt2.EventClass
    assert ec.name is None
    assert type(ec.id) is int
    assert ec.specific_context_field_class is None
    assert ec.payload_field_class is None
    assert ec.emf_uri is None
    assert ec.log_level is None
    assert len(ec.user_attributes) == 0

    if mip_version >= 1:
        assert ec.namespace is None
        assert ec.uid is None


@pytest.mark.mip_versions(min=1)
def test_create_namespace(sc):
    assert sc.create_event_class(namespace="ze-ns").namespace == "ze-ns"


@pytest.mark.mip_versions(min=1)
def test_create_uid(sc):
    assert sc.create_event_class(uid="ze-uid").uid == "ze-uid"


@pytest.mark.mip_versions(min=1)
def test_const_namespace_uid(sc):
    ec = _create_const_ec(sc, namespace="ze-ns", uid="ze-uid")
    assert ec.namespace == "ze-ns"
    assert ec.uid == "ze-uid"


@pytest.mark.mip_versions(min=1)
def test_create_invalid_namespace(sc):
    with pytest.raises(TypeError, match="'int' is not a 'str' object"):
        sc.create_event_class(namespace=17)

    assert len(sc) == 0


@pytest.mark.mip_versions(min=1)
def test_create_invalid_uid(sc):
    with pytest.raises(TypeError, match="'int' is not a 'str' object"):
        sc.create_event_class(uid=17)

    assert len(sc) == 0


@pytest.mark.mip_versions(0)
def test_namespace_uid_mip0(def_tc, sc):
    with utils.raises_mip_unavail("Event class namespace", "≥ 1", def_tc):
        sc.create_event_class(namespace="ze-ns")

    with utils.raises_mip_unavail("Event class UID", "≥ 1", def_tc):
        sc.create_event_class(uid="ze-uid")

    assert len(sc) == 0
    ec = sc.create_event_class()

    with utils.raises_mip_unavail("Event class namespace", "≥ 1", def_tc):
        ec.namespace

    with utils.raises_mip_unavail("Event class UID", "≥ 1", def_tc):
        ec.uid


def test_create_invalid_id(def_tc):
    sc = def_tc.create_stream_class(assigns_automatic_event_class_id=False)

    with pytest.raises(TypeError):
        sc.create_event_class(id="lel")

    assert len(sc) == 0


def test_create_specific_context_field_class(def_tc, sc):
    fc = def_tc.create_structure_field_class()
    ec = sc.create_event_class(specific_context_field_class=fc)
    assert ec.specific_context_field_class.addr == fc.addr
    assert type(ec.specific_context_field_class) is bt2.StructureFieldClass


def test_const_create_specific_context_field_class(const_ec):
    assert type(const_ec.specific_context_field_class) is bt2.StructureFieldClassConst


def test_create_invalid_specific_context_field_class(sc):
    with pytest.raises(TypeError):
        sc.create_event_class(specific_context_field_class="lel")

    assert len(sc) == 0


def test_create_payload_field_class(def_tc, sc):
    fc = def_tc.create_structure_field_class()
    ec = sc.create_event_class(payload_field_class=fc)
    assert ec.payload_field_class.addr == fc.addr
    assert type(ec.payload_field_class) is bt2.StructureFieldClass


def test_const_create_payload_field_class(const_ec):
    assert type(const_ec.payload_field_class) is bt2.StructureFieldClassConst


def test_create_invalid_payload_field_class(sc):
    with pytest.raises(TypeError):
        sc.create_event_class(payload_field_class="lel")

    assert len(sc) == 0


def test_create_name(sc):
    ec = sc.create_event_class(name="viande à chien")
    assert ec.name == "viande à chien"


def test_create_invalid_name(sc):
    with pytest.raises(TypeError):
        sc.create_event_class(name=2)

    assert len(sc) == 0


def test_emf_uri(sc):
    ec = sc.create_event_class(emf_uri="salut")
    assert ec.emf_uri == "salut"


def test_create_invalid_emf_uri(sc):
    with pytest.raises(TypeError):
        sc.create_event_class(emf_uri=23)

    assert len(sc) == 0


def test_create_log_level(sc):
    ec = sc.create_event_class(log_level=bt2.EventClassLogLevel.EMERGENCY)
    assert ec.log_level == bt2.EventClassLogLevel.EMERGENCY


def test_create_invalid_log_level(sc):
    with pytest.raises(ValueError):
        sc.create_event_class(log_level="zoom")

    assert len(sc) == 0


def test_create_user_attrs(sc):
    ec = sc.create_event_class(user_attributes={"salut": 23})
    assert ec.user_attributes == {"salut": 23}
    assert type(ec.user_attributes) is bt2.MapValue


def test_const_create_user_attrs(const_ec):
    assert type(const_ec.user_attributes) is bt2.MapValueConst


def test_create_invalid_user_attrs(sc):
    with pytest.raises(TypeError):
        sc.create_event_class(user_attributes=object())

    assert len(sc) == 0


def test_create_invalid_user_attrs_value_type(sc):
    with pytest.raises(TypeError):
        sc.create_event_class(user_attributes=23)

    assert len(sc) == 0


def test_stream_class(sc):
    ec = sc.create_event_class()
    assert ec.stream_class.addr == sc.addr
    assert type(ec.stream_class) is bt2.StreamClass


def test_const_stream_class(const_ec):
    assert type(const_ec.stream_class) is bt2.StreamClassConst
