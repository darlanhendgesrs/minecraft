#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace estratos {

constexpr double WeatherCycleSeconds = 180.0;

struct Weather {
    double rain = 0.0;
    double storm = 0.0;
};

inline Weather EvaluateWeather(double elapsedSeconds, std::uint32_t seed) {
    if (!std::isfinite(elapsedSeconds)) { return {}; }
    const double time = std::fmod(std::max(0.0, elapsedSeconds) + seed % 12u, WeatherCycleSeconds);
    const auto envelope = [time](double start, double end, double ramp) {
        const double strength = std::clamp(std::min(time - start, end - time) / ramp, 0.0, 1.0);
        return strength * strength * (3.0 - 2.0 * strength);
    };
    const double storm = envelope(84, 126, 8);
    return {envelope(48, 150, 8) * (.55 + .45 * storm), storm};
}

inline double SecondsSinceLightning(double elapsedSeconds, std::uint32_t seed) {
    if (!std::isfinite(elapsedSeconds) || elapsedSeconds < 0.0) { return WeatherCycleSeconds; }
    const double time = std::fmod(elapsedSeconds + seed % 12u, WeatherCycleSeconds);
    const double latest = time >= 117.0 ? 117.0 : time >= 105.0 ? 105.0 :
        time >= 94.0 ? 94.0 : 117.0 - WeatherCycleSeconds;
    return time - latest;
}

inline double LightningFlash(double age) {
    if (age < 0.0) { return 0.0; }
    const double first = std::max(0.0, 1.0 - age / .09);
    const double second = std::max(0.0, 1.0 - std::abs(age - .16) / .04);
    return .28 * first + .14 * second;
}

}
