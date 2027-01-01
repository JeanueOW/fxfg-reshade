# Frayxel Frame Generation (D3D11 Realtime Runtime)

- Upstream: https://github.com/shiquc/Frayxel-Frame-Generation
- Version: 0.9.2 (source release, upstream has no Windows package for it yet)
- Commit: `668cb01e155c078818131656bed2bd4317549e76`
- License: MIT (see [LICENSE](LICENSE))

## Local modifications

- `frayxel.h`: Added `#ifdef FRAYXEL_STATIC` branch so `FX_API` expands to empty when linking statically into the ReShade add-on.
- `CMakeLists.txt`: Minimal static library build target (`frayxel_d3d11`) and build-time shader packer (`frayxel_pack_shaders`) supporting both x64 and x86 Windows builds. Ranked flow, rail correction and HDR edge protection are on, as in the upstream defaults.
- `.gitattributes`: Upstream's LF rule, so every checkout builds the same shader bundle as the official source.
