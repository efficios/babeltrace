/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2016 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 *
 * Trace IR Reference Count test
 */

#include <cstdint>
#include <optional>
#include <utility>

#include <babeltrace2-ctf-writer/clock.h>
#include <babeltrace2-ctf-writer/event-fields.h>
#include <babeltrace2-ctf-writer/event-types.h>
#include <babeltrace2-ctf-writer/event.h>
#include <babeltrace2-ctf-writer/stream-class.h>
#include <babeltrace2-ctf-writer/stream.h>
#include <babeltrace2-ctf-writer/trace.h>
#include <babeltrace2-ctf-writer/writer.h>

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2/trace-ir.hpp"

/* clang-format off */
extern "C" {

#include "common.h"
#include "common/object-struct.h"

}
/* clang-format on */

#include "catch2/catch_test_macros.hpp"
#include "utils/run-in.hpp"

namespace {

unsigned long long getRefCount(const void * const obj)
{
    return static_cast<const bt_object *>(obj)->ref_count;
}

template <typename LibObjT>
unsigned long long getRefCount(const bt2::BorrowedObject<LibObjT> obj)
{
    return getRefCount(obj.libObjPtr());
}

bt2::StructureFieldClass::Shared createIntegerStruct(const bt2::TraceClass tc)
{
    const auto structure = tc.createStructureFieldClass();

    structure->appendMember("payload_8", *tc.createUnsignedIntegerFieldClass());
    structure->appendMember("payload_16", *tc.createUnsignedIntegerFieldClass());
    structure->appendMember("payload_32", *tc.createUnsignedIntegerFieldClass());
    return structure;
}

bt2::EventClass::Shared createSimpleEc(const bt2::StreamClass sc, const char * const name)
{
    const auto event = sc.createEventClass();

    event->name(name);
    event->payloadFieldClass(*createIntegerStruct(sc.traceClass()));
    return event;
}

bt2::EventClass::Shared createComplexEc(const bt2::StreamClass sc, const char * const name)
{
    const auto tc = sc.traceClass();
    const auto event = sc.createEventClass();

    event->name(name);

    const auto outerStruct = createIntegerStruct(tc);

    outerStruct->appendMember("payload_struct", *createIntegerStruct(tc));
    event->payloadFieldClass(*outerStruct);
    return event;
}

void createSc1(const bt2::TraceClass tc)
{
    const auto sc = tc.createStreamClass();

    sc->name("sc1");

    {
        const auto ec = createComplexEc(*sc, "ec1");

        REQUIRE(ec->streamClass().libObjPtr() == sc->libObjPtr());
    }

    {
        const auto ec = createSimpleEc(*sc, "ec2");

        REQUIRE(ec->streamClass().libObjPtr() == sc->libObjPtr());
    }
}

void createSc2(const bt2::TraceClass tc)
{
    const auto sc = tc.createStreamClass();

    sc->name("sc2");

    const auto ec = createSimpleEc(*sc, "ec3");

    REQUIRE(ec->streamClass().libObjPtr() == sc->libObjPtr());
}

bt2::TraceClass::Shared createTc1(const bt2::SelfComponent selfComp)
{
    const auto tc = selfComp.createTraceClass();

    createSc1(*tc);
    createSc2(*tc);
    return tc;
}

void testExampleScenario(const bt2::SelfComponent selfComp)
{
    bt_trace_class *weakTc1 = nullptr;
    bt_stream_class *weakSc1 = nullptr, *weakSc2 = nullptr;
    bt_event_class *weakEc1 = nullptr, *weakEc2 = nullptr, *weakEc3 = nullptr;

    struct User final
    {
        std::optional<bt2::TraceClass::Shared> tc;
        std::optional<bt2::StreamClass::Shared> sc;
        std::optional<bt2::EventClass::Shared> ec;
    };

    User userA, userB, userC;

    /* The only reference which exists at this point is on TC1 */
    {
        const auto tc1 = createTc1(selfComp);

        REQUIRE(tc1);

        /* Initialize weak refs */
        weakTc1 = tc1->libObjPtr();

        const auto sc1 = (*tc1)[0];
        const auto sc2 = (*tc1)[1];

        weakSc1 = sc1.libObjPtr();
        weakSc2 = sc2.libObjPtr();
        weakEc1 = sc1[0].libObjPtr();
        weakEc2 = sc1[1].libObjPtr();
        weakEc3 = sc2[0].libObjPtr();

        CHECK(getRefCount(weakSc1) == 0);
        CHECK(getRefCount(weakSc2) == 0);
        CHECK(getRefCount(weakEc1) == 0);
        CHECK(getRefCount(weakEc2) == 0);
        CHECK(getRefCount(weakEc3) == 0);

        /* User A has ownership of the trace */
        userA.tc = bt2::toShared(*tc1);
    }

    CHECK(getRefCount(**userA.tc) == 1);

    /* User A acquires a reference to SC2 from TC1 */
    {
        userA.sc = bt2::toShared((**userA.tc)[1]);
        REQUIRE(userA.sc);
        CHECK(getRefCount(weakTc1) == 2);
        CHECK(getRefCount(weakSc2) == 1);
    }

    /* User A acquires a reference to EC3 from SC2 */
    {
        userA.ec = bt2::toShared((**userA.sc)[0]);
        REQUIRE(userA.ec);
        CHECK(getRefCount(weakTc1) == 2);
        CHECK(getRefCount(weakSc2) == 2);
        CHECK(getRefCount(weakEc3) == 1);
    }

    /* User A releases its reference to SC2 */
    {
        INFO("User A releases SC2");
        userA.sc.reset();
        CHECK(getRefCount(weakTc1) == 2);
        CHECK(getRefCount(weakSc2) == 1);
        CHECK(getRefCount(weakEc3) == 1);
    }

    /* User A releases its reference to TC1 */
    {
        INFO("User A releases TC1");
        userA.tc.reset();
        /*
         * We keep the pointer to TC1 around to validate its reference
         * count.
         */
        CHECK(getRefCount(weakTc1) == 1);
        CHECK(getRefCount(weakSc2) == 1);
        CHECK(getRefCount(weakEc3) == 1);
    }

    /* User B acquires a reference to SC1 */
    {
        INFO("User B acquires a reference to SC1");
        userB.sc = bt2::toShared(bt2::StreamClass {weakSc1});
        CHECK(getRefCount(weakTc1) == 2);
        CHECK(getRefCount(weakSc1) == 1);
    }

    /* User C acquires a reference to EC1 */
    {
        INFO("User C acquires a reference to EC1");
        userC.ec = bt2::toShared((**userB.sc)[0]);
        CHECK(getRefCount(weakEc1) == 1);
        CHECK(getRefCount(weakSc1) == 2);
    }

    /* User A releases its reference on EC3 */
    {
        INFO("User A releases its reference on EC3");
        userA.ec.reset();
        CHECK(getRefCount(weakEc3) == 0);
        CHECK(getRefCount(weakSc2) == 0);
        CHECK(getRefCount(weakTc1) == 1);
    }

    /* User B releases its reference on SC1 */
    {
        INFO("User B releases its reference on SC1");
        userB.sc.reset();
        CHECK(getRefCount(weakSc1) == 1);
    }

    /*
     * User C is the sole owner of an object and is keeping the whole
     * trace hierarchy "alive" by holding a reference to EC1.
     */
    CHECK(getRefCount(weakTc1) == 1);
    CHECK(getRefCount(weakSc1) == 1);
    CHECK(getRefCount(weakSc2) == 0);
    CHECK(getRefCount(weakEc1) == 1);
    CHECK(getRefCount(weakEc2) == 0);
    CHECK(getRefCount(weakEc3) == 0);
}

class TestRunIn final : public RunIn
{
    void onCompInit(const bt2::SelfComponent self) override
    {
        testExampleScenario(self);
    }
};

} /* namespace */

TEST_CASE("Trace IR reference counting")
{
    TestRunIn testRunIn;

    runIn(testRunIn, 0);
}

namespace {

/*
 * "Run in" class to test the library objects which get a reference on
 * a parented trace IR object (stream, stream class, or event class) on
 * which the user doesn't hold any reference (the reference count of the
 * object is zero: it's only reachable through its parent).
 *
 * Such a library object must keep the parented object, and therefore
 * its parent, alive, and release both when it's destroyed.
 *
 * This exercises all the internal sites of the library which get a
 * reference on a stream, a stream class, or an event class, to make
 * sure they consider the parent of the object.
 */
class NoUserRefRunIn final : public RunIn
{
    void onCompInit(const bt2::SelfComponent self) override
    {
        const auto tc = self.createTraceClass();

        /*
         * First stream class: doesn't support packets, supports
         * discarded events, and has one event class.
         *
         * Second stream class: supports packets.
         *
         * We don't keep any stream class or event class reference.
         */
        {
            const auto sc = tc->createStreamClass();

            sc->supportsDiscardedEvents(true, false);
            sc->createEventClass();
        }

        tc->createStreamClass()->supportsPackets(true, false, false);

        /* Keep a single trace reference */
        _mTrace = tc->instantiate();

        /* Create one stream per stream class, without keeping a reference */
        for (std::uint64_t i = 0; i < tc->length(); ++i) {
            INFO("Stream of stream class at index " << i);

            const auto sc = (*tc)[i];
            const auto tcRefCountBefore = getRefCount(*tc);

            REQUIRE(getRefCount(sc) == 0);
            sc.instantiate(**_mTrace);

            /*
             * The stream keeps its class, and therefore the trace
             * class, alive.
             */
            CHECK(getRefCount(sc) == 1);
            CHECK(getRefCount(*tc) == tcRefCountBefore + 1);
        }
    }

    void onMsgIterNext(bt2::SelfMessageIterator self, bt2::ConstMessageArray&) override
    {
        const auto trace = **_mTrace;
        const auto stream = trace[0];
        const auto streamWithPackets = trace[1];

        REQUIRE(getRefCount(trace) == 1);
        REQUIRE(getRefCount(stream) == 0);
        REQUIRE(getRefCount(streamWithPackets) == 0);

        /*
         * Checks that `obj` keeps `objStream`, and therefore the trace,
         * alive, then releases `obj` and checks that only our own trace
         * reference remains.
         */
        const auto checkStreamRefs = [&trace](auto obj, const bt2::Stream objStream) {
            CHECK(getRefCount(objStream) == 1);
            CHECK(getRefCount(trace) == 2);

            obj.reset();

            CHECK(getRefCount(objStream) == 0);
            CHECK(getRefCount(trace) == 1);
        };

        SECTION("Stream beginning message")
        {
            checkStreamRefs(self.createStreamBeginningMessage(stream), stream);
        }

        SECTION("Discarded events message")
        {
            checkStreamRefs(self.createDiscardedEventsMessage(stream), stream);
        }

        SECTION("New packet")
        {
            checkStreamRefs(streamWithPackets.createPacket(), streamWithPackets);
        }

        SECTION("Recycled packet")
        {
            /* Create and release a first packet so that the next one is recycled */
            streamWithPackets.createPacket();
            checkStreamRefs(streamWithPackets.createPacket(), streamWithPackets);
        }

        SECTION("Event message")
        {
            /* An event also gets a reference on its class */
            const auto sc = stream.cls();
            const auto ec = sc[0];

            REQUIRE(getRefCount(ec) == 0);
            REQUIRE(getRefCount(sc) == 1);

            auto msg = self.createEventMessage(ec, stream);

            /* The event keeps its class, and therefore the stream class, alive */
            CHECK(getRefCount(ec) == 1);
            CHECK(getRefCount(sc) == 2);

            checkStreamRefs(std::move(msg), stream);

            /* Only the stream class reference of the stream must remain */
            CHECK(getRefCount(ec) == 0);
            CHECK(getRefCount(sc) == 1);
        }
    }

    std::optional<bt2::Trace::Shared> _mTrace;
};

} /* namespace */

TEST_CASE("Objects using a parented trace IR object without a user reference")
{
    NoUserRefRunIn testRunIn;

    runIn(testRunIn, 0);
}

namespace {

/*
 * "Run in" class to test setting a property of a trace IR object to its
 * current value, borrowed from the object itself, when this object
 * holds the only reference on the value.
 *
 * The setter must not destroy the value by putting the current
 * reference before getting the new one.
 */
class SetCurValRunIn final : public RunIn
{
    void onCompInit(const bt2::SelfComponent self) override
    {
        /*
         * Sets the user attributes of `obj` to its current ones and
         * checks that `obj` still holds the only reference on them.
         */
        const auto checkUserAttrs = [](const auto obj) {
            REQUIRE(getRefCount(obj.userAttributes()) == 1);
            obj.userAttributes(obj.userAttributes());
            CHECK(getRefCount(obj.userAttributes()) == 1);
        };

        /*
         * Each section creates the objects it needs, other than the
         * trace class, so that nothing freezes the object under test
         * before the section sets its property: creating a stream class
         * freezes its trace class, creating an event class or a stream
         * freezes its stream class, and so on.
         */
        const auto tc = self.createTraceClass();

        SECTION("Trace class user attributes")
        {
            checkUserAttrs(*tc);
        }

        SECTION("Stream class user attributes")
        {
            checkUserAttrs(*tc->createStreamClass());
        }

        SECTION("Stream class default clock class")
        {
            const auto sc = tc->createStreamClass();

            /* The stream class holds the only clock class reference */
            sc->defaultClockClass(*self.createClockClass());
            REQUIRE(getRefCount(*sc->defaultClockClass()) == 1);
            sc->defaultClockClass(*sc->defaultClockClass());
            CHECK(getRefCount(*sc->defaultClockClass()) == 1);
        }

        SECTION("Event class user attributes")
        {
            const auto sc = tc->createStreamClass();

            checkUserAttrs(*sc->createEventClass());
        }

        SECTION("Clock class user attributes")
        {
            checkUserAttrs(*self.createClockClass());
        }

        SECTION("Field class user attributes")
        {
            checkUserAttrs(*tc->createUnsignedIntegerFieldClass());
        }

        SECTION("Structure field class member user attributes")
        {
            const auto structFc = tc->createStructureFieldClass();

            structFc->appendMember("member", *tc->createUnsignedIntegerFieldClass());
            checkUserAttrs((*structFc)[0]);
        }

        SECTION("Trace user attributes")
        {
            checkUserAttrs(*tc->instantiate());
        }

        SECTION("Stream user attributes")
        {
            const auto sc = tc->createStreamClass();
            const auto trace = tc->instantiate();

            checkUserAttrs(*sc->instantiate(*trace));
        }
    }
};

} /* namespace */

TEST_CASE("Setting a trace IR object property to its current value")
{
    SetCurValRunIn testRunIn;

    runIn(testRunIn, 0);
}

namespace {

/*
 * Unsigned integer members of the event payload of the
 * "CTF writer user" test case.
 */
struct WriterIntegerMember final
{
    const char *name;
    unsigned int size;
    std::uint64_t val;
};

constexpr WriterIntegerMember writerIntegerMembers[] = {
    {"payload_8", 8, 10},
    {"payload_16", 16, 20},
    {"payload_32", 32, 30},
};

bt_ctf_field_type *createWriterIntegerStruct()
{
    const auto structure = bt_ctf_field_type_structure_create();

    REQUIRE(structure);

    for (const auto& member : writerIntegerMembers) {
        auto ft = bt_ctf_field_type_integer_create(member.size);

        REQUIRE(ft);
        REQUIRE(bt_ctf_field_type_structure_add_field(structure, ft, member.name) == 0);
        BT_CTF_OBJECT_PUT_REF_AND_RESET(ft);
    }

    return structure;
}

} /* namespace */

TEST_CASE("CTF writer user")
{
    const auto tracePath = g_build_filename(g_get_tmp_dir(), "ctfwriter_XXXXXX", NULL);

    REQUIRE(g_mkdtemp(tracePath));

    auto writer = bt_ctf_writer_create(tracePath);

    REQUIRE(writer);
    REQUIRE(bt_ctf_writer_set_byte_order(writer, BT_CTF_BYTE_ORDER_LITTLE_ENDIAN) == 0);

    auto tc = bt_ctf_writer_get_trace(writer);

    REQUIRE(tc);

    auto sc = bt_ctf_stream_class_create("sc");

    REQUIRE(sc);

    {
        auto clock = bt_ctf_clock_create("the_clock");

        REQUIRE(clock);
        REQUIRE(bt_ctf_writer_add_clock(writer, clock) == 0);
        REQUIRE(bt_ctf_stream_class_set_clock(sc, clock) == 0);
        BT_CTF_OBJECT_PUT_REF_AND_RESET(clock);
    }

    auto stream = bt_ctf_writer_create_stream(writer, sc);

    REQUIRE(stream);

    auto ec = bt_ctf_event_class_create("ec");

    REQUIRE(ec);

    {
        auto ft = createWriterIntegerStruct();

        REQUIRE(ft);
        REQUIRE(bt_ctf_event_class_set_payload_field_type(ec, ft) == 0);
        BT_CTF_OBJECT_PUT_REF_AND_RESET(ft);
    }

    REQUIRE(bt_ctf_stream_class_add_event_class(sc, ec) == 0);

    auto event = bt_ctf_event_create(ec);

    REQUIRE(event);

    for (const auto& member : writerIntegerMembers) {
        auto field = bt_ctf_event_get_payload(event, member.name);

        REQUIRE(field);
        REQUIRE(bt_ctf_field_integer_unsigned_set_value(field, member.val) == 0);
        BT_CTF_OBJECT_PUT_REF_AND_RESET(field);
    }

    REQUIRE(bt_ctf_stream_append_event(stream, event) == 0);
    BT_CTF_OBJECT_PUT_REF_AND_RESET(event);
    BT_CTF_OBJECT_PUT_REF_AND_RESET(ec);
    BT_CTF_OBJECT_PUT_REF_AND_RESET(stream);
    BT_CTF_OBJECT_PUT_REF_AND_RESET(sc);
    BT_CTF_OBJECT_PUT_REF_AND_RESET(tc);
    BT_CTF_OBJECT_PUT_REF_AND_RESET(writer);
    recursive_rmdir(tracePath);
    g_free(tracePath);
}
