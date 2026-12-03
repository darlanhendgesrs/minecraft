#pragma once

#include <algorithm>
#include <cmath>

namespace estratos {

constexpr double InitialDayPhase = 0.35;
constexpr double DayDurationSeconds = 240.0;

inline double NormalizeDayPhase(double phase) {
    return std::isfinite(phase) ? phase - std::floor(phase) : InitialDayPhase;
}

inline int ClockMinutes(double phase) {
    // The sun rises at phase .25, corresponding to 06:00.
    return static_cast<int>(NormalizeDayPhase(phase) * 1440.0);
}

inline double AdvanceDayPhase(double phase, double elapsedSeconds) {
    return NormalizeDayPhase(phase + elapsedSeconds / DayDurationSeconds);
}

struct DayLighting {
    double sunPitch;
    double daylight;
    double twilight;
};

inline DayLighting EvaluateDayLighting(double phase) {
    const double pitch = (0.25 - NormalizeDayPhase(phase)) * 360.0;
    constexpr double RadiansPerDegree = 0.017453292519943295;
    const double elevation = -std::sin(pitch * RadiansPerDegree);
    const double horizon = std::clamp(1.0 - std::abs(elevation - .07) / .23, 0.0, 1.0);
    const double twilight = horizon * horizon * (3.0 - 2.0 * horizon);
    return {pitch, std::clamp(elevation * 3.0, 0.0, 1.0), twilight};
}

constexpr int LunarCycleNights = 8;

inline int AdvanceLunarNight(int night, double dayPhase, double elapsedSeconds) {
    const double completedDays = std::floor(NormalizeDayPhase(dayPhase) + elapsedSeconds / DayDurationSeconds);
    if (!std::isfinite(completedDays)) { return night; }
    const int steps = static_cast<int>(std::fmod(completedDays, LunarCycleNights));
    return ((night % LunarCycleNights) + steps + LunarCycleNights) % LunarCycleNights;
}

struct NightSky {
    double moonElevation;
    double moonYaw;
    double visibility;
    double terminator;
    bool waxing;
};

inline NightSky EvaluateNightSky(double phase, int night) {
    const double day = NormalizeDayPhase(phase);
    const int lunarDay = ((night % LunarCycleNights) + LunarCycleNights) % LunarCycleNights;
    constexpr double Pi = 3.14159265358979323846;
    return {
        50.0 * std::sin((day - .75) * 2.0 * Pi),
        335.0 + (day < .25 ? day + 1.0 : day) * 180.0,
        std::clamp(-std::sin((day - .25) * 2.0 * Pi) * 3.0, 0.0, 1.0),
        std::cos(lunarDay * (2.0 * Pi / LunarCycleNights)),
        lunarDay <= LunarCycleNights / 2
    };
}

}
