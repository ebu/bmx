# Tests a bmxtranswrap --group whose pictures run at twice the sound edit rate: 50p pictures in one file and two
# 25 Hz frame-wrapped PCM tracks in another. The group runs at 50/1, keeps the picture track and both sound tracks,
# and the sound extracted from the output equals the input sound sample for sample.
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

run_command(${CREATE_TEST_ESSENCE} -t 42 -d 24 audio)
run_command(${CREATE_TEST_ESSENCE} -t 8 -d 24 video)
run_command(${RAW2BMX} --regtest -t op1a -f 50 -o video.mxf --avci100_1080p video)
run_command(${RAW2BMX} --regtest -t op1a -f 25 -o sound.mxf
    -q 24 --pcm audio
    -q 24 --pcm audio
)
run_command(${BMXTRANSWRAP} --regtest -t op1a --group -o output.mxf video.mxf sound.mxf)

execute_process(COMMAND ${MXF2RAW} -i output.mxf
    OUTPUT_VARIABLE info
    ERROR_VARIABLE info_err
    RESULT_VARIABLE ret
)
if(NOT ret EQUAL 0)
    message(FATAL_ERROR "mxf2raw failed (${ret}): ${info_err}")
endif()
if(NOT info MATCHES "edit_rate *: 50/1")
    message(FATAL_ERROR "group output does not run at 50/1:\n${info}")
endif()
if(NOT info MATCHES "duration *: [^\n]*count='24'")
    message(FATAL_ERROR "group output does not hold the 24 picture frames:\n${info}")
endif()
string(REGEX MATCHALL "essence_type *: AVCI_100_1080p" pictures "${info}")
string(REGEX MATCHALL "essence_type *: WAVE_PCM" sounds "${info}")
list(LENGTH pictures num_pictures)
list(LENGTH sounds num_sounds)
if(NOT num_pictures EQUAL 1 OR NOT num_sounds EQUAL 2)
    message(FATAL_ERROR "group output has ${num_pictures} picture and ${num_sounds} sound tracks, 1 and 2 expected")
endif()

# The sound of the 24 pictures is 12 sound frames of 1920 samples, the start of each input track.
run_command(${MXF2RAW} --ess-out out output.mxf)
run_command(${MXF2RAW} --ess-out in sound.mxf)
foreach(track 0 1)
    file(READ out_a${track}.raw out_bytes HEX)
    file(READ in_a${track}.raw in_bytes HEX)
    string(LENGTH "${out_bytes}" out_length)
    string(SUBSTRING "${in_bytes}" 0 ${out_length} in_prefix)
    if(out_length EQUAL 0 OR NOT out_bytes STREQUAL in_prefix)
        message(FATAL_ERROR "sound track ${track} of the group output differs from its input")
    endif()
endforeach()
