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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <cstring>

#include <bmx/mxf_helper/WaveMXFDescriptorHelper.h>
#include <bmx/Utils.h>
#include <bmx/BMXException.h>
#include <bmx/Logging.h>

#include <mxf/mxf_avid_labels_and_keys.h>

using namespace std;
using namespace bmx;
using namespace mxfpp;



typedef struct
{
    mxfUL ec_label;
    EssenceType essence_type;
    bool frame_wrapped;
} SupportedEssence;

static const SupportedEssence SUPPORTED_ESSENCE[] =
{
    {MXF_EC_L(BWFFrameWrapped),     WAVE_PCM,     true},
    {MXF_EC_L(BWFClipWrapped),      WAVE_PCM,     false},
    {MXF_EC_L(AES3FrameWrapped),    WAVE_PCM,     true},
    {MXF_EC_L(AES3ClipWrapped),     WAVE_PCM,     false},
};



EssenceType WaveMXFDescriptorHelper::IsSupported(FileDescriptor *file_descriptor, mxfUL alternative_ec_label)
{
    mxfUL ec_label = file_descriptor->getEssenceContainer();
    size_t i;
    for (i = 0; i < BMX_ARRAY_SIZE(SUPPORTED_ESSENCE); i++) {
        if (CompareECULs(ec_label, alternative_ec_label, SUPPORTED_ESSENCE[i].ec_label))
            return SUPPORTED_ESSENCE[i].essence_type;
    }

    return UNKNOWN_ESSENCE_TYPE;
}

bool WaveMXFDescriptorHelper::IsSupported(EssenceType essence_type)
{
    size_t i;
    for (i = 0; i < BMX_ARRAY_SIZE(SUPPORTED_ESSENCE); i++) {
        if (essence_type == SUPPORTED_ESSENCE[i].essence_type)
            return true;
    }

    return false;
}

WaveMXFDescriptorHelper::WaveMXFDescriptorHelper()
: SoundMXFDescriptorHelper()
{
    mEssenceType = WAVE_PCM;
    mSequenceOffset = 0;
    mUseAES3AudioDescriptor = false;
    mChannelAssignment = g_Null_UL;
    mAES3NonAudioWordLength = 0;
    mSoundEssenceCoding = g_Null_UL;
}

WaveMXFDescriptorHelper::~WaveMXFDescriptorHelper()
{
}

void WaveMXFDescriptorHelper::Initialize(FileDescriptor *file_descriptor, uint16_t mxf_version,
                                         mxfUL alternative_ec_label)
{
    BMX_ASSERT(IsSupported(file_descriptor, alternative_ec_label));

    SoundMXFDescriptorHelper::Initialize(file_descriptor, mxf_version, alternative_ec_label);

    mxfUL ec_label = file_descriptor->getEssenceContainer();
    size_t i;
    for (i = 0; i < BMX_ARRAY_SIZE(SUPPORTED_ESSENCE); i++) {
        if (CompareECULs(ec_label, alternative_ec_label, SUPPORTED_ESSENCE[i].ec_label)) {
            mEssenceType = SUPPORTED_ESSENCE[i].essence_type;
            mFrameWrapped = SUPPORTED_ESSENCE[i].frame_wrapped;
            break;
        }
    }
    BMX_ASSERT(i < BMX_ARRAY_SIZE(SUPPORTED_ESSENCE));
}

void WaveMXFDescriptorHelper::SetSequenceOffset(uint8_t offset)
{
    mSequenceOffset = offset;

    if (mFileDescriptor) {
        WaveAudioDescriptor *wav_descriptor = dynamic_cast<WaveAudioDescriptor*>(mFileDescriptor);
        BMX_ASSERT(wav_descriptor);
        if ((!wav_descriptor->haveSequenceOffset() && mSequenceOffset != 0) ||
            ( wav_descriptor->haveSequenceOffset() && mSequenceOffset != wav_descriptor->getSequenceOffset()))
        {
            wav_descriptor->setSequenceOffset(mSequenceOffset);
        }
    }
}

void WaveMXFDescriptorHelper::SetUseAES3AudioDescriptor(bool enable)
{
    BMX_ASSERT(!mFileDescriptor);
    mUseAES3AudioDescriptor = enable;
}

void WaveMXFDescriptorHelper::SetChannelAssignment(mxfUL label)
{
    mChannelAssignment = label;
}

void WaveMXFDescriptorHelper::SetAES3NonAudio(uint32_t word_length)
{
    BMX_ASSERT(!mFileDescriptor);
    BMX_CHECK_M(word_length == 16 || word_length == 20 || word_length == 24,
                ("Invalid AES3 non-audio word length %u; expected 16, 20 or 24", word_length));
    mAES3NonAudioWordLength = word_length;
    mUseAES3AudioDescriptor = true;
}

void WaveMXFDescriptorHelper::SetSoundEssenceCoding(mxfUL label)
{
    mSoundEssenceCoding = label;
}

FileDescriptor* WaveMXFDescriptorHelper::CreateFileDescriptor(mxfpp::HeaderMetadata *header_metadata)
{
    if ((mFlavour & MXFDESC_RDD9_FLAVOUR) ||
        (mFlavour & MXFDESC_ARD_ZDF_HDF_PROFILE_FLAVOUR) ||
        mUseAES3AudioDescriptor)
    {
        mFileDescriptor = new AES3AudioDescriptor(header_metadata);
    }
    else
    {
        mFileDescriptor = new WaveAudioDescriptor(header_metadata);
    }
    UpdateFileDescriptor();
    return mFileDescriptor;
}

void WaveMXFDescriptorHelper::UpdateFileDescriptor()
{
    SoundMXFDescriptorHelper::UpdateFileDescriptor();

    WaveAudioDescriptor *wav_descriptor = dynamic_cast<WaveAudioDescriptor*>(mFileDescriptor);
    BMX_ASSERT(wav_descriptor);

    uint32_t sample_size = GetSampleSize();
    if ((mFlavour & MXFDESC_ARD_ZDF_XDF_PROFILE_FLAVOUR))
        wav_descriptor->setSoundEssenceCompression(MXF_CMDEF_L(ST382_UNC_SOUND));
    else if ((mFlavour & MXFDESC_ARD_ZDF_HDF_PROFILE_FLAVOUR))
        wav_descriptor->setSoundEssenceCompression(MXF_CMDEF_L(UNDEFINED_SOUND));
    if (mSoundEssenceCoding != g_Null_UL && !(mFlavour & MXFDESC_RDD9_FLAVOUR))
        wav_descriptor->setSoundEssenceCompression(mSoundEssenceCoding);
    if (mChannelAssignment != g_Null_UL)
        wav_descriptor->setChannelAssignment(mChannelAssignment);
    wav_descriptor->setBlockAlign(sample_size);
    wav_descriptor->setAvgBps(sample_size * mSamplingRate.numerator / mSamplingRate.denominator);
    if (mSequenceOffset > 0)
        wav_descriptor->setSequenceOffset(mSequenceOffset);
    if (mAES3NonAudioWordLength > 0) {
        // Non-PCM data such as Dolby E. Channel status (bit 0 is the least significant bit of each byte):
        // Byte 0 (SMPTE ST 337 6.2, EBU Tech 3250 byte 0): bit 0 professional use, bit 1 non-audio, bits 2-4 '000'
        // (emphasis not indicated, required by ST 337 for non-PCM data), bit 5 '0' (locked), bits 6-7 '01' (48 kHz):
        // 0x83.
        // Byte 2 (EBU Tech 3250 byte 2): bits 0-2 the maximum word length ('000' 20 bits, '001' = bit 2: 24 bits),
        // bits 3-5 the word length within it ('100' = bit 3: 16 of 20, '101' = bits 3 and 5: 20 of 20 or 24 of 24):
        // 16 bits 0x08, 20 bits 0x28, 24 bits 0x2c.
        // Byte 23: CRCC, x^8 + x^4 + x^3 + x^2 + 1 preset to ones over bytes 0-22 in transmission order (bit 0
        // first), as the examples of EBU Tech 3250 Appendix 1 give.
        mxfAES3FixedData fixed_channel_status_data;
        memset(&fixed_channel_status_data, 0, sizeof(fixed_channel_status_data));
        fixed_channel_status_data.bytes[0] = 0x83;
        if (mAES3NonAudioWordLength == 16)
            fixed_channel_status_data.bytes[2] = 0x08;
        else if (mAES3NonAudioWordLength == 20)
            fixed_channel_status_data.bytes[2] = 0x28;
        else
            fixed_channel_status_data.bytes[2] = 0x2c;
        uint8_t crc = 0xff;
        for (size_t i = 0; i < 23; i++) {
            crc ^= fixed_channel_status_data.bytes[i];
            for (int bit = 0; bit < 8; bit++)
                crc = (crc & 1) ? (uint8_t)((crc >> 1) ^ 0xb8) : (uint8_t)(crc >> 1);
        }
        fixed_channel_status_data.bytes[23] = crc;

        AES3AudioDescriptor *aes3_descriptor = dynamic_cast<AES3AudioDescriptor*>(mFileDescriptor);
        BMX_ASSERT(aes3_descriptor);

        // FIXED (SMPTE ST 382 9.3.5 Table 4): the 24 bytes below are the channel status. One entry per channel.
        for (uint32_t channel = 0; channel < (mChannelCount > 0 ? mChannelCount : 1); channel++) {
            aes3_descriptor->appendChannelStatusMode(3);
            aes3_descriptor->appendFixedChannelStatusData(fixed_channel_status_data);
        }
    } else if ((mFlavour & MXFDESC_ARD_ZDF_HDF_PROFILE_FLAVOUR) &&
        !(mFlavour & MXFDESC_ARD_ZDF_XDF_PROFILE_FLAVOUR)) { // Note: this trumps RDD9 flavour
        // Professional use, linear PCM, no emphasis, 48KHz sampling, CRCC value 60
        static const mxfAES3FixedData fixed_channel_status_data =
        {
            {
                0x85, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60
            }
        };

        AES3AudioDescriptor *aes3_descriptor = dynamic_cast<AES3AudioDescriptor*>(mFileDescriptor);
        BMX_ASSERT(aes3_descriptor);

        aes3_descriptor->appendChannelStatusMode(2); // STANDARD mode
        aes3_descriptor->appendFixedChannelStatusData(fixed_channel_status_data);
    } else if ((mFlavour & MXFDESC_RDD9_FLAVOUR) ||
        (mFlavour & MXFDESC_ARD_ZDF_XDF_PROFILE_FLAVOUR)) {
        // Professional use, linear PCM, no emphasis, 48KHz sampling
        static const mxfAES3FixedData fixed_channel_status_data =
        {
            {
                0x85, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
            }
        };

        AES3AudioDescriptor *aes3_descriptor = dynamic_cast<AES3AudioDescriptor*>(mFileDescriptor);
        BMX_ASSERT(aes3_descriptor);

        aes3_descriptor->appendChannelStatusMode(1); // MINIMUM mode
        aes3_descriptor->appendFixedChannelStatusData(fixed_channel_status_data);
    }
}

uint32_t WaveMXFDescriptorHelper::GetSampleSize()
{
    return mChannelCount * ((mQuantizationBits + 7) / 8);
}

mxfUL WaveMXFDescriptorHelper::ChooseEssenceContainerUL() const
{
    if ((mFlavour & MXFDESC_RDD9_FLAVOUR) ||
        (mFlavour & MXFDESC_ARD_ZDF_HDF_PROFILE_FLAVOUR) ||
        mUseAES3AudioDescriptor)
    {
        if (mFrameWrapped)
            return MXF_EC_L(AES3FrameWrapped);
        else
            return MXF_EC_L(AES3ClipWrapped);
    }
    else
    {
        if (mFrameWrapped)
            return MXF_EC_L(BWFFrameWrapped);
        else
            return MXF_EC_L(BWFClipWrapped);
    }
}

