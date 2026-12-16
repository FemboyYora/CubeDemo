// src/graphics/lod.cpp
#include "pch.h"
#include "graphics/lod.h"

#include <cmath>
#include <limits>
#include <tuple>

namespace CubeDemo {
namespace {

/* ---------------- QEM内部数据结构 ---------------- */

// 4x4对称矩阵，只存上三角10个系数：
// m00 m01 m02 m03
//     m11 m12 m13
//         m22 m23
//             m33
struct Quadric {
    double m[10] = {};

    // p = (a, b, c, d) 表示平面ax+by+cz+d=0（n为单位向量）
    // Q += w * p * p^T
    void AddPlane(double a, double b, double c, double d, double w = 1.0) {
        m[0] += w * a * a;
        m[1] += w * a * b;
        m[2] += w * a * c;
        m[3] += w * a * d;
        m[4] += w * b * b;
        m[5] += w * b * c;
        m[6] += w * b * d;
        m[7] += w * c * c;
        m[8] += w * c * d;
        m[9] += w * d * d;
    }

    void Add(const Quadric& o) {
        for (int i = 0; i < 10; ++i) m[i] += o.m[i];
    }

    // q(v) = [x y z 1] Q [x y z 1]^T
    double Error(double x, double y, double z) const {
        return m[0] * x * x + 2.0 * m[1] * x * y + 2.0 * m[2] * x * z + 2.0 * m[3] * x
             + m[4] * y * y + 2.0 * m[5] * y * z + 2.0 * m[6] * y
             + m[7] * z * z + 2.0 * m[8] * z
             + m[9];
    }

    // 求误差极小点：解3x3线性方程A * p = -b
    // A = [[m00,m01,m02],[m01,m11,m12],[m02,m12,m22]], b = [m03,m13,m23]
    bool Optimal(vec3& out) const {
        const double c00 = m[4] * m[7] - m[5] * m[5];
        const double c01 = m[2] * m[5] - m[1] * m[7];
        const double c02 = m[1] * m[5] - m[2] * m[4];
        const double c11 = m[0] * m[7] - m[2] * m[2];
        const double c12 = m[1] * m[2] - m[0] * m[5];
        const double c22 = m[0] * m[4] - m[1] * m[1];

        const double det = m[0] * c00 + m[1] * c01 + m[2] * c02;
        if (!std::isfinite(det) || std::abs(det) < 1e-14) return false;

        const double inv = 1.0 / det;
        const double x = -(c00 * m[3] + c01 * m[6] + c02 * m[8]) * inv;
        const double y = -(c01 * m[3] + c11 * m[6] + c12 * m[8]) * inv;
        const double z = -(c02 * m[3] + c12 * m[6] + c22 * m[8]) * inv;
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;

        out = vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
        return true;
    }
};

// 焊接顶点时的属性累加器
struct AttrAcc {
    vec3 pos{0.0f}, normal{0.0f}, tangent{0.0f}, emit{0.0f};
    vec2 uv{0.0f};
    unsigned count = 0;

    void Add(const Vertex& v) {
        pos += v.Position;
        normal += v.Normal;
        tangent += v.Tangent;
        emit += v.emitColor;
        uv += v.TexCoords;
        ++count;
    }
};

struct WorkVertex {
    Vertex attr;     // 顶点属性（Position会随折叠更新）
    Quadric q;       // 累积误差
    bool alive = true;
    int version = 0; // 版本号，用于优先队列懒删除
};

struct Tri {
    unsigned v[3];
    bool alive = true;
};

// 优先队列条目：cost小的先弹出
struct EdgeRec {
    double cost = std::numeric_limits<double>::infinity();
    unsigned u = 0, v = 0;
    int vu = 0, vv = 0;
    vec3 pos{0.0f};

    bool operator<(const EdgeRec& other) const { return cost > other.cost; }
};

using PosKey = std::tuple<int64_t, int64_t, int64_t>;

static PosKey Quantize(const vec3& p) {
    constexpr double SCALE = 100000.0; // 1e-5精度
    return PosKey(
        static_cast<int64_t>(std::llround(static_cast<double>(p.x) * SCALE)),
        static_cast<int64_t>(std::llround(static_cast<double>(p.y) * SCALE)),
        static_cast<int64_t>(std::llround(static_cast<double>(p.z) * SCALE))
    );
}

// 在若干候选点中选出误差最小的折叠目标位置
static double BestCollapseTarget(
    const Quadric& q,
    const vec3& a,
    const vec3& b,
    vec3& out
) {
    double best = std::numeric_limits<double>::infinity();
    out = (a + b) * 0.5f;

    vec3 candidate;
    if (q.Optimal(candidate)) {
        best = q.Error(candidate.x, candidate.y, candidate.z);
        out = candidate;
    }

    const vec3 mid = (a + b) * 0.5f;
    const vec3 candidates[] = {a, b, mid};
    for (const vec3& p : candidates) {
        const double e = q.Error(p.x, p.y, p.z);
        if (e < best) {
            best = e;
            out = p;
        }
    }
    return std::isfinite(best) ? best : 0.0;
}

} // namespace

/* ---------------- QEM边折叠简化 ---------------- */

void LOD_QEMSimplify(
    const VertexArray& srcVertices,
    const UnsignedArray& srcIndices,
    float ratio,
    VertexArray& outVertices,
    UnsignedArray& outIndices
) {
    outVertices.clear();
    outIndices.clear();

    if (ratio <= 0.0f || ratio >= 1.0f || srcVertices.empty() || srcIndices.size() < 6) return;

    /* 1) 按位置焊接重复顶点（处理UV/硬边造成的顶点分裂） */
    std::map<PosKey, unsigned> weldMap;
    std::vector<AttrAcc> accs;
    std::vector<unsigned> remap(srcVertices.size(), 0);

    for (size_t i = 0; i < srcVertices.size(); ++i) {
        const Vertex& v = srcVertices[i];
        const PosKey key = Quantize(v.Position);
        auto it = weldMap.find(key);
        unsigned idx;
        if (it == weldMap.end()) {
            idx = static_cast<unsigned>(accs.size());
            weldMap.emplace(key, idx);
            accs.emplace_back();
        } else {
            idx = it->second;
        }
        remap[i] = idx;
        accs[idx].Add(v);
    }

    const unsigned weldedCount = static_cast<unsigned>(accs.size());
    if (weldedCount < 4) return;

    std::vector<WorkVertex> verts(weldedCount);
    for (unsigned i = 0; i < weldedCount; ++i) {
        const AttrAcc& a = accs[i];
        const float inv = 1.0f / static_cast<float>(std::max(1u, a.count));
        Vertex v;
        v.Position = a.pos * inv;
        vec3 n = a.normal * inv;
        v.Normal = glm::length(n) > 1e-8f ? glm::normalize(n) : vec3(0.0f, 1.0f, 0.0f);
        vec3 t = a.tangent * inv;
        v.Tangent = glm::length(t) > 1e-8f ? glm::normalize(t) : vec3(0.0f);
        v.emitColor = a.emit * inv;
        v.TexCoords = a.uv * inv;
        verts[i].attr = v;
    }

    /* 2) 建立三角形列表 */
    std::vector<Tri> tris;
    tris.reserve(srcIndices.size() / 3);
    for (size_t i = 0; i + 2 < srcIndices.size(); i += 3) {
        const unsigned a = remap[srcIndices[i]];
        const unsigned b = remap[srcIndices[i + 1]];
        const unsigned c = remap[srcIndices[i + 2]];
        if (a == b || b == c || a == c) continue;
        tris.push_back(Tri{{a, b, c}, true});
    }
    if (tris.empty()) return;

    /* 3) 初始化各顶点误差矩阵：面平面 + 边界平面约束 */
    using EdgeKey = std::pair<unsigned, unsigned>;
    auto MakeEdgeKey = [](unsigned a, unsigned b) -> EdgeKey {
        return a < b ? EdgeKey(a, b) : EdgeKey(b, a);
    };
    std::map<EdgeKey, unsigned> edgeCount;
    for (const Tri& t : tris) {
        ++edgeCount[MakeEdgeKey(t.v[0], t.v[1])];
        ++edgeCount[MakeEdgeKey(t.v[1], t.v[2])];
        ++edgeCount[MakeEdgeKey(t.v[2], t.v[0])];
    }

    constexpr double BOUNDARY_WEIGHT = 1.0;
    for (const Tri& t : tris) {
        const vec3& p0 = verts[t.v[0]].attr.Position;
        const vec3& p1 = verts[t.v[1]].attr.Position;
        const vec3& p2 = verts[t.v[2]].attr.Position;

        vec3 faceN = glm::cross(p1 - p0, p2 - p0);
        const float len = glm::length(faceN);
        if (len < 1e-12f) continue;
        faceN /= len;

        const double d = -glm::dot(faceN, p0);
        Quadric faceQ;
        faceQ.AddPlane(faceN.x, faceN.y, faceN.z, d);
        for (unsigned k = 0; k < 3; ++k) verts[t.v[k]].q.Add(faceQ);

        // 边界边：加一个包含该边且与面垂直的平面，防止轮廓收缩
        for (unsigned k = 0; k < 3; ++k) {
            const unsigned a = t.v[k];
            const unsigned b = t.v[(k + 1) % 3];
            auto it = edgeCount.find(MakeEdgeKey(a, b));
            if (it == edgeCount.end() || it->second != 1) continue;

            const vec3 dir = verts[b].attr.Position - verts[a].attr.Position;
            const float dl = glm::length(dir);
            if (dl < 1e-12f) continue;
            vec3 sideN = glm::cross(dir / dl, faceN);
            const float sn = glm::length(sideN);
            if (sn < 1e-12f) continue;
            sideN /= sn;

            const double sd = -glm::dot(sideN, verts[a].attr.Position);
            Quadric boundaryQ;
            boundaryQ.AddPlane(sideN.x, sideN.y, sideN.z, sd, BOUNDARY_WEIGHT);
            verts[a].q.Add(boundaryQ);
            verts[b].q.Add(boundaryQ);
        }
    }

    /* 4) 邻接表 */
    std::vector<std::unordered_set<unsigned>> adj(weldedCount);
    for (const Tri& t : tris) {
        adj[t.v[0]].insert(t.v[1]);
        adj[t.v[0]].insert(t.v[2]);
        adj[t.v[1]].insert(t.v[0]);
        adj[t.v[1]].insert(t.v[2]);
        adj[t.v[2]].insert(t.v[0]);
        adj[t.v[2]].insert(t.v[1]);
    }

    const size_t target = std::min(
        std::max<size_t>(
            4, static_cast<size_t>(std::floor(static_cast<double>(srcVertices.size()) * ratio))
        ),
        static_cast<size_t>(weldedCount)
    );

    std::priority_queue<EdgeRec> heap;
    auto PushEdge = [&](unsigned u, unsigned v) {
        if (u == v || !verts[u].alive || !verts[v].alive) return;
        Quadric q = verts[u].q;
        q.Add(verts[v].q);
        vec3 pos;
        const double cost = BestCollapseTarget(q, verts[u].attr.Position, verts[v].attr.Position, pos);
        heap.push(EdgeRec{cost, u, v, verts[u].version, verts[v].version, pos});
    };

    for (unsigned u = 0; u < weldedCount; ++u)
        for (unsigned v : adj[u])
            if (u < v) PushEdge(u, v);

    // 折叠映射：foldTo[v] 表示v被折叠到了哪个顶点（用于重建索引时解析）
    std::vector<unsigned> foldTo(weldedCount);
    for (unsigned i = 0; i < weldedCount; ++i) foldTo[i] = i;

    /* 5) 迭代折叠代价最低的边 */
    unsigned current = weldedCount;
    while (current > target && !heap.empty()) {
        const EdgeRec e = heap.top();
        heap.pop();
        unsigned u = e.u, v = e.v;

        if (!verts[u].alive || !verts[v].alive) continue;
        if (verts[u].version != e.vu || verts[v].version != e.vv) continue;
        if (adj[u].find(v) == adj[u].end()) continue;

        // 保留邻居更多的顶点作为折叠目标，减少邻接表维护开销
        if (adj[v].size() > adj[u].size()) std::swap(u, v);

        verts[u].q.Add(verts[v].q);
        verts[u].attr.Position = e.pos;
        verts[v].alive = false;
        foldTo[v] = u;
        --current;
        ++verts[u].version; // 使所有与u相关的旧边记录失效

        // 迁移v的邻接关系到u
        for (unsigned k : adj[v]) {
            if (!verts[k].alive || k == u) continue;
            adj[k].erase(v);
            adj[k].insert(u);
            adj[u].insert(k);
        }
        adj[v].clear();
        adj[u].erase(v);

        // u的误差与位置已改变，重新计算它与所有邻居的折叠代价
        for (unsigned k : adj[u])
            PushEdge(u, k);
    }

    /* 6) 重建输出网格 */
    // 将任意顶点解析到它最终所属的根（路径压缩）
    auto Resolve = [&](unsigned i) {
        unsigned root = i;
        while (foldTo[root] != root) root = foldTo[root];
        while (foldTo[i] != i) {
            const unsigned next = foldTo[i];
            foldTo[i] = root;
            i = next;
        }
        return root;
    };

    // 先解析所有仍存活的三角形，收集真正被引用的顶点
    std::vector<unsigned> remapOut(weldedCount, 0);
    struct OutTri { unsigned a, b, c; };
    std::vector<OutTri> outTris;
    outTris.reserve(tris.size());

    for (const Tri& t : tris) {
        if (!t.alive) continue;
        const unsigned a = Resolve(t.v[0]);
        const unsigned b = Resolve(t.v[1]);
        const unsigned c = Resolve(t.v[2]);
        if (a == b || b == c || a == c) continue; // 折叠后退化面
        outTris.push_back(OutTri{a, b, c});
    }

    if (outTris.empty()) return;

    // 只输出被三角形引用的顶点，剔除孤立点，并紧凑重编号
    for (const OutTri& t : outTris) {
        for (unsigned root : {t.a, t.b, t.c}) {
            if (remapOut[root] != 0) continue;
            remapOut[root] = static_cast<unsigned>(outVertices.size()) + 1; // +1区分未访问
            outVertices.push_back(verts[root].attr);
        }
    }

    outIndices.reserve(outTris.size() * 3);
    for (const OutTri& t : outTris) {
        outIndices.push_back(remapOut[t.a] - 1);
        outIndices.push_back(remapOut[t.b] - 1);
        outIndices.push_back(remapOut[t.c] - 1);
    }
}

// 兼容旧接口：顶点聚类已被QEM边折叠取代
void LOD_ClusterSimplify(
    const VertexArray& srcVertices,
    const UnsignedArray& srcIndices,
    float ratio,
    VertexArray& outVertices,
    UnsignedArray& outIndices
) {
    LOD_QEMSimplify(srcVertices, srcIndices, ratio, outVertices, outIndices);
}

/* ---------------- 调试统计 ---------------- */
namespace {
    unsigned long long s_LodTris[3] = {0, 0, 0};
}

void LODStats::Reset() {
    s_LodTris[0] = s_LodTris[1] = s_LodTris[2] = 0;
}

void LODStats::Record(int level, size_t triangles) {
    const int l = std::clamp(level, 0, 2);
    s_LodTris[l] += triangles;
}

void LODStats::Report(unsigned int infoLevel) {
    if (infoLevel < 2) return;
    const unsigned long long total = s_LodTris[0] + s_LodTris[1] + s_LodTris[2];
    if (total == 0) return;
    std::cout << "[LOD] 三角形=" << total
              << " L0=" << s_LodTris[0]
              << " L1=" << s_LodTris[1]
              << " L2=" << s_LodTris[2]
              << " 精简率=" << std::fixed << std::setprecision(1)
              << (100.0f * static_cast<float>(total - s_LodTris[0]) / static_cast<float>(total))
              << "%" << std::dec << std::endl;
}

} // namespace CubeDemo
