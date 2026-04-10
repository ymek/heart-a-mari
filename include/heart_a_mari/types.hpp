#pragma once

#include <algorithm>

namespace heart_a_mari {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

inline float clamp(float value, float minimum, float maximum) {
    return std::max(minimum, std::min(maximum, value));
}

}  // namespace heart_a_mari
