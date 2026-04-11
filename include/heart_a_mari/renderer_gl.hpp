#pragma once

#include <cstdint>
#include <vector>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/simulator.hpp"

namespace heart_a_mari {

class HeartRendererGL {
  public:
    HeartRendererGL() = default;
    ~HeartRendererGL();

    void resize(int width, int height);
    void render(const std::vector<HeartParticle>& particles, const HeartConfig& config, float elapsed_seconds) const;

  private:
    struct Vertex {
        float x;
        float y;
        float r;
        float g;
        float b;
        float a;
    };

    bool initialize_if_needed() const;
    bool initialize_program() const;
    void append_heart_fill_triangles(const HeartParticle& particle, float pulse_scale, std::vector<Vertex>& out_vertices) const;
    void append_heart_outline_segments(const HeartParticle& particle, float pulse_scale, std::vector<Vertex>& out_vertices) const;
    void append_rain_overlay(std::vector<Vertex>& out_vertices) const;
    void upload_and_draw(unsigned int mode, const std::vector<Vertex>& vertices) const;
    static void to_heart_local(float angle_radians, float* x, float* y);
    static void rotate_point(float in_x, float in_y, float radians, float* out_x, float* out_y);
    static float pulse_scale_for_time(float elapsed_seconds, float particle_pulse);

    mutable unsigned int vao_ = 0;
    mutable unsigned int vbo_ = 0;
    mutable unsigned int shader_program_ = 0;
    mutable int viewport_uniform_ = -1;
    mutable bool initialized_ = false;

    int viewport_width_ = 1;
    int viewport_height_ = 1;
};

}  // namespace heart_a_mari
