/*
 * SPDX-FileCopyrightText: 2020-2023 Philippe Proulx <pproulx@efficios.com>
 * SPDX-FileCopyrightText: 2022 Francis Deslauriers <francis.deslauriers@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_UUID_HPP
#define BABELTRACE_CPP_COMMON_BT2C_UUID_HPP

/*
 * C++ UUID CLASSES
 * ━━━━━━━━━━━━━━━━
 * This file offers two UUID [1] classes:
 *
 * `bt2c::Uuid`:
 *     An instance contains a UUID, therefore its size is 16 bytes.
 *
 * `bt2c::UuidView`:
 *     An instance only views the bytes of an existing UUID without
 *     containing it.
 *
 * You can convert from an instance of `bt2c::Uuid` to
 * `bt2c::UuidView` implicitly. The opposite conversion
 * copies the 16 UUID bytes, therefore it's explicit: use the
 * bt2c::Uuid::Uuid(const UuidView&) constructor.
 *
 * This file also contains the {fmt} formatting functions for
 * `bt2c::Uuid` and `bt2c::UuidView`.
 *
 * [1]: https://en.wikipedia.org/wiki/Universally_unique_identifier
 */

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "common/assert.h"
#include "common/uuid.h"

namespace bt2c {

class Uuid;

/*
 * UUID view.
 *
 * A UUID view is a view of existing UUID data.
 *
 * A `UuidView` object doesn't contain its UUID data: see `Uuid` for a
 * UUID data container.
 *
 * Get the viewed bytes of a UUID view with data().
 *
 * Get a single viewed byte by index with operator[]().
 *
 * Iterate the viewed bytes with begin() and end().
 *
 * Create a textual representation of the viewed UUID with str().
 *
 * Check whether or not the viewed UUID is the nil UUID with isNil().
 */
class UuidView final
{
public:
    /* UUID byte */
    using Val = std::uint8_t;

    /* Constant data iterator */
    using ConstIter = const Val *;

public:
    /*
     * Builds a view of the 16 UUID bytes `uuid`.
     *
     * `uuid` must have at least 16 bytes available.
     */
    explicit UuidView(const Val * const uuid) noexcept
        : _mUuid {uuid}
    {
        BT_ASSERT_DBG(uuid);
    }

    /*
     * Builds a view of the UUID `uuid`.
     */
    explicit UuidView(const Uuid& uuid) noexcept;

    UuidView(const UuidView&) noexcept = default;
    UuidView& operator=(const UuidView&) noexcept = default;

    /*
     * Makes this view view the 16 UUID bytes `uuid`, returning `*this`.
     *
     * `uuid` must have at least 16 bytes available.
     */
    UuidView& operator=(const Val * const uuid) noexcept
    {
        _mUuid = uuid;
        return *this;
    }

    /*
     * Creates and returns a string containing the textual
     * representation of the viewed UUID.
     */
    std::string str() const
    {
        std::string s;

        s.resize(BT_UUID_STR_LEN);
        bt_uuid_to_str(_mUuid, &s[0]);

        return s;
    }

    /*
     * Returns whether or not the viewed UUID is equal to `other`.
     */
    bool operator==(const UuidView& other) const noexcept
    {
        return bt_uuid_compare(_mUuid, other._mUuid) == 0;
    }

    /*
     * Returns whether or not the viewed UUID is not equal to `other`.
     */
    bool operator!=(const UuidView& other) const noexcept
    {
        return !(*this == other);
    }

    /*
     * Returns whether or not the viewed UUID is less than `other`.
     */
    bool operator<(const UuidView& other) const noexcept
    {
        return bt_uuid_compare(_mUuid, other._mUuid) < 0;
    }

    /*
     * Size of a UUID in bytes, that is, 16.
     */
    static constexpr std::size_t size() noexcept
    {
        return BT_UUID_LEN;
    }

    /*
     * Pointer to the 16 viewed UUID bytes.
     */
    const Val *data() const noexcept
    {
        return _mUuid;
    }

    /*
     * Returns the viewed UUID byte at index `index`.
     *
     * `index` must be less than 16.
     */
    Val operator[](const std::size_t index) const noexcept
    {
        return _mUuid[index];
    }

    /*
     * Iterator at the first byte of the viewed UUID.
     */
    ConstIter begin() const noexcept
    {
        return _mUuid;
    }

    /*
     * Iterator _after_ the last byte of the viewed UUID.
     */
    ConstIter end() const noexcept
    {
        return _mUuid + this->size();
    }

    /*
     * Whether or not the viewed UUID is the nil UUID.
     */
    bool isNil() const noexcept
    {
        return std::all_of(this->begin(), this->end(), [](const auto byte) {
            return byte == 0;
        });
    }

private:
    const Val *_mUuid;
};

/*
 * Universally unique identifier (UUID).
 *
 * A `Uuid` instance contains the 16 bytes of a UUID: see `UuidView` to
 * have a UUID view on existing UUID data.
 *
 * Generate a new UUID with Uuid::generate().
 *
 * Get the bytes of a UUID with data().
 *
 * Get a single byte by index with operator[]().
 *
 * Iterate the bytes with begin() and end().
 *
 * Create a textual representation of the UUID with str().
 *
 * Check whether or not the UUID is the nil UUID with isNil().
 *
 * Validate a UUID string with Uuid::isValidUuidStr().
 */
class Uuid final
{
public:
    using Val = UuidView::Val;
    using ConstIter = UuidView::ConstIter;

public:
    /*
     * Builds the nil UUID.
     */
    explicit Uuid() noexcept = default;

    /*
     * Builds a UUID containing a copy of the 16 bytes `uuid`.
     *
     * `uuid` must have at least 16 bytes available.
     */
    explicit Uuid(const Val * const uuid) noexcept
    {
        this->_setFromPtr(uuid);
    }

    /*
     * Builds a UUID containing the bytes represented by `str`.
     *
     * `str` must be a valid standard textual representation of a
     * UUID, for example `40311ef2-16a5-4a16-8ef4-10783d8701ab`
     * (see isValidUuidStr()).
     */
    explicit Uuid(const std::string_view str) noexcept
    {
        const auto ret = bt_uuid_from_str(str.data(), str.data() + str.size(), _mUuid.data());
        BT_ASSERT(ret == 0);
    }

    /*
     * Builds a UUID containing a copy of the 16 bytes viewed by `view`.
     */
    explicit Uuid(const UuidView& view) noexcept
        : Uuid {view.data()}
    {
    }

    Uuid(const Uuid&) noexcept = default;
    Uuid& operator=(const Uuid&) noexcept = default;

    /*
     * Makes this UUID contain a copy of the 16 UUID bytes `uuid`,
     * returning `*this`.
     *
     * `uuid` must have at least 16 bytes available.
     */
    Uuid& operator=(const Val * const uuid) noexcept
    {
        this->_setFromPtr(uuid);
        return *this;
    }

    /*
     * Generates and returns a new UUID.
     */
    static Uuid generate() noexcept
    {
        bt_uuid_t uuidGen;

        bt_uuid_generate(uuidGen);
        return Uuid {uuidGen};
    }

    /*
     * Creates and returns a string containing the textual
     * representation of this UUID.
     */
    std::string str() const
    {
        return this->_view().str();
    }

    /*
     * Returns whether or not this UUID is equal to `other`.
     */
    bool operator==(const Uuid& other) const noexcept
    {
        return this->_view() == other._view();
    }

    /*
     * Returns whether or not this UUID is not equal to `other`.
     */
    bool operator!=(const Uuid& other) const noexcept
    {
        return this->_view() != other._view();
    }

    /*
     * Returns whether or not this UUID is less than `other`.
     */
    bool operator<(const Uuid& other) const noexcept
    {
        return this->_view() < other._view();
    }

    /*
     * Creates a view of this UUID.
     *
     * The returned UUID view must not outlive this UUID.
     */
    operator UuidView() const noexcept
    {
        return this->_view();
    }

    /*
     * Size of a UUID in bytes, that is, 16.
     */
    static constexpr std::size_t size() noexcept
    {
        return UuidView::size();
    }

    /*
     * Pointer to the 16 bytes of this UUID.
     */
    const Val *data() const noexcept
    {
        return _mUuid.data();
    }

    /*
     * Returns the UUID byte at index `index`.
     *
     * `index` must be less than 16.
     */
    Val operator[](const std::size_t index) const noexcept
    {
        return this->_view()[index];
    }

    /*
     * Iterator at the first byte of this UUID.
     */
    ConstIter begin() const noexcept
    {
        return this->_view().begin();
    }

    /*
     * Iterator _after_ the last byte of this UUID.
     */
    ConstIter end() const noexcept
    {
        return this->_view().end();
    }

    /*
     * Whether or not this UUID is the nil UUID.
     */
    bool isNil() const noexcept
    {
        return this->_view().isNil();
    }

    /*
     * Returns whether or not `str` is a valid UUID
     * textual representation.
     */
    static bool isValidUuidStr(const std::string_view str) noexcept
    {
        std::array<Val, Uuid::size()> tmp;

        return bt_uuid_from_str(str.data(), str.data() + str.size(), tmp.data()) == 0;
    }

private:
    /*
     * std::copy_n() won't throw when simply copying bytes below,
     * therefore this method won't throw.
     */
    void _setFromPtr(const Val * const uuid) noexcept
    {
        BT_ASSERT(uuid);
        std::copy_n(uuid, BT_UUID_LEN, std::begin(_mUuid));
    }

    UuidView _view() const noexcept
    {
        return UuidView {_mUuid.data()};
    }

    std::array<Val, UuidView::size()> _mUuid = {};
};

inline UuidView::UuidView(const Uuid& uuid) noexcept
    : _mUuid {uuid.data()}
{
}

inline std::string format_as(const UuidView uuid)
{
    return uuid.str();
}

inline std::string format_as(const bt2c::Uuid& uuid)
{
    return uuid.str();
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_UUID_HPP */
