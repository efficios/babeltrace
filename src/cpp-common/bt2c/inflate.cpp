/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>

#if !defined BABELTRACE_HAVE_ZSTD || !defined BABELTRACE_HAVE_ZLIB
#    include <string_view>
#endif

#ifdef BABELTRACE_HAVE_ZLIB
#    include <zlib.h>
#endif

#ifdef BABELTRACE_HAVE_ZSTD
#    include <zstd.h>
#endif

#include "logging.hpp"

#include "common/assert.h"

#if !defined BABELTRACE_HAVE_ZSTD || !defined BABELTRACE_HAVE_ZLIB
#    include "common/common.h"
#    include "common/macros.h"
#endif

#include "exc.hpp"
#include "inflate.hpp"
#include "safe-int.hpp"

namespace bt2c {

#if defined BABELTRACE_HAVE_ZSTD || defined BABELTRACE_HAVE_ZLIB

namespace {

/*
 * Makes `dst` accept more inflated data, knowing that its first
 * `pos` bytes are already filled.
 */
void growDst(std::vector<std::uint8_t>& dst, const std::size_t pos)
{
    BT_ASSERT(pos == dst.size());

    /*
     * Can't overflow: the size of a vector of bytes is at most
     * `PTRDIFF_MAX`.
     */
    dst.resize(std::max<std::size_t>((SafeIntDbg<std::size_t> {dst.size()} * std::size_t {2}).val(),
                                     64 * 1024));
}

} /* namespace */

#endif /* defined BABELTRACE_HAVE_ZSTD || defined BABELTRACE_HAVE_ZLIB */

#if !defined BABELTRACE_HAVE_ZSTD || !defined BABELTRACE_HAVE_ZLIB

namespace {

/*
 * Logs a fatal error stating that this build of Babeltrace 2 has no
 * `name` support, and aborts.
 *
 * This is deliberately not marked `[[noreturn]]`: doing so would make
 * its callers below provably non-returning too, moving the
 * `-Wmissing-noreturn` warning to each of them instead of keeping a
 * single place to silence it.
 */
BT_DIAG_PUSH
BT_DIAG_IGNORE_MISSING_NORETURN

void noSupport(const Logger& logger, const std::string_view name)
{
    BT_CPPLOGF_SPEC(logger, "This build of Babeltrace 2 has no {} support.", name);
    bt_common_abort();
}

BT_DIAG_POP

} /* namespace */

#endif /* !defined BABELTRACE_HAVE_ZSTD || !defined BABELTRACE_HAVE_ZLIB */

bool haveZstd() noexcept
{
#ifdef BABELTRACE_HAVE_ZSTD
    return true;
#else
    return false;
#endif
}

bool haveZlib() noexcept
{
#ifdef BABELTRACE_HAVE_ZLIB
    return true;
#else
    return false;
#endif
}

#ifdef BABELTRACE_HAVE_ZSTD

namespace {

struct ZstdDCtxDeleter final
{
    void operator()(ZSTD_DCtx * const dCtx) const noexcept
    {
        ZSTD_freeDCtx(dCtx);
    }
};

using ZstdDCtxUP = std::unique_ptr<ZSTD_DCtx, ZstdDCtxDeleter>;

} /* namespace */

void zstdInflate(const ConstByteSpan src, std::vector<std::uint8_t>& dst, const Logger& logger)
{
    const ZstdDCtxUP dCtx {ZSTD_createDCtx()};

    if (!dCtx) {
        throw MemoryError {};
    }

    /*
     * The frame header of `src` may announce the size of its inflated
     * data: use it as an allocation hint when it does.
     */
    {
        const auto contentLen = ZSTD_getFrameContentSize(src.data(), src.size());

        if (contentLen == ZSTD_CONTENTSIZE_ERROR) {
            BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(logger, Error, "Invalid Zstandard data.");
        }

        if (contentLen != ZSTD_CONTENTSIZE_UNKNOWN) {
            /*
             * The maximum below exists so that corrupted data can't
             * make us allocate a huge buffer at once: the inflation
             * loop grows the vector as needed anyway.
             */
            dst.resize(std::max(dst.size(), static_cast<std::size_t>(std::min<unsigned long long>(
                                                contentLen, 64 * 1024 * 1024))));
        }
    }

    ZSTD_inBuffer in {src.data(), src.size(), 0};
    ZSTD_outBuffer out {dst.data(), dst.size(), 0};

    /*
     * Last return value of ZSTD_decompressStream(): zero means the
     * current frame is completely inflated and flushed.
     */
    std::size_t lastRet = 0;

    /*
     * `src` may contain more than one frame: keep going until all its
     * bytes are consumed.
     *
     * ZSTD_decompressStream() doesn't consume the last byte of a frame
     * until it has flushed all its inflated data, therefore consuming
     * all the bytes of `src` means there's nothing left to flush,
     * unless `src` is truncated.
     *
     * Any trailing byte which isn't part of a valid frame makes
     * ZSTD_decompressStream() fail, or leaves an incomplete frame
     * behind (see the check after the loop).
     */
    while (in.pos < in.size) {
        if (out.pos == out.size) {
            growDst(dst, out.pos);
            out.dst = dst.data();
            out.size = dst.size();
        }

        lastRet = ZSTD_decompressStream(dCtx.get(), &out, &in);

        if (ZSTD_isError(lastRet)) {
            BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(logger, Error,
                                                   "Cannot inflate Zstandard data: {}: "
                                                   "in-pos={}, in-size={}, out-pos={}, out-size={}",
                                                   ZSTD_getErrorName(lastRet), in.pos, in.size,
                                                   out.pos, out.size);
        }
    }

    if (lastRet != 0) {
        BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(logger, Error,
                                               "Truncated Zstandard data: "
                                               "in-size={}, out-pos={}",
                                               in.size, out.pos);
    }

    dst.resize(out.pos);
}

#else /* BABELTRACE_HAVE_ZSTD */

void zstdInflate(ConstByteSpan, std::vector<std::uint8_t>&, const Logger& logger)
{
    noSupport(logger, "Zstandard");
}

#endif /* BABELTRACE_HAVE_ZSTD */

#ifdef BABELTRACE_HAVE_ZLIB

namespace {

struct ZlibInflateEnder final
{
    void operator()(z_stream * const strm) const noexcept
    {
        inflateEnd(strm);
    }
};

/*
 * Unique pointer which doesn't own the pointed `z_stream` structure
 * itself: its only purpose is to end the inflate stream.
 */
using ZlibInflateStreamUP = std::unique_ptr<z_stream, ZlibInflateEnder>;

/*
 * Returns `len`, capped to what an `uInt` may hold.
 */
uInt zlibAvail(const std::size_t len) noexcept
{
    return static_cast<uInt>(std::min<std::size_t>(len, std::numeric_limits<uInt>::max()));
}

} /* namespace */

void zlibInflate(const ConstByteSpan src, std::vector<std::uint8_t>& dst, const Logger& logger)
{
    z_stream strm {};

    if (const auto ret = inflateInit(&strm); ret != Z_OK) {
        if (ret == Z_MEM_ERROR) {
            throw MemoryError {};
        }

        BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(logger, Error,
                                               "Cannot initialize zlib inflate stream: {}",
                                               strm.msg ? strm.msg : zError(ret));
    }

    const ZlibInflateStreamUP strmUp {&strm};
    SafeIntDbg<std::size_t> srcPos, dstPos;

    while (true) {
        if (dstPos == dst.size()) {
            growDst(dst, dstPos.val());
        }

        /*
         * `avail_in` and `avail_out` are `uInt` fields: feed zlib at
         * most what they may hold at each iteration.
         */
        const auto availIn = zlibAvail((SafeIntDbg<std::size_t> {src.size()} - srcPos).val());
        const auto availOut = zlibAvail((SafeIntDbg<std::size_t> {dst.size()} - dstPos).val());

        strm.next_in = const_cast<Bytef *>(src.data() + srcPos.val());
        strm.avail_in = availIn;
        strm.next_out = dst.data() + dstPos.val();
        strm.avail_out = availOut;

        const auto ret = inflate(&strm, Z_NO_FLUSH);

        /* zlib consumes and produces at most what we offer */
        srcPos += std::size_t {availIn - strm.avail_in};
        dstPos += std::size_t {availOut - strm.avail_out};

        if (ret == Z_STREAM_END) {
            /*
             * Be strict: `src` must contain exactly one zlib stream,
             * without any trailing byte.
             */
            if (srcPos != src.size()) {
                BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(
                    logger, Error, "Unexpected data after zlib stream: src-pos={}, src-size={}",
                    srcPos.val(), src.size());
            }

            break;
        }

        /*
         * `Z_BUF_ERROR` means no progress was possible: because the
         * loop always offers some output space, this means `src`
         * is truncated.
         */
        if (ret != Z_OK) {
            BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(
                logger, Error,
                "Cannot inflate zlib data: {}: "
                "next-in={}, avail-in={}, next-out={}, avail-out={}",
                strm.msg ? strm.msg : zError(ret), fmt::ptr(strm.next_in), strm.avail_in,
                fmt::ptr(strm.next_out), strm.avail_out);
        }
    }

    dst.resize(dstPos.val());
}

#else /* BABELTRACE_HAVE_ZLIB */

void zlibInflate(ConstByteSpan, std::vector<std::uint8_t>&, const Logger& logger)
{
    noSupport(logger, "zlib");
}

#endif /* BABELTRACE_HAVE_ZLIB */

} /* namespace bt2c */
