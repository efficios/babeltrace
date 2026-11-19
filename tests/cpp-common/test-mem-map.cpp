/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

#include "cpp-common/bt2c/data-len.hpp"
#include "cpp-common/bt2c/libc-up.hpp"
#include "cpp-common/bt2c/logging.hpp"
#include "cpp-common/bt2c/mem-map.hpp"

#include "catch2/catch_test_macros.hpp"

using namespace bt2c::literals::datalen;

namespace {

const bt2c::Logger& logger()
{
    static const bt2c::Logger logger {"test-module", "test-tag", bt2c::Logger::Level::None};

    return logger;
}

/*
 * Opens the test file for reading, aborting the test if it can't
 * be opened.
 *
 * `bt2c::MemMap` doesn't own the file descriptor it maps, therefore
 * the caller keeps the returned `bt2c::FileUP` alive for the whole
 * lifetime of the map.
 */
bt2c::FileUP openTestFile()
{
    bt2c::FileUP file {std::fopen(BT_MEM_MAP_TEST_FILE_PATH, "rb")};

    REQUIRE(file);
    return file;
}

/*
 * Whole content of the test file, read the simple way, to act as the
 * ground truth against which `bt2c::MemMap` is verified.
 */
std::vector<std::uint8_t> groundTruth()
{
    std::ifstream ifs {BT_MEM_MAP_TEST_FILE_PATH, std::ios::binary};
    std::vector<std::uint8_t> content {std::istreambuf_iterator<char> {ifs},
                                       std::istreambuf_iterator<char> {}};

    REQUIRE(!content.empty());
    return content;
}

/*
 * Checks that reading `len` bytes at `offset` yields exactly the
 * expected bytes from `expected`.
 */
void checkData(bt2c::MemMap& map, const std::vector<std::uint8_t>& expected,
               const bt2c::BitDataLen offset, const bt2c::BitDataLen len)
{
    const auto buf = map.data(offset, len);

    REQUIRE(buf.size() == len.bytes());
    CHECK(std::equal(buf.begin(), buf.end(), expected.begin() + offset.bytes()));
}

} /* namespace */

TEST_CASE("`bt2c::MemMap` reports the correct file and window lengths")
{
    const auto file = openTestFile();
    bt2c::MemMap map {fileno(file.get()), BT_MEM_MAP_TEST_FILE_PATH, logger(),
                      bt2c::BitDataLen::fromBytes(8_KiBytes)};

    CHECK(map.fileLen() == bt2c::BitDataLen::fromBytes(groundTruth().size()));
    CHECK(map.windowLen() >= 8_KiBytes);
}

TEST_CASE("`bt2c::MemMap` accepts an `std::FILE`")
{
    const auto file = openTestFile();
    bt2c::MemMap map {*file, BT_MEM_MAP_TEST_FILE_PATH, logger(),
                      bt2c::BitDataLen::fromBytes(8_KiBytes)};

    CHECK(map.fd() == fileno(file.get()));
    CHECK(map.fileLen() == bt2c::BitDataLen::fromBytes(groundTruth().size()));

    const auto expected = groundTruth();

    checkData(map, expected, 0_bits,
              std::min(map.windowLen(), bt2c::BitDataLen::fromBytes(expected.size())));
}

TEST_CASE("bt2c::MemMap::fd() returns the borrowed file descriptor")
{
    const auto file = openTestFile();
    const auto fd = fileno(file.get());
    bt2c::MemMap map {fd, BT_MEM_MAP_TEST_FILE_PATH, logger(),
                      bt2c::BitDataLen::fromBytes(8_KiBytes)};

    CHECK(map.fd() == fd);
}

TEST_CASE("bt2c::MemMap::data() returns correct bytes across window boundaries")
{
    const auto file = openTestFile();

    /* Tiny window (one block) so walking the file forces many remaps */
    bt2c::MemMap map {fileno(file.get()), BT_MEM_MAP_TEST_FILE_PATH, logger(),
                      bt2c::BitDataLen::fromBytes(1_bytes)};

    const auto windowLen = map.windowLen();
    const auto expected = groundTruth();
    const auto fileLen = bt2c::BitDataLen::fromBytes(expected.size());

    /* Walk the whole file in chunks which straddle window boundaries */
    const auto chunkLen =
        bt2c::BitDataLen::fromBytes(std::max<std::uint64_t>(windowLen.bytes() / 3, 1));

    for (auto offset = 0_bits; offset < fileLen; offset += chunkLen) {
        checkData(map, expected, offset, std::min(chunkLen, fileLen - offset));
    }

    /* A read at a non-block-aligned offset */
    if (fileLen > 100_bytes) {
        checkData(map, expected, bt2c::BitDataLen::fromBytes(1_bytes),
                  bt2c::BitDataLen::fromBytes(63_bytes));
        checkData(map, expected, bt2c::BitDataLen::fromBytes(65_bytes),
                  std::min(windowLen, fileLen - bt2c::BitDataLen::fromBytes(65_bytes)));
    }
}

TEST_CASE("bt2c::MemMap::data() reuses the current window when possible")
{
    const auto file = openTestFile();
    bt2c::MemMap map {fileno(file.get()), BT_MEM_MAP_TEST_FILE_PATH, logger(),
                      bt2c::BitDataLen::fromBytes(8_KiBytes)};

    const auto windowLen = map.windowLen();
    const auto chunk = bt2c::BitDataLen::fromBytes(
        std::min<std::uint64_t>(windowLen.bytes() / 4, map.fileLen().bytes() / 4));

    REQUIRE(chunk > 0_bits);

    /*
     * The first read maps a window at offset 0; reading the same range
     * again reuses that mapping and yields the same pointer.
     */
    const auto first = map.data(0_bits, chunk);

    CHECK(map.data(0_bits, chunk).data() == first.data());

    /*
     * Reading a bit further, still within the same window, reuses the
     * mapping too: the returned pointer is offset from the same base.
     */
    CHECK(map.data(chunk, chunk).data() == first.data() + chunk.bytes());
}

TEST_CASE("bt2c::MemMap::data() handles a maximum-length read at an unaligned offset")
{
    const auto file = openTestFile();

    bt2c::MemMap map {fileno(file.get()), BT_MEM_MAP_TEST_FILE_PATH, logger(),
                      bt2c::BitDataLen::fromBytes(4_KiBytes)};

    const auto windowLen = map.windowLen();
    const auto expected = groundTruth();
    const auto fileLen = bt2c::BitDataLen::fromBytes(expected.size());

    /*
     * A read of exactly windowLen() bytes at an unaligned offset
     * exercises the coverage logic (the mapping must grow past
     * windowLen() to cover the range).
     */
    if (windowLen + bt2c::BitDataLen::fromBytes(1_bytes) <= fileLen) {
        checkData(map, expected, bt2c::BitDataLen::fromBytes(1_bytes), windowLen);
    }
}

TEST_CASE("bt2c::MemMap::data() works with every access pattern")
{
    const auto expected = groundTruth();
    const auto file = openTestFile();

    for (const auto pattern :
         {bt2c::MemMap::AccessPattern::Normal, bt2c::MemMap::AccessPattern::Sequential,
          bt2c::MemMap::AccessPattern::Random}) {
        bt2c::MemMap map {fileno(file.get()), BT_MEM_MAP_TEST_FILE_PATH, logger(),
                          bt2c::BitDataLen::fromBytes(4_KiBytes), pattern};

        /* Walk the whole file in window-length chunks */
        const auto chunkLen = map.windowLen();
        const auto fileLen = bt2c::BitDataLen::fromBytes(expected.size());

        for (auto offset = 0_bits; offset < fileLen; offset += chunkLen) {
            checkData(map, expected, offset, std::min(chunkLen, fileLen - offset));
        }
    }
}
