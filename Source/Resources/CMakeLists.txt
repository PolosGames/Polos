set(engine_shader_sources forward_shading.vert forward_shading.frag main_compute.comp debug_draw.vert debug_draw.frag)
file(MAKE_DIRECTORY "${POLOS_ENGINE_SHADERS_DIR}")

set(compiled_shaders)
foreach (shader IN LISTS engine_shader_sources)
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/${shader}")
    set(output "${POLOS_ENGINE_SHADERS_DIR}/${shader}.spv")

    add_custom_command(
        OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${POLOS_ENGINE_SHADERS_DIR}"
        COMMAND "${POLOS_GLSLANG_EXECUTABLE}" --target-env vulkan1.3 -o "${output}" "${source}"
        DEPENDS "${source}" "${POLOS_GLSLANG_EXECUTABLE}"
        COMMENT "Compiling engine shader: ${shader}"
        VERBATIM
    )
    list(APPEND compiled_shaders "${output}")
    install(FILES "${output}"
        DESTINATION "${POLOS_INSTALL_DIR}/Resources/Shaders"
        COMPONENT Runtime
    )
endforeach()

add_custom_target(
    compile_shaders
        DEPENDS ${compiled_shaders}
)
