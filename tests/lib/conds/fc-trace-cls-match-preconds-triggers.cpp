/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS Inc.
 */

#include "cpp-common/bt2/integer-range-set.hpp"
#include "cpp-common/vendor/fmt/core.h"

#include "conds-triggers.hpp"
#include "utils.hpp"

namespace {

/*
 * Adds the field class vs. trace class match triggers of the field
 * class functions having an unsigned or signed (depending on
 * `SignednessV`) integer selector.
 */
template <bt2c::Signedness SignednessV>
void addIntSelTcMatchTriggers(CondTriggers& triggers)
{
    using Funcs = SignednessFuncs<SignednessV>;

    const auto optCreateCondId = fmt::format(
        "field-class-option-with-selector-field-integer-{}-create:fc-has-expected-trace-class",
        Funcs::name);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls2 = selfComp.createTraceClass();
            const auto ranges = Funcs::RangeSet::create();

            ranges->addRange(1, 10);
            Funcs::createOptionFc(*traceCls2, *Funcs::createFc(*selfComp.createTraceClass()),
                                  *Funcs::createFc(*traceCls2), *ranges);
        },
        optCreateCondId, mip0Only, "opt-different-tc");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls1 = selfComp.createTraceClass();
            const auto ranges = Funcs::RangeSet::create();

            ranges->addRange(1, 10);
            Funcs::createOptionFc(*traceCls1, *Funcs::createFc(*traceCls1),
                                  *Funcs::createFc(*selfComp.createTraceClass()), *ranges);
        },
        optCreateCondId, mip0Only, "sel-different-tc");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls1 = selfComp.createTraceClass();
            const auto ranges = Funcs::RangeSet::create();

            ranges->addRange(1, 10);
            createIntSelVariantFc<SignednessV>(*traceCls1)
                ->appendOption("opt", *Funcs::createFc(*selfComp.createTraceClass()), *ranges);
        },
        fmt::format(
            "field-class-variant-with-selector-field-integer-{}-append-option:fcs-have-same-trace-class",
            Funcs::name));

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls2 = selfComp.createTraceClass();
            const auto ranges = Funcs::RangeSet::create();

            ranges->addRange(1, 10);
            Funcs::createOptionFc(*traceCls2, *Funcs::createFc(*selfComp.createTraceClass()),
                                  *createDummyFieldLoc(*traceCls2), *ranges);
        },
        fmt::format(
            "field-class-option-with-selector-field-location-integer-{}-create:fc-has-expected-trace-class",
            Funcs::name),
        mip1AndUp);
}

} /* namespace */

/*
 * Add triggers for field class vs. trace class match API.
 */
void addFcTcMatchTriggers(CondTriggers& triggers)
{
    /* Tests valid for all MIP versions */
    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createStaticArrayFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass(), 10);
        },
        "field-class-array-static-create:fc-has-expected-trace-class");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createStructureFieldClass()->appendMember(
                "field", *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-structure-append-member:fcs-have-same-trace-class");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createDynamicArrayFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-array-dynamic-create:fc-has-expected-trace-class", mip0Only,
        "elem-different-tc");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls1 = selfComp.createTraceClass();

            traceCls1->createDynamicArrayFieldClass(
                *traceCls1->createUnsignedIntegerFieldClass(),
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-array-dynamic-create:fc-has-expected-trace-class", mip0Only,
        "len-different-tc");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createOptionFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-option-without-selector-create:fc-has-expected-trace-class", mip0Only);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls2 = selfComp.createTraceClass();

            traceCls2->createOptionWithBoolSelectorFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass(),
                *traceCls2->createBoolFieldClass());
        },
        "field-class-option-with-selector-field-bool-create:fc-has-expected-trace-class", mip0Only,
        "opt-different-tc");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls1 = selfComp.createTraceClass();

            traceCls1->createOptionWithBoolSelectorFieldClass(
                *traceCls1->createUnsignedIntegerFieldClass(),
                *selfComp.createTraceClass()->createBoolFieldClass());
        },
        "field-class-option-with-selector-field-bool-create:fc-has-expected-trace-class", mip0Only,
        "sel-different-tc");

    addIntSelTcMatchTriggers<bt2c::Signedness::Unsigned>(triggers);
    addIntSelTcMatchTriggers<bt2c::Signedness::Signed>(triggers);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createVariantWithUnsignedIntegerSelectorFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-variant-create:fc-has-expected-trace-class", mip0Only);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            createVariantFc(*selfComp.createTraceClass())
                ->appendOption("opt",
                               *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-variant-without-selector-append-option:fcs-have-same-trace-class");

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createDynamicArrayWithoutLengthFieldLocationFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-array-dynamic-without-length-field-location-create:fc-has-expected-trace-class",
        mip1AndUp);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            selfComp.createTraceClass()->createOptionWithoutSelectorFieldLocationFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass());
        },
        "field-class-option-without-selector-field-location-create:fc-has-expected-trace-class",
        mip1AndUp);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls2 = selfComp.createTraceClass();

            traceCls2->createOptionWithBoolSelectorFieldLocationFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass(),
                *createDummyFieldLoc(*traceCls2));
        },
        "field-class-option-with-selector-field-location-bool-create:fc-has-expected-trace-class",
        mip1AndUp);

    addRunInCompInitTrigger(
        triggers,
        [](const auto selfComp) {
            const auto traceCls2 = selfComp.createTraceClass();

            traceCls2->createDynamicArrayWithLengthFieldLocationFieldClass(
                *selfComp.createTraceClass()->createUnsignedIntegerFieldClass(),
                *createDummyFieldLoc(*traceCls2));
        },
        "field-class-array-dynamic-with-length-field-location-create:fc-has-expected-trace-class",
        mip1AndUp);
}
