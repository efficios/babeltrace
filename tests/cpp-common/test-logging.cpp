/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <cerrno>
#include <cstdint>
#include <string>
#include <string_view>

#include <fmt/format.h>
#include <glib.h>

#include "cpp-common/bt2/error.hpp"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/bt2c/exc.hpp"
#include "cpp-common/bt2c/logging.hpp"
#include "cpp-common/bt2c/text-loc.hpp"

#include "catch2/catch_test_macros.hpp"

/*
 * These tests check the messages of `bt2c::Logger` through the error
 * causes it appends to the error of the current thread: an appended
 * cause has exactly the formatted message but without the variable
 * parts of a printed log line (timestamp, process/thread IDs,
 * terminal colors).
 *
 * The logger of each test has the `None` level so that it never prints
 * anything: the methods which append an error cause format the message
 * whatever the current logging level.
 */

namespace {

constexpr auto modName = "test-logging";

/*
 * Rendered context fields of makeLoggerWithFields().
 */
constexpr auto fieldsStr = R"(path="trace/ch0", fd=37)";

/*
 * Returns a logger which never prints anything.
 */
bt2c::Logger makeLogger()
{
    return bt2c::Logger {modName, "TEST", bt2c::Logger::Level::None};
}

/*
 * Returns a logger which never prints anything, with the context
 * fields `path="trace/ch0"` and `fd=37`.
 */
bt2c::Logger makeLoggerWithFields()
{
    auto logger = makeLogger();

    logger.setCtxField("path", "trace/ch0");
    logger.setCtxField("fd", 37);
    return logger;
}

/*
 * Takes the error of the current thread, checks that it has exactly
 * one cause, and returns the message of this cause.
 */
std::string takeSingleCauseMsg()
{
    const auto error = bt2::takeCurrentThreadError();

    REQUIRE(error);
    REQUIRE(error.length() == 1);
    return error[0].message().str();
}

/*
 * Appends an error cause having the message `msg` using `logger`, and
 * then returns the effective message of this cause.
 */
std::string causeMsg(const bt2c::Logger& logger, const std::string_view msg)
{
    BT_CPPLOGE_APPEND_CAUSE_SPEC(logger, "{}", msg);
    return takeSingleCauseMsg();
}

/*
 * Returns `prefix` followed with the context fields
 * of makeLoggerWithFields().
 */
std::string withFields(const std::string_view prefix)
{
    return std::string {prefix} + fieldsStr;
}

/*
 * Returns the message for `errno` value `errnoVal`.
 *
 * The exact message depends on the platform, therefore the tests build
 * their expected messages with this function.
 */
std::string errnoMsg(const int errnoVal)
{
    return g_strerror(errnoVal);
}

/*
 * Type which {fmt} formats through format_as().
 */
struct Version final
{
    unsigned int major;
    unsigned int minor;
};

std::string format_as(const Version version)
{
    return fmt::format("{}.{}", version.major, version.minor);
}

} /* namespace */

TEST_CASE("bt2c::Logger::log() appends an error cause without context fields")
{
    const auto logger = makeLogger();

    CHECK(causeMsg(logger, "Cannot read file.") == "Cannot read file.");
    CHECK(causeMsg(logger, "Cannot read file: index=17") == "Cannot read file: index=17");

    BT_CPPLOGE_APPEND_CAUSE_SPEC(logger, "Cannot read {} bytes: offset={}", 17, 1024);
    CHECK(takeSingleCauseMsg() == "Cannot read 17 bytes: offset=1024");
}

TEST_CASE("bt2c::Logger::log() appends an error cause whatever the logging level")
{
    const auto logger = makeLoggerWithFields();

    REQUIRE_FALSE(logger.wouldLog(bt2c::Logger::Level::Fatal));
    CHECK(causeMsg(logger, "Cannot read file.") == withFields("Cannot read file: "));
}

TEST_CASE("bt2c::Logger::log() appends an error cause with the actor and source location")
{
    const auto logger = makeLogger();
    const std::uint64_t lineNo = __LINE__ + 1;
    BT_CPPLOGE_APPEND_CAUSE_SPEC(logger, "Cannot read file.");

    const auto error = bt2::takeCurrentThreadError();

    REQUIRE(error);
    REQUIRE(error.length() == 1);

    const auto cause = error[0];

    CHECK(cause.actorType() == bt2::ErrorCauseActorType::Unknown);
    CHECK(cause.moduleName() == modName);
    CHECK(cause.fileName() == __FILE__);
    CHECK(cause.lineNumber() == lineNo);
}

TEST_CASE("bt2c::Logger::log() appends context fields to prose with a trailing period")
{
    CHECK(causeMsg(makeLoggerWithFields(), "Indexing stream file.") ==
          withFields("Indexing stream file: "));
}

TEST_CASE("bt2c::Logger::log() appends context fields to prose without a trailing period")
{
    CHECK(causeMsg(makeLoggerWithFields(), "Indexing stream file") ==
          withFields("Indexing stream file: "));
}

TEST_CASE("bt2c::Logger::log() appends context fields to an empty message")
{
    /* Nothing to separate the fields from: no `: ` */
    CHECK(causeMsg(makeLoggerWithFields(), "") == fieldsStr);

    /* Empty once the trailing period is removed */
    CHECK(causeMsg(makeLoggerWithFields(), ".") == fieldsStr);

    /* Without context fields, the message is left as is */
    CHECK(causeMsg(makeLogger(), "").empty());
    CHECK(causeMsg(makeLogger(), ".") == ".");
}

TEST_CASE("bt2c::Logger::log() appends context fields to prose following a colon")
{
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot read file: permission denied") ==
          withFields("Cannot read file: permission denied: "));
}

TEST_CASE("bt2c::Logger::log() appends context fields to a field list following prose")
{
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode packet: index=1867") ==
          withFields("Cannot decode packet: index=1867, "));
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode packet: index=1867, offset=4096") ==
          withFields("Cannot decode packet: index=1867, offset=4096, "));
}

TEST_CASE("bt2c::Logger::log() appends context fields to a field list without prose")
{
    CHECK(causeMsg(makeLoggerWithFields(), "index=1867") == withFields("index=1867, "));
    CHECK(causeMsg(makeLoggerWithFields(), "index=1867, offset=4096") ==
          withFields("index=1867, offset=4096, "));
}

TEST_CASE("bt2c::Logger::log() appends context fields to a field list ending with an empty value")
{
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot find: name=") ==
          withFields("Cannot find: name=, "));
}

TEST_CASE("bt2c::Logger::log() recognizes the field names of an existing field list")
{
    /* Valid field names: continue the field list */
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode: _stream-id.v2=3") ==
          withFields("Cannot decode: _stream-id.v2=3, "));
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode: ID=3") ==
          withFields("Cannot decode: ID=3, "));

    /* Invalid field names: start a new field list */
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode: 2nd=3") ==
          withFields("Cannot decode: 2nd=3: "));
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode: stream id=3") ==
          withFields("Cannot decode: stream id=3: "));
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode: -id=3") ==
          withFields("Cannot decode: -id=3: "));
}

TEST_CASE("bt2c::Logger::log() only considers `, ` and `: ` as field list separators")
{
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode:id=3") ==
          withFields("Cannot decode:id=3: "));
    CHECK(causeMsg(makeLoggerWithFields(), "Cannot decode,id=3") ==
          withFields("Cannot decode,id=3: "));
}

/*
 * Known limitation: the logger ignores double quotes, so a `, ` or `: `
 * within the last value starts a new field list instead of continuing
 * the existing one.
 */
TEST_CASE("bt2c::Logger::log() ignores double quotes (known limitation)")
{
    CHECK(causeMsg(makeLoggerWithFields(), R"(Cannot open file: name="a, b")") ==
          withFields(R"(Cannot open file: name="a, b": )"));
    CHECK(causeMsg(makeLoggerWithFields(), R"(Cannot open file: name="a: b")") ==
          withFields(R"(Cannot open file: name="a: b": )"));
}

TEST_CASE("bt2c::Logger::setCtxField() makes string-like context field values double-quoted")
{
    auto logger = makeLogger();
    const std::string str {"str"};
    char chars[] = "chars";

    logger.setCtxField("string", str);
    logger.setCtxField("string-rvalue", std::string {"rvalue"});
    logger.setCtxField("string-view", std::string_view {"view"});
    logger.setCtxField("c-string-view", bt2c::CStringView {"cview"});
    logger.setCtxField("literal", "literal");
    logger.setCtxField("const-char-ptr", static_cast<const char *>("ptr"));
    logger.setCtxField("char-ptr", static_cast<char *>(chars));

    CHECK(causeMsg(logger, "Done.") ==
          R"(Done: string="str", string-rvalue="rvalue", string-view="view", )"
          R"(c-string-view="cview", literal="literal", const-char-ptr="ptr", )"
          R"(char-ptr="chars")");
}

TEST_CASE("bt2c::Logger::setCtxField() makes other context field values not double-quoted")
{
    auto logger = makeLogger();

    logger.setCtxField("int", 37);
    logger.setCtxField("negative", -5);
    logger.setCtxField("unsigned", 18'446'744'073'709'551'615ULL);
    logger.setCtxField("char", 'x');
    logger.setCtxField("bool", true);
    logger.setCtxField("double", 1.5);
    logger.setCtxField("version", Version {2, 1});

    CHECK(causeMsg(logger, "Done.") ==
          "Done: int=37, negative=-5, unsigned=18446744073709551615, char=x, bool=true, "
          "double=1.5, version=2.1");
}

TEST_CASE("bt2c::Logger::setExactCtxField() sets exact context field values")
{
    auto logger = makeLogger();

    logger.setExactCtxField("addr", "0xdeadbeef");
    logger.setExactCtxField("mode", "rw");
    logger.setExactCtxField("name", R"("quoted")");

    CHECK(causeMsg(logger, "Done.") == R"(Done: addr=0xdeadbeef, mode=rw, name="quoted")");
}

TEST_CASE("bt2c::Logger::setCtxField() keeps the position of a modified context field")
{
    auto logger = makeLogger();

    logger.setCtxField("a", 1);
    logger.setCtxField("b", 2);
    logger.setCtxField("c", 3);
    logger.setCtxField("b", 20);
    CHECK(causeMsg(logger, "Done.") == "Done: a=1, b=20, c=3");

    logger.setExactCtxField("a", "one");
    CHECK(causeMsg(logger, "Done.") == "Done: a=one, b=20, c=3");

    REQUIRE(logger.ctxFields().size() == 3);
    CHECK(logger.ctxFields()[0].name == "a");
    CHECK(logger.ctxFields()[0].value == "one");
    CHECK(logger.ctxFields()[1].name == "b");
    CHECK(logger.ctxFields()[1].value == "20");
}

TEST_CASE("bt2c::Logger::unsetCtxField() removes context fields")
{
    auto logger = makeLogger();

    logger.setCtxField("a", 1);
    logger.setCtxField("b", 2);
    logger.setCtxField("c", 3);

    /* Remove the middle field */
    logger.unsetCtxField("b");
    CHECK(causeMsg(logger, "Done.") == "Done: a=1, c=3");

    /* Removing an unknown field does nothing */
    logger.unsetCtxField("b");
    logger.unsetCtxField("unknown");
    CHECK(causeMsg(logger, "Done.") == "Done: a=1, c=3");

    /* The name may be a substring */
    logger.unsetCtxField(std::string_view {"c-and-more"}.substr(0, 1));
    CHECK(causeMsg(logger, "Done.") == "Done: a=1");

    /* Without context fields, the message is left as is */
    logger.unsetCtxField(std::string {"a"});
    CHECK(logger.ctxFields().empty());
    CHECK(causeMsg(logger, "Done.") == "Done.");
}

TEST_CASE("bt2c::Logger::ctxFields() returns context fields in insertion order")
{
    auto logger = makeLogger();

    CHECK(logger.ctxFields().empty());

    logger.setCtxField("zeta", "z");
    logger.setCtxField("alpha", 1);
    logger.setExactCtxField("mu", "m");

    const auto& fields = logger.ctxFields();

    REQUIRE(fields.size() == 3);
    CHECK(fields[0].name == "zeta");
    CHECK(fields[0].value == R"("z")");
    CHECK(fields[1].name == "alpha");
    CHECK(fields[1].value == "1");
    CHECK(fields[2].name == "mu");
    CHECK(fields[2].value == "m");
    CHECK(causeMsg(logger, "Done.") == R"(Done: zeta="z", alpha=1, mu=m)");
}

TEST_CASE("bt2c::Logger::Logger() inherits the context fields of a parent logger")
{
    const auto parent = makeLoggerWithFields();
    const bt2c::Logger child {parent, "CHILD"};

    CHECK(child.tag() == "CHILD");
    CHECK(causeMsg(child, "Indexing stream file.") == withFields("Indexing stream file: "));
}

TEST_CASE("bt2c::Logger::Logger() copies the context fields of a parent logger")
{
    auto parent = makeLoggerWithFields();
    bt2c::Logger child {parent, "CHILD"};

    /* Changes to the parent don't affect the child */
    parent.setCtxField("path", "other");
    parent.setCtxField("parent-only", 1);
    CHECK(causeMsg(child, "Done.") == withFields("Done: "));

    /* Changes to the child don't affect the parent */
    child.unsetCtxField("fd");
    child.setCtxField("child-only", 2);
    CHECK(causeMsg(parent, "Done.") == R"(Done: path="other", fd=37, parent-only=1)");
    CHECK(causeMsg(child, "Done.") == R"(Done: path="trace/ch0", child-only=2)");
}

TEST_CASE("bt2c::Logger::logErrno() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const auto expectedPrefix = "Cannot open file: " + errnoMsg(ENOENT);

    /* Empty message, like in `bt2c::MemMap` */
    errno = ENOENT;
    BT_CPPLOGE_ERRNO_APPEND_CAUSE_SPEC(logger, "Cannot open file", "");
    CHECK(takeSingleCauseMsg() == withFields(expectedPrefix + ": "));

    /*
     * Message with a single period (empty once the period is removed,
     * but the `errno` message precedes it)
     */
    errno = ENOENT;
    BT_CPPLOGE_ERRNO_APPEND_CAUSE_SPEC(logger, "Cannot open file", ".");
    CHECK(takeSingleCauseMsg() == withFields(expectedPrefix + ": "));

    /* Message with a field list, like in `bt2c::MemMap` */
    errno = ENOENT;
    BT_CPPLOGE_ERRNO_APPEND_CAUSE_SPEC(logger, "Cannot open file", ": offset={}, len={}", 0, 4096);
    CHECK(takeSingleCauseMsg() == withFields(expectedPrefix + ": offset=0, len=4096, "));
}

TEST_CASE("bt2c::Logger::logErrorErrnoAndThrow() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const auto func = [&logger] {
        errno = ENOENT;
        BT_CPPLOGE_ERRNO_APPEND_CAUSE_AND_THROW_SPEC(logger, bt2c::Error, "Cannot stat file", "");
    };

    CHECK_THROWS_AS(func(), bt2c::Error);
    CHECK(takeSingleCauseMsg() == withFields("Cannot stat file: " + errnoMsg(ENOENT) + ": "));
}

TEST_CASE("bt2c::Logger::logErrorErrnoAndRethrow() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const auto func = [&logger] {
        try {
            throw bt2c::OverflowError {};
        } catch (...) {
            errno = ENOENT;
            BT_CPPLOGE_ERRNO_APPEND_CAUSE_AND_RETHROW_SPEC(logger, "Cannot stat file", "");
        }
    };

    CHECK_THROWS_AS(func(), bt2c::OverflowError);
    CHECK(takeSingleCauseMsg() == withFields("Cannot stat file: " + errnoMsg(ENOENT) + ": "));
}

TEST_CASE("bt2c::Logger::logTextLoc() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const bt2c::TextLoc loc {10, 2, 4};

    BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_SPEC(logger, loc, "Unexpected token.");
    CHECK(takeSingleCauseMsg() == withFields("[3:5 @ 10 bytes] Unexpected token: "));

    BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_SPEC(logger, loc, "Unexpected token: token={}", "]");
    CHECK(takeSingleCauseMsg() == withFields("[3:5 @ 10 bytes] Unexpected token: token=], "));

    /* Empty message: the text location prefix ends with a space */
    BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_SPEC(logger, loc, "");
    CHECK(takeSingleCauseMsg() == withFields("[3:5 @ 10 bytes] "));
}

TEST_CASE("bt2c::Logger::logErrorTextLocAndThrow() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const bt2c::TextLoc loc {10, 2, 4};

    CHECK_THROWS_AS((BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_THROW_SPEC(logger, bt2c::Error, loc,
                                                                     "Unexpected token.")),
                    bt2c::Error);
    CHECK(takeSingleCauseMsg() == withFields("[3:5 @ 10 bytes] Unexpected token: "));
}

TEST_CASE("bt2c::Logger::logErrorTextLocAndRethrow() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const bt2c::TextLoc loc {10, 2, 4};
    const auto func = [&logger, &loc] {
        try {
            throw bt2c::OverflowError {};
        } catch (...) {
            BT_CPPLOGE_TEXT_LOC_APPEND_CAUSE_AND_RETHROW_SPEC(logger, loc, "Unexpected token.");
        }
    };

    CHECK_THROWS_AS(func(), bt2c::OverflowError);
    CHECK(takeSingleCauseMsg() == withFields("[3:5 @ 10 bytes] Unexpected token: "));
}

TEST_CASE("bt2c::Logger::logErrorAndThrow() appends context fields")
{
    const auto logger = makeLoggerWithFields();

    CHECK_THROWS_AS((BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(
                        logger, bt2c::Error, "Cannot decode packet: index={}", 1867)),
                    bt2c::Error);
    CHECK(takeSingleCauseMsg() == withFields("Cannot decode packet: index=1867, "));
}

TEST_CASE("bt2c::Logger::logErrorAndRethrow() appends context fields")
{
    const auto logger = makeLoggerWithFields();
    const auto func = [&logger] {
        try {
            throw bt2c::OverflowError {};
        } catch (...) {
            BT_CPPLOGE_APPEND_CAUSE_AND_RETHROW_SPEC(logger, "Cannot decode packet.");
        }
    };

    CHECK_THROWS_AS(func(), bt2c::OverflowError);
    CHECK(takeSingleCauseMsg() == withFields("Cannot decode packet: "));
}
