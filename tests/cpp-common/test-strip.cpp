/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS, Inc.
 */

#include <string_view>

#include "cpp-common/bt2c/strip.hpp"

#include "catch2/catch_test_macros.hpp"

TEST_CASE("bt2c::strip() with no whitespace")
{
    CHECK(bt2c::strip("allo") == "allo");
}

TEST_CASE("bt2c::strip() with leading whitespace")
{
    CHECK(bt2c::strip("   allo") == "allo");
}

TEST_CASE("bt2c::strip() with trailing whitespace")
{
    CHECK(bt2c::strip("allo   ") == "allo");
}

TEST_CASE("bt2c::strip() with leading and trailing whitespace")
{
    CHECK(bt2c::strip("   allo   ") == "allo");
}

TEST_CASE("bt2c::strip() preserves internal whitespace")
{
    CHECK(bt2c::strip("  allo   bobo  ") == "allo   bobo");
}

TEST_CASE("bt2c::strip() with every kind of whitespace character")
{
    CHECK(bt2c::strip("\t\n\v\f\r allo \t\n\v\f\r") == "allo");
}

TEST_CASE("bt2c::strip() with an empty string")
{
    CHECK(bt2c::strip("") == "");
}

TEST_CASE("bt2c::strip() with a string containing only whitespace")
{
    CHECK(bt2c::strip("   \t\n  ") == "");
}

TEST_CASE("bt2c::strip() with a single non-whitespace character")
{
    CHECK(bt2c::strip("a") == "a");
}

TEST_CASE("bt2c::strip() with a single whitespace character")
{
    CHECK(bt2c::strip(" ") == "");
}

TEST_CASE("bt2c::strip() returns a view into the original string, without copying")
{
    static constexpr std::string_view orig {"  allo  "};
    const auto stripped = bt2c::strip(orig);

    CHECK(stripped.data() == orig.data() + 2);
    CHECK(stripped.size() == 4);
}
