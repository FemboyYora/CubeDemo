// include/prefabs/geometry.h
// 程序化基础几何体：不依赖 obj 文件，直接在内存构造顶点/索引。
#pragma once
#include "resources/mesh.h"

namespace CubeDemo::Prefabs {

enum class PrimitiveKind { Cube, Sphere, Tetrahedron };

// 生成基础几何体的顶点与索引（局部坐标，中心在原点，尺度约 1）
struct PrimitiveData {
    VertexArray vertices;
    UnsignedArray indices;
};

PrimitiveData MakeCube();
PrimitiveData MakeSphere(int segments = 32, int rings = 16);
PrimitiveData MakeTetrahedron();
PrimitiveData MakePrimitive(PrimitiveKind kind, vec3 emitColor = vec3(0.0f));

} // namespace CubeDemo::Prefabs
