#include "Stats.h"

#include <algorithm>
#include <numeric>

void Stats::reset() {
    shots = 0;
    hits = 0;
    misses = 0;
    score = 0;
    combo = 0;
    bestCombo = 0;
    reactions.clear();
    onTargetTime = 0.f;
    totalActiveTime = 0.f;
}

void Stats::registerHit(float reactionSeconds, int points) {
    ++shots;
    ++hits;
    ++combo;
    bestCombo = std::max(bestCombo, combo);
    score += points + std::min(combo, 20) * 5;
    if (reactionSeconds > 0.f) {
        reactions.push_back(reactionSeconds);
    }
}

void Stats::registerMiss() {
    ++shots;
    ++misses;
    combo = 0;
}

void Stats::addTrackingTime(float onTarget, float total) {
    onTargetTime += onTarget;
    totalActiveTime += total;
}

float Stats::accuracy() const {
    if (shots == 0) {
        return totalActiveTime > 0.f
                   ? std::min(100.f, onTargetTime / totalActiveTime * 100.f)
                   : 0.f;
    }
    return static_cast<float>(hits) / static_cast<float>(shots) * 100.f;
}

float Stats::avgReaction() const {
    if (reactions.empty()) {
        return 0.f;
    }
    const float sum = std::accumulate(reactions.begin(), reactions.end(), 0.f);
    return sum / static_cast<float>(reactions.size());
}
