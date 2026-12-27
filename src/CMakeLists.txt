add_library(pixelpack-core STATIC
    core/exporter/data_format.cpp
    core/exporter/frame_geometry.cpp
    core/exporter/godot_export.cpp
    core/exporter/json_export.cpp
    core/exporter/spine_export.cpp
    core/exporter/xml_export.cpp
    core/image/image.cpp
    core/image/nine_slice.cpp
    core/image/scale.cpp
    core/image/transform.cpp
    core/image/trim.cpp
    core/packing/atlas.cpp
    core/packing/grid_placer.cpp
    core/packing/max_rects_placer.cpp
    core/packing/ordering.cpp
    core/packing/packer.cpp
    core/packing/placer.cpp
    core/packing/plan_job.cpp
    core/packing/profile.cpp
    core/packing/shape.cpp
    core/packing/shelf_placer.cpp
    core/packing/size_search.cpp
    core/packing/skyline_placer.cpp
    core/packing/stacking.cpp
    core/pipeline/atlas_writer.cpp
    core/pipeline/file_tree.cpp
    core/pipeline/image_cache.cpp
    core/pipeline/image_files.cpp
    core/pipeline/pipeline.cpp
    core/project/project.cpp
    core/project/project_loader.cpp
    core/project/settings.cpp
    core/texture/pixel_conversion.cpp
    core/texture/texture.cpp
    core/version.cpp
)

find_package(Threads REQUIRED)

target_include_directories(pixelpack-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pixelpack-core PRIVATE nlohmann_json stb tomlplusplus::tomlplusplus Threads::Threads)
target_compile_definitions(pixelpack-core PRIVATE PIXELPACK_VERSION="${PROJECT_VERSION}" TOML_EXCEPTIONS=0)

add_library(pixelpack-cli-lib STATIC cli/run.cpp)

target_include_directories(pixelpack-cli-lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pixelpack-cli-lib PUBLIC pixelpack-core PRIVATE CLI11::CLI11)

add_executable(pixelpack-cli cli/main.cpp)

target_link_libraries(pixelpack-cli PRIVATE pixelpack-cli-lib)
set_target_properties(pixelpack-cli PROPERTIES OUTPUT_NAME pixelpack)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(pixelpack-cli PRIVATE -static-libstdc++ -static-libgcc)
endif()

install(TARGETS pixelpack-cli RUNTIME DESTINATION bin)

if(PIXELPACK_BUILD_GUI)
    add_executable(pixelpack-gui
        gui/app/application.cpp
        gui/app/application_commands.cpp
        gui/app/application_prompts.cpp
        gui/app/document.cpp
        gui/app/document_jobs.cpp
        gui/app/document_settings.cpp
        gui/app/folder_snapshot.cpp
        gui/app/preferences.cpp
        gui/app/selection.cpp
        gui/app/sprite_images.cpp
        gui/app/update_check.cpp
        gui/main.cpp
        gui/panels/atlas_panel.cpp
        gui/panels/copy_finder.cpp
        gui/panels/folder_rows.cpp
        gui/panels/folders_panel.cpp
        gui/panels/settings_panel.cpp
        gui/panels/sheet_layout.cpp
        gui/panels/slice_panel.cpp
        gui/panels/slice_preview.cpp
        gui/panels/slice_widgets.cpp
        gui/panels/sprite_grid.cpp
        gui/panels/sprite_outlines.cpp
        gui/panels/sprite_panel.cpp
        gui/panels/sprite_preview.cpp
        gui/panels/sprite_search.cpp
        gui/panels/sprite_settings_panel.cpp
        gui/panels/sprite_tree.cpp
        gui/panels/toggle_buttons.cpp
        gui/platform/file_dialogs.cpp
        gui/platform/gl_texture.cpp
        gui/platform/links.cpp
        gui/platform/release_feed.cpp
        gui/shell/info_bar.cpp
        gui/shell/menus.cpp
        gui/shell/panes.cpp
        gui/shell/popups.cpp
        gui/shell/status_bar.cpp
        gui/shell/top_bar.cpp
        gui/widgets/buttons.cpp
        gui/widgets/glyphs.cpp
        gui/widgets/number_inputs.cpp
        gui/widgets/theme.cpp
        gui/widgets/widgets.cpp
    )

    include(${PROJECT_SOURCE_DIR}/cmake/embed.cmake)

    pixelpack_embed(pixelpack-gui gui/assets/assets.hpp ${CMAKE_CURRENT_BINARY_DIR}/gui/assets/assets.cpp
        PaperTexture ${CMAKE_CURRENT_SOURCE_DIR}/gui/assets/paper.png
        BodyFont ${PROJECT_SOURCE_DIR}/third_party/fonts/BarlowSemiCondensed-Regular.ttf
        StrongFont ${PROJECT_SOURCE_DIR}/third_party/fonts/BarlowSemiCondensed-SemiBold.ttf
        HeavyFont ${PROJECT_SOURCE_DIR}/third_party/fonts/BarlowSemiCondensed-Bold.ttf
        WordmarkFont ${PROJECT_SOURCE_DIR}/third_party/fonts/BlackHanSans-Latin.ttf
        WindowIcon32 ${CMAKE_CURRENT_SOURCE_DIR}/gui/assets/icon/icon-32.png
        WindowIcon64 ${CMAKE_CURRENT_SOURCE_DIR}/gui/assets/icon/icon-64.png
        WindowIcon256 ${CMAKE_CURRENT_SOURCE_DIR}/gui/assets/icon/icon-256.png
    )

    target_include_directories(pixelpack-gui SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/external/glfw/deps)
    target_link_libraries(pixelpack-gui PRIVATE pixelpack-core imgui pfd tomlplusplus::tomlplusplus Threads::Threads)
    target_compile_definitions(pixelpack-gui PRIVATE TOML_EXCEPTIONS=0)
    target_compile_options(pixelpack-gui PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    set_target_properties(pixelpack-gui PROPERTIES WIN32_EXECUTABLE ON)

    if(WIN32)
        target_sources(pixelpack-gui PRIVATE gui/assets/icon/pixelpack.rc)
        target_link_libraries(pixelpack-gui PRIVATE winhttp)
        target_link_options(pixelpack-gui PRIVATE "LINKER:/ENTRY:mainCRTStartup")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_options(pixelpack-gui PRIVATE -static-libstdc++ -static-libgcc)
        install(FILES ${PROJECT_SOURCE_DIR}/packaging/linux/pixelpack.desktop DESTINATION share/applications)
        install(FILES gui/assets/icon/icon-256.png DESTINATION share/icons/hicolor/256x256/apps RENAME pixelpack.png)
        install(FILES gui/assets/icon/icon.svg DESTINATION share/icons/hicolor/scalable/apps RENAME pixelpack.svg)
    endif()

    install(TARGETS pixelpack-gui RUNTIME DESTINATION bin)
endif()
