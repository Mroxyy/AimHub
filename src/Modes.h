#pragma once

#include "Config.h"
#include "Props.h"
#include "Renderer.h"
#include "Stats.h"

#include <memory>
#include <random>
#include <string>
#include <vector>

struct Vec3 {
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
};

// Birinci şahıs kamerası: yaw/pitch radyan, fov derece, position dünya uzayı.
struct Camera {
    float yaw = 0.f;
    float pitch = 0.f;
    float fov = 90.f;
    Vec3 position{0.f, 0.f, 0.f};
};

struct Projected {
    bool visible = false;
    float x = 0.f;
    float y = 0.f;
    float r = 0.f;
    float depth = 0.f;
};

Projected projectSphere(const Vec3& pos, float radius, const Camera& camera,
                        int width, int height);
Vec3 cameraOffsetToWorld(const Camera& camera, float x, float y, float z);
Vec3 cameraForward(const Camera& camera);
Vec3 cameraRight(const Camera& camera);

void drawProp(Renderer& renderer, const PropModel& model, Vec3 position,
              Vec3 scale, float yaw, const Camera& camera, Color color,
              int width, int height);
void drawEnvironmentProps(Renderer& renderer, const Camera& camera,
                          const Config& config, int width, int height);

enum class ModeID {
    Gridshot = 0,
    Spotshot,
    Tracking,
    Strafing,
    Precision,
    Switch,
    Flick,
    Reflex,
    Evolve,
    Orbit,
    // 2. sayfa: yurunebilir modlar.
    Hunter,
    Approach,
    Chase,
    Cover,
    Zone,
    Count
};

inline const Color kColorRed{248, 105, 105};
inline const Color kColorCyan{79, 227, 193};
inline const Color kColorOrange{255, 183, 77};
inline const Color kColorViolet{167, 139, 250};

struct WorldBounds {
    float halfX = 6.f;
    float halfY = 4.f;
    float minZ = 5.f;
    float maxZ = 28.f;
};

struct Target3D {
    Vec3 pos;
    Vec3 vel;
    float radius = 0.5f;
    float life = 0.f;   // > 0 ise ömür sonunda kaybolur
    float age = 0.f;
    float bornAt = 0.f; // tur başlangıcından itibaren saniye
    bool active = false;
    int id = 0;
    Color color = kColorRed;
};

class TargetSet3D {
public:
    void clear();
    int spawn(Vec3 pos, float radius, float bornAt, Vec3 vel = Vec3{},
              float life = 0.f, Color color = kColorRed);
    void update(float dt, const WorldBounds& bounds);
    int hitTest(const Camera& camera, int width, int height) const;
    void removeAt(int index);
    int activeCount() const;
    const std::vector<Target3D>& targets() const { return items_; }
    std::vector<Target3D>& targets() { return items_; }
    Target3D& at(int index) { return items_[static_cast<size_t>(index)]; }
    const Target3D& at(int index) const { return items_[static_cast<size_t>(index)]; }

private:
    std::vector<Target3D> items_;
    int nextId_ = 1;
};

struct ModeContext {
    int w = 0;
    int h = 0;
    float dt = 0.f;
    float elapsed = 0.f;
    bool fire = false;      // bu karede sol tıklama
    bool fireHeld = false;  // sol tuş basılı
    Camera& camera;         // kamera / projeksiyon
    Config& cfg;
    Stats& stats;
    std::mt19937& rng;
    Vec3 body{};            // yuruyen karakterin goz konumu
};

class Mode {
public:
    virtual ~Mode() = default;
    virtual ModeID id() const = 0;
    virtual const char* name() const = 0;
    virtual const char* description() const = 0;
    virtual void reset(const ModeContext& ctx) = 0;
    virtual void update(ModeContext& ctx) = 0;
    virtual void draw(Renderer& renderer, const ModeContext& ctx) const = 0;
};

inline bool isWalkMode(ModeID id) { return id >= ModeID::Hunter; }
std::unique_ptr<Mode> createMode(ModeID id);
const char* modeName(ModeID id);
const char* modeName(ModeID id, const Config& config);
const char* modeDescription(ModeID id);
const char* modeDescription(ModeID id, const Config& config);
const char* modeBestKey(ModeID id);
float randomFloat(std::mt19937& rng, float low, float high);
int randomInt(std::mt19937& rng, int low, int high);
Color configColor(const Config& config, const char* key, Color fallback);
