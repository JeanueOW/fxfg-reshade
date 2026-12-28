#include "../support.hpp"
#include <core/color.hpp>
#include <core/timer.hpp>
#include <cmath>
#include <limits>
#include <random>

namespace {
using namespace test;

void color_pass(Device& gpu) {
    ColorPass pass;
    require(pass.initialize(gpu.context.Get()));
    constexpr unsigned w = 256, h = 64;
    constexpr DXGI_FORMAT fmt = DXGI_FORMAT_R10G10B10A2_UNORM;
    constexpr unsigned drawn = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    Surface input(gpu, w, h, fmt), output(gpu, w, h, fmt, drawn), staging(gpu, w, h, fmt, 0);
    std::vector<unsigned> expected(w * h), actual(w * h);
    std::mt19937 rng(2026);
    for (auto& p : expected) p = rng();
    gpu.context->UpdateSubresource(input.texture.Get(), 0, nullptr, expected.data(), w * 4, 0);
    require(pass.draw(input.srv.Get(), output.rtv.Get(), w, h, ColorOp::Copy));
    staging.read(gpu, output, actual.data(), w * 4, h);
    expect(actual == expected, "Point copy mismatch");
    require(pass.draw(input.srv.Get(), output.rtv.Get(), w, h, ColorOp::SwapRB));
    staging.read(gpu, output, actual.data(), w * 4, h);
    for (unsigned i = 0; i < w * h; ++i) {
        const auto pixel = expected[i];
        expect(actual[i] == ((pixel & 0xc00ffc00u) | ((pixel & 1023u) << 20) | ((pixel >> 20) & 1023u)),
               "R/B swap mismatch");
    }
    gpu.audit();
}

void generator_contracts(Device& gpu) {
    std::unique_ptr<FrameGenerator> gen;
    expect(FrameGenerator::create(gpu.context.Get(),
                                  {16, 16, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM}, gen)
                   .hr == E_INVALIDARG,
           "Accepted resolution below 32");

    constexpr unsigned w = 160, h = 120;
    struct ModeCase {
        const char* name;
        DXGI_FORMAT in_fmt, out_fmt;
        ColorEncoding enc;
        Quality q;
    };
    const ModeCase cases[]{
        {"SDR RGBA8 Standard", DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, ColorEncoding::Sdr,
         Quality::Standard},
        {"SDR BGRA8 Balanced", DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, ColorEncoding::Sdr,
         Quality::Balanced},
        {"SDR RGB10A2 Performance", DXGI_FORMAT_R10G10B10A2_UNORM, DXGI_FORMAT_R10G10B10A2_UNORM, ColorEncoding::Sdr,
         Quality::Performance},
        {"HDR10 PQ Standard", DXGI_FORMAT_R10G10B10A2_UNORM, DXGI_FORMAT_R10G10B10A2_UNORM, ColorEncoding::Hdr10Pq,
         Quality::Standard},
        {"scRGB Performance", DXGI_FORMAT_R16G16B16A16_FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT, ColorEncoding::ScRgb,
         Quality::Performance},
    };
    GpuTimer timer;
    require(timer.initialize(gpu.context.Get()));
    for (const auto& c : cases) {
        require(FrameGenerator::create(gpu.context.Get(), {w, h, c.in_fmt, c.out_fmt, c.enc, c.q}, gen));
        Surface in(gpu, w, h, c.in_fmt), out(gpu, w, h, c.out_fmt, D3D11_BIND_UNORDERED_ACCESS);
        expect(!gen->ready(), "Generator reported ready before any frames");
        expect(gen->generate(0.5f, out.uav.Get()).hr == E_PENDING, "Generated before two frames");
        expect(gen->generate(0.0f, out.uav.Get()).hr == E_INVALIDARG, "Accepted phase 0");
        expect(gen->generate(1.0f, out.uav.Get()).hr == E_INVALIDARG, "Accepted phase 1");
        expect(gen->generate(std::numeric_limits<float>::quiet_NaN(), out.uav.Get()).hr == E_INVALIDARG,
               "Accepted NaN phase");

        require(gen->push_frame(in.srv.Get()));
        expect(!gen->ready(), "Generator reported ready after single frame");
        timer.begin();
        require(gen->push_frame(in.srv.Get(), &timer));
        expect(gen->ready(), "Generator not ready after two frames");
        require(gen->generate(0.25f, out.uav.Get(), &timer));
        require(gen->generate(0.5f, out.uav.Get(), &timer));
        require(gen->generate(0.75f, out.uav.Get(), &timer));
        timer.end();

        gen->reset();
        expect(!gen->ready(), "Generator stayed ready after reset");
        expect(gen->generate(0.5f, out.uav.Get()).hr == E_PENDING, "Generated after reset");
        gpu.audit();
    }
}
} // namespace

int wmain(int argc, wchar_t** argv) try {
    bool debug = false;
    for (int i = 1; i < argc; ++i) {
        if (std::wstring_view(argv[i]) == L"--debug-layer")
            debug = true;
        else
            throw std::runtime_error("Unknown argument");
    }
    Device gpu(debug);
    color_pass(gpu);
    generator_contracts(gpu);
    std::cout << "Core tests passed\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
}
