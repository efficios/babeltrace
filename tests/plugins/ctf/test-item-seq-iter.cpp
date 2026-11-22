/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "cpp-common/bt2c/data-len.hpp"
#include "cpp-common/bt2c/logging.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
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
    [[noreturn]] ctf::src::Buf buf(bt2c::BitDataLen, bt2c::BitDataLen) override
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
 * Maximum supported packet offset (bits): 2^64 - `ctf::src::maxAlign`.
 */
constexpr unsigned long long maxPktOffsetBits = 0ULL - ctf::src::maxAlign;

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
    CHECK_NOTHROW(_mIter.seekPkt(bt2c::BitDataLen::fromBits(maxPktOffsetBits)));
    CHECK(!_mIter.next());
}

TEST_CASE_METHOD(ItemSeqIterFixture,
                 "ctf::src::ItemSeqIter::seekPkt() accepts an offset which is too large")
{
    const auto pktOffsetBits = GENERATE(maxPktOffsetBits + 8, ~7ULL);

    /* No data at this offset: the iterator ends without an error */
    CHECK_NOTHROW(_mIter.seekPkt(bt2c::BitDataLen::fromBits(pktOffsetBits)));
    CHECK(!_mIter.next());
}

TEST_CASE("`ctf::src::ItemSeqIter` constructor accepts a packet offset which is too large")
{
    const auto traceCls = parseMetadata(minimalMetadata);
    ctf::src::ItemSeqIter iter {std::make_unique<NoDataMedium>(), *traceCls,
                                bt2c::BitDataLen::fromBits(maxPktOffsetBits + 8), testLogger()};

    /* No data at this offset: the iterator ends without an error */
    CHECK(!iter.next());
}
