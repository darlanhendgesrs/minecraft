#pragma once

#include <algorithm>

namespace estratos {

struct SurvivalVitals {
    static constexpr double MaxHealth = 100.0;
    static constexpr double MaxAir = 12.0;
    double health = MaxHealth;
    double air = MaxAir;

    void TickBreathing(bool submerged, double seconds) {
        if (seconds <= 0.0) { return; }
        if (!submerged) {
            air = std::min(MaxAir, air + seconds * 4.0);
            return;
        }
        const double timeWithoutAir = std::max(0.0, seconds - air);
        air = std::max(0.0, air - seconds);
        Damage(timeWithoutAir * 20.0);
    }

    void TickCold(bool exposed, double seconds) {
        if (seconds <= 0.0) { return; }
        if (!exposed) {
            coldSeconds = std::max(0.0, coldSeconds - seconds * 2.0);
            return;
        }
        constexpr double Grace = 15.0;
        const double timeUntilDamage = std::max(0.0, Grace - coldSeconds);
        coldSeconds = std::min(Grace, coldSeconds + seconds);
        Damage(std::max(0.0, seconds - timeUntilDamage) * 4.0);
    }

    bool IsChilled() const { return coldSeconds > 0.0; }

    void Land(double fallDistanceCm) {
        Damage(std::max(0.0, fallDistanceCm - 400.0) * .10);
    }

    bool IsDead() const { return health <= 0.0; }

private:
    double coldSeconds = 0.0;
    void Damage(double amount) { health = std::max(0.0, health - amount); }
};

}
