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

#include <bmx/essence_parser/SADMFrameDeframer.h>
#include <bmx/Logging.h>

using namespace std;
using namespace bmx;


static uint32_t get_uint32_be(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static void put_uint16_le(vector<unsigned char> &out, uint16_t v)
{
    out.push_back((unsigned char)(v & 0xff));
    out.push_back((unsigned char)((v >> 8) & 0xff));
}

static void put_uint32_le(vector<unsigned char> &out, uint32_t v)
{
    out.push_back((unsigned char)(v & 0xff));
    out.push_back((unsigned char)((v >> 8) & 0xff));
    out.push_back((unsigned char)((v >> 16) & 0xff));
    out.push_back((unsigned char)((v >> 24) & 0xff));
}

static void put_uint64_le(vector<unsigned char> &out, uint64_t v)
{
    put_uint32_le(out, (uint32_t)(v & 0xffffffff));
    put_uint32_le(out, (uint32_t)((v >> 32) & 0xffffffff));
}

// Read a BER definite-form length (ISO/IEC 8824-1), as written by
// BW64SADMEssenceSource::append_ber_length(). On success returns true, sets
// *length and advances *consumed by the number of bytes read.
static bool read_ber_length(const unsigned char *data, uint32_t avail, uint32_t *length, uint32_t *consumed)
{
    if (avail < 1)
        return false;

    unsigned char first = data[0];
    if (first < 0x80) {
        *length = first;
        *consumed = 1;
        return true;
    }

    uint32_t n = first & 0x7f;
    if (n == 0 || n > 4 || avail < 1 + n)
        return false;

    uint32_t value = 0;
    for (uint32_t i = 0; i < n; i++)
        value = (value << 8) | data[1 + i];

    *length = value;
    *consumed = 1 + n;
    return true;
}


bool SADMFrameDeframer::Deframe(const unsigned char *data, uint32_t size, SADMDeframedFrame *frame)
{
    if (!data || size < 1)
        return false;

    *frame = SADMDeframedFrame();

    uint32_t pos = 0;
    uint32_t num_sections = data[pos++];
    if (num_sections == 0)
        return false;

    bool have_audio = false;
    bool have_metadata = false;

    for (uint32_t s = 0; s < num_sections; s++) {
        // Section header: index(1) + identifier(1) + length(4, big-endian).
        if (pos + 6 > size)
            return false;
        uint8_t identifier = data[pos + 1];
        uint32_t section_len = get_uint32_be(data + pos + 2);
        pos += 6;

        if (pos + section_len > size)
            return false;

        const unsigned char *value = data + pos;

        if (identifier == SADM_SECTION_AUDIO_ESSENCE) {
            frame->audio = value;
            frame->audio_size = section_len;
            have_audio = true;
        } else if (identifier == SADM_SECTION_METADATA_PAYLOAD) {
            // Metadata value = tag(1) + BER length + version(1) + format(1) + xmlData.
            if (section_len < 1 || value[0] != SADM_PAYLOAD_TAG)
                return false;

            uint32_t payload_len = 0;
            uint32_t ber_consumed = 0;
            if (!read_ber_length(value + 1, section_len - 1, &payload_len, &ber_consumed))
                return false;

            uint32_t vpos = 1 + ber_consumed;
            // payload = version(1) + format(1) + xmlData; needs at least the two header bytes.
            if (payload_len < 2 || vpos + payload_len > section_len)
                return false;

            frame->fmt_type = value[vpos + 1];  // value[vpos] is the version byte
            frame->xml = value + vpos + 2;
            frame->xml_size = payload_len - 2;
            have_metadata = true;
        }
        // Other identifiers (e.g. FILL) are skipped.

        pos += section_len;
    }

    if (!have_audio || !have_metadata)
        return false;

    return true;
}


SXMLChunkBuilder::SXMLChunkBuilder()
{
    mFmtType = SADM_FORMAT_XML;
    mFmtTypeSet = false;
}

bool SXMLChunkBuilder::AddFrame(const unsigned char *xml, uint32_t xml_size, uint16_t fmt_type,
                                uint32_t num_samples)
{
    if (!mFmtTypeSet) {
        mFmtType = fmt_type;
        mFmtTypeSet = true;
    } else if (fmt_type != mFmtType) {
        log_error("S-ADM frames have inconsistent compression format (%u vs %u); "
                  "cannot reconstruct a single sxml chunk\n", fmt_type, mFmtType);
        return false;
    }

    Entry entry;
    entry.xml.assign(xml, xml + xml_size);
    entry.num_samples = num_samples;
    mEntries.push_back(entry);

    return true;
}

void SXMLChunkBuilder::GetChunkData(vector<unsigned char> *out) const
{
    out->clear();

    // subXMLChunkTableSize = size in bytes of the sub-XML chunk table that follows
    // the numberOfSubXMLChunks field: each entry is subXMLChunkSize(4) +
    // nSamplesSubDataChunk(4) + xmlData.
    uint64_t table_size = 0;
    for (size_t i = 0; i < mEntries.size(); i++)
        table_size += 8 + mEntries[i].xml.size();

    put_uint16_le(*out, mFmtType);
    put_uint64_le(*out, table_size);
    put_uint32_le(*out, (uint32_t)mEntries.size());

    for (size_t i = 0; i < mEntries.size(); i++) {
        put_uint32_le(*out, (uint32_t)mEntries[i].xml.size());
        put_uint32_le(*out, mEntries[i].num_samples);
        out->insert(out->end(), mEntries[i].xml.begin(), mEntries[i].xml.end());
    }
}
