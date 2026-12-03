/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS Inc.
 */

#ifndef BABELTRACE_TESTS_LIB_UTILS_MIP_VERSION_RANGE_HPP
#define BABELTRACE_TESTS_LIB_UTILS_MIP_VERSION_RANGE_HPP

#include <cstdint>
#include <optional>

#include "common/assert.h"
#include "cpp-common/bt2/mip.hpp"

/*
 * Inclusive range of MIP versions.
 *
 * Iterate a MIP version range with a range-based `for` loop to get its
 * MIP versions, in ascending order.
 */
class MipVersionRange final
{
public:
    /*
     * MIP version range iterator.
     */
    class Iterator final
    {
    public:
        explicit Iterator(const std::uint64_t mipVersion) noexcept
            : _mMipVersion {mipVersion}
        {
        }

        std::uint64_t operator*() const noexcept
        {
            return _mMipVersion;
        }

        Iterator& operator++() noexcept
        {
            ++_mMipVersion;
            return *this;
        }

        bool operator==(const Iterator other) const noexcept
        {
            return _mMipVersion == other._mMipVersion;
        }

        bool operator!=(const Iterator other) const noexcept
        {
            return !(*this == other);
        }

    private:
        std::uint64_t _mMipVersion;
    };

    /*
     * Builds a MIP version range from `first` to `last`, or from
     * `first` to the maximal MIP version (bt2::getMaximalMipVersion())
     * if `last` isn't set.
     */
    explicit MipVersionRange(const std::uint64_t first,
                             const std::optional<std::uint64_t> last = {}) noexcept
        : _mFirst {first},
          _mLast {last.value_or(bt2::getMaximalMipVersion())}
    {
        BT_ASSERT(_mFirst <= _mLast);
        BT_ASSERT(_mLast <= bt2::getMaximalMipVersion());
    }

    std::uint64_t first() const noexcept
    {
        return _mFirst;
    }

    std::uint64_t last() const noexcept
    {
        return _mLast;
    }

    Iterator begin() const noexcept
    {
        return Iterator {_mFirst};
    }

    Iterator end() const noexcept
    {
        return Iterator {_mLast + 1};
    }

private:
    std::uint64_t _mFirst;
    std::uint64_t _mLast;
};

/* All the supported MIP versions */
inline const auto allMipVersions = MipVersionRange {0};

/* MIP 0 only */
inline const auto mip0Only = MipVersionRange {0, 0};

/* MIP 1 and up */
inline const auto mip1AndUp = MipVersionRange {1};

#endif /* BABELTRACE_TESTS_LIB_UTILS_MIP_VERSION_RANGE_HPP */
