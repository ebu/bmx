/*
 * Copyright (C) 2010, British Broadcasting Corporation
 * All Rights Reserved.
 * Copyright (C) 2026, Jaume Puig
 *
 * Author: Philip de Nier
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright notice,
 *       this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the British Broadcasting Corporation nor the names
 *       of its contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef BMX_WAVE_MXF_DESCRIPTOR_HELPER_H_
#define BMX_WAVE_MXF_DESCRIPTOR_HELPER_H_


#include <bmx/mxf_helper/SoundMXFDescriptorHelper.h>



namespace bmx
{


class WaveMXFDescriptorHelper : public SoundMXFDescriptorHelper
{
public:
    static EssenceType IsSupported(mxfpp::FileDescriptor *file_descriptor, mxfUL alternative_ec_label);
    static bool IsSupported(EssenceType essence_type);

public:
    WaveMXFDescriptorHelper();
    virtual ~WaveMXFDescriptorHelper();

public:
    // initialize from existing descriptor
    virtual void Initialize(mxfpp::FileDescriptor *file_descriptor, uint16_t mxf_version, mxfUL alternative_ec_label);

public:
    // configure and create new descriptor
    void SetSequenceOffset(uint8_t offset);         // default not set (0)
    void SetUseAES3AudioDescriptor(bool enable);    // default Wave audio descriptor
    void SetChannelAssignment(mxfUL label);         // default not set
    // Non-PCM data (e.g. SMPTE ST 337 Dolby E) in an AES3 audio descriptor: the fixed channel status is
    // professional, non-audio, 48 kHz, with the given maximum word length (16, 20 or 24 bits). Default not set.
    void SetAES3NonAudio(uint32_t word_length);
    // Sound Essence Coding (SMPTE ST 382 7.2.1), e.g. the Dolby E label for SMPTE ST 337 data. Not written with the
    // RDD 9 flavour, whose descriptor has no such property (RDD 9 section 7). Default not set.
    void SetSoundEssenceCoding(mxfUL label);

    virtual mxfpp::FileDescriptor* CreateFileDescriptor(mxfpp::HeaderMetadata *header_metadata);
    virtual void UpdateFileDescriptor();

protected:
    virtual mxfUL ChooseEssenceContainerUL() const;

public:
    uint8_t GetSequenceOffset() const { return mSequenceOffset; }

    virtual uint32_t GetSampleSize();

private:
    uint8_t mSequenceOffset;
    bool mUseAES3AudioDescriptor;
    mxfUL mChannelAssignment;
    uint32_t mAES3NonAudioWordLength;
    mxfUL mSoundEssenceCoding;
};


};



#endif

