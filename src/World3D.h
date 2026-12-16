#pragma once

#include "Player.h"

// Dolu yuzeyli 3D arena (zemin, duvarlar).
void drawArena(Renderer& renderer, const Camera& camera, bool grid,
               float brightness, int width, int height);
// Kasalar ve hedefler derinlik sirasiyla birlikte cizilir; sutun arkasindaki
// hedef gorunmez.
void drawScene(Renderer& renderer, const Camera& camera,
               const std::vector<Crate>& crates,
               const std::vector<Target3D>& targets, int width, int height);
void drawFloorRing(Renderer& renderer, const Camera& camera, float x, float z,
                   float radius, Color color, int width, int height);
void drawAvatar(Renderer& renderer, const Camera& camera, const Player& player,
                float yaw, int width, int height);
// 1. sahista ekranin sag altindaki el ve silah.
void drawViewModel(Renderer& renderer, const Camera& camera,
                   const Player& player, float kick, int width, int height);
