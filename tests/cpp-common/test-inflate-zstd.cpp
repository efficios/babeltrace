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

const bt2c::Logger theLogger {"test-inflate-zstd", "TEST-INFLATE-ZSTD", bt2c::Logger::Level::None};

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
 * Inflates the file named `name` with the `.zstd` extension and checks
 * that the result is exactly the content of the file named `name`.
 */
void checkInflate(const std::string& name)
{
    std::vector<std::uint8_t> dst;

    bt2c::zstdInflate(readDataFile(name + ".zstd"), dst, theLogger);
    checkData(dst, readDataFile(name));
}

/*
 * Checks that inflating `src` throws, clearing the error of the
 * current thread.
 */
void checkInflateThrows(const bt2c::ConstByteSpan src)
{
    std::vector<std::uint8_t> dst;

    REQUIRE_THROWS_AS(bt2c::zstdInflate(src, dst, theLogger), bt2c::Error);
    CHECK(bt2::takeCurrentThreadError());
}

} /* namespace */

TEST_CASE("bt2c::haveZstd() returns `true` in this build")
{
    /* This test is only built with `--enable-zstd` */
    CHECK(bt2c::haveZstd());
}

TEST_CASE("bt2c::zstdInflate() inflates empty data")
{
    checkInflate("empty");
}

TEST_CASE("bt2c::zstdInflate() inflates text data")
{
    checkInflate("text");
}

TEST_CASE("bt2c::zstdInflate() inflates incompressible data")
{
    checkInflate("binary");
}

TEST_CASE("bt2c::zstdInflate() inflates data larger than the destination growth step")
{
    checkInflate("large");
}

TEST_CASE("bt2c::zstdInflate() inflates more than one frame")
{
    checkInflate("two-frames");
}

TEST_CASE("bt2c::zstdInflate() inflates a frame having no content size")
{
    checkInflate("unknown-content-size");
}

TEST_CASE("bt2c::zstdInflate() replaces the previous content of the destination")
{
    std::vector<std::uint8_t> dst {1, 2, 3, 4, 5};

    bt2c::zstdInflate(readDataFile("text.zstd"), dst, theLogger);
    checkData(dst, readDataFile("text"));
}

TEST_CASE("bt2c::zstdInflate() reuses the destination across calls")
{
    std::vector<std::uint8_t> dst;

    /* Inflate large data first so that `dst` has a large capacity */
    bt2c::zstdInflate(readDataFile("large.zstd"), dst, theLogger);
    checkData(dst, readDataFile("large"));

    const auto capacity = dst.capacity();

    /* Inflating smaller data keeps that capacity */
    bt2c::zstdInflate(readDataFile("text.zstd"), dst, theLogger);
    checkData(dst, readDataFile("text"));
    CHECK(dst.capacity() == capacity);

    /* Inflating empty data leaves an empty vector */
    bt2c::zstdInflate(readDataFile("empty.zstd"), dst, theLogger);
    CHECK(dst.empty());
}

TEST_CASE("bt2c::zstdInflate() throws with invalid data")
{
    const std::vector<std::uint8_t> src {0x6d, 0x65, 0x6f, 0x77, 0x21};

    checkInflateThrows(src);
}

TEST_CASE("bt2c::zstdInflate() throws with a corrupted frame")
{
    auto src = readDataFile("large.zstd");

    /* Keep the frame header, but wreck the compressed blocks */
    for (auto i = 20U; i < src.size(); ++i) {
        src[i] = static_cast<std::uint8_t>(~src[i]);
    }

    checkInflateThrows(src);
}

TEST_CASE("bt2c::zstdInflate() throws with a truncated frame")
{
    auto src = readDataFile("large.zstd");

    src.resize(src.size() / 2);
    checkInflateThrows(src);
}

TEST_CASE("bt2c::zstdInflate() throws with trailing data")
{
    auto src = readDataFile("text.zstd");

    SECTION("Fewer bytes than a frame header")
    {
        src.push_back(0x6d);
        src.push_back(0x65);
    }

    SECTION("Not a frame")
    {
        src.insert(src.end(), {0x6d, 0x65, 0x6f, 0x77, 0x21});
    }

    checkInflateThrows(src);
}
