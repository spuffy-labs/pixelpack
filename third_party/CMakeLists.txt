add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE include)
target_compile_definitions(doctest INTERFACE DOCTEST_CONFIG_USE_STD_HEADERS)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE include)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE include)

add_library(pfd INTERFACE)
target_include_directories(pfd SYSTEM INTERFACE include)

if(PIXELPACK_BUILD_GUI)
    set(IMGUI_DIR ${PROJECT_SOURCE_DIR}/external/imgui)

    add_library(imgui STATIC
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(imgui SYSTEM PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends ${IMGUI_DIR}/misc/cpp)
    target_compile_definitions(imgui PUBLIC GLFW_INCLUDE_NONE)
    target_link_libraries(imgui PUBLIC glfw ${CMAKE_DL_LIBS})
endif()
