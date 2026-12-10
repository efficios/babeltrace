/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2019 Philippe Proulx <pproulx@efficios.com>
 */

#include <cstdint>

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2/visit.hpp"
#include "cpp-common/bt2c/logging.hpp"
#include "cpp-common/bt2c/uuid.hpp"

#include "ctf-meta-configure-ir-trace.hpp"

void ctf_trace_class_configure_ir_trace(const ctf::src::TraceCls& tc, bt2::Trace irTrace,
                                        const std::uint64_t mipVersion,
                                        const bt2c::Logger& parentLogger)
{
    bt2c::Logger logger {parentLogger, "PLUGIN/CTF/META/CONFIG-IR-TRACE"};

    if (tc.ns() && mipVersion >= 1) {
        irTrace.nameSpace(*tc.ns());
    }

    if (tc.name() && mipVersion >= 1) {
        irTrace.name(*tc.name());
    }

    if (tc.uid()) {
        if (mipVersion == 0) {
            /*
             * CTF 2 isn't supported under MIP 0, therefore we expect
             * `tc.uid()` to be a UUID string.
             */
            irTrace.uuid(bt2c::Uuid {*tc.uid()});
        } else {
            /* MIP ≥ 1: always a UID */
            irTrace.uid(*tc.uid());
        }
    }

    if (tc.env()) {
        tc.env()->forEach([&irTrace, &logger](const auto name, const auto val) {
            bt2::visit(
                val,
                [&](const bt2::ConstSignedIntegerValue intVal) {
                    irTrace.environmentEntry(name, intVal.value());
                },
                [&](const bt2::ConstUnsignedIntegerValue intVal) {
                    const auto uval = intVal.value();

                    if (uval > std::numeric_limits<std::int64_t>::max()) {
                        BT_CPPLOGW_SPEC(
                            logger,
                            "Cannot convert unsigned integer environment entry value to signed integer without overflowing. Skipping environment entry: "
                            "entry-name=\"{}\", entry-value={}",
                            name, uval);
                        return;
                    }

                    irTrace.environmentEntry(name, static_cast<std::int64_t>(uval));
                },
                [&](const bt2::ConstStringValue strVal) {
                    irTrace.environmentEntry(name, strVal.value().data());
                },
                [](const bt2::ConstValue) {
                    bt_common_abort();
                });
        });
    }
}
