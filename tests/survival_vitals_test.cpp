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
    vitals.TickActivity(true, true, false, 8.5);
    assert(vitals.energy == 0.0 && vitals.food == 100.0 && vitals.saturation == 15.75);
    assert(!vitals.CanSprint(false));
    vitals.TickActivity(false, false, true, 1.0);
    assert(vitals.energy == 16.0 && vitals.CanSprint(false));
    vitals.food = 60.0;
    assert(vitals.EatBerry() && vitals.food == 72.0);
    vitals.Land(500.0);
    assert(vitals.health == 90.0);
    vitals.TickActivity(false, false, true, 2.0);
    assert(vitals.health == 90.0);
    assert(vitals.EatBerry());
    vitals.TickActivity(false, false, true, 2.0);
    assert(vitals.health == 94.0);
    vitals.food = 1.0;
    vitals.saturation = 0.0;
    vitals.TickActivity(true, true, false, 3.0);
    assert(vitals.food == 0.0 && vitals.health == 91.0);
    assert(!vitals.CanSprint(false));
    vitals.food = 100.0;
    vitals.saturation = 30.0;
    assert(!vitals.EatBerry());
}
