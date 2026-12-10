function(pixelpack_embed target header output)
    set(content "#include \"${header}\"\n\nnamespace pixelpack::gui::assets\n{\n")
    list(LENGTH ARGN count)
    math(EXPR isOdd "${count} % 2")

    if(count EQUAL 0 OR isOdd)
        message(FATAL_ERROR "pixelpack_embed expects name and path pairs")
    endif()

    math(EXPR last "${count} - 1")

    foreach(idx RANGE 0 ${last} 2)
        math(EXPR pathIdx "${idx} + 1")
        list(GET ARGN ${idx} name)
        list(GET ARGN ${pathIdx} path)
        file(READ ${path} hex HEX)

        if(hex STREQUAL "")
            message(FATAL_ERROR "pixelpack_embed: ${path} is empty")
        endif()

        string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
        string(APPEND content "    namespace\n    {\n        constexpr std::uint8_t k${name}Bytes[] {${bytes}};\n    }\n\n")
        string(APPEND content "    std::span<const std::uint8_t> Get${name}() noexcept\n    {\n        return k${name}Bytes;\n    }\n\n")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${path})
    endforeach()

    string(APPEND content "}\n")
    file(CONFIGURE OUTPUT ${output} CONTENT "${content}" @ONLY)
    target_sources(${target} PRIVATE ${output})
endfunction()
