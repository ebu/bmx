# Common driver for the wave_sadm tests. The test_name is either "mxf_<n>"
# (mux a BW64 S-ADM wave into an MXF) or "wave_<n>" (the return trip: demux the
# MXF back into a BW64/WAVE file). Naming mirrors the wave_adm tests.

include("${TEST_SOURCE_DIR}/../testing.cmake")

string(REPLACE "_" ";" _name_parts "${test_name}")
list(GET _name_parts 0 direction)
list(GET _name_parts 1 num)

if(direction STREQUAL "mxf")
    set(suffix "mxf")
else()
    set(suffix "wav")
endif()

if(TEST_MODE STREQUAL "samples")
    file(MAKE_DIRECTORY ${BMX_TEST_SAMPLES_DIR})
    set(output_file ${BMX_TEST_SAMPLES_DIR}/test_${test_name}.${suffix})
    set(mxf_file ${BMX_TEST_SAMPLES_DIR}/test_mxf_${num}.mxf)
else()
    set(output_file test_${test_name}.${suffix})
    set(mxf_file test_mxf_${num}.mxf)
endif()


if(direction STREQUAL "mxf")

    # Mux the BW64 S-ADM wave into an op1a MXF and validate the MXF checksum and
    # the mxf2raw info output.
    if(TEST_MODE STREQUAL "check")
        set(output_info_file test_mxf_${num}.xml)
    elseif(TEST_MODE STREQUAL "samples")
        set(output_info_file ${BMX_TEST_SAMPLES_DIR}/test_mxf_${num}.xml)
    else()
        set(output_info_file ${TEST_SOURCE_DIR}/test_mxf_${num}.xml.bin)
    endif()

    set(create_command ${RAW2BMX}
        --regtest-real
        -t op1a
        -o ${output_file}
        --wave "${TEST_SOURCE_DIR}/sadm_${num}.wav"
    )
    set(read_command ${MXF2RAW}
        --regtest
        --info
        --info-format xml
        --info-file ${output_info_file}
        ${output_file}
    )

    run_test_a(
        "${TEST_MODE}"
        "${BMX_TEST_WITH_VALGRIND}"
        ""
        ""
        ""
        "${create_command}"
        ""
        ""
        "${read_command}"
        "${output_file}"
        "test_mxf_${num}.md5"
        "${output_info_file};test_mxf_${num}.xml.bin"
        ""
    )

else()

    # Return trip: demux the MXF back into a BW64/WAVE file.
    set(create_command ${BMXTRANSWRAP}
        --regtest
        -t wave
        -o ${output_file}
        ${mxf_file}
    )

    run_test_a(
        "${TEST_MODE}"
        "${BMX_TEST_WITH_VALGRIND}"
        ""
        ""
        ""
        "${create_command}"
        ""
        ""
        ""
        "${output_file}"
        "test_wave_${num}.md5"
        ""
        ""
    )

    # Re-mux the reconstructed wave and require the MXF to be byte-identical to the
    # original mux, proving the PCM audio and per-frame S-ADM metadata survived.
    if(TEST_MODE STREQUAL "samples")
        set(remux_file ${BMX_TEST_SAMPLES_DIR}/test_wave_${num}_remux.mxf)
    else()
        set(remux_file test_wave_${num}_remux.mxf)
    endif()
    execute_process(COMMAND ${RAW2BMX} --regtest-real -t op1a -o ${remux_file} --wave ${output_file}
                    RESULT_VARIABLE _remux_result OUTPUT_QUIET)
    if(NOT _remux_result EQUAL 0)
        message(FATAL_ERROR "Re-mux of reconstructed wave '${output_file}' failed")
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files ${remux_file} ${mxf_file}
                    RESULT_VARIABLE _compare_result)
    if(NOT _compare_result EQUAL 0)
        message(FATAL_ERROR "S-ADM round-trip failed: re-muxed MXF '${remux_file}' differs from '${mxf_file}'")
    endif()

endif()
