#pragma once

#include <algorithm>
#include <cmath>

namespace estratos {

constexpr double InitialDayPhase = 0.35;
constexpr double DayDurationSeconds = 240.0;

inline double NormalizeDayPhase(double phase) {
    return std::isfinite(phase) ? phase - std::floor(phase) : InitialDayPhase;
}

inline double AdvanceDayPhase(double phase, double elapsedSeconds) {
    return NormalizeDayPhase(phase + elapsedSeconds / DayDurationSeconds);
}

struct DayLighting {
    double sunPitch;
    double daylight;
};

inline DayLighting EvaluateDayLighting(double phase) {
    const double pitch = (0.25 - NormalizeDayPhase(phase)) * 360.0;
    constexpr double RadiansPerDegree = 0.017453292519943295;
    const double elevation = -std::sin(pitch * RadiansPerDegree);
    return {pitch, std::clamp(elevation * 3.0, 0.0, 1.0)};
}

}
