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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <cstring>

#include <bmx/wave/WaveBufferChunk.h>

using namespace std;
using namespace bmx;


WaveBufferChunk::WaveBufferChunk(WaveChunkId id, const vector<unsigned char> &data)
: WaveChunk(id)
{
    mData = data;
    mPosition = 0;
}

WaveBufferChunk::~WaveBufferChunk()
{
}

uint32_t WaveBufferChunk::Read(unsigned char *data, uint32_t size)
{
    uint32_t avail = (uint32_t)mData.size() - mPosition;
    uint32_t num = (size < avail) ? size : avail;
    if (num > 0) {
        memcpy(data, &mData[mPosition], num);
        mPosition += num;
    }
    return num;
}
