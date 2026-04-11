#include "heart_a_mari/config.hpp"
#include "heart_a_mari/mesh_builder.hpp"
#include "heart_a_mari/palette.hpp"
#include "heart_a_mari/simulator.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace heart_a_mari;

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

}  // namespace

int main() {
    auto parsed_color = parse_hex_color("#FF7BAC");
    expect(parsed_color.has_value(), "parse hex color");
    expect(color_to_hex(*parsed_color) == "#FF7BAC", "round-trip color hex");

    HeartConfig config;
    config.color_mode = ColorMode::Solid;
    config.motion_mode = MotionMode::Fade;
    config.solid_color = {0.1f, 0.2f, 0.3f, 1.0f};
    config.background_color = {0.05f, 0.06f, 0.07f, 1.0f};
    config.rotate_hearts = false;
    config.max_hearts = 99;
    config.speed_scale = 1.75f;

    const auto serialized = serialize_config(config);
    const auto restored = merge_config_text({}, serialized);
    expect(restored.color_mode == config.color_mode, "restore color mode");
    expect(restored.motion_mode == config.motion_mode, "restore motion mode");
    expect(color_to_hex(restored.solid_color) == color_to_hex(config.solid_color), "restore solid color");
    expect(color_to_hex(restored.background_color) == color_to_hex(config.background_color), "restore background color");
    expect(restored.rotate_hearts == config.rotate_hearts, "restore rotate hearts");
    expect(restored.max_hearts == config.max_hearts, "restore heart count");
    expect(std::fabs(restored.speed_scale - config.speed_scale) < 0.001f, "restore speed scale");
    expect(HeartConfig {}.motion_mode == MotionMode::Fade, "default motion mode should be fade");

    HeartSimulator simulator(1234u);
    HeartConfig rain_config;
    rain_config.motion_mode = MotionMode::Rain;
    rain_config.max_hearts = 16;
    simulator.set_config(rain_config);
    simulator.resize(800, 600);
    simulator.step(0.016f);
    expect(simulator.particles().size() > 0, "rain simulation spawns particles");
    for (const auto& particle : simulator.particles()) {
        expect(particle.size > 0.0f, "particle size stays positive");
        expect(particle.color.a >= 0.0f && particle.color.a <= 1.0f, "particle alpha normalized");
    }

    HeartConfig fade_config;
    fade_config.motion_mode = MotionMode::Fade;
    fade_config.max_hearts = 32;
    simulator.set_config(fade_config);
    simulator.resize(640, 480);
    simulator.step(0.016f);
    expect(!simulator.particles().empty(), "fade mode should spawn particles");
    expect(simulator.particles().size() < static_cast<std::size_t>(fade_config.max_hearts), "fade mode should build density gradually");
    bool found_partial_alpha = false;
    for (const auto& particle : simulator.particles()) {
        if (particle.color.a > 0.0f && particle.color.a < 1.0f) {
            found_partial_alpha = true;
        }
    }
    expect(found_partial_alpha, "fade mode should preserve alpha fading");
    expect(default_palette().size() == 12u, "default palette has 12 colors");

    const FrameMesh mesh = build_frame_mesh(simulator.particles(), fade_config, 640, 480, 0.1f);
    expect(!mesh.triangle_vertices.empty(), "mesh builder should generate triangles");
    expect(!mesh.line_vertices.empty(), "mesh builder should generate line geometry");

    std::cout << "heart-a-mari tests passed\n";
    return 0;
}
