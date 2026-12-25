#pragma once
#include "Math.h"

// Sir ke upar dikhne wala HP bar (duniya me jagah, bhara hua hissa 0 se 1, dhundhla pan, chaudai meter me)
struct HpBar {
    Vec3 pos;
    float frac;
    float alpha;
    float widthM;
};
