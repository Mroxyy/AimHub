#pragma once

#include "Modes.h"

#include <vector>

// Yurunebilir karakter. eye: goz noktasi (yerde dururken y = 0).
struct Player {
    Vec3 eye{0.f, 0.f, 0.f};
    float vy = 0.f;
    float phase = 0.f;   // adim animasyonu
    float stride = 0.f;  // 0 duruyor .. 1 yuruyor
    bool grounded = true;
};

struct MoveInput {
    float forward = 0.f;  // -1..1
    float strafe = 0.f;   // -1..1
    bool jump = false;
    bool sprint = false;
};

struct Crate {
    float x, z, half, height;
};

constexpr float kFloorY = -3.6f;
constexpr float kWalkX = 12.f;
constexpr float kWalkMinZ = -12.f;
constexpr float kWalkMaxZ = 22.f;
constexpr float kBodyRadius = 0.45f;
// Yurume modunun engelleri (SIPER modunda yuksek sutunlar).
const std::vector<Crate>& levelCrates(ModeID mode);
void stepPlayer(Player& player, const MoveInput& input, float yaw, float dt,
                const std::vector<Crate>& crates);
// Goz (1. sahis) veya omuz arkasi (3. sahis) kamera konumu.
Vec3 viewPosition(const Player& player, const Camera& camera, bool thirdPerson);
