#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "heart_a_mari/types.hpp"

namespace heart_a_mari {

enum class ColorMode {
    Rainbow,
    BlackWhite,
    Solid,
};

enum class MotionMode {
    Rain,
    Fade,
};

struct HeartConfig {
    ColorMode color_mode = ColorMode::Rainbow;
    MotionMode motion_mode = MotionMode::Fade;
    Color solid_color {1.0f, 0.482f, 0.675f, 1.0f};
    Color background_color {0.04f, 0.02f, 0.05f, 1.0f};
    bool rotate_hearts = true;
    int max_hearts = 180;
    float spawn_rate = 18.0f;
    float min_size = 22.0f;
    float max_size = 60.0f;
    float speed_scale = 1.0f;
};

std::string to_string(ColorMode mode);
std::string to_string(MotionMode mode);
std::optional<ColorMode> parse_color_mode(const std::string& value);
std::optional<MotionMode> parse_motion_mode(const std::string& value);
std::string color_to_hex(Color color);
std::optional<Color> parse_hex_color(const std::string& value);
std::vector<std::pair<std::string, std::string>> config_entries(const HeartConfig& config);
std::string serialize_config(const HeartConfig& config);
HeartConfig merge_config_text(const HeartConfig& defaults, const std::string& text);

}  // namespace heart_a_mari
