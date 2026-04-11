#include "heart_a_mari/simulator.hpp"

#include <algorithm>
#include <cmath>

#include "heart_a_mari/palette.hpp"

namespace heart_a_mari {

HeartSimulator::HeartSimulator(std::uint32_t seed) : rng_(seed) {
    reset();
}

void HeartSimulator::set_config(const HeartConfig& config) {
    config_ = config;
    reset();
}

void HeartSimulator::resize(int width, int height) {
    viewport_width_ = std::max(width, 16);
    viewport_height_ = std::max(height, 16);
    reset();
}

void HeartSimulator::reset() {
    particles_.clear();
    spawn_accumulator_ = 0.0f;
    color_index_ = 0;
    const int initial_count = config_.motion_mode == MotionMode::Fade
        ? std::max(6, config_.max_hearts / 10)
        : std::min(48, config_.max_hearts / 3);
    particles_.reserve(static_cast<std::size_t>(config_.max_hearts));
    for (int index = 0; index < initial_count; ++index) {
        particles_.push_back(make_particle());
    }
}

void HeartSimulator::step(float delta_seconds) {
    delta_seconds = clamp(delta_seconds, 0.0f, 0.05f);
    spawn_particles(delta_seconds);
    integrate(delta_seconds);
}

HeartParticle HeartSimulator::make_particle() {
    HeartParticle particle;
    particle.color = pick_color();
    particle.size = random_between(config_.min_size, config_.max_size);
    if (config_.rotate_hearts) {
        particle.rotation_degrees = random_between(0.0f, 360.0f);
        particle.angular_velocity = random_between(-28.0f, 28.0f);
    } else {
        particle.rotation_degrees = 0.0f;
        particle.angular_velocity = 0.0f;
    }
    particle.pulse = random_between(0.0f, 6.28318f);

    if (config_.motion_mode == MotionMode::Rain) {
        particle.position.x = random_between(-64.0f, static_cast<float>(viewport_width_) + 64.0f);
        particle.position.y = random_between(static_cast<float>(viewport_height_), static_cast<float>(viewport_height_) + 220.0f);
        particle.velocity.x = random_between(-22.0f, 22.0f);
        particle.velocity.y = -random_between(55.0f, 220.0f) * config_.speed_scale;
        particle.lifetime = 18.0f;
        particle.age = 0.0f;
    } else {
        particle.position.x = random_between(40.0f, static_cast<float>(viewport_width_) - 40.0f);
        particle.position.y = random_between(40.0f, static_cast<float>(viewport_height_) - 40.0f);
        particle.velocity = {random_between(-4.0f, 4.0f), random_between(-4.0f, 4.0f)};
        particle.lifetime = random_between(2.0f, 5.5f) / config_.speed_scale;
        particle.age = 0.0f;
        particle.color.a = 0.0f;
    }

    return particle;
}

Color HeartSimulator::pick_color() {
    switch (config_.color_mode) {
        case ColorMode::Solid:
            return config_.solid_color;
        case ColorMode::BlackWhite:
            return (color_index_++ % 2 == 0) ? Color {1.0f, 1.0f, 1.0f, 1.0f} : Color {0.0f, 0.0f, 0.0f, 1.0f};
        case ColorMode::Rainbow:
        default:
            return palette_color(color_index_++);
    }
}

float HeartSimulator::random_between(float minimum, float maximum) {
    std::uniform_real_distribution<float> distribution(minimum, maximum);
    return distribution(rng_);
}

void HeartSimulator::spawn_particles(float delta_seconds) {
    if (static_cast<int>(particles_.size()) >= config_.max_hearts) {
        return;
    }

    const float spawn_multiplier = config_.motion_mode == MotionMode::Fade ? 1.35f : 1.0f;
    spawn_accumulator_ += delta_seconds * config_.spawn_rate * config_.speed_scale * spawn_multiplier;
    while (spawn_accumulator_ >= 1.0f && static_cast<int>(particles_.size()) < config_.max_hearts) {
        particles_.push_back(make_particle());
        spawn_accumulator_ -= 1.0f;
    }
}

void HeartSimulator::integrate(float delta_seconds) {
    for (auto it = particles_.begin(); it != particles_.end();) {
        it->age += delta_seconds;
        it->rotation_degrees += it->angular_velocity * delta_seconds;
        it->position.x += it->velocity.x * delta_seconds;
        it->position.y += it->velocity.y * delta_seconds;

        if (config_.motion_mode == MotionMode::Fade) {
            const float lifetime = std::max(it->lifetime, 0.001f);
            const float phase = std::sin((it->age / lifetime) * 3.1415926f);
            it->color.a = clamp(phase, 0.0f, 1.0f);
        }

        const bool dead =
            it->age >= it->lifetime ||
            it->position.y < -260.0f ||
            it->position.x < -260.0f ||
            it->position.x > static_cast<float>(viewport_width_) + 260.0f;

        if (dead) {
            it = particles_.erase(it);
        } else {
            ++it;
        }
    }
}

}  // namespace heart_a_mari
