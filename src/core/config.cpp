#include "heart_a_mari/config.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <sstream>

namespace heart_a_mari {
namespace {

std::string trim_copy(const std::string& value) {
    const auto start = value.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(start, end - start + 1);
}

std::string lower_copy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

float clamp_channel(float value) {
    return clamp(value, 0.0f, 1.0f);
}

std::string bool_to_string(bool value) {
    return value ? "true" : "false";
}

std::optional<bool> parse_bool(const std::string& value) {
    const auto lowered = lower_copy(trim_copy(value));
    if (lowered == "true" || lowered == "1" || lowered == "yes" || lowered == "on") {
        return true;
    }
    if (lowered == "false" || lowered == "0" || lowered == "no" || lowered == "off") {
        return false;
    }
    return std::nullopt;
}

}  // namespace

std::string to_string(ColorMode mode) {
    switch (mode) {
        case ColorMode::Rainbow:
            return "rainbow";
        case ColorMode::BlackWhite:
            return "black_white";
        case ColorMode::Solid:
            return "solid";
    }
    return "rainbow";
}

std::string to_string(MotionMode mode) {
    switch (mode) {
        case MotionMode::Rain:
            return "rain";
        case MotionMode::Fade:
            return "fade";
    }
    return "rain";
}

std::optional<ColorMode> parse_color_mode(const std::string& value) {
    const auto lowered = lower_copy(trim_copy(value));
    if (lowered == "rainbow") {
        return ColorMode::Rainbow;
    }
    if (lowered == "black_white" || lowered == "black-white" || lowered == "blackwhite" || lowered == "black & white") {
        return ColorMode::BlackWhite;
    }
    if (lowered == "solid") {
        return ColorMode::Solid;
    }
    return std::nullopt;
}

std::optional<MotionMode> parse_motion_mode(const std::string& value) {
    const auto lowered = lower_copy(trim_copy(value));
    if (lowered == "rain") {
        return MotionMode::Rain;
    }
    if (lowered == "fade" || lowered == "pop-in" || lowered == "pop_in" || lowered == "popin") {
        return MotionMode::Fade;
    }
    return std::nullopt;
}

std::optional<Color> parse_hex_color(const std::string& value) {
    auto text = trim_copy(value);
    if (text.empty()) {
        return std::nullopt;
    }
    if (text.front() == '#') {
        text.erase(text.begin());
    }
    if (text.size() != 6) {
        return std::nullopt;
    }

    std::array<unsigned int, 3> channels{};
    for (int i = 0; i < 3; ++i) {
        const auto part = std::string_view(text).substr(static_cast<std::size_t>(i) * 2, 2);
        unsigned int parsed = 0;
        const auto result = std::from_chars(part.data(), part.data() + part.size(), parsed, 16);
        if (result.ec != std::errc{}) {
            return std::nullopt;
        }
        channels[static_cast<std::size_t>(i)] = parsed;
    }

    return Color {
        static_cast<float>(channels[0]) / 255.0f,
        static_cast<float>(channels[1]) / 255.0f,
        static_cast<float>(channels[2]) / 255.0f,
        1.0f,
    };
}

std::string color_to_hex(Color color) {
    auto to_byte = [](float channel) -> int {
        return static_cast<int>(std::lround(clamp_channel(channel) * 255.0f));
    };

    std::ostringstream out;
    out << '#';
    out << std::uppercase << std::hex;
    for (float channel : {color.r, color.g, color.b}) {
        const int byte = to_byte(channel);
        if (byte < 16) {
            out << '0';
        }
        out << byte;
    }
    return out.str();
}

std::vector<std::pair<std::string, std::string>> config_entries(const HeartConfig& config) {
    return {
        {"color_mode", to_string(config.color_mode)},
        {"motion_mode", to_string(config.motion_mode)},
        {"solid_color", color_to_hex(config.solid_color)},
        {"background_color", color_to_hex(config.background_color)},
        {"rotate_hearts", bool_to_string(config.rotate_hearts)},
        {"max_hearts", std::to_string(config.max_hearts)},
        {"spawn_rate", std::to_string(config.spawn_rate)},
        {"min_size", std::to_string(config.min_size)},
        {"max_size", std::to_string(config.max_size)},
        {"speed_scale", std::to_string(config.speed_scale)},
    };
}

std::string serialize_config(const HeartConfig& config) {
    std::ostringstream out;
    for (const auto& [key, value] : config_entries(config)) {
        out << key << '=' << value << '\n';
    }
    return out.str();
}

HeartConfig merge_config_text(const HeartConfig& defaults, const std::string& text) {
    HeartConfig config = defaults;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        const auto trimmed = trim_copy(line);
        if (trimmed.empty() || trimmed.front() == '#' || trimmed.front() == ';') {
            continue;
        }
        const auto split = trimmed.find('=');
        if (split == std::string::npos) {
            continue;
        }

        const auto key = lower_copy(trim_copy(trimmed.substr(0, split)));
        const auto value = trim_copy(trimmed.substr(split + 1));
        if (key == "color_mode") {
            if (const auto parsed = parse_color_mode(value)) {
                config.color_mode = *parsed;
            }
        } else if (key == "motion_mode") {
            if (const auto parsed = parse_motion_mode(value)) {
                config.motion_mode = *parsed;
            }
        } else if (key == "solid_color") {
            if (const auto parsed = parse_hex_color(value)) {
                config.solid_color = *parsed;
            }
        } else if (key == "background_color") {
            if (const auto parsed = parse_hex_color(value)) {
                config.background_color = *parsed;
            }
        } else if (key == "rotate_hearts") {
            if (const auto parsed = parse_bool(value)) {
                config.rotate_hearts = *parsed;
            }
        } else if (key == "max_hearts") {
            config.max_hearts = std::max(1, std::stoi(value));
        } else if (key == "spawn_rate") {
            config.spawn_rate = std::max(1.0f, std::stof(value));
        } else if (key == "min_size") {
            config.min_size = std::max(4.0f, std::stof(value));
        } else if (key == "max_size") {
            config.max_size = std::max(config.min_size, std::stof(value));
        } else if (key == "speed_scale") {
            config.speed_scale = std::max(0.1f, std::stof(value));
        }
    }
    return config;
}

}  // namespace heart_a_mari
