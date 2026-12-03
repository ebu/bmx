# Test creating (mux) and reading (demux) an op1a MXF file with Serial ADM
# (S-ADM) sound essence read from a BW64 file (ITU-R BS.2088, SMPTE ST 2127-1).
# Uses --regtest-real because the input is real essence.

include("${TEST_SOURCE_DIR}/../testing.cmake")


if(TEST_MODE STREQUAL "samples")
    file(MAKE_DIRECTORY ${BMX_TEST_SAMPLES_DIR})
endif()


if(TEST_MODE STREQUAL "check")
    set(output_file test_2.mxf)
    set(output_info_file info_2.xml)
elseif(TEST_MODE STREQUAL "samples")
    set(output_file ${BMX_TEST_SAMPLES_DIR}/test_2.mxf)
    set(output_info_file ${BMX_TEST_SAMPLES_DIR}/info_2.xml)
else()
    set(output_file test_2.mxf)
    set(output_info_file ${TEST_SOURCE_DIR}/info_2.xml.bin)
endif()

set(create_command ${RAW2BMX}
    --regtest-real
    -t op1a
    -o ${output_file}
    --wave "${TEST_SOURCE_DIR}/test_2_sadm/test_2.wav"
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
    "test_2.md5"
    "${output_info_file};info_2.xml.bin"
    ""
)
