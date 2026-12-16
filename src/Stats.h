#pragma once

#include <vector>

// Bir tur boyunca tutulan tum metrikler.
struct Stats {
    int shots = 0;
    int hits = 0;
    int misses = 0;
    int score = 0;
    int combo = 0;
    int bestCombo = 0;

    std::vector<float> reactions;  // saniye
    float onTargetTime = 0.f;      // tracking modu: hedef uzerinde kalinan sure
    float totalActiveTime = 0.f;   // tracking modu: toplam aktif sure

    void reset();
    void registerHit(float reactionSeconds, int points);
    void registerMiss();
    void addTrackingTime(float onTarget, float total);

    float accuracy() const;        // 0..100
    float avgReaction() const;     // saniye, 0 ise veri yok
};
