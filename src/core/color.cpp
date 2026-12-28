#include "color.hpp"
#include "fullscreen.h"
#include "copy_color.h"
#include "swap_rb.h"

namespace fxfg {
Status ColorPass::initialize(ID3D11DeviceContext* context) noexcept {
    if (!context) return {E_POINTER, "Missing color pass context"};
    context_ = context;
    ComPtr<ID3D11Device> device;
    context->GetDevice(&device);
    HRESULT hr = device->CreateVertexShader(fullscreen, sizeof(fullscreen), nullptr, &vs_);
    if (FAILED(hr)) return {hr, "Cannot create fullscreen vertex shader"};
    struct Code {
        const BYTE* data;
        size_t size;
    };
    const Code shaders[] = {{copy_color, sizeof(copy_color)}, {swap_rb, sizeof(swap_rb)}};
    for (unsigned i = 0; i < ps_.size(); ++i) {
        hr = device->CreatePixelShader(shaders[i].data, shaders[i].size, nullptr, &ps_[i]);
        if (FAILED(hr)) return {hr, "Cannot create color pixel shader"};
    }
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    s.ComparisonFunc = D3D11_COMPARISON_NEVER;
    s.MaxAnisotropy = 1;
    hr = device->CreateSamplerState(&s, &point_);
    if (FAILED(hr)) return {hr, "Cannot create point sampler"};
    return {};
}
Status ColorPass::draw(ID3D11ShaderResourceView* source, ID3D11RenderTargetView* destination, unsigned width,
                       unsigned height, ColorOp op) noexcept {
    const unsigned index = static_cast<unsigned>(op);
    if (!source || !destination || !width || !height || index >= ps_.size() || !point_)
        return {E_INVALIDARG, "Invalid color pass"};
    auto* c = context_.Get();
    D3D11_VIEWPORT vp{0, 0, static_cast<float>(width), static_cast<float>(height), 0, 1};
    c->RSSetViewports(1, &vp);
    c->RSSetState(nullptr);
    c->OMSetBlendState(nullptr, nullptr, ~0u);
    c->OMSetDepthStencilState(nullptr, 0);
    c->OMSetRenderTargets(1, &destination, nullptr);
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(vs_.Get(), nullptr, 0);
    c->HSSetShader(nullptr, nullptr, 0);
    c->DSSetShader(nullptr, nullptr, 0);
    c->GSSetShader(nullptr, nullptr, 0);
    c->PSSetShader(ps_[index].Get(), nullptr, 0);
    c->PSSetSamplers(0, 1, point_.GetAddressOf());
    c->PSSetShaderResources(0, 1, &source);
    c->Draw(3, 0);
    source = nullptr;
    c->PSSetShaderResources(0, 1, &source);
    c->OMSetRenderTargets(0, nullptr, nullptr);
    return {};
}
} // namespace fxfg
