#include "core.hpp"
#include "timer.hpp"
#include <frayxel_rt_d3d11.h>
#include <cmath>
#include <memory>

namespace fxfg {
namespace {
class FrayxelGenerator final : public FrameGenerator {
    FxRtApi11 api_{};
    FxRtStream11* stream_{};
    uint64_t frame_id_{};
    bool ready_{};

public:
    FrayxelGenerator(const FxRtApi11& api, FxRtStream11* stream) noexcept : api_(api), stream_(stream) {}
    ~FrayxelGenerator() override {
        if (stream_ && api_.destroy) api_.destroy(stream_);
    }

    void activate() noexcept override {}

    Status push_frame(ID3D11ShaderResourceView* input, GpuTimer* timer) noexcept override {
        if (!input) return {E_POINTER, "Missing input frame"};
        if (timer) timer->after_prep();
        FxRtInput11 in{};
        in.structSize = sizeof(in);
        in.frameId = ++frame_id_;
        in.current = input;
        FxRtResult res{};
        res.structSize = sizeof(res);
        const int32_t rc = fxSubmitFlowD3D11(stream_, &in, &res);
        if (timer) timer->after_flow();
        if (rc == FXRT_OK) {
            ready_ = true;
            return {};
        }
        if (rc == FXRT_WARMUP) {
            ready_ = false;
            return {};
        }
        ready_ = false;
        if (rc == FXRT_DEVICE_LOST) return {DXGI_ERROR_DEVICE_REMOVED, "Graphics device removed"};
        if (rc == FXRT_INVALID) return {E_INVALIDARG, "Invalid Frayxel frame input"};
        if (rc == FXRT_UNSUPPORTED) return {E_NOTIMPL, "Unsupported Frayxel texture format"};
        return {E_FAIL, "Frayxel optical flow failed"};
    }

    Status generate(float t, ID3D11UnorderedAccessView* target, GpuTimer*) noexcept override {
        if (!target || !std::isfinite(t) || t <= 0.f || t >= 1.f)
            return {E_INVALIDARG, "Invalid interpolation phase or target"};
        if (!ready_) return {E_PENDING, "Need two frames before generating"};
        FxRtInput11 in{};
        in.structSize = sizeof(in);
        in.frameId = frame_id_;
        in.outputs[0] = target;
        FxRtPhases phases{};
        phases.count = 1;
        phases.times[0] = t;
        FxRtResult res{};
        res.structSize = sizeof(res);
        const int32_t rc = fxSubmitComposeD3D11(stream_, &in, &phases, &res);
        if (rc == FXRT_OK && (res.validMask & 1u)) return {};
        if (rc == FXRT_NOT_READY) {
            ready_ = false;
            return {E_PENDING, "Need two frames before generating"};
        }
        if (rc == FXRT_DEVICE_LOST) {
            ready_ = false;
            return {DXGI_ERROR_DEVICE_REMOVED, "Graphics device removed"};
        }
        if (rc == FXRT_INVALID) return {E_INVALIDARG, "Invalid Frayxel compose request"};
        return {E_FAIL, "Frayxel frame composition failed"};
    }

    void reset() noexcept override {
        if (stream_ && api_.reset) api_.reset(stream_);
        ready_ = false;
    }

    bool ready() const noexcept override { return ready_; }
};
} // namespace

Status FrameGenerator::build(ID3D11Device* device, const GeneratorDesc& desc,
                             std::unique_ptr<FrameGenerator>& result) noexcept try {
    result.reset();
    if (!device) return {E_POINTER, "Missing D3D11 device"};
    if (desc.width < 32 || desc.height < 32 || desc.width > 16384 || desc.height > 16384)
        return {E_INVALIDARG, "Frayxel resolution out of range"};

    FxRtApi11 api{};
    api.structSize = sizeof(api);
    if (fxGetRealtimeApiD3D11(FXRT_ABI_V2, &api) != FXRT_OK || api.abiVersion != FXRT_ABI_V2 || !api.getCaps ||
        !api.create || !api.queryFormat || !api.reset || !api.destroy)
        return {E_FAIL, "Frayxel runtime initialization failed"};

    FxRtCaps11 caps{};
    caps.structSize = sizeof(caps);
    const int32_t cap_rc = api.getCaps(device, &caps);
    if (cap_rc == FXRT_DEVICE_LOST) return {DXGI_ERROR_DEVICE_REMOVED, "Graphics device removed"};
    if (cap_rc != FXRT_OK) return {E_NOTIMPL, "Frayxel unsupported on this device"};

    constexpr uint32_t needed = FXRT_CAP_FLOW | FXRT_CAP_PHASES | FXRT_CAP_CACHED_FLOW | FXRT_CAP_PREPARE;
    if ((caps.flags & needed) != needed) return {E_NOTIMPL, "Frayxel capabilities incomplete"};
    if (desc.encoding == ColorEncoding::ScRgb && !(caps.flags & FXRT_CAP_SCRGB))
        return {E_NOTIMPL, "Frayxel scRGB unsupported"};
    if (desc.encoding == ColorEncoding::Hdr10Pq && !(caps.flags & FXRT_CAP_HDR10_PQ))
        return {E_NOTIMPL, "Frayxel HDR10 unsupported"};

    FxRtConfig11 config{};
    config.structSize = sizeof(config);
    config.algorithm = FXRT_FLOW;
    switch (desc.quality) {
    case Quality::Standard:
        config.shaderVariant = FXRT_STANDARD;
        break;
    case Quality::Balanced:
        config.shaderVariant = (caps.flags & FXRT_CAP_BALANCED) ? FXRT_BALANCED : FXRT_STANDARD;
        break;
    case Quality::Performance:
        config.shaderVariant = FXRT_PERFORMANCE;
        config.options |= FXRT_HALF_FLOW;
        break;
    }
    if (desc.wide_motion) config.options |= FXRT_WIDE_MOTION;
    if (desc.encoding == ColorEncoding::ScRgb)
        config.options |= FXRT_SCRGB;
    else if (desc.encoding == ColorEncoding::Hdr10Pq)
        config.options |= FXRT_HDR10_PQ;

    FxRtStream11* stream = nullptr;
    const int32_t create_rc = api.create(device, &config, &stream);
    if (create_rc == FXRT_DEVICE_LOST) return {DXGI_ERROR_DEVICE_REMOVED, "Graphics device removed"};
    if (create_rc != FXRT_OK || !stream) return {E_FAIL, "Frayxel stream creation failed"};

    auto generator = std::make_unique<FrayxelGenerator>(api, stream);

    uint32_t in_flags = 0, out_flags = 0;
    if (api.queryFormat(stream, static_cast<uint32_t>(desc.input_format), &in_flags) != FXRT_OK ||
        !(in_flags & FX_FORMAT_INPUT) ||
        api.queryFormat(stream, static_cast<uint32_t>(desc.color_format), &out_flags) != FXRT_OK ||
        !(out_flags & FX_FORMAT_OUTPUT))
        return {E_NOTIMPL, "Unsupported Frayxel texture format"};

    const int32_t prep_rc =
        fxPrepareD3D11(stream, desc.width, desc.height, static_cast<uint32_t>(desc.input_format));
    if (prep_rc == FXRT_DEVICE_LOST) return {DXGI_ERROR_DEVICE_REMOVED, "Graphics device removed"};
    if (prep_rc != FXRT_OK) return {E_FAIL, "Frayxel resource preparation failed"};

    result = std::move(generator);
    return {};
} catch (...) {
    return {E_FAIL, "Frayxel initialization failed"};
}

Status FrameGenerator::create(ID3D11DeviceContext* context, const GeneratorDesc& desc,
                              std::unique_ptr<FrameGenerator>& result) noexcept {
    if (!context) return {E_POINTER, "Missing D3D11 context"};
    ComPtr<ID3D11Device> device;
    context->GetDevice(&device);
    const auto status = build(device.Get(), desc, result);
    if (status) result->activate();
    return status;
}
} // namespace fxfg
