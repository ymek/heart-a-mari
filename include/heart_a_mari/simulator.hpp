#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/types.hpp"

namespace heart_a_mari {

struct HeartParticle {
    Vec2 position;
    Vec2 velocity;
    Color color;
    float size = 24.0f;
    float rotation_degrees = 0.0f;
    float angular_velocity = 0.0f;
    float age = 0.0f;
    float lifetime = 5.0f;
    float pulse = 0.0f;
};

class HeartSimulator {
  public:
    explicit HeartSimulator(std::uint32_t seed = 1337u);

    void set_config(const HeartConfig& config);
    void resize(int width, int height);
    void reset();
    void step(float delta_seconds);

    const std::vector<HeartParticle>& particles() const { return particles_; }
    const HeartConfig& config() const { return config_; }

  private:
    HeartParticle make_particle();
    Color pick_color();
    float random_between(float minimum, float maximum);
    void spawn_particles(float delta_seconds);
    void integrate(float delta_seconds);

    HeartConfig config_;
    std::vector<HeartParticle> particles_;
    std::mt19937 rng_;
    float spawn_accumulator_ = 0.0f;
    int viewport_width_ = 1920;
    int viewport_height_ = 1080;
    std::size_t color_index_ = 0;
};

}  // namespace heart_a_mari
