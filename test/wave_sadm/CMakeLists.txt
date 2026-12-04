include("${CMAKE_CURRENT_SOURCE_DIR}/../testing.cmake")

setup_test_dir("wave_sadm")


# Function to add a dependency on a test that provides the input file
function(set_test_input_dep test_name dep_test_name)
    set_tests_properties(bmx_wave_sadm_${dep_test_name} PROPERTIES
        FIXTURES_SETUP bmx_wave_sadm_${dep_test_name}_input
    )
    set_tests_properties(bmx_wave_sadm_${test_name} PROPERTIES
        FIXTURES_REQUIRED bmx_wave_sadm_${dep_test_name}_input
    )

    # Sample and data custom targets
    add_dependencies(bmx_wave_sadm_${test_name}_samples bmx_wave_sadm_${dep_test_name}_samples)
    add_dependencies(bmx_wave_sadm_${test_name}_data bmx_wave_sadm_${dep_test_name}_data)
endfunction()


# MXF output tests (mux a BW64 S-ADM wave into an MXF)
foreach(test_num RANGE 1 4)
    set(args
        "${common_args}"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/test_mxf_${test_num}.cmake
    )
    setup_test("wave_sadm" "bmx_wave_sadm_mxf_${test_num}" "${args}")
endforeach()

# Wave output tests (return trip: demux the MXF back into a BW64/WAVE file)
foreach(test_num RANGE 1 4)
    set(args
        "${common_args}"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/test_wave_${test_num}.cmake
    )
    setup_test("wave_sadm" "bmx_wave_sadm_wave_${test_num}" "${args}")
endforeach()

# Each wave (return trip) test uses the MXF produced by the matching mxf test
foreach(test_num RANGE 1 4)
    set_test_input_dep(wave_${test_num} mxf_${test_num})
endforeach()
