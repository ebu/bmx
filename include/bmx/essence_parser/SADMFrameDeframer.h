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

#ifndef BMX_SADM_FRAME_DEFRAMER_H_
#define BMX_SADM_FRAME_DEFRAMER_H_

#include <cstdint>
#include <vector>


namespace bmx
{


// S-ADM metadata payload format values (ST 2127-10 Table 2), matching the BW64
// <sxml> fmtType (ITU-R BS.2088 Section 7): 0 = uncompressed XML, 1 = gzip.
// These mirror the values written by BW64SADMEssenceSource on the mux side.
enum SADMPayloadFormat
{
    SADM_FORMAT_XML  = 0x00,
    SADM_FORMAT_GZIP = 0x01,
};

// ST 2127-1 metadata section identifiers (the identifier byte of an MGA section).
enum SADMSectionIdentifier
{
    SADM_SECTION_AUDIO_ESSENCE    = 0x00,
    SADM_SECTION_METADATA_PAYLOAD = 0x02,
    SADM_SECTION_FILL             = 0xFF,
};

// ST 2127-1 metadata section: a single S-ADM payload begins with this Tag.
const uint8_t SADM_PAYLOAD_TAG = 0x12;


// One deframed MGA frame. The audio/xml pointers reference the caller's input
// buffer (the MXF essence frame) and are only valid while that buffer lives.
struct SADMDeframedFrame
{
    SADMDeframedFrame() : audio(0), audio_size(0), xml(0), xml_size(0), fmt_type(SADM_FORMAT_XML) {}

    const unsigned char *audio;
    uint32_t audio_size;
    const unsigned char *xml;       // S-ADM payload (possibly gzip-compressed)
    uint32_t xml_size;
    uint16_t fmt_type;              // SADM_FORMAT_XML or SADM_FORMAT_GZIP
};


// Parses the ST 2127-1 MGA frame bitstream produced by BW64SADMEssenceSource,
// recovering the PCM audio and the S-ADM metadata payload. This is the exact
// inverse of BW64SADMEssenceSource::BuildFrames().
class SADMFrameDeframer
{
public:
    // Deframe one complete MGA frame. Returns true on success and fills 'frame'
    // with pointers into 'data'. Returns false if the frame is malformed.
    static bool Deframe(const unsigned char *data, uint32_t size, SADMDeframedFrame *frame);
};


// Rebuilds the BW64 <sxml> chunk payload (ITU-R BS.2088 Section 7) from the
// per-frame S-ADM payloads recovered by SADMFrameDeframer. Inverse of the sxml
// parsing in BW64SADMEssenceSource::Open().
class SXMLChunkBuilder
{
public:
    SXMLChunkBuilder();

    // Append one frame's S-ADM payload. All frames must share the same fmt_type
    // (BW64 carries a single sxml fmtType); a differing value is rejected.
    // Returns false if fmt_type is inconsistent with previously added frames.
    bool AddFrame(const unsigned char *xml, uint32_t xml_size, uint16_t fmt_type, uint32_t num_samples);

    bool IsEmpty() const { return mEntries.empty(); }
    uint16_t GetFormatType() const { return mFmtType; }

    // Produce the <sxml> chunk content (the chunk value, excluding the 4CC id and
    // size that WaveIO writes). Layout: formatType(u16 LE) + subXMLChunkTableSize
    // (u64 LE) + numberOfSubXMLChunks(u32 LE) + [subXMLChunkSize(u32 LE) +
    // nSamplesSubDataChunk(u32 LE) + xmlData]*.
    void GetChunkData(std::vector<unsigned char> *out) const;

private:
    struct Entry
    {
        std::vector<unsigned char> xml;
        uint32_t num_samples;
    };

    uint16_t mFmtType;
    bool mFmtTypeSet;
    std::vector<Entry> mEntries;
};


};


#endif
