# Frayxel Frame Generation (D3D11 Realtime Runtime)

- Upstream: https://github.com/shiquc/Frayxel-Frame-Generation
- Version: 0.9.1
- Commit: `5845ea0508b26f42474d9262772ceeeba88928e1`
- License: MIT (see [LICENSE](LICENSE))

## Local modifications

- `frayxel.h`: Added `#ifdef FRAYXEL_STATIC` branch so `FX_API` expands to empty when linking statically into the ReShade add-on.
- `CMakeLists.txt`: Minimal static library build target (`frayxel_d3d11`) and build-time shader packer (`frayxel_pack_shaders`) supporting both x64 and x86 Windows builds.
