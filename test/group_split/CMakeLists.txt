include("${CMAKE_CURRENT_SOURCE_DIR}/../testing.cmake")

setup_test_dir("group_split")

set(args
    "${common_args}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_group_split.cmake"
)
setup_test("group_split" "bmx_group_split" "${args}")
