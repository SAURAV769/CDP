#pragma once
#include "Math.h"

// Software occlusion culling: bade dabbon (imaarat) ko chhote depth buffer me "parda" bana kar
// dekhta hai ki koi dabba poori tarah unke peeche chhupa hai ya nahi.
class OcclusionCuller {
public:
    static constexpr int kW = 160;
    static constexpr int kH = 90;

    void begin(const Mat4& viewProj, float nearZ);        // naye frame ki shuruaat
    void addOccluder(Vec3 mn, Vec3 mx);                   // thos dabba (imaarat) ko parda banao
    bool isOccluded(Vec3 mn, Vec3 mx) const;              // true = poora chhupa hua, draw mat karo

private:
    bool project(Vec3 p, float& sx, float& sy, float& invW) const;
    void rasterTri(float x0, float y0, float i0, float x1, float y1, float i1,
                   float x2, float y2, float i2);

    Mat4 vp_;
    float near_ = 0.3f;
    float depth_[kW * kH];       // har pixel ka sabse paas wala parda (1/w). 0 = koi parda nahi
};
