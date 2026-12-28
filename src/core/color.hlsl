struct Vertex {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

Vertex fullscreen(uint id : SV_VertexID) {
    Vertex v;
    v.uv = float2((id << 1) & 2, id & 2);
    v.position = float4(v.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return v;
}

Texture2D<float4> source : register(t0);
SamplerState nearest : register(s0);

float4 copy_color(Vertex v) : SV_Target { return source.Sample(nearest, v.uv); }
float4 swap_rb(Vertex v) : SV_Target { return copy_color(v).bgra; }
