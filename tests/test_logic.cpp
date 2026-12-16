#include "Config.h"
#include "CrosshairCode.h"
#include "Modes.h"
#include "Player.h"
#include "Stats.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>

namespace {

float dist3(const Vec3& a, const Vec3& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace

int main() {
    const char* path = "aimhub_test.ini";

    {
        Config config;
        config.setInt("number", 42);
        config.setFloat("ratio", 1.5f);
        config.setBool("flag", true);
        config.setString("word", "hello");
        assert(config.save(path));

        Config loaded;
        assert(loaded.load(path));
        assert(loaded.getInt("number", 0) == 42);
        assert(std::fabs(loaded.getFloat("ratio", 0.f) - 1.5f) < 0.001f);
        assert(loaded.getBool("flag", false));
        assert(loaded.getString("word", "") == "hello");
        assert(loaded.getInt("missing", 7) == 7);
    }

    {
        Config config;
        config.setInt("crosshair_gap", 9);
        config.setInt("crosshair_len", 14);
        config.setInt("crosshair_thickness", 3);
        config.setString("crosshair_color", "79,227,193");
        config.setBool("crosshair_dot", true);
        config.setBool("crosshair_ring", false);
        config.setBool("crosshair_outline", true);

        const std::string code = encodeCrosshair(config);
        assert(code.compare(0, 4, "AH1-") == 0);

        Config loaded;
        assert(decodeCrosshair(loaded, code));
        assert(loaded.getInt("crosshair_gap", 0) == 9);
        assert(loaded.getInt("crosshair_len", 0) == 14);
        assert(loaded.getInt("crosshair_thickness", 0) == 3);
        assert(loaded.getString("crosshair_color", "") == "79,227,193");
        assert(loaded.getBool("crosshair_dot", false));
        assert(!loaded.getBool("crosshair_ring", true));
        assert(loaded.getBool("crosshair_outline", false));

        assert(!decodeCrosshair(loaded, "not-a-code"));
        assert(!decodeCrosshair(loaded, "AH1-broken"));
    }

    {
        Stats stats;
        stats.registerHit(0.2f, 100);
        stats.registerHit(0.4f, 100);
        stats.registerMiss();
        assert(stats.shots == 3);
        assert(stats.hits == 2);
        assert(stats.misses == 1);
        assert(stats.score == 215);
        assert(stats.bestCombo == 2);
        assert(std::fabs(stats.accuracy() - 66.6667f) < 0.01f);
        assert(std::fabs(stats.avgReaction() - 0.3f) < 0.001f);
    }

    {
        Camera camera;
        TargetSet3D targets;
        const int id = targets.spawn(Vec3{0.f, 0.f, 10.f}, 1.f, 0.f);
        (void)id;
        assert(targets.activeCount() == 1);
        assert(targets.hitTest(camera, 1280, 720) == 0);

        // Kamera saga donunce hedef ekranda sola kayar, merkez isabeti kaybolur.
        camera.yaw = 0.2f;
        const Projected shifted = projectSphere(Vec3{0.f, 0.f, 10.f}, 1.f,
                                                camera, 1280, 720);
        assert(shifted.visible);
        assert(shifted.x < 640.f);
        assert(targets.hitTest(camera, 1280, 720) == -1);

        // Kamera asagi bakinca hedef yukari kayar.
        camera.yaw = 0.f;
        camera.pitch = 0.2f;
        const Projected pitched = projectSphere(Vec3{0.f, 0.f, 10.f}, 1.f,
                                                camera, 1280, 720);
        assert(pitched.y < 360.f);

        targets.clear();
        const int moving = targets.spawn(Vec3{-5.9f, 0.f, 10.f}, 0.3f, 0.f,
                                         Vec3{-2.f, 0.f, 0.f});
        (void)moving;
        targets.update(1.f, WorldBounds{});
        assert(targets.at(0).pos.x >= -6.f - 0.001f);
        assert(targets.at(0).vel.x > 0.f);

        targets.clear();
        targets.spawn(Vec3{1.f, 1.f, 10.f}, 0.5f, 0.f, Vec3{}, 0.5f);
        targets.update(0.6f, WorldBounds{});
        assert(targets.activeCount() == 0);

        // Kamera <-> dunya donusumleri birbirinin tersi olmali.
        Camera tilted{0.4f, -0.25f, 90.f};
        const Vec3 world{2.f, 1.f, 12.f};
        const float cy = std::cos(tilted.yaw);
        const float sy = std::sin(tilted.yaw);
        const float cp = std::cos(tilted.pitch);
        const float sp = std::sin(tilted.pitch);
        const float x1 = world.x * cy - world.z * sy;
        const float z1 = world.x * sy + world.z * cy;
        const float y2 = world.y * cp + z1 * sp;
        const float z2 = -world.y * sp + z1 * cp;
        const Vec3 back = cameraOffsetToWorld(tilted, x1, y2, z2);
        assert(dist3(world, back) < 0.0001f);

        // Kamera dunyada hareket edince hedefler ters yonde kayar.
        Camera walked;
        walked.position = Vec3{2.f, 0.f, 0.f};
        const Projected shiftedByWalk = projectSphere(
            Vec3{0.f, 0.f, 10.f}, 1.f, walked, 1280, 720);
        assert(shiftedByWalk.visible);
        assert(shiftedByWalk.x < 640.f);
        const Vec3 walkedBack = cameraOffsetToWorld(walked, 0.f, 0.f, 10.f);
        assert(dist3(walkedBack, Vec3{2.f, 0.f, 10.f}) < 0.0001f);

        // Yon vektorleri kamera yaw'ina gore doner.
        const Camera turned{static_cast<float>(3.14159265358979323846 / 2.0),
                            0.f, 90.f};
        const Vec3 forward = cameraForward(turned);
        const Vec3 right = cameraRight(turned);
        assert(std::fabs(forward.x - 1.f) < 0.0001f);
        assert(std::fabs(forward.z) < 0.0001f);
        assert(std::fabs(right.x) < 0.0001f);
        assert(std::fabs(right.z + 1.f) < 0.0001f);
    }

    {
        Config config;
        Stats stats;
        std::mt19937 rng(12345);
        Camera camera;
        const int modeCount = static_cast<int>(ModeID::Count);
        assert(modeCount == 15);
        for (int i = 0; i < modeCount; ++i) {
            const ModeID id = static_cast<ModeID>(i);
            auto mode = createMode(id);
            assert(mode != nullptr);
            assert(mode->id() == id);
            assert(std::string(mode->name()) == modeName(id));
            assert(mode->description() != nullptr);
            assert(modeBestKey(id) != nullptr);

            ModeContext ctx{1280, 720, 0.016f, 0.f, false, false,
                            camera, config, stats, rng};
            mode->reset(ctx);
            for (int frame = 0; frame < 120; ++frame) {
                ctx.dt = 0.016f;
                ctx.elapsed += ctx.dt;
                ctx.fire = (frame % 30 == 0);
                ctx.fireHeld = (i == static_cast<int>(ModeID::Tracking));
                if (i == static_cast<int>(ModeID::Flick)) {
                    camera.yaw += 0.01f;
                }
                mode->update(ctx);
            }
            assert(stats.shots >= 0);
            assert(stats.score >= 0);
            if (i == static_cast<int>(ModeID::Tracking)) {
                assert(stats.totalActiveTime > 0.f);
            }
        }
    }

    {
        Player player;
        MoveInput forward;
        forward.forward = 1.f;
        stepPlayer(player, forward, 0.f, 0.1f, levelCrates(ModeID::Hunter));
        assert(player.eye.z > 0.4f && player.grounded);
        for (int i = 0; i < 100; ++i) stepPlayer(player, forward, 0.f, 0.05f, levelCrates(ModeID::Hunter));
        assert(player.eye.z <= kWalkMaxZ + 0.001f);

        MoveInput jump;
        jump.jump = true;
        stepPlayer(player, jump, 0.f, 0.05f, levelCrates(ModeID::Hunter));
        assert(player.eye.y > 0.f && !player.grounded);
        for (int i = 0; i < 40; ++i) stepPlayer(player, MoveInput{}, 0.f, 0.05f, levelCrates(ModeID::Hunter));
        assert(player.eye.y == 0.f && player.grounded);

        // Kasanin icinden yuruyerek gecilemez.
        Player walker;
        walker.eye = Vec3{levelCrates(ModeID::Hunter)[0].x, 0.f, 0.f};
        for (int i = 0; i < 40; ++i) stepPlayer(walker, forward, 0.f, 0.05f, levelCrates(ModeID::Hunter));
        assert(walker.eye.z < levelCrates(ModeID::Hunter)[0].z - levelCrates(ModeID::Hunter)[0].half);
    }

    std::remove(path);
    std::printf("aimhub logic tests: OK\n");
    return 0;
}
