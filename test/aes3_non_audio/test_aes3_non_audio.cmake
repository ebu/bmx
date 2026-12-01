# Tests the AES3 non-audio mark of --aes3-non-audio (raw2bmx and bmxtranswrap).
#
# The mark is checked byte for byte in the written file. Each marked track's AES3 audio descriptor carries
#   Channel Status Mode (3D10): one entry 3, FIXED (SMPTE ST 382 9.3.5 Table 4)
#   Fixed Channel Status Data (3D11): 24 bytes, byte 0 0x83 (professional, non-audio, emphasis '000', 48 kHz;
#   SMPTE ST 337 6.2), byte 2 0x08, 0x28 or 0x2c for 16, 20 or 24 bits (EBU Tech 3250), byte 23 the CRCC
#   (EBU Tech 3250 Appendix 1): 0x30, 0xdb, 0xb4.
# The test only checks; it writes no checksum file, so the "samples" and "data" modes do nothing more.

include("${TEST_SOURCE_DIR}/../testing.cmake")


function(run_command)
    execute_process(COMMAND ${ARGN}
        OUTPUT_QUIET
        ERROR_VARIABLE err
        RESULT_VARIABLE ret
    )
    if(NOT ret EQUAL 0)
        message(FATAL_ERROR "Command failed (${ret}): ${ARGN}\n${err}")
    endif()
endfunction()

# The array of one 24-byte fixed channel status (batch header: count 1, size 24) for a word length.
function(status_pattern bits out_var)
    if(bits EQUAL 16)
        set(byte2 08)
        set(crc 30)
    elseif(bits EQUAL 20)
        set(byte2 28)
        set(crc db)
    else()
        set(byte2 2c)
        set(crc b4)
    endif()
    string(REPEAT "00" 20 zeros)
    set(${out_var} "00000001000000188300${byte2}${zeros}${crc}" PARENT_SCOPE)
endfunction()

function(expect_count file pattern expected what)
    file(READ "${file}" content HEX)
    string(REGEX MATCHALL "${pattern}" matches "${content}")
    list(LENGTH matches count)
    if(NOT count EQUAL expected)
        message(FATAL_ERROR "${file}: ${what}: ${count} found, ${expected} expected")
    endif()
endfunction()

# Channel Status Mode arrays of one entry: FIXED (03), as written for the mark.
set(fixed_mode "0000000100000001" "03")
string(CONCAT fixed_mode ${fixed_mode})
# A status with byte 0 0x87 (emphasis bit 2 set), which ST 337 6.2 does not allow for non-audio data.
set(old_status "000000010000001887")
set(prefix "${AES3_TEST}")

run_command(${CREATE_TEST_ESSENCE} -t 42 -d 24 ${prefix}_audio)

if(AES3_TEST STREQUAL "raw2bmx_op1a")
    # One PCM track and one marked track at each word length.
    foreach(bits 16 20 24)
        run_command(${RAW2BMX} --regtest -t op1a -f 25 -o ${prefix}_${bits}.mxf
            -q 24 --pcm ${prefix}_audio
            -q 24 --aes3-non-audio ${bits} --pcm ${prefix}_audio
        )
        status_pattern(${bits} status)
        expect_count(${prefix}_${bits}.mxf "${status}" 1 "${bits}-bit non-audio channel status")
        expect_count(${prefix}_${bits}.mxf "${fixed_mode}" 1 "FIXED channel status mode")
        expect_count(${prefix}_${bits}.mxf "${old_status}" 0 "channel status with byte 0 0x87")
    endforeach()

elseif(AES3_TEST STREQUAL "raw2bmx_rdd9")
    # RDD 9: two PCM tracks keep the RDD 9 status, two marked tracks get the non-audio one.
    run_command(${CREATE_TEST_ESSENCE} -t 14 -d 24 ${prefix}_video)
    run_command(${RAW2BMX} --regtest -t rdd9 -f 25 -o ${prefix}.mxf
        --mpeg2lg_422p_hl_1080i ${prefix}_video
        -q 24 --pcm ${prefix}_audio
        -q 24 --pcm ${prefix}_audio
        -q 24 --aes3-non-audio 20 --pcm ${prefix}_audio
        -q 24 --aes3-non-audio 20 --pcm ${prefix}_audio
    )
    status_pattern(20 status)
    expect_count(${prefix}.mxf "${status}" 2 "20-bit non-audio channel status")
    expect_count(${prefix}.mxf "${fixed_mode}" 2 "FIXED channel status mode")
    expect_count(${prefix}.mxf "000000010000001885" 2 "RDD 9 PCM channel status")

elseif(AES3_TEST STREQUAL "bmxtranswrap")
    # A marked track keeps its mark and word length; --aes3-non-audio marks every track.
    run_command(${RAW2BMX} --regtest -t op1a -f 25 -o ${prefix}_input.mxf
        -q 24 --pcm ${prefix}_audio
        -q 24 --aes3-non-audio 16 --pcm ${prefix}_audio
    )
    run_command(${BMXTRANSWRAP} --regtest -t op1a -o ${prefix}_kept.mxf ${prefix}_input.mxf)
    status_pattern(16 status16)
    expect_count(${prefix}_kept.mxf "${status16}" 1 "16-bit non-audio channel status kept")

    run_command(${BMXTRANSWRAP} --regtest -t op1a --aes3-non-audio 24 -o ${prefix}_all.mxf ${prefix}_input.mxf)
    status_pattern(24 status24)
    expect_count(${prefix}_all.mxf "${status24}" 2 "24-bit non-audio channel status on every track")

elseif(AES3_TEST STREQUAL "sound_coding")
    # --sound-coding writes Sound Essence Coding (local tag 3D06, 16 bytes) in OP-1A only: RDD 9 has no such property
    # (RDD 9 section 7), and bmxtranswrap does not copy it.
    set(label "060e2b34040101010402020203021c00")
    set(coding "3d060010${label}")
    run_command(${RAW2BMX} --regtest -t op1a -f 25 -o ${prefix}_op1a.mxf
        -q 24 --pcm ${prefix}_audio
        -q 24 --aes3-non-audio 20 --sound-coding urn:smpte:ul:060e2b34.04010101.04020202.03021c00 --pcm ${prefix}_audio
    )
    expect_count(${prefix}_op1a.mxf "${coding}" 1 "Sound Essence Coding in OP-1A")

    run_command(${CREATE_TEST_ESSENCE} -t 14 -d 24 ${prefix}_video)
    run_command(${RAW2BMX} --regtest -t rdd9 -f 25 -o ${prefix}_rdd9.mxf
        --mpeg2lg_422p_hl_1080i ${prefix}_video
        -q 24 --pcm ${prefix}_audio
        -q 24 --pcm ${prefix}_audio
        -q 24 --aes3-non-audio 20 --sound-coding urn:smpte:ul:060e2b34.04010101.04020202.03021c00 --pcm ${prefix}_audio
        -q 24 --aes3-non-audio 20 --sound-coding urn:smpte:ul:060e2b34.04010101.04020202.03021c00 --pcm ${prefix}_audio
    )
    expect_count(${prefix}_rdd9.mxf "${label}" 0 "Sound Essence Coding in RDD 9")

    run_command(${BMXTRANSWRAP} --regtest -t op1a -o ${prefix}_rewrapped.mxf ${prefix}_op1a.mxf)
    expect_count(${prefix}_rewrapped.mxf "${label}" 0 "Sound Essence Coding after bmxtranswrap")
    status_pattern(20 status)
    expect_count(${prefix}_rewrapped.mxf "${status}" 1 "20-bit non-audio channel status after bmxtranswrap")

    # The labelled track still reads as PCM sound.
    execute_process(COMMAND ${MXF2RAW} -i ${prefix}_op1a.mxf
        OUTPUT_VARIABLE info
        ERROR_VARIABLE info_err
        RESULT_VARIABLE ret
    )
    if(NOT ret EQUAL 0 OR NOT info_err STREQUAL "")
        message(FATAL_ERROR "mxf2raw failed or warned (${ret}): ${info_err}")
    endif()
    string(REGEX MATCHALL "essence_type *: WAVE_PCM" sounds "${info}")
    list(LENGTH sounds num_sounds)
    if(NOT num_sounds EQUAL 2)
        message(FATAL_ERROR "the labelled file has ${num_sounds} PCM sound tracks, 2 expected")
    endif()

else()
    message(FATAL_ERROR "unknown test ${AES3_TEST}")
endif()
