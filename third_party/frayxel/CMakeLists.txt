set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS midpoint.hlsl balanced.hlsl)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/midpoint.hlsl" midpoint_source)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/midpoint-performance.hlsl"
     CONTENT "#define FX_PERFORMANCE 1\n${midpoint_source}")

add_executable(frayxel_pack_shaders pack_shaders.cpp shader_variants.h)
target_compile_features(frayxel_pack_shaders PRIVATE cxx_std_17)
# Upstream enables ranked flow, rail correction (FX_LINE_FLOW below) and HDR edge
# protection by default. Without its definition each one silently falls back to
# the older result, which core_tests checks for.
target_compile_definitions(frayxel_pack_shaders PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN
    FX_AUTO_PAN FX_PACK_RANKED_FLOW FX_PACK_HDR_EDGES)
target_link_libraries(frayxel_pack_shaders PRIVATE d3dcompiler)
if(MSVC)
    target_compile_options(frayxel_pack_shaders PRIVATE /W4 /utf-8)
endif()

set(shader_bundle "${CMAKE_CURRENT_BINARY_DIR}/embedded_shaders.h")
add_custom_command(OUTPUT "${shader_bundle}"
    COMMAND frayxel_pack_shaders
        "${CMAKE_CURRENT_SOURCE_DIR}/midpoint.hlsl"
        "${CMAKE_CURRENT_BINARY_DIR}/midpoint-performance.hlsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/balanced.hlsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/line_flow.hlsl"
        "${shader_bundle}"
    # The packer finds ranked_flow next to midpoint.hlsl.
    DEPENDS frayxel_pack_shaders shader_variants.h midpoint.hlsl balanced.hlsl line_flow.hlsl
        ranked_flow/search.hlsl ranked_flow/rank.hlsl ranked_flow/confidence.hlsl ranked_flow/smooth.hlsl
        "${CMAKE_CURRENT_BINARY_DIR}/midpoint-performance.hlsl"
    VERBATIM)

add_library(frayxel_d3d11 STATIC
    gpu.cpp
    realtime_d3d11.cpp
    "${shader_bundle}")
target_compile_features(frayxel_d3d11 PRIVATE cxx_std_17)
target_compile_definitions(frayxel_d3d11 PUBLIC FRAYXEL_STATIC
    PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN FX_EMBED_SHADERS FX_AUTO_PAN FX_LINE_FLOW FX_OPTIONAL_COMPILER)
target_include_directories(frayxel_d3d11
    SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(frayxel_d3d11 PUBLIC d3d11 dxgi)
if(MSVC)
    target_compile_options(frayxel_d3d11 PRIVATE /W4 /utf-8)
endif()
