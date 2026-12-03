#include "../Source/Estratos/survival_vitals.h"
#include <cassert>

int main() {
    estratos::SurvivalVitals vitals;
    vitals.TickBreathing(true, 10.0);
    assert(vitals.air == 2.0 && vitals.health == 100.0);
    vitals.TickBreathing(true, 3.0);
    assert(vitals.air == 0.0 && vitals.health == 80.0);
    vitals.TickBreathing(false, 10.0);
    assert(vitals.air == 12.0 && vitals.health == 80.0);
    vitals.Land(400.0);
    assert(vitals.health == 80.0);
    vitals.Land(600.0);
    assert(vitals.health == 60.0);
    vitals.TickCold(true, 14.0);
    assert(vitals.IsChilled() && vitals.health == 60.0);
    vitals.TickCold(true, 2.0);
    assert(vitals.health == 56.0);
    vitals.TickCold(false, 8.0);
    assert(!vitals.IsChilled());
    vitals.TickBreathing(true, 15.0);
    assert(vitals.IsDead() && vitals.health == 0.0);
    vitals = {};
    assert(!vitals.IsDead() && vitals.air == 12.0);
}
