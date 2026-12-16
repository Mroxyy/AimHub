#include "Player.h"

#include <algorithm>
#include <cmath>

namespace {

bool overlaps(float x, float z, const Crate& c) {
    return std::fabs(x - c.x) < c.half + kBodyRadius &&
           std::fabs(z - c.z) < c.half + kBodyRadius;
}

// Ayak seviyesi kasanin ustunden asagidaysa o konum kapalidir.
bool blocked(const std::vector<Crate>& crates, float x, float z, float feet) {
    for (const Crate& c : crates) {
        if (overlaps(x, z, c) && feet < kFloorY + c.height - 0.05f) {
            return true;
        }
    }
    return false;
}

}  // namespace

const std::vector<Crate>& levelCrates(ModeID mode) {
    static const std::vector<Crate> boxes{
        {-4.5f, 4.f, 0.8f, 1.0f}, {5.f, -3.f, 0.8f, 1.0f},
        {7.f, 11.f, 1.1f, 1.0f},  {-8.f, 14.f, 1.1f, 1.0f}};
    static const std::vector<Crate> pillars{
        {-4.f, 7.f, 1.2f, 4.6f},  {4.f, 7.f, 1.2f, 4.6f},
        {0.f, 14.f, 1.4f, 4.6f},  {-8.f, 1.f, 1.2f, 4.6f},
        {8.f, 1.f, 1.2f, 4.6f},   {0.f, -7.f, 1.2f, 4.6f}};
    return mode == ModeID::Cover ? pillars : boxes;
}

void stepPlayer(Player& p, const MoveInput& in, float yaw, float dt,
                const std::vector<Crate>& crates) {
    float mx = std::sin(yaw) * in.forward + std::cos(yaw) * in.strafe;
    float mz = std::cos(yaw) * in.forward - std::sin(yaw) * in.strafe;
    const float len = std::sqrt(mx * mx + mz * mz);
    const bool moving = len > 0.001f;
    const float speed = in.sprint ? 8.5f : 5.f;
    const float feet = p.eye.y + kFloorY;

    if (moving) {
        mx *= speed * dt / len;
        mz *= speed * dt / len;
        // Eksenler ayri denenir; duvara carpinca kayarak devam edilir.
        const float nx = std::clamp(p.eye.x + mx, -kWalkX, kWalkX);
        if (!blocked(crates, nx, p.eye.z, feet)) {
            p.eye.x = nx;
        }
        const float nz = std::clamp(p.eye.z + mz, kWalkMinZ, kWalkMaxZ);
        if (!blocked(crates, p.eye.x, nz, feet)) {
            p.eye.z = nz;
        }
    }

    if (in.jump && p.grounded) {
        p.vy = 7.f;
        p.grounded = false;
    }
    p.vy -= 20.f * dt;
    p.eye.y += p.vy * dt;

    float ground = 0.f;
    for (const Crate& c : crates) {
        if (overlaps(p.eye.x, p.eye.z, c) && feet >= kFloorY + c.height - 0.05f) {
            ground = std::max(ground, c.height);
        }
    }
    p.grounded = p.eye.y <= ground;
    if (p.grounded) {
        p.eye.y = ground;
        p.vy = 0.f;
    }

    const float target = moving && p.grounded ? 1.f : 0.f;
    p.stride += (target - p.stride) * std::clamp(dt * 10.f, 0.f, 1.f);
    if (moving) {
        p.phase = std::fmod(p.phase + dt * speed * 1.7f, 6.2831853f);
    }
}

Vec3 viewPosition(const Player& player, const Camera& camera, bool thirdPerson) {
    if (!thirdPerson) {
        Vec3 eye = player.eye;
        eye.y += std::sin(player.phase * 2.f) * 0.07f * player.stride;
        return eye;
    }
    Camera at = camera;
    at.position = player.eye;
    Vec3 back = cameraOffsetToWorld(at, 1.5f, 0.9f, -5.5f);
    back.y = std::max(back.y, kFloorY + 0.4f);
    return back;
}
