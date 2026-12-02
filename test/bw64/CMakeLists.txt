include("${CMAKE_CURRENT_SOURCE_DIR}/../testing.cmake")

setup_test_dir("bw64")

# Mux+demux test for Serial ADM (S-ADM) sound essence from a BW64 file
# (ITU-R BS.2088, SMPTE ST 2127-1).
set(tests
    1
    2
)

foreach(test ${tests})
    set(args
        "${common_args}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_${test}.cmake"
    )
    setup_test("bw64" "bmx_bw64_${test}" "${args}")
endforeach()

set(failure_tests
    3
    4
)

foreach(test ${failure_tests})
    set(args
        "${common_args}"
        "-D" "BW64_TEST_NUMBER=${test}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_expected_failure.cmake"
    )
    setup_test("bw64" "bmx_bw64_${test}" "${args}")
endforeach()
