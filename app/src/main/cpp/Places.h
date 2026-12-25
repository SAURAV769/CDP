#pragma once
#include <vector>
#include "Math.h"
#include "Mesh.h"
#include "Collision.h"

// Ek jagah (dukaan/imaarat): naam, darwaze ke paas ki jagah, aur andar jaane ka gola (step 4 me kaam aayega)
struct Place {
    const char* name;
    Vec3 pos;
    float radius;
};

// 3D board: text ko imaarat ki deewar par lagata hai.
// facing = deewar kis taraf dekh rahi hai: 0 = +Z, 1 = +X, 2 = -Z, 3 = -X.
// center = text ka beech, px = ek font-pixel ka size (meter).
void addSignText(MeshBuilder& b, const char* text, Vec3 center, float px, int facing,
                 Vec3 color, float depth = 0.12f);

// Police Station: block (cx, cz) ke beech. Darwaza +Z ki taraf.
void buildPoliceStation(MeshBuilder& b, Collision& col, float cx, float cz,
                        std::vector<Place>& places);
                        
                        
                        
// Hospital: block (cx, cz) ke beech. Darwaza -Z (uttar) ki taraf.
void buildHospital(MeshBuilder& b, Collision& col, float cx, float cz,
                   std::vector<Place>& places);
                   
// Dukaan ka karmchari (store malik, helper, customer, salesman)
struct StaffSpec {
    Vec3 pos;
    float yaw = 0.0f;
    int variant = 0;               // kapde/rang (0 se 5)
    bool indoor = false;           // andar ki roshni me draw ho
    bool lookAtPlayer = false;     // paas aane par player ki taraf dekhe
    bool patrol = false;           // pos se patrolTo tak tahalta hai
    Vec3 patrolTo;
};

// Car Store: block (cx, cz) ke beech. Shoroom +Z (dakshin) ki taraf khula hai.
void buildCarStore(MeshBuilder& b, Collision& col, float cx, float cz,
                   std::vector<Place>& places, std::vector<StaffSpec>& staff);

// Health & Supply Store: andar se khokhli, saamne darwaza. ind = andar ki cheezein (andar ki roshni me).
void buildHealthSupply(MeshBuilder& b, MeshBuilder& ind, Collision& col, float cx, float cz,
                       std::vector<Place>& places, std::vector<StaffSpec>& staff);
                       
// Gun Store 1: block (cx, cz) ke beech. Muh -Z (uttar). Andar se khokhla, saath me range wala hissa.
void buildGunStore1(MeshBuilder& b, MeshBuilder& ind, Collision& col, float cx, float cz,
                    std::vector<Place>& places, std::vector<StaffSpec>& staff);

// Gun Store 2: city ke bahar, samtal pad par. (px, pz) = pad ka beech, gy = zameen ki unchai. Muh +X (purab).
void buildGunStore2(MeshBuilder& b, MeshBuilder& ind, Collision& col, float px, float pz, float gy,
                    std::vector<Place>& places, std::vector<StaffSpec>& staff);
                    
// Player ka ghar: city ke bahar, samtal pad par. (px, pz) = pad ka beech, gy = wahan ki unchai.
// Ghar ka muh -X (paschim) ki taraf. b = bahar ka dhancha, ind = andar ki cheezein (andar ki roshni me draw hoti hain).
void buildPlayerHome(MeshBuilder& b, MeshBuilder& ind, Collision& col, float px, float pz, float gy,
                     std::vector<Place>& places);
                     
// Har jagah ka akshar aur rang (minimap aur 3D marker ke liye)
void placeStyle(const char* name, char& icon, Vec3& color);

// Jagah ka menu: panel me kya likha aaye, aur JUMP (A) / RUN (B) button par kya vikalp ho
struct PlaceMenu {
    const char* descr;
    const char* labelA;
    const char* descA;
    const char* labelB;
    const char* descB;
};
PlaceMenu placeMenu(const char* name);


                                         
                    
                                                               