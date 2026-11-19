/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (C) 2016 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_PLUGINS_CTF_FS_SRC_DATA_STREAM_FILE_HPP
#define BABELTRACE_PLUGINS_CTF_FS_SRC_DATA_STREAM_FILE_HPP

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2/trace-ir.hpp"
#include "cpp-common/bt2c/data-len.hpp"
#include "cpp-common/bt2c/libc-up.hpp"
#include "cpp-common/bt2c/logging.hpp"
#include "cpp-common/bt2c/mem-map.hpp"

#include "../common/src/item-seq/medium.hpp"
#include "../common/src/metadata/ctf-ir.hpp"

struct ctf_fs_ds_file_info
{
    using UP = std::unique_ptr<ctf_fs_ds_file_info>;

    ctf_fs_ds_file_info(std::string path, const bt2c::Logger& parentLogger);

    const bt2c::Logger& logger() const noexcept
    {
        return _mLogger;
    }

    const std::string& path() const noexcept
    {
        return _mPath;
    }

    bt2c::ByteDataLen size() const noexcept
    {
        return _mSize;
    }

private:
    bt2c::Logger _mLogger;
    std::string _mPath;
    bt2c::ByteDataLen _mSize;
};

struct ctf_fs_ds_index_entry
{
    ctf_fs_ds_index_entry(const bt2c::CStringView pathParam,
                          const bt2c::ByteDataLen offsetInFileParam,
                          const bt2c::ByteDataLen packetSizeParam)
        : path {pathParam},
          offsetInFile {offsetInFileParam},
          offsetInStream {offsetInFileParam},
          packetSize {packetSizeParam}
    {
        BT_ASSERT(path);
    }

    /* Weak, belongs to ctf_fs_ds_file_info. */
    const char *path;

    /* Position of the packet from the beginning of the file. */
    bt2c::ByteDataLen offsetInFile;

    /*
     * Position of the packet from the beginning of the stream.  Starts equal
     * to `offsetInFile`, but can change when multiple data stream files
     * belonging to the same stream are merged.
     */
    bt2c::ByteDataLen offsetInStream;

    /* Size of the packet. */
    bt2c::ByteDataLen packetSize;

    /*
     * Extracted from the packet context, relative to the respective fields'
     * mapped clock classes (in cycles).
     */
    uint64_t timestamp_begin = 0, timestamp_end = 0;

    /*
     * Packet sequence number, or UINT64_MAX if not present in the index.
     */
    uint64_t packet_seq_num = UINT64_MAX;
};

struct ctf_fs_ds_index
{
    using EntriesT = std::vector<ctf_fs_ds_index_entry>;

    EntriesT entries;

    void updateOffsetsInStream();
};

struct ctf_fs_ds_file_group
{
    using UP = std::unique_ptr<ctf_fs_ds_file_group>;

    explicit ctf_fs_ds_file_group(struct ctf_fs_trace * const ctfFsTrace,
                                  const ctf::src::DataStreamCls& dataStreamClsParam,
                                  const uint64_t streamInstanceId,
                                  ctf_fs_ds_index indexParam) noexcept
        : dataStreamCls {&dataStreamClsParam},
          stream_id {streamInstanceId},
          ctf_fs_trace {ctfFsTrace},
          /* Don't use brace initialization, because of gcc 4.8. */
          index(std::move(indexParam))
    {
    }

    /*
     * Add ds_file_info to the list of ds_file_infos.
     */
    void add_ds_file_info(ctf_fs_ds_file_info::UP ds_file_info);

    /*
     * This is an array of data stream file infos which belong to this
     * group (a single stream instance).
     */
    std::vector<ctf_fs_ds_file_info::UP> ds_file_infos;

    const ctf::src::DataStreamCls *dataStreamCls;

    bt2::Stream::Shared stream;

    /* Stream (instance) ID; -1ULL means none */
    uint64_t stream_id = 0;

    /* Weak, belongs to component */
    struct ctf_fs_trace *ctf_fs_trace = nullptr;

    ctf_fs_ds_index index;
};

std::optional<ctf_fs_ds_index> ctf_fs_ds_file_build_index(const ctf_fs_ds_file_info& file_info,
                                                          const ctf::src::TraceCls& traceCls);

namespace ctf::src::fs {

struct Medium : public ctf::src::Medium
{
    explicit Medium(const ctf_fs_ds_index& index, const bt2c::Logger& parentLogger);

    ~Medium() = default;
    Medium(const Medium&) = delete;
    Medium& operator=(const Medium&) = delete;

    ctf::src::Buf buf(bt2c::ByteDataLen offset, bt2c::ByteDataLen minSize) override;

private:
    ctf_fs_ds_index::EntriesT::const_iterator
    _mFindIndexEntryForOffset(bt2c::ByteDataLen offsetInStream) const;

    const ctf_fs_ds_index& _mIndex;
    bt2c::Logger _mLogger;

    /* Target length of each memory-mapped window */
    bt2c::ByteDataLen _mWindowLen;

    /*
     * Path (weak, owned by a `ctf_fs_ds_file_info`) of the file which
     * `_mMemMap` below is currently mapping, or `nullptr` if there's
     * no map yet.
     *
     * All the index entries of a given file share the same `path`
     * pointer, therefore we only reopen the file and recreate the map
     * when moving to another file.
     */
    const char *_mPath = nullptr;

    /*
     * Open file at `_mPath`, owning the file descriptor which
     * `_mMemMap` below borrows (a `bt2c::MemMap` doesn't own its
     * file descriptor).
     */
    bt2c::FileUP _mFile;

    /* Memory map of the file at `_mPath` */
    std::optional<bt2c::MemMap> _mMemMap;
};

} /* namespace ctf::src::fs */

#endif /* BABELTRACE_PLUGINS_CTF_FS_SRC_DATA_STREAM_FILE_HPP */
