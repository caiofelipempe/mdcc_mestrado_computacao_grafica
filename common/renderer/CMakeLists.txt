file(GLOB RENDERER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

# -----------------------------
# Shaders: GLSL -> SPIR-V (arrays C++ em basic_vert.h / basic_frag.h)
# -----------------------------
find_program(GLSLANG_VALIDATOR
    NAMES glslangValidator glslang
    HINTS ${CMAKE_PREFIX_PATH}/tools/glslang
    REQUIRED
)

set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

set(SHADER_HEADERS "")
foreach(SHADER basic.vert basic.frag)
    string(REPLACE "." "_" SHADER_NAME ${SHADER})
    set(OUTPUT "${SHADER_OUTPUT_DIR}/${SHADER_NAME}.h")

    add_custom_command(
        OUTPUT ${OUTPUT}
        COMMAND ${GLSLANG_VALIDATOR} -V --vn ${SHADER_NAME}
                -o ${OUTPUT} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${SHADER}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${SHADER}
        COMMENT "Compilando shader ${SHADER}"
    )
    list(APPEND SHADER_HEADERS ${OUTPUT})
endforeach()

add_library(renderer STATIC ${RENDERER_SOURCES} ${SHADER_HEADERS})

target_include_directories(renderer
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE
        ${SHADER_OUTPUT_DIR}
)

target_link_libraries(renderer PUBLIC
    Vulkan::Vulkan
    glfw
    imgui::imgui
    geometry
)
