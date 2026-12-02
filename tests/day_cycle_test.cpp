#include "../Source/Estratos/day_cycle.h"

#include <cassert>
#include <limits>

int main() {
    using namespace estratos;
    assert(EvaluateDayLighting(.25).daylight == 0.0);
    assert(EvaluateDayLighting(.5).daylight == 1.0);
    assert(EvaluateDayLighting(0).daylight == 0.0);
    assert(EvaluateDayLighting(.75).daylight < 1e-12);
    assert(EvaluateDayLighting(.5).sunPitch == -90.0);
    assert(AdvanceDayPhase(.875, 60.0) == .125);
    assert(AdvanceDayPhase(.125, DayDurationSeconds) == .125);
    assert(NormalizeDayPhase(-.25) == .75);
    assert(NormalizeDayPhase(std::numeric_limits<double>::quiet_NaN()) == InitialDayPhase);
}
