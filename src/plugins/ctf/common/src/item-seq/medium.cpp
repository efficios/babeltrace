/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#include "common/assert.h"

#include "medium.hpp"

namespace ctf::src {

Buf::Buf(const std::uint8_t * const addr, const bt2c::ByteDataLen size) noexcept
    : _mAddr {addr},
      _mSize {size}
{
}

Buf Buf::slice(const bt2c::ByteDataLen offset) const noexcept
{
    BT_ASSERT_DBG(offset <= _mSize);
    return Buf {_mAddr + offset.bytes(), _mSize.subDbg(offset)};
}

} /* namespace ctf::src */
