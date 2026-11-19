/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "cpp-common/bt2/error.hpp"
#include "cpp-common/bt2c/aliases.hpp"
#include "cpp-common/bt2c/data-len.hpp"
#include "cpp-common/bt2c/endian.hpp"
#include "cpp-common/bt2c/exc.hpp"
#include "cpp-common/bt2c/logging.hpp"
#include "cpp-common/bt2c/simple-bin-reader.hpp"

#include "catch2/catch_template_test_macros.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers_string.hpp"

using namespace bt2c::literals::datalen;

/*
 * Some checks below use unary `+` to promote an 8-bit value so that
 * Catch2 prints it as a number instead of as a raw character.
 */

namespace {

const bt2c::Logger theLogger {"test-simple-bin-reader", "TEST-SIMPLE-BIN-READER",
                              bt2c::Logger::Level::None};

using LeReader = bt2c::SimpleBinReader<bt2c::Endianness::Little>;
using BeReader = bt2c::SimpleBinReader<bt2c::Endianness::Big>;

/* Eight bytes of arbitrary data */
const std::vector<std::uint8_t> theData {0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0};

/* `meow`, `bobo`, and an empty string, each one null-terminated */
const std::vector<std::uint8_t> theStrData {'m', 'e', 'o', 'w', 0, 'b', 'o', 'b', 'o', 0, 0};

/*
 * Checks that `bytes` contains exactly the bytes of `expected`.
 *
 * This deliberately doesn't compare both sequences within a single
 * assertion: Catch2 would stringify them, dumping binary data to
 * the output.
 */
void checkBytes(const bt2c::ConstByteSpan bytes, const std::vector<std::uint8_t>& expected)
{
    REQUIRE(bytes.size() == expected.size());
    CHECK(std::equal(bytes.begin(), bytes.end(), expected.begin()));
}

/*
 * Checks that calling `func()` throws `bt2c::Error` and that the first
 * cause of the resulting error of the current thread contains
 * `expectedMsgSubstr`, clearing that error.
 */
template <typename FuncT>
void checkThrowsAndClearError(FuncT&& func, const std::string_view expectedMsgSubstr)
{
    REQUIRE_THROWS_AS(func(), bt2c::Error);

    const auto error = bt2::takeCurrentThreadError();

    REQUIRE(error);
    REQUIRE(error.length() > 0);
    CHECK_THAT(error[0].message().data(),
               Catch::Matchers::ContainsSubstring(std::string {expectedMsgSubstr}));
}

} /* namespace */

TEMPLATE_TEST_CASE("`bt2c::SimpleBinReader` initial reading position is zero by default", "",
                   LeReader, BeReader)
{
    const TestType reader {theData, theLogger};

    CHECK(reader.pos().bits() == 0);
    CHECK(reader.remainingLen().bytes() == theData.size());
}

TEMPLATE_TEST_CASE("`bt2c::SimpleBinReader` honours its initial reading position", "", LeReader,
                   BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(3_bytes)};

    CHECK(reader.pos().bytes() == 3);
    CHECK(reader.remainingLen().bytes() == 5);
}

TEMPLATE_TEST_CASE(
    "`bt2c::SimpleBinReader` accepts an initial reading position at the end of its data", "",
    LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(8_bytes)};

    CHECK(reader.pos().bytes() == 8);
    CHECK(reader.remainingLen().bits() == 0);
    CHECK(reader.hasRemainingBytes(0_bits));
    CHECK_FALSE(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(1_bytes)));
}

TEMPLATE_TEST_CASE("`bt2c::SimpleBinReader` with empty data", "", LeReader, BeReader)
{
    const TestType reader {bt2c::ConstByteSpan {}, theLogger};

    CHECK(reader.data().empty());
    CHECK(reader.pos().bits() == 0);
    CHECK(reader.remainingLen().bits() == 0);
    CHECK(reader.hasRemainingBytes(0_bits));
    CHECK_FALSE(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(1_bytes)));
    CHECK(reader.peekBytes(0_bits).empty());
}

TEST_CASE("bt2c::SimpleBinReader::endianness() returns the endianness of the reader")
{
    static_assert(LeReader::endianness() == bt2c::Endianness::Little,
                  "The endianness of `LeReader` is little-endian.");
    static_assert(BeReader::endianness() == bt2c::Endianness::Big,
                  "The endianness of `BeReader` is big-endian.");

    CHECK(LeReader::endianness() == bt2c::Endianness::Little);
    CHECK(BeReader::endianness() == bt2c::Endianness::Big);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::data() returns the data passed at construction time", "",
                   LeReader, BeReader)
{
    const TestType reader {theData, theLogger};

    CHECK(reader.data().data() == theData.data());
    CHECK(reader.data().size() == theData.size());

    /* The reading position doesn't affect what data() returns */
    TestType otherReader {theData, theLogger, bt2c::BitDataLen::fromBytes(5_bytes)};

    otherReader.readU8();
    CHECK(otherReader.data().data() == theData.data());
    CHECK(otherReader.data().size() == theData.size());
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::seek() moves the reading position", "", LeReader,
                   BeReader)
{
    TestType reader {theData, theLogger};

    reader.seek(bt2c::BitDataLen::fromBytes(6_bytes));
    CHECK(reader.pos().bytes() == 6);
    CHECK(reader.remainingLen().bytes() == 2);

    /* Seeking backwards works too */
    reader.seek(bt2c::BitDataLen::fromBytes(2_bytes));
    CHECK(reader.pos().bytes() == 2);
    CHECK(reader.remainingLen().bytes() == 6);

    /* Seeking to the end of the data works */
    reader.seek(bt2c::BitDataLen::fromBytes(8_bytes));
    CHECK(reader.pos().bytes() == 8);
    CHECK(reader.remainingLen().bits() == 0);

    /* Seeking to the current position changes nothing */
    reader.seek(bt2c::BitDataLen::fromBytes(8_bytes));
    CHECK(reader.pos().bytes() == 8);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::skip() advances", "", LeReader, BeReader)
{
    TestType reader {theData, theLogger};

    reader.skip(bt2c::BitDataLen::fromBytes(3_bytes));
    CHECK(reader.pos().bytes() == 3);

    reader.skip(bt2c::BitDataLen::fromBytes(5_bytes));
    CHECK(reader.pos().bytes() == 8);
    CHECK(reader.remainingLen().bits() == 0);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::skip() with a zero length changes nothing", "", LeReader,
                   BeReader)
{
    TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(4_bytes)};

    reader.skip(0_bits);
    CHECK(reader.pos().bytes() == 4);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::hasRemainingBytes() returns the expected value", "",
                   LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(5_bytes)};

    CHECK(reader.hasRemainingBytes(0_bits));
    CHECK(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(1_bytes)));
    CHECK(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(3_bytes)));
    CHECK_FALSE(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(4_bytes)));
    CHECK_FALSE(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(100_bytes)));
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::peekBytes() doesn't advance", "", LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(2_bytes)};

    checkBytes(reader.peekBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0x56, 0x78, 0x9a});
    checkBytes(reader.peekBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0x56, 0x78, 0x9a});
    CHECK(reader.pos().bytes() == 2);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::peekBytes() with a zero length returns an empty view",
                   "", LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(8_bytes)};

    CHECK(reader.peekBytes(0_bits).empty());
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::peekBytes() returns a view into the data of the reader",
                   "", LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(3_bytes)};

    CHECK(reader.peekBytes(bt2c::BitDataLen::fromBytes(2_bytes)).data() == theData.data() + 3);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::readBytes() advances", "", LeReader, BeReader)
{
    TestType reader {theData, theLogger};

    checkBytes(reader.readBytes(bt2c::BitDataLen::fromBytes(2_bytes)), {0x12, 0x34});
    CHECK(reader.pos().bytes() == 2);
    checkBytes(reader.readBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0x56, 0x78, 0x9a});
    CHECK(reader.pos().bytes() == 5);
    checkBytes(reader.readBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0xbc, 0xde, 0xf0});
    CHECK(reader.pos().bytes() == 8);
    CHECK(reader.remainingLen().bits() == 0);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::readBytes() with a zero length changes nothing", "",
                   LeReader, BeReader)
{
    TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(6_bytes)};

    CHECK(reader.readBytes(0_bits).empty());
    CHECK(reader.pos().bytes() == 6);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::readBytes() with the whole data", "", LeReader, BeReader)
{
    TestType reader {theData, theLogger};

    checkBytes(reader.readBytes(bt2c::BitDataLen::fromBytes(8_bytes)), theData);
    CHECK(reader.pos().bytes() == 8);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::peekU8() doesn't advance", "", LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(4_bytes)};

    CHECK(+reader.peekU8() == 0x9a);
    CHECK(+reader.peekU8() == 0x9a);
    CHECK(reader.pos().bytes() == 4);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::readU8() advances", "", LeReader, BeReader)
{
    TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(6_bytes)};

    CHECK(+reader.readU8() == 0xde);
    CHECK(reader.pos().bytes() == 7);
    CHECK(+reader.readU8() == 0xf0);
    CHECK(reader.pos().bytes() == 8);
}

TEST_CASE("bt2c::SimpleBinReader instances over the same data have independent reading positions")
{
    LeReader readerA {theData, theLogger};
    LeReader readerB {theData, theLogger, bt2c::BitDataLen::fromBytes(4_bytes)};

    CHECK(+readerA.readU8() == 0x12);
    CHECK(+readerB.readU8() == 0x9a);
    CHECK(readerA.pos().bytes() == 1);
    CHECK(readerB.pos().bytes() == 5);
    CHECK(readerA.data().data() == readerB.data().data());
}

TEST_CASE("bt2c::SimpleBinReader::peekInt() decodes unsigned little-endian integers")
{
    const LeReader reader {theData, theLogger};

    CHECK(+reader.peekInt<std::uint8_t>() == 0x12);
    CHECK(reader.peekInt<std::uint16_t>() == 0x3412);
    CHECK(reader.peekInt<std::uint32_t>() == 0x78563412);
    CHECK(reader.peekInt<std::uint64_t>() == 0xf0debc9a78563412ULL);
    CHECK(reader.pos().bits() == 0);
}

TEST_CASE("bt2c::SimpleBinReader::peekInt() decodes unsigned big-endian integers")
{
    const BeReader reader {theData, theLogger};

    CHECK(+reader.peekInt<std::uint8_t>() == 0x12);
    CHECK(reader.peekInt<std::uint16_t>() == 0x1234);
    CHECK(reader.peekInt<std::uint32_t>() == 0x12345678);
    CHECK(reader.peekInt<std::uint64_t>() == 0x123456789abcdef0ULL);
    CHECK(reader.pos().bits() == 0);
}

TEST_CASE("bt2c::SimpleBinReader::peekInt() decodes signed little-endian integers")
{
    const LeReader reader {theData, theLogger, bt2c::BitDataLen::fromBytes(4_bytes)};

    CHECK(+reader.peekInt<std::int8_t>() == +static_cast<std::int8_t>(0x9a));
    CHECK(reader.peekInt<std::int16_t>() == static_cast<std::int16_t>(0xbc9a));
    CHECK(reader.peekInt<std::int32_t>() == static_cast<std::int32_t>(0xf0debc9aUL));
}

TEST_CASE("bt2c::SimpleBinReader::peekInt() decodes signed big-endian integers")
{
    const BeReader reader {theData, theLogger, bt2c::BitDataLen::fromBytes(4_bytes)};

    CHECK(+reader.peekInt<std::int8_t>() == +static_cast<std::int8_t>(0x9a));
    CHECK(reader.peekInt<std::int16_t>() == static_cast<std::int16_t>(0x9abc));
    CHECK(reader.peekInt<std::int32_t>() == static_cast<std::int32_t>(0x9abcdef0UL));
}

TEST_CASE("bt2c::SimpleBinReader::peekInt() decodes a negative 64-bit integer")
{
    const LeReader leReader {theData, theLogger};
    const BeReader beReader {theData, theLogger};

    CHECK(leReader.peekInt<std::int64_t>() == static_cast<std::int64_t>(0xf0debc9a78563412ULL));
    CHECK(leReader.peekInt<std::int64_t>() < 0);
    CHECK(beReader.peekInt<std::int64_t>() == 0x123456789abcdef0LL);
}

TEST_CASE("bt2c::SimpleBinReader::readInt() advances")
{
    LeReader reader {theData, theLogger};

    CHECK(+reader.readInt<std::uint8_t>() == 0x12);
    CHECK(reader.pos().bytes() == 1);
    CHECK(reader.readInt<std::uint16_t>() == 0x5634);
    CHECK(reader.pos().bytes() == 3);
    CHECK(reader.readInt<std::uint32_t>() == 0xdebc9a78);
    CHECK(reader.pos().bytes() == 7);
    CHECK(+reader.readInt<std::uint8_t>() == 0xf0);
    CHECK(reader.pos().bytes() == 8);
    CHECK(reader.remainingLen().bits() == 0);
}

TEST_CASE("bt2c::SimpleBinReader::readInt() reads consecutive big-endian integers")
{
    BeReader reader {theData, theLogger};

    CHECK(reader.readInt<std::uint32_t>() == 0x12345678);
    CHECK(reader.readInt<std::uint32_t>() == 0x9abcdef0);
    CHECK(reader.pos().bytes() == 8);
}

TEST_CASE("bt2c::SimpleBinReader::readInt() decodes the last integer of the data")
{
    LeReader reader {theData, theLogger, bt2c::BitDataLen::fromBytes(6_bytes)};

    REQUIRE(reader.hasRemainingBytes(bt2c::BitDataLen::fromBytes(sizeof(std::uint16_t))));
    CHECK(reader.readInt<std::uint16_t>() == 0xf0de);
    CHECK(reader.remainingLen().bits() == 0);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryPeekBytes() doesn't advance", "", LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(5_bytes)};

    checkBytes(reader.tryPeekBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0xbc, 0xde, 0xf0});
    checkBytes(reader.tryPeekBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0xbc, 0xde, 0xf0});
    CHECK(reader.pos().bytes() == 5);
    CHECK(reader.tryPeekBytes(0_bits).empty());
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryReadBytes() advances", "", LeReader, BeReader)
{
    TestType reader {theData, theLogger};

    checkBytes(reader.tryReadBytes(bt2c::BitDataLen::fromBytes(3_bytes)), {0x12, 0x34, 0x56});
    CHECK(reader.pos().bytes() == 3);
    checkBytes(reader.tryReadBytes(bt2c::BitDataLen::fromBytes(5_bytes)),
               {0x78, 0x9a, 0xbc, 0xde, 0xf0});
    CHECK(reader.pos().bytes() == 8);
    CHECK(reader.tryReadBytes(0_bits).empty());
    CHECK(reader.pos().bytes() == 8);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryPeekBytes() throws without enough remaining data", "",
                   LeReader, BeReader)
{
    const TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(6_bytes)};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryPeekBytes(bt2c::BitDataLen::fromBytes(3_bytes));
        },
        "Not enough remaining data");
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryReadBytes() throws without enough remaining data, "
                   "leaving the reading position unchanged",
                   "", LeReader, BeReader)
{
    TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(6_bytes)};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadBytes(bt2c::BitDataLen::fromBytes(3_bytes));
        },
        "Not enough remaining data");

    CHECK(reader.pos().bytes() == 6);
}

TEST_CASE("bt2c::SimpleBinReader::tryReadBytes() throws with empty data")
{
    LeReader reader {bt2c::ConstByteSpan {}, theLogger};

    CHECK(reader.tryReadBytes(0_bits).empty());
    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadBytes(bt2c::BitDataLen::fromBytes(1_bytes));
        },
        "Not enough remaining data");
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryPeekU8() and tryReadU8() at the end of the data", "",
                   LeReader, BeReader)
{
    TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(7_bytes)};

    CHECK(+reader.tryPeekU8() == 0xf0);
    CHECK(reader.pos().bytes() == 7);
    CHECK(+reader.tryReadU8() == 0xf0);
    CHECK(reader.pos().bytes() == 8);

    checkThrowsAndClearError(
        [&reader] {
            reader.tryPeekU8();
        },
        "Not enough remaining data");

    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadU8();
        },
        "Not enough remaining data");

    CHECK(reader.pos().bytes() == 8);
}

TEST_CASE("bt2c::SimpleBinReader::tryPeekInt() and tryReadInt() decode like peekInt() and "
          "readInt()")
{
    LeReader leReader {theData, theLogger};
    BeReader beReader {theData, theLogger};

    CHECK(leReader.tryPeekInt<std::uint32_t>() == 0x78563412);
    CHECK(leReader.pos().bits() == 0);
    CHECK(leReader.tryReadInt<std::uint32_t>() == 0x78563412);
    CHECK(leReader.pos().bytes() == 4);
    CHECK(leReader.tryReadInt<std::int32_t>() == static_cast<std::int32_t>(0xf0debc9aUL));
    CHECK(leReader.pos().bytes() == 8);

    CHECK(beReader.tryPeekInt<std::uint64_t>() == 0x123456789abcdef0ULL);
    CHECK(beReader.pos().bits() == 0);
    CHECK(beReader.tryReadInt<std::uint16_t>() == 0x1234);
    CHECK(beReader.pos().bytes() == 2);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryPeekInt() and tryReadInt() throw without enough "
                   "remaining data, leaving the reading position unchanged",
                   "", LeReader, BeReader)
{
    TestType reader {theData, theLogger, bt2c::BitDataLen::fromBytes(5_bytes)};

    checkThrowsAndClearError(
        [&reader] {
            reader.template tryPeekInt<std::uint32_t>();
        },
        "Not enough remaining data");

    checkThrowsAndClearError(
        [&reader] {
            reader.template tryReadInt<std::int64_t>();
        },
        "Not enough remaining data");

    CHECK(reader.pos().bytes() == 5);

    /* Three bytes remain: a 16-bit integer still fits */
    const auto expected = reader.template peekInt<std::uint16_t>();

    CHECK(reader.template tryReadInt<std::uint16_t>() == expected);
}

namespace {

/*
 * Checks, for the `IntT` integer type, that the fixed-width integer
 * helpers `readFunc`, `peekFunc`, `tryReadFunc`, and `tryPeekFunc` of
 * `ReaderT` decode the same integers as its integer method templates,
 * from every possible reading position.
 *
 * The exact parameter types also make sure that each helper returns
 * `IntT` and has the expected constness and exception specification.
 */
template <typename IntT, typename ReaderT>
void checkIntHelpers(IntT (ReaderT::* const readFunc)() noexcept,
                     IntT (ReaderT::* const peekFunc)() const noexcept,
                     IntT (ReaderT::* const tryReadFunc)(),
                     IntT (ReaderT::* const tryPeekFunc)() const)
{
    for (auto offset = 0U; offset + sizeof(IntT) <= theData.size(); ++offset) {
        const auto initPos = bt2c::BitDataLen::fromBytes(offset);
        const auto expected = ReaderT {theData, theLogger, initPos}.template peekInt<IntT>();
        const ReaderT constReader {theData, theLogger, initPos};

        CHECK(+(constReader.*peekFunc)() == +expected);
        CHECK(+(constReader.*tryPeekFunc)() == +expected);
        CHECK(constReader.pos() == initPos);

        ReaderT reader {theData, theLogger, initPos};

        CHECK(+(reader.*readFunc)() == +expected);
        CHECK(reader.pos().bytes() == offset + sizeof(IntT));
        reader.seek(initPos);
        CHECK(+(reader.*tryReadFunc)() == +expected);
        CHECK(reader.pos().bytes() == offset + sizeof(IntT));
    }

    /* Not enough remaining data for the `try*()` helpers */
    ReaderT reader {theData, theLogger,
                    bt2c::BitDataLen::fromBytes(theData.size() - sizeof(IntT) + 1)};
    const auto pos = reader.pos();

    checkThrowsAndClearError(
        [&reader, tryPeekFunc] {
            (reader.*tryPeekFunc)();
        },
        "Not enough remaining data");

    checkThrowsAndClearError(
        [&reader, tryReadFunc] {
            (reader.*tryReadFunc)();
        },
        "Not enough remaining data");

    CHECK(reader.pos() == pos);
}

} /* namespace */

TEMPLATE_TEST_CASE("`bt2c::SimpleBinReader` fixed-width integer helpers decode like the integer "
                   "method templates",
                   "", LeReader, BeReader)
{
    checkIntHelpers<std::uint8_t, TestType>(&TestType::readU8, &TestType::peekU8,
                                            &TestType::tryReadU8, &TestType::tryPeekU8);
    checkIntHelpers<std::int8_t, TestType>(&TestType::readS8, &TestType::peekS8,
                                           &TestType::tryReadS8, &TestType::tryPeekS8);
    checkIntHelpers<std::uint16_t, TestType>(&TestType::readU16, &TestType::peekU16,
                                             &TestType::tryReadU16, &TestType::tryPeekU16);
    checkIntHelpers<std::int16_t, TestType>(&TestType::readS16, &TestType::peekS16,
                                            &TestType::tryReadS16, &TestType::tryPeekS16);
    checkIntHelpers<std::uint32_t, TestType>(&TestType::readU32, &TestType::peekU32,
                                             &TestType::tryReadU32, &TestType::tryPeekU32);
    checkIntHelpers<std::int32_t, TestType>(&TestType::readS32, &TestType::peekS32,
                                            &TestType::tryReadS32, &TestType::tryPeekS32);
    checkIntHelpers<std::uint64_t, TestType>(&TestType::readU64, &TestType::peekU64,
                                             &TestType::tryReadU64, &TestType::tryPeekU64);
    checkIntHelpers<std::int64_t, TestType>(&TestType::readS64, &TestType::peekS64,
                                            &TestType::tryReadS64, &TestType::tryPeekS64);
}

TEST_CASE("`bt2c::SimpleBinReader` fixed-width integer helpers decode the expected values")
{
    LeReader leReader {theData, theLogger};

    CHECK(+leReader.readU8() == 0x12);
    CHECK(+leReader.readS8() == 0x34);
    CHECK(leReader.readU16() == 0x7856);
    CHECK(leReader.readS16() == static_cast<std::int16_t>(0xbc9a));
    CHECK(leReader.readS16() < 0);
    leReader.seek(0_bits);
    CHECK(leReader.readU32() == 0x78563412);
    CHECK(leReader.readS32() == static_cast<std::int32_t>(0xf0debc9aUL));
    leReader.seek(0_bits);
    CHECK(leReader.peekU64() == 0xf0debc9a78563412ULL);
    CHECK(leReader.peekS64() < 0);

    BeReader beReader {theData, theLogger};

    CHECK(beReader.tryReadU32() == 0x12345678);
    CHECK(beReader.tryPeekS32() == static_cast<std::int32_t>(0x9abcdef0UL));
    CHECK(+beReader.tryReadS8() == +static_cast<std::int8_t>(0x9a));
    CHECK(+beReader.tryPeekU8() == 0xbc);
    beReader.seek(0_bits);
    CHECK(beReader.tryReadU64() == 0x123456789abcdef0ULL);
    CHECK(beReader.remainingLen().bits() == 0);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryPeekNullTerminatedStr() doesn't advance", "",
                   LeReader, BeReader)
{
    const TestType reader {theStrData, theLogger};

    CHECK(reader.tryPeekNullTerminatedStr() == "meow");
    CHECK(reader.tryPeekNullTerminatedStr() == "meow");
    CHECK(reader.pos().bits() == 0);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryReadNullTerminatedStr() advances", "", LeReader,
                   BeReader)
{
    TestType reader {theStrData, theLogger};

    CHECK(reader.tryReadNullTerminatedStr() == "meow");
    CHECK(reader.pos().bytes() == 5);
}

TEMPLATE_TEST_CASE("bt2c::SimpleBinReader::tryReadNullTerminatedStr() reads consecutive strings",
                   "", LeReader, BeReader)
{
    TestType reader {theStrData, theLogger};

    CHECK(reader.tryReadNullTerminatedStr() == "meow");
    CHECK(reader.tryReadNullTerminatedStr() == "bobo");
    CHECK(reader.pos().bytes() == 10);

    /* Last string is empty and its null character is the last byte */
    CHECK(reader.tryReadNullTerminatedStr() == "");
    CHECK(reader.pos().bytes() == 11);
    CHECK(reader.remainingLen().bits() == 0);
}

TEMPLATE_TEST_CASE(
    "bt2c::SimpleBinReader::tryReadNullTerminatedStr() reads from the middle of a string", "",
    LeReader, BeReader)
{
    TestType reader {theStrData, theLogger, bt2c::BitDataLen::fromBytes(2_bytes)};

    CHECK(reader.tryReadNullTerminatedStr() == "ow");
    CHECK(reader.pos().bytes() == 5);
}

TEMPLATE_TEST_CASE(
    "bt2c::SimpleBinReader::tryPeekNullTerminatedStr() returns a view into the data of the reader",
    "", LeReader, BeReader)
{
    const TestType reader {theStrData, theLogger, bt2c::BitDataLen::fromBytes(5_bytes)};
    const auto str = reader.tryPeekNullTerminatedStr();

    CHECK(str.data() == reinterpret_cast<const char *>(theStrData.data()) + 5);
    CHECK(str.size() == 4);
}

TEMPLATE_TEST_CASE(
    "bt2c::SimpleBinReader::tryPeekNullTerminatedStr() throws without any null character", "",
    LeReader, BeReader)
{
    const std::vector<std::uint8_t> data {'m', 'e', 'o', 'w'};
    const TestType reader {data, theLogger};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryPeekNullTerminatedStr();
        },
        "No null terminator found");
}

TEST_CASE("bt2c::SimpleBinReader::tryReadNullTerminatedStr() throws without any null character, "
          "leaving the reading position unchanged")
{
    const std::vector<std::uint8_t> data {'m', 'e', 'o', 'w'};
    LeReader reader {data, theLogger, bt2c::BitDataLen::fromBytes(1_bytes)};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadNullTerminatedStr();
        },
        "No null terminator found");

    CHECK(reader.pos().bytes() == 1);
}

TEST_CASE("bt2c::SimpleBinReader::tryReadNullTerminatedStr() throws at the end of the data")
{
    LeReader reader {theStrData, theLogger, bt2c::BitDataLen::fromBytes(11_bytes)};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadNullTerminatedStr();
        },
        "No null terminator found");
}

TEST_CASE("bt2c::SimpleBinReader::tryReadNullTerminatedStr() throws with empty data")
{
    LeReader reader {bt2c::ConstByteSpan {}, theLogger};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadNullTerminatedStr();
        },
        "No null terminator found");
}

TEST_CASE(
    "bt2c::SimpleBinReader::tryReadNullTerminatedStr() ignores a null character located before "
    "the reading position")
{
    const std::vector<std::uint8_t> data {0, 'm', 'e', 'o', 'w'};
    LeReader reader {data, theLogger, bt2c::BitDataLen::fromBytes(1_bytes)};

    checkThrowsAndClearError(
        [&reader] {
            reader.tryReadNullTerminatedStr();
        },
        "No null terminator found");
}

TEST_CASE("bt2c::SimpleBinReader reads a sequence of mixed data items")
{
    const std::vector<std::uint8_t> data {
        0x2a,                      /* Single byte */
        0xef, 0xbe, 0xad, 0xde,    /* 0xdeadbeef */
        'm',  'e',  'o',  'w',  0, /* `meow` */
        0x34, 0x12,                /* 0x1234 */
        0xff, 0xff,                /* Two raw bytes */
    };

    LeReader reader {data, theLogger};

    CHECK(+reader.readU8() == 0x2a);
    CHECK(reader.readInt<std::uint32_t>() == 0xdeadbeef);
    CHECK(reader.tryReadNullTerminatedStr() == "meow");
    CHECK(reader.readInt<std::int16_t>() == 0x1234);
    checkBytes(reader.readBytes(bt2c::BitDataLen::fromBytes(2_bytes)), {0xff, 0xff});
    CHECK(reader.pos().bytes() == data.size());
    CHECK(reader.remainingLen().bits() == 0);

    /* Read again from the start */
    reader.seek(0_bits);
    CHECK(+reader.readU8() == 0x2a);
    CHECK(reader.peekInt<std::uint32_t>() == 0xdeadbeef);

    /* Read again from the start with the `try*()` methods and helpers */
    reader.seek(0_bits);
    CHECK(+reader.tryReadU8() == 0x2a);
    CHECK(reader.tryReadU32() == 0xdeadbeef);
    CHECK(reader.tryReadNullTerminatedStr() == "meow");
    CHECK(reader.tryReadS16() == 0x1234);
    checkBytes(reader.tryReadBytes(bt2c::BitDataLen::fromBytes(2_bytes)), {0xff, 0xff});
    CHECK(reader.remainingLen().bits() == 0);
}
