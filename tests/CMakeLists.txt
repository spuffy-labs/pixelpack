add_executable(pixelpack-tests
    cli/run_tests.cpp
    core/exporter/atlas_export_tests.cpp
    core/exporter/json_export_tests.cpp
    core/image/image_tests.cpp
    core/image/nine_slice_tests.cpp
    core/image/scale_tests.cpp
    core/image/transform_tests.cpp
    core/image/trim_tests.cpp
    core/packing/atlas_tests.cpp
    core/packing/packer_tests.cpp
    core/packing/placer_tests.cpp
    core/packing/shape_tests.cpp
    core/packing/size_constraint_tests.cpp
    core/packing/stacking_tests.cpp
    core/pipeline/file_tree_tests.cpp
    core/pipeline/image_files_tests.cpp
    core/pipeline/pipeline_tests.cpp
    core/pipeline/sprite_processing_tests.cpp
    core/project/project_tests.cpp
    core/project/settings_tests.cpp
    core/project/sprite_settings_tests.cpp
    core/texture/texture_tests.cpp
    core/version_tests.cpp
    support/main.cpp
)

target_include_directories(pixelpack-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pixelpack-tests PRIVATE pixelpack-core pixelpack-cli-lib doctest nlohmann_json)
target_compile_definitions(pixelpack-tests PRIVATE
    PIXELPACK_TEST_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
    PIXELPACK_TEST_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs"
)

add_test(NAME pixelpack-tests COMMAND pixelpack-tests)

add_test(NAME pixelpack-cli-version COMMAND pixelpack-cli --version)
set_tests_properties(pixelpack-cli-version PROPERTIES PASS_REGULAR_EXPRESSION "^[0-9]+\\.[0-9]+\\.[0-9]+")

add_test(NAME pixelpack-cli-help COMMAND pixelpack-cli pack --help)
set_tests_properties(pixelpack-cli-help PROPERTIES PASS_REGULAR_EXPRESSION "--max-size")

add_test(NAME pixelpack-cli-no-command COMMAND pixelpack-cli)
set_tests_properties(pixelpack-cli-no-command PROPERTIES WILL_FAIL TRUE)
