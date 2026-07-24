/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "cpp-common/bt2/error.hpp"
#include "cpp-common/bt2c/file-utils.hpp"
#include "cpp-common/bt2c/inflate.hpp"
#include "cpp-common/bt2c/logging.hpp"

#include "catch2/catch_test_macros.hpp"

namespace {

const bt2c::Logger theLogger {"test-inflate-zlib", "TEST-INFLATE-ZLIB", bt2c::Logger::Level::None};

/*
 * Whole content of the file named `name` within the test
 * data directory.
 */
std::vector<std::uint8_t> readDataFile(const std::string& name)
{
    return bt2c::dataFromFile(std::string {BT_INFLATE_TEST_DATA_DIR} + '/' + name, theLogger, true);
}

/*
 * Checks that `data` is exactly `expected`.
 *
 * This deliberately doesn't compare both vectors within a single
 * assertion: Catch2 would stringify them, dumping binary data to
 * the output.
 */
void checkData(const std::vector<std::uint8_t>& data, const std::vector<std::uint8_t>& expected)
{
    REQUIRE(data.size() == expected.size());
    CHECK(std::equal(data.begin(), data.end(), expected.begin()));
}

/*
 * Inflates the file named `name` with the `.zlib` extension and checks
 * that the result is exactly the content of the file named `name`.
 */
void checkInflate(const std::string& name)
{
    std::vector<std::uint8_t> dst;

    bt2c::zlibInflate(readDataFile(name + ".zlib"), dst, theLogger);
    checkData(dst, readDataFile(name));
}

/*
 * Checks that inflating `src` throws, clearing the error of the
 * current thread.
 */
void checkInflateThrows(const bt2c::ConstByteSpan src)
{
    std::vector<std::uint8_t> dst;

    REQUIRE_THROWS_AS(bt2c::zlibInflate(src, dst, theLogger), bt2c::Error);
    CHECK(bt2::takeCurrentThreadError());
}

} /* namespace */

TEST_CASE("bt2c::haveZlib() returns `true` in this build")
{
    /* This test is only built with `--enable-zlib` */
    CHECK(bt2c::haveZlib());
}

TEST_CASE("bt2c::zlibInflate() inflates empty data")
{
    checkInflate("empty");
}

TEST_CASE("bt2c::zlibInflate() inflates text data")
{
    checkInflate("text");
}

TEST_CASE("bt2c::zlibInflate() inflates incompressible data")
{
    checkInflate("binary");
}

TEST_CASE("bt2c::zlibInflate() inflates data larger than the destination growth step")
{
    checkInflate("large");
}

TEST_CASE("bt2c::zlibInflate() replaces the previous content of the destination")
{
    std::vector<std::uint8_t> dst {1, 2, 3, 4, 5};

    bt2c::zlibInflate(readDataFile("text.zlib"), dst, theLogger);
    checkData(dst, readDataFile("text"));
}

TEST_CASE("bt2c::zlibInflate() reuses the destination across calls")
{
    std::vector<std::uint8_t> dst;

    /* Inflate large data first so that `dst` has a large capacity */
    bt2c::zlibInflate(readDataFile("large.zlib"), dst, theLogger);
    checkData(dst, readDataFile("large"));

    const auto capacity = dst.capacity();

    /* Inflating smaller data keeps that capacity */
    bt2c::zlibInflate(readDataFile("text.zlib"), dst, theLogger);
    checkData(dst, readDataFile("text"));
    CHECK(dst.capacity() == capacity);

    /* Inflating empty data leaves an empty vector */
    bt2c::zlibInflate(readDataFile("empty.zlib"), dst, theLogger);
    CHECK(dst.empty());
}

TEST_CASE("bt2c::zlibInflate() throws with invalid data")
{
    const std::vector<std::uint8_t> src {0x6d, 0x65, 0x6f, 0x77, 0x21};

    checkInflateThrows(src);
}

TEST_CASE("bt2c::zlibInflate() throws with a truncated stream")
{
    auto src = readDataFile("large.zlib");

    src.resize(src.size() / 2);
    checkInflateThrows(src);
}

TEST_CASE("bt2c::zlibInflate() throws with a corrupted stream")
{
    auto src = readDataFile("large.zlib");

    /* Keep the zlib header, but wreck the deflate blocks */
    for (auto i = 2U; i < src.size(); ++i) {
        src[i] = static_cast<std::uint8_t>(~src[i]);
    }

    checkInflateThrows(src);
}

TEST_CASE("bt2c::zlibInflate() throws with trailing data")
{
    auto src = readDataFile("text.zlib");

    src.insert(src.end(), {0x6d, 0x65, 0x6f, 0x77, 0x21});
    checkInflateThrows(src);
}
