cmake_minimum_required(VERSION 3.31.6)

project(PixelPack VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

option(PIXELPACK_BUILD_TESTS "Build the tests" ON)
option(PIXELPACK_BUILD_GUI "Build the desktop GUI" ON)

if(WIN32 AND PIXELPACK_BUILD_GUI)
    enable_language(RC)
endif()

add_subdirectory(external/CLI11)
add_subdirectory(external/tomlplusplus)

if(PIXELPACK_BUILD_GUI)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
    add_subdirectory(external/glfw)
endif()

add_subdirectory(third_party)
add_subdirectory(src)

if(PIXELPACK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(FILES LICENSE README.md DESTINATION .)
install(FILES third_party/licenses/nlohmann_json.txt third_party/licenses/stb.txt DESTINATION licenses)
install(FILES external/CLI11/LICENSE DESTINATION licenses RENAME CLI11.txt)
install(FILES external/tomlplusplus/LICENSE DESTINATION licenses RENAME tomlplusplus.txt)

if(PIXELPACK_BUILD_GUI)
    install(FILES external/imgui/LICENSE.txt DESTINATION licenses RENAME imgui.txt)
    install(FILES external/glfw/LICENSE.md DESTINATION licenses RENAME glfw.md)
    install(FILES third_party/licenses/portable_file_dialogs.txt third_party/licenses/barlow.txt third_party/licenses/black_han_sans.txt DESTINATION licenses)
endif()

set(CPACK_PACKAGE_NAME "pixelpack")
set(CPACK_PACKAGE_VENDOR "Luca Moretti")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Texture atlas packer")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_FILE_NAME "pixelpack-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_GENERATOR TGZ)

if(WIN32)
    set(CPACK_GENERATOR ZIP)
endif()

include(CPack)