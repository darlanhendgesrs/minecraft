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
    assert(EvaluateDayLighting(.25).twilight > .7);
    assert(EvaluateDayLighting(.75).twilight > .7);
    assert(EvaluateDayLighting(.5).twilight == 0);
    assert(EvaluateDayLighting(0).twilight == 0);
    assert(AdvanceLunarNight(4, .75, 0) == 4);
    assert(AdvanceLunarNight(7, .99, 5) == 0);
    assert(AdvanceLunarNight(4, .5, DayDurationSeconds * 3) == 7);
    assert(EvaluateNightSky(.5, 4).visibility == 0);
    assert(EvaluateNightSky(0, 4).visibility == 1);
    assert(EvaluateNightSky(0, 4).moonElevation > 49);
    assert(EvaluateNightSky(0, 0).terminator == 1);
    assert(EvaluateNightSky(0, 4).terminator == -1);
    assert(EvaluateNightSky(0, 2).waxing);
    assert(!EvaluateNightSky(0, 6).waxing);
}
