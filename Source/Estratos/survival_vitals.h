#pragma once

#include <algorithm>

namespace estratos {

struct SurvivalVitals {
    static constexpr double MaxHealth = 100.0;
    static constexpr double MaxAir = 12.0;
    double health = MaxHealth;
    double air = MaxAir;
    double food = 100.0;
    double saturation = 20.0;
    double energy = 100.0;

    bool CanSprint(bool alreadySprinting) const {
        return food > 5.0 && energy > (alreadySprinting ? 0.0 : 15.0);
    }

    bool EatBerry() { return Eat(12.0, 6.0); }
    bool EatGrain() { return Eat(8.0, 9.0); }

    bool Eat(double nutrition, double reserve) {
        if (IsDead() || (food >= 100.0 && saturation >= 30.0)) { return false; }
        food = std::min(100.0, food + nutrition);
        saturation = std::min(30.0, saturation + reserve);
        return true;
    }

    void TickActivity(bool moving, bool strenuous, bool resting, double seconds) {
        if (seconds <= 0.0 || IsDead()) { return; }
        const double rate = strenuous ? .50 : moving ? .17 : .075;
        const double cost = rate * seconds;
        const double effectiveCost = std::max(0.0, cost - saturation);
        const double starving = std::max(0.0, effectiveCost - food) / rate;
        saturation = std::max(0.0, saturation - cost);
        food = std::max(0.0, food - effectiveCost);
        Damage(starving * 3.0);
        energy = std::clamp(energy + seconds * (strenuous ? -12.0 : resting ? 16.0 : 6.0), 0.0, 100.0);
        if (resting && food >= 75.0 && air == MaxAir && !IsChilled()) {
            health = std::min(MaxHealth, health + seconds * 2.0);
        }
    }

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
