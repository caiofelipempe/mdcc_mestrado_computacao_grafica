# Dissertação: estimativa robusta de curvatura discreta (ver README.md)

# Biblioteca com tudo que é independente de interface gráfica
file(GLOB CURVATURE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/curvature/*.cpp"
)

add_library(curvature STATIC ${CURVATURE_SOURCES})
target_include_directories(curvature PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/curvature)
target_link_libraries(curvature PUBLIC geometry)

# Benchmark: gera os CSVs dos experimentos
add_executable(dissertacao_benchmark apps/benchmark.cpp)
target_link_libraries(dissertacao_benchmark PRIVATE curvature)

# Visualizador interativo (Vulkan + ImGui)
add_executable(dissertacao_viewer apps/viewer.cpp)
target_link_libraries(dissertacao_viewer PRIVATE curvature renderer imgui::imgui)

# Testes de validação
add_executable(dissertacao_tests tests/test_curvature.cpp)
target_link_libraries(dissertacao_tests PRIVATE curvature)
add_test(NAME curvature COMMAND dissertacao_tests)
