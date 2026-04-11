#pragma once

#include <cstdint>
#include <vector>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/mesh_builder.hpp"
#include "heart_a_mari/simulator.hpp"

namespace heart_a_mari {

class HeartRendererGL {
  public:
    HeartRendererGL() = default;
    ~HeartRendererGL();

    void resize(int width, int height);
    void render(const std::vector<HeartParticle>& particles, const HeartConfig& config, float elapsed_seconds) const;

  private:
#if !defined(__APPLE__)
    bool initialize_if_needed() const;
    bool initialize_program() const;
    void upload_and_draw(unsigned int mode, const std::vector<MeshVertex>& vertices) const;

    mutable unsigned int vao_ = 0;
    mutable unsigned int vbo_ = 0;
    mutable unsigned int shader_program_ = 0;
    mutable int viewport_uniform_ = -1;
    mutable bool initialized_ = false;
#endif

    int viewport_width_ = 1;
    int viewport_height_ = 1;
};

}  // namespace heart_a_mari
