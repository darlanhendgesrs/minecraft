#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace estratos {

struct Weather {
    double rain = 0.0;
    double storm = 0.0;
};

inline Weather EvaluateWeather(double elapsedSeconds, std::uint32_t seed) {
    constexpr double cycle = 180.0;
    if (!std::isfinite(elapsedSeconds)) { return {}; }
    const double time = std::fmod(std::max(0.0, elapsedSeconds) + seed % 12u, cycle);
    const auto envelope = [time](double start, double end, double ramp) {
        const double strength = std::clamp(std::min(time - start, end - time) / ramp, 0.0, 1.0);
        return strength * strength * (3.0 - 2.0 * strength);
    };
    const double storm = envelope(84, 126, 8);
    return {envelope(48, 150, 8) * (.55 + .45 * storm), storm};
}

}
