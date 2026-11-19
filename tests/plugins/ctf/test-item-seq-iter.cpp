/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "cpp-common/bt2/error.hpp"
#include "cpp-common/bt2c/data-len.hpp"
#include "cpp-common/bt2c/exc.hpp"
#include "cpp-common/bt2c/logging.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "catch2/matchers/catch_matchers_string.hpp"
#include "plugins/ctf/common/src/clk-cls-cfg.hpp"
#include "plugins/ctf/common/src/item-seq/item-seq-iter.hpp"
#include "plugins/ctf/common/src/item-seq/medium.hpp"
#include "plugins/ctf/common/src/metadata/ctf-ir.hpp"
#include "plugins/ctf/common/src/metadata/metadata-stream-parser-utils.hpp"

namespace {

/*
 * Medium which has no data.
 */
class NoDataMedium final : public ctf::src::Medium
{
public:
    [[noreturn]] ctf::src::Buf buf(bt2c::ByteDataLen, bt2c::ByteDataLen) override
    {
        throw ctf::src::NoData {};
    }
};

bt2c::Logger testLogger()
{
    return bt2c::Logger {"TEST", "ITEM-SEQ-ITER", bt2c::Logger::Level::None};
}

/*
 * Parses the metadata stream `metadata` and returns the resulting
 * trace class.
 */
std::unique_ptr<ctf::src::TraceCls> parseMetadata(const std::string& metadata)
{
    auto ret = ctf::src::parseMetadataStream(
        {}, ctf::src::ClkClsCfg {},
        bt2c::ConstByteSpan {reinterpret_cast<const std::uint8_t *>(metadata.data()),
                             metadata.size()},
        testLogger());

    REQUIRE(ret.traceCls);
    return std::move(ret.traceCls);
}

/*
 * Minimal CTF 2 metadata stream: a preamble fragment and an empty data
 * stream class fragment.
 */
const std::string minimalMetadata = "\x1e"
                                    R"({"type": "preamble", "version": 2})"
                                    "\x1e"
                                    R"({"type": "data-stream-class"})";

/*
 * Requires that func() throws `bt2c::Error` and checks that the message
 * of the innermost cause of the error of the current thread contains
 * `expectedMsgSubstr`.
 *
 * Clears the error of the current thread.
 */
template <typename FuncT>
void requireThrowsAndClearError(FuncT&& func, const std::string& expectedMsgSubstr)
{
    REQUIRE_THROWS_AS(func(), bt2c::Error);

    const auto error = bt2::takeCurrentThreadError();

    REQUIRE(error);
    REQUIRE(error.length() > 0);
    CHECK_THAT(std::string {error[0].message()},
               Catch::Matchers::ContainsSubstring(expectedMsgSubstr));
}

/*
 * Part of the error message when a packet offset is too large.
 */
const std::string pktOffsetTooLargeMsg =
    "Packet offset is greater than the maximum supported offset";

/*
 * Maximum supported packet offset (bytes): (2^64 - `ctf::src::maxAlign`)
 * bits.
 */
constexpr unsigned long long maxPktOffsetBytes = (0ULL - ctf::src::maxAlign) / 8;

/*
 * Fixture providing a trace class from `minimalMetadata` and an item
 * sequence iterator using it with a medium which has no data.
 */
class ItemSeqIterFixture
{
protected:
    std::unique_ptr<ctf::src::TraceCls> _mTraceCls = parseMetadata(minimalMetadata);
    ctf::src::ItemSeqIter _mIter {std::make_unique<NoDataMedium>(), *_mTraceCls, testLogger()};
};

} /* namespace */

TEST_CASE_METHOD(ItemSeqIterFixture,
                 "ctf::src::ItemSeqIter::seekPkt() accepts the maximum supported offset")
{
    CHECK_NOTHROW(_mIter.seekPkt(bt2c::ByteDataLen::fromBytes(maxPktOffsetBytes)));
    CHECK(!_mIter.next());
}

TEST_CASE_METHOD(ItemSeqIterFixture,
                 "ctf::src::ItemSeqIter::seekPkt() throws when the offset is too large")
{
    const auto pktOffsetBytes = GENERATE(maxPktOffsetBytes + 1, 1ULL << 61, ~0ULL);

    requireThrowsAndClearError(
        [this, pktOffsetBytes] {
            _mIter.seekPkt(bt2c::ByteDataLen::fromBytes(pktOffsetBytes));
        },
        pktOffsetTooLargeMsg);
}

TEST_CASE("`ctf::src::ItemSeqIter` constructor throws when the packet offset is too large")
{
    const auto traceCls = parseMetadata(minimalMetadata);

    requireThrowsAndClearError(
        [&traceCls] {
            ctf::src::ItemSeqIter {std::make_unique<NoDataMedium>(), *traceCls,
                                   bt2c::ByteDataLen::fromBytes(maxPktOffsetBytes + 1),
                                   testLogger()};
        },
        pktOffsetTooLargeMsg);
}
