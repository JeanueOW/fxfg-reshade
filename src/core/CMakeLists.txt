find_program(FXC fxc HINTS "$ENV{WindowsSdkVerBinPath}/x64"
    "$ENV{WindowsSdkDir}/bin/$ENV{WindowsSDKVersion}/x64" REQUIRED)
add_library(fxfg_core STATIC generator.cpp timer.cpp color.cpp)
target_include_directories(fxfg_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/.." PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(fxfg_core PUBLIC d3d11 frayxel_d3d11 PRIVATE dxguid)

function(embed_shader entry profile)
    set(header "${CMAKE_CURRENT_BINARY_DIR}/${entry}.h")
    add_custom_command(OUTPUT "${header}"
        COMMAND "${FXC}" /nologo /WX /O3 /T ${profile} /E ${entry} /Vn ${entry} /Fh "${header}"
                "${CMAKE_CURRENT_SOURCE_DIR}/color.hlsl"
        DEPENDS color.hlsl VERBATIM)
    target_sources(fxfg_core PRIVATE "${header}")
endfunction()
embed_shader(fullscreen vs_5_0)
foreach(entry copy_color swap_rb)
    embed_shader(${entry} ps_5_0)
endforeach()
