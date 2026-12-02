set(input_file "${TEST_SOURCE_DIR}/test_${BW64_TEST_NUMBER}_bw64/test_${BW64_TEST_NUMBER}.wav")
set(output_file "test_${BW64_TEST_NUMBER}_expected_failure.mxf")
file(REMOVE "${output_file}")

execute_process(
    COMMAND "${RAW2BMX}"
        --regtest-real
        -t op1a
        -o "${output_file}"
        --bw64 "${input_file}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr
)

file(REMOVE "${output_file}")

if(result EQUAL 0)
    message(FATAL_ERROR "raw2bmx unexpectedly accepted ${input_file}")
endif()

set(output "${stdout}${stderr}")
string(FIND "${output}" "missing sxml chunk (no S-ADM metadata)" error_position)
if(error_position EQUAL -1)
    message(FATAL_ERROR "raw2bmx failed for an unexpected reason:\n${output}")
endif()
