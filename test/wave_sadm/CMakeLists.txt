include("${CMAKE_CURRENT_SOURCE_DIR}/../testing.cmake")

setup_test_dir("wave_sadm")

set(tests
    1
    2
    3
    4
)

foreach(test ${tests})
    set(args
        "${common_args}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_${test}.cmake"
    )
    setup_test("wave_sadm" "bmx_wave_sadm_${test}" "${args}")
endforeach()
