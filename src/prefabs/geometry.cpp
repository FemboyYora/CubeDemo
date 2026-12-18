// src/prefabs/geometry.cpp
#include "pch.h"
#include "prefabs/geometry.h"

namespace CubeDemo::Prefabs {

static Vertex MakeVertex(vec3 pos, vec3 normal, vec2 uv) {
    Vertex v;
    v.Position = pos;
    v.Normal = normal;
    v.TexCoords = uv;
    v.Tangent = vec3(1.0f, 0.0f, 0.0f);
    v.emitColor = vec3(0.0f);
    return v;
}

PrimitiveData MakeCube() {
    // 六个面，每面独立顶点以获得正确法线与 UV
    struct Face { vec3 n; vec3 u; vec3 v; };
    const vec3 X(1,0,0), Y(0,1,0), Z(0,0,1);
    const Face faces[] = {
        { X, -Z,  Y }, { -X, Z, Y },
        { Y,  X, -Z }, { -Y, X, Z },
        { Z,  X,  Y }, { -Z, -X, Y },
    };
    PrimitiveData d;
    unsigned base = 0;
    for (const auto& f : faces) {
        // 四角：中心 ±u/2 ±v/2，面位于 n*0.5
        const vec3 c = f.n * 0.5f;
        const vec3 corners[4] = {
            c - f.u*0.5f - f.v*0.5f,
            c + f.u*0.5f - f.v*0.5f,
            c + f.u*0.5f + f.v*0.5f,
            c - f.u*0.5f + f.v*0.5f,
        };
        const vec2 uvs[4] = {{0,0},{1,0},{1,1},{0,1}};
        for (int i = 0; i < 4; ++i) d.vertices.push_back(MakeVertex(corners[i], f.n, uvs[i]));
        d.indices.push_back(base+0); d.indices.push_back(base+1); d.indices.push_back(base+2);
        d.indices.push_back(base+0); d.indices.push_back(base+2); d.indices.push_back(base+3);
        base += 4;
    }
    return d;
}

PrimitiveData MakeSphere(int segments, int rings) {
    PrimitiveData d;
    const float R = 0.5f;
    for (int y = 0; y <= rings; ++y) {
        const float v = static_cast<float>(y) / rings;
        const float phi = v * glm::pi<float>();
        for (int x = 0; x <= segments; ++x) {
            const float u = static_cast<float>(x) / segments;
            const float theta = u * glm::two_pi<float>();
            const vec3 n(std::sin(phi)*std::cos(theta), std::cos(phi), std::sin(phi)*std::sin(theta));
            d.vertices.push_back(MakeVertex(n * R, n, vec2(u, 1.0f - v)));
        }
    }
    for (int y = 0; y < rings; ++y) {
        for (int x = 0; x < segments; ++x) {
            const unsigned a = y * (segments + 1) + x;
            const unsigned b = a + segments + 1;
            d.indices.push_back(a); d.indices.push_back(b); d.indices.push_back(a+1);
            d.indices.push_back(a+1); d.indices.push_back(b); d.indices.push_back(b+1);
        }
    }
    return d;
}

PrimitiveData MakeTetrahedron() {
    // 正四面体，四个面各自独立顶点（平面法线）
    const vec3 v0( 0.0f,  0.816f,  0.0f);
    const vec3 v1( 0.943f,-0.408f,  0.0f);
    const vec3 v2(-0.471f,-0.408f,  0.816f);
    const vec3 v3(-0.471f,-0.408f, -0.816f);
    const vec3 faces[4][3] = {
        {v0, v1, v2}, {v0, v2, v3}, {v0, v3, v1}, {v1, v3, v2}
    };
    const vec2 uvs[3] = {{0.5f,1.0f},{0.0f,0.0f},{1.0f,0.0f}};
    PrimitiveData d;
    unsigned base = 0;
    for (const auto& f : faces) {
        const vec3 n = glm::normalize(glm::cross(f[1]-f[0], f[2]-f[0]));
        for (int i = 0; i < 3; ++i) d.vertices.push_back(MakeVertex(f[i] * 0.6f, n, uvs[i]));
        d.indices.push_back(base); d.indices.push_back(base+1); d.indices.push_back(base+2);
        base += 3;
    }
    return d;
}

PrimitiveData MakePrimitive(PrimitiveKind kind, vec3 emitColor) {
    PrimitiveData d;
    switch (kind) {
        case PrimitiveKind::Cube:        d = MakeCube(); break;
        case PrimitiveKind::Sphere:      d = MakeSphere(); break;
        case PrimitiveKind::Tetrahedron: d = MakeTetrahedron(); break;
        default:                         d = MakeCube(); break;
    }
    // 自发光走顶点色通道
    for (auto& v : d.vertices) v.emitColor = emitColor;
    return d;
}

} // namespace CubeDemo::Prefabs
