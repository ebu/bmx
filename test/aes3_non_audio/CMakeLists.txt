include("${CMAKE_CURRENT_SOURCE_DIR}/../testing.cmake")

setup_test_dir("aes3_non_audio")

foreach(test raw2bmx_op1a raw2bmx_rdd9 bmxtranswrap sound_coding)
    set(args
        "${common_args}"
        -D AES3_TEST=${test}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_aes3_non_audio.cmake"
    )
    setup_test("aes3_non_audio" "bmx_aes3_non_audio_${test}" "${args}")
endforeach()
