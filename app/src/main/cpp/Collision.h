#pragma once
#include <vector>
#include "Math.h"

struct AABB {
    Vec3 mn, mx;   // minimum aur maximum corner
};

// Simple deewar-wali collision: buildings/boxes ko seedhe dabbe maan kar.
class Collision {
public:
    void clear() { boxes_.clear(); }

    // baseCenter = box ke neeche ka beech (zameen par), w/d = chaudai, h = unchai
    void addBox(Vec3 baseCenter, float w, float h, float d);

    // Circle (player) ko boxes se bahar dhakelta hai, sirf X/Z me.
    // p = player ke paon ki position. True aaye to kisi se takraya.
    bool resolveCircle(Vec3& p, float radius, float height) const;

    const std::vector<AABB>& boxes() const { return boxes_; }

private:
    std::vector<AABB> boxes_;
};