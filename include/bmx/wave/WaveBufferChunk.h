/*
 * Copyright (C) 2026, Dolby Laboratories
 * All Rights Reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright notice,
 *       this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of Dolby Laboratories nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DAMAGES ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 */

#ifndef BMX_WAVE_BUFFER_CHUNK_H_
#define BMX_WAVE_BUFFER_CHUNK_H_

#include <vector>

#include <bmx/wave/WaveChunk.h>


namespace bmx
{


// A WaveChunk whose payload is held in memory. Used to emit chunks that are
// generated at runtime (e.g. an <sxml> chunk reconstructed from MGA essence)
// rather than copied from a file or MXF generic stream.
class WaveBufferChunk : public WaveChunk
{
public:
    WaveBufferChunk(WaveChunkId id, const std::vector<unsigned char> &data);
    virtual ~WaveBufferChunk();

    virtual uint32_t Read(unsigned char *data, uint32_t size);

    virtual int64_t Tell() { return mPosition; }
    virtual int64_t Size() { return (int64_t)mData.size(); }

private:
    std::vector<unsigned char> mData;
    uint32_t mPosition;
};


};


#endif
