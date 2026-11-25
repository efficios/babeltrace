/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2016-2017 Philippe Proulx <pproulx@efficios.com>
 * Copyright 2016 Jérémie Galarneau <jeremie.galarneau@efficios.com>
 * Copyright 2010-2011 EfficiOS Inc. and Linux Foundation
 */

#include <fmt/format.h>
#include <glib.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

#include "compat/endian.h"         /* IWYU pragma: keep  */
#include "compat/mman.h"           /* IWYU: pragma keep  */
#include "cpp-common/bt2c/fmt.hpp" /* IWYU pragma: keep */
#include "cpp-common/bt2c/glib-up.hpp"

#include "../common/lttng-index.hpp"
#include "../common/src/pkt-props.hpp"
#include "data-stream-file.hpp"

using namespace bt2c::literals::datalen;

static bt2c::BitDataLen getFileSize(const char * const path, const bt2c::Logger& logger)
{
    struct stat st;
    if (stat(path, &st) != 0) {
        BT_CPPLOGE_ERRNO_APPEND_CAUSE_AND_THROW_SPEC(
            logger, bt2::Error, "Failed to stat stream file", ": path={}", path);
    }

    return bt2c::BitDataLen::fromBytes(st.st_size);
}

ctf_fs_ds_file_info::ctf_fs_ds_file_info(std::string path, const bt2c::Logger& parentLogger)
    : _mLogger {parentLogger, "PLUGIN/SRC.CTF.FS/DS-FILE-INFO"},
      _mPath(std::move(path)),
      _mSize(getFileSize(_mPath.c_str(), _mLogger))
{
}

void ctf_fs_ds_index::updateOffsetsInStream()
{
    auto offsetInStream = 0_bits;

    for (ctf_fs_ds_index_entry& entry : this->entries) {
        entry.offsetInStream = offsetInStream;
        offsetInStream += entry.packetSize;
    }
}

static std::optional<ctf_fs_ds_index> build_index_from_idx_file(const ctf_fs_ds_file_info& fileInfo,
                                                                const ctf::src::TraceCls& traceCls)
{
    const char *path = fileInfo.path().c_str();
    BT_CPPLOGI_SPEC(fileInfo.logger(), "Building index from .idx file of stream file {}", path);

    /* Look for index file in relative path index/name.idx. */
    bt2c::GCharUP basename {g_path_get_basename(path)};
    if (!basename) {
        BT_CPPLOGE_SPEC(fileInfo.logger(), "Cannot get the basename of datastream file {}", path);
        return std::nullopt;
    }

    bt2c::GCharUP directory {g_path_get_dirname(path)};
    if (!directory) {
        BT_CPPLOGE_SPEC(fileInfo.logger(), "Cannot get dirname of datastream file {}", path);
        return std::nullopt;
    }

    std::string index_basename = fmt::format("{}.idx", basename.get());
    bt2c::GCharUP index_file_path {
        g_build_filename(directory.get(), "index", index_basename.c_str(), NULL)};
    bt2c::GMappedFileUP mapped_file {g_mapped_file_new(index_file_path.get(), FALSE, NULL)};
    if (!mapped_file) {
        BT_CPPLOGD_SPEC(fileInfo.logger(), "Cannot create new mapped file {}",
                        index_file_path.get());
        return std::nullopt;
    }

    /*
     * The g_mapped_file API limits us to 4GB files on 32-bit.
     * Traces with such large indexes have never been seen in the wild,
     * but this would need to be adjusted to support them.
     */
    gsize filesize = g_mapped_file_get_length(mapped_file.get());
    if (filesize < sizeof(ctf_packet_index_file_hdr)) {
        BT_CPPLOGW_SPEC(fileInfo.logger(),
                        "Invalid LTTng trace index file: "
                        "file size ({} bytes) < header size ({} bytes)",
                        filesize, sizeof(ctf_packet_index_file_hdr));
        return std::nullopt;
    }

    const char *mmap_begin = g_mapped_file_get_contents(mapped_file.get());
    const ctf_packet_index_file_hdr *header = (const ctf_packet_index_file_hdr *) mmap_begin;

    const char *file_pos = g_mapped_file_get_contents(mapped_file.get()) + sizeof(*header);
    if (be32toh(header->magic) != CTF_INDEX_MAGIC) {
        BT_CPPLOGW_SPEC(fileInfo.logger(),
                        "Invalid LTTng trace index: \"magic\" field validation failed");
        return std::nullopt;
    }

    uint32_t version_major = be32toh(header->index_major);
    uint32_t version_minor = be32toh(header->index_minor);
    if (version_major != 1) {
        BT_CPPLOGW_SPEC(fileInfo.logger(), "Unknown LTTng trace index version: major={}, minor={}",
                        version_major, version_minor);
        return std::nullopt;
    }

    size_t file_index_entry_size = be32toh(header->packet_index_len);
    if (file_index_entry_size < CTF_INDEX_1_0_SIZE) {
        BT_CPPLOGW_SPEC(
            fileInfo.logger(),
            "Invalid `packet_index_len` in LTTng trace index file (`packet_index_len` < CTF index 1.0 index entry size): "
            "packet_index_len={}, CTF_INDEX_1_0_SIZE={}",
            file_index_entry_size, CTF_INDEX_1_0_SIZE);
        return std::nullopt;
    }

    size_t file_entry_count = (filesize - sizeof(*header)) / file_index_entry_size;
    if ((filesize - sizeof(*header)) % file_index_entry_size) {
        BT_CPPLOGW_SPEC(fileInfo.logger(),
                        "Invalid LTTng trace index: the index's size after the header "
                        "({} bytes) is not a multiple of the index entry size "
                        "({} bytes)",
                        (filesize - sizeof(*header)), sizeof(*header));
        return std::nullopt;
    }

    /*
     * We need the clock class to convert cycles to ns.  For that, we need the
     * stream class.  Read the stream class id from the first packet's header.
     * We don't know the size of that packet yet, so pretend that it spans the
     * whole file (the reader will only read the header anyway).
     */
    ctf_fs_ds_index_entry tempIndexEntry {path, 0_bits, fileInfo.size()};
    ctf_fs_ds_index tempIndex;
    tempIndex.entries.emplace_back(tempIndexEntry);

    ctf::src::fs::Medium::UP medium =
        std::make_unique<ctf::src::fs::Medium>(tempIndex, fileInfo.logger());
    ctf::src::PktProps props =
        ctf::src::readPktProps(traceCls, std::move(medium), 0_bits, fileInfo.logger());

    const ctf::src::DataStreamCls *sc = props.dataStreamCls;
    BT_ASSERT(sc);
    if (!sc->defClkCls()) {
        BT_CPPLOGI_SPEC(fileInfo.logger(), "Cannot find stream class's default clock class.");
        return std::nullopt;
    }

    ctf_fs_ds_index index;
    ctf_fs_ds_index_entry *prev_index_entry = nullptr;
    auto totalPacketsSize = 0_bits;

    try {
        for (size_t i = 0; i < file_entry_count; i++) {
            struct ctf_packet_index *file_index = (struct ctf_packet_index *) file_pos;
            const auto packetSize = bt2c::BitDataLen::fromBits(be64toh(file_index->packet_size));

            if (packetSize.hasExtraBits()) {
                BT_CPPLOGW_SPEC(fileInfo.logger(),
                                "Invalid packet size encountered in LTTng trace index file");
                return std::nullopt;
            }

            const auto offset = bt2c::BitDataLen::fromBytes(be64toh(file_index->offset));

            if (i != 0 && offset < prev_index_entry->offsetInFile) {
                BT_CPPLOGW_SPEC(
                    fileInfo.logger(),
                    "Invalid, non-monotonic, packet offset encountered in LTTng trace index file: "
                    "previous-offset={}, current-offset={}",
                    prev_index_entry->offsetInFile, offset);
                return std::nullopt;
            }

            ctf_fs_ds_index_entry index_entry {path, offset, packetSize};
            index_entry.timestamp_begin = be64toh(file_index->timestamp_begin);
            index_entry.timestamp_end = be64toh(file_index->timestamp_end);
            if (index_entry.timestamp_end < index_entry.timestamp_begin) {
                BT_CPPLOGW_SPEC(
                    fileInfo.logger(),
                    "Invalid packet time bounds encountered in LTTng trace index file (begin > end): "
                    "timestamp_begin={}, timestamp_end={}",
                    index_entry.timestamp_begin, index_entry.timestamp_end);
                return std::nullopt;
            }

            if (version_minor >= 1) {
                index_entry.packet_seq_num = be64toh(file_index->packet_seq_num);
            }

            totalPacketsSize += packetSize;
            file_pos += file_index_entry_size;

            index.entries.emplace_back(index_entry);

            prev_index_entry = &index.entries.back();
        }
    } catch (const bt2c::OverflowError& exc) {
        BT_CPPLOGW_SPEC(fileInfo.logger(),
                        "Invalid packet offset or size encountered in LTTng trace index file: {}",
                        exc.what());
        return std::nullopt;
    }

    /* Validate that the index addresses the complete stream. */
    if (fileInfo.size() != totalPacketsSize) {
        BT_CPPLOGW_SPEC(fileInfo.logger(),
                        "Invalid LTTng trace index file; indexed size != stream file size: "
                        "stream-file-size={}, total-packets-size={}",
                        fileInfo.size(), totalPacketsSize);
        return std::nullopt;
    }

    return index;
}

static int init_index_entry(ctf_fs_ds_index_entry& entry, ctf::src::PktProps *props)
{
    if (props->snapshots.beginDefClk) {
        entry.timestamp_begin = *props->snapshots.beginDefClk;
    } else {
        entry.timestamp_begin = UINT64_C(-1);
    }

    if (props->snapshots.endDefClk) {
        entry.timestamp_end = *props->snapshots.endDefClk;
    } else {
        entry.timestamp_end = UINT64_C(-1);
    }

    return 0;
}

static std::optional<ctf_fs_ds_index>
build_index_from_stream_file(const ctf_fs_ds_file_info& fileInfo,
                             const ctf::src::TraceCls& traceCls)
{
    const char *path = fileInfo.path().c_str();

    BT_CPPLOGI_SPEC(fileInfo.logger(), "Indexing stream file {}", path);

    ctf_fs_ds_index index;
    auto currentPacketOffset = 0_bits;

    while (true) {
        if (currentPacketOffset > fileInfo.size()) {
            BT_CPPLOGE_SPEC(fileInfo.logger(),
                            "Unexpected current packet's offset (larger than file).");
            return std::nullopt;
        } else if (currentPacketOffset == fileInfo.size()) {
            /* No more data */
            break;
        }

        /*
         * Create a temporary index and medium to read the properties of the
         * current packet.  We don't know yet the size of the packet (that's
         * one of the things we want to find out), so pretend it spans the rest
         * of the file.
         */
        ctf_fs_ds_index_entry tempIndexEntry {path, currentPacketOffset,
                                              fileInfo.size() - currentPacketOffset};
        ctf_fs_ds_index tempIndex;
        tempIndex.entries.emplace_back(tempIndexEntry);
        ctf::src::fs::Medium::UP medium =
            std::make_unique<ctf::src::fs::Medium>(tempIndex, fileInfo.logger());
        ctf::src::PktProps props = ctf::src::readPktProps(traceCls, std::move(medium),
                                                          currentPacketOffset, fileInfo.logger());

        /*
         * Get the current packet size from the packet header, if set.  Else,
         * assume there is a single packet in the file, so take the file size
         * as the packet size.
         */
        const auto currentPacketSize =
            props.expectedTotalLen ? *props.expectedTotalLen : fileInfo.size();

        BT_CPPLOGI_SPEC(fileInfo.logger(), "Packet: offset={}, len={}, begin-clk={}, end-clk={}",
                        currentPacketOffset, currentPacketSize,
                        props.snapshots.beginDefClk ? *props.snapshots.beginDefClk : -1,
                        props.snapshots.endDefClk ? *props.snapshots.endDefClk : -1);

        /* `currentPacketOffset` is less than the file size (checked above) */
        if (currentPacketSize > fileInfo.size() - currentPacketOffset) {
            BT_CPPLOGW_SPEC(fileInfo.logger(),
                            "Invalid packet size reported in file: stream=\"{}\", "
                            "packet-offset={}, packet-size={}, file-size={}",
                            path, currentPacketOffset, currentPacketSize, fileInfo.size());
            return std::nullopt;
        }

        ctf_fs_ds_index_entry index_entry {path, currentPacketOffset, currentPacketSize};

        if (init_index_entry(index_entry, &props)) {
            return std::nullopt;
        }

        index.entries.emplace_back(index_entry);

        currentPacketOffset += currentPacketSize;
        BT_CPPLOGD_SPEC(fileInfo.logger(),
                        "Seeking to next packet: current-packet-offset={}, next-packet-offset={}",
                        currentPacketOffset - currentPacketSize, currentPacketOffset);
    }

    return index;
}

namespace ctf::src::fs {

Medium::Medium(const ctf_fs_ds_index& index, const bt2c::Logger& parentLogger)
    : _mIndex(index),
      _mLogger {parentLogger, "PLUGIN/SRC.CTF.FS/DS-MEDIUM"},
      _mWindowLen {bt2c::ByteDataLen::fromBytes(
          bt_mmap_get_offset_align_size(static_cast<int>(_mLogger.level())) * 2048)}
{
    BT_ASSERT(!_mIndex.entries.empty());
}

ctf_fs_ds_index::EntriesT::const_iterator
Medium::_mFindIndexEntryForOffset(bt2c::BitDataLen offsetInStream) const
{
    return std::lower_bound(_mIndex.entries.begin(), _mIndex.entries.end(), offsetInStream,
                            [](const auto& entry, const auto offsetInStreamLambda) {
                                return (entry.offsetInStream + entry.packetSize -
                                        bt2c::BitDataLen::fromBytesDbg(1_bytes)) <
                                       offsetInStreamLambda;
                            });
}

ctf::src::Buf Medium::buf(const bt2c::BitDataLen requestedOffsetInStream,
                          const bt2c::BitDataLen minSize)
{
    BT_CPPLOGD("buf called: offset={}, min-size={}", requestedOffsetInStream, minSize);

    /* The medium only gets asked about whole byte offsets and min sizes. */
    BT_ASSERT_DBG(requestedOffsetInStream.extraBitCount() == 0);
    BT_ASSERT_DBG(minSize.extraBitCount() == 0);

    /*
     *  +-file 1-----+  +-file 2-----+------------+------------+
     *  |            |  |            |            |            |
     *  | packet 1   |  | packet 2   | packet 3   | packet 4   |
     *  |            |  |            |            |            |
     *  +------------+  +------------+------v-----+------------+
     *  ^-----------------------------------^               requestedOffsetInStream (passed as parameter)
     *  ^----------------------------^                      indexEntry.offsetInStream (known)
     *                  ^------------^                      indexEntry.offsetInFile (known)
     *  ^---------------^                                   fileStartInStream (computed)
     *                  ^-------------------^               requestedOffsetInFile (computed)
     */
    const ctf_fs_ds_index::EntriesT::const_iterator indexEntryIt =
        this->_mFindIndexEntryForOffset(requestedOffsetInStream);
    if (indexEntryIt == _mIndex.entries.end()) {
        BT_CPPLOGD("no index entry containing this offset");
        throw NoData();
    }

    const ctf_fs_ds_index_entry& indexEntry = *indexEntryIt;

    /*
     * Make sure our map maps the file which contains this offset.
     *
     * All the index entries of a given file share the same `path`
     * pointer, therefore a plain pointer comparison tells us whether
     * the current map (if any) is already mapping the right file.
     */
    if (!_mMemMap || _mPath != indexEntry.path) {
        /*
         * Drop the current map before closing the file it maps, then
         * open the new file and map it.
         *
         * A `bt2c::MemMap` borrows its file descriptor without owning
         * it, therefore `_mFile` must stay open for the whole lifetime
         * of `_mMemMap`.
         */
        _mMemMap.reset();
        _mFile.reset(fopen(indexEntry.path, "rb"));

        if (!_mFile) {
            BT_CPPLOGE_ERRNO_APPEND_CAUSE_AND_THROW(bt2::Error, "Cannot open data stream file",
                                                    ": path={}", indexEntry.path);
        }

        _mMemMap.emplace(*_mFile, indexEntry.path, _mLogger, _mWindowLen);
        _mPath = indexEntry.path;
    }

    const auto fileStartInStream = indexEntry.offsetInStream - indexEntry.offsetInFile;
    const auto requestedOffsetInFile = requestedOffsetInStream - fileStartInStream;

    /*
     * Find where to end the returned buffer.
     *
     * The index is the source of truth: because of session rotation,
     * a given packet may exist in more than one data stream file, while
     * the index only refers to one of them. Therefore, the buffer may
     * only extend to the following index entries as long as:
     *
     * • They're located in the same file as `indexEntry`.
     *
     * • They're contiguous within that file.
     *
     * • They start within the memory map window.
     *
     * The resulting buffer may span more than one packet: that's
     * expected and fine, as the caller only reads what it needs and
     * asks again for the rest.
     */
    const auto maxBufEndInFile =
        requestedOffsetInFile + bt2c::BitDataLen::fromBytesDbg(_mMemMap->windowLen());
    auto endIndexEntryIt = indexEntryIt;

    while (true) {
        const auto nextIndexEntryIt = endIndexEntryIt + 1;

        if (nextIndexEntryIt == _mIndex.entries.end() ||
            nextIndexEntryIt->path != indexEntry.path ||
            nextIndexEntryIt->offsetInFile !=
                endIndexEntryIt->offsetInFile + endIndexEntryIt->packetSize ||
            nextIndexEntryIt->offsetInFile >= maxBufEndInFile) {
            break;
        }

        endIndexEntryIt = nextIndexEntryIt;
    }

    /*
     * End the buffer at the end of the memory map window, at the end
     * of the end entry, or at the end of the file, whichever comes
     * first.
     */
    const auto bufLen =
        std::min({maxBufEndInFile, endIndexEntryIt->offsetInFile + endIndexEntryIt->packetSize,
                  bt2c::BitDataLen::fromBytesDbg(_mMemMap->fileLen())}) -
        requestedOffsetInFile;

    if (bufLen < minSize) {
        BT_CPPLOGE_APPEND_CAUSE_AND_THROW(
            bt2::Error,
            "Insufficient data in file to fulfill request: path=\"{}\", requested-offset-in-file={}, "
            "remaining-data-len-in-file={}, min-size={}",
            indexEntry.path, requestedOffsetInFile, bufLen, minSize);
    }

    const ctf::src::Buf buf {_mMemMap
                                 ->data(bt2c::ByteDataLen::fromBitsDbg(requestedOffsetInFile),
                                        bt2c::ByteDataLen::fromBitsDbg(bufLen))
                                 .data(),
                             bufLen};

    BT_CPPLOGD("CtfFsMedium::buf returns: buf-addr={}, buf-size={}", fmt::ptr(buf.addr()),
               buf.size());

    return buf;
}

} /* namespace ctf::src::fs */

std::optional<ctf_fs_ds_index> ctf_fs_ds_file_build_index(const ctf_fs_ds_file_info& fileInfo,
                                                          const ctf::src::TraceCls& traceCls)
{
    auto index = build_index_from_idx_file(fileInfo, traceCls);
    if (index) {
        return index;
    }

    BT_CPPLOGI_SPEC(fileInfo.logger(), "Failed to build index from .index file; "
                                       "falling back to stream indexing.");
    return build_index_from_stream_file(fileInfo, traceCls);
}

void ctf_fs_ds_file_group::add_ds_file_info(ctf_fs_ds_file_info::UP ds_file_info)
{
    this->ds_file_infos.emplace_back(std::move(ds_file_info));
}
