#pragma once
#include <vector>
#include "Math.h"

struct AABB {
    Vec3 mn, mx;   // minimum aur maximum corner
};

// Simple deewar-wali collision: buildings/boxes ko seedhe dabbe maan kar.
// Andar se ek grid (jaali) banti hai, taaki har check poori list par na chale.
class Collision {
public:
    void clear() { boxes_.clear(); gridOk_ = false; }

    // baseCenter = box ke neeche ka beech (zameen par), w/d = chaudai, h = unchai
    void addBox(Vec3 baseCenter, float w, float h, float d);

    // Circle (player) ko boxes se bahar dhakelta hai, sirf X/Z me. True aaye to kisi se takraya.
    bool resolveCircle(Vec3& p, float radius, float height) const;

    // Camera ke liye: from (player ka sir) se to (camera) tak jao, aur pehli deewar par ruk jao.
    // Chhoti cheezein (khambe, ped, kursi) ignore.
    Vec3 clipSegment(Vec3 from, Vec3 to, float margin) const;

    // Koi box (x, z) ko dhakta hai? (margin ke saath)
    bool pointInside(float x, float z, float margin) const;

    const std::vector<AABB>& boxes() const { return boxes_; }

private:
    void buildGrid() const;
    template <class F>
    void query(float x0, float z0, float x1, float z1, F fn) const;

    std::vector<AABB> boxes_;

    static constexpr int kGW = 48;               // 48 x 48 khane
    static constexpr float kCell = 14.0f;        // har khana 14 m
    static constexpr float kOrg = -336.0f;       // jaali -336 se +336 tak
    mutable bool gridOk_ = false;
    mutable std::vector<std::vector<int>> cells_;
    mutable std::vector<unsigned> stamp_;
    mutable unsigned stampNow_ = 0;
};