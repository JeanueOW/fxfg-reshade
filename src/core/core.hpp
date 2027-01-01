#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
#include <memory>

namespace fxfg {
using Microsoft::WRL::ComPtr;

struct Status {
    HRESULT hr = S_OK;
    const char* reason = "OK";
    explicit operator bool() const noexcept { return SUCCEEDED(hr); }
};

enum class Quality { Standard, Balanced, Performance };
enum class ColorEncoding { Sdr, ScRgb, Hdr10Pq };

struct GeneratorDesc {
    uint32_t width{}, height{};
    DXGI_FORMAT input_format{};
    DXGI_FORMAT color_format{};
    ColorEncoding encoding = ColorEncoding::Sdr;
    Quality quality = Quality::Standard;
    bool wide_motion = false;
    bool operator==(const GeneratorDesc&) const = default;
};

class GpuTimer;
class FrameGenerator {
public:
    virtual ~FrameGenerator() = default;
    static constexpr const char* backend_version() noexcept { return "0.9.2"; }
    // Build on a worker with a multithreaded device. Call activate once on
    // the engine thread before push/reset. create combines both steps.
    static Status build(ID3D11Device* device, const GeneratorDesc& desc,
                        std::unique_ptr<FrameGenerator>& result) noexcept;
    virtual void activate() noexcept = 0;
    static Status create(ID3D11DeviceContext* context, const GeneratorDesc& desc,
                         std::unique_ptr<FrameGenerator>& result) noexcept;
    // Supply a non-MSAA 2D SRV of the configured size and input format, using
    // UNORM (not sRGB) for SDR. The immediate context belongs exclusively to the engine.
    virtual Status push_frame(ID3D11ShaderResourceView* input, GpuTimer* timer = nullptr) noexcept = 0;
    // Renders the image at 0 < t < 1 between the last two frames. The target
    // needs the configured size and color_format.
    virtual Status generate(float t, ID3D11UnorderedAccessView* target, GpuTimer* timer = nullptr) noexcept = 0;
    virtual void reset() noexcept = 0;
    virtual bool ready() const noexcept = 0;
};
} // namespace fxfg
