#pragma once

#include <vector>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/simulator.hpp"

namespace heart_a_mari {

class HeartRendererGL {
  public:
    void resize(int width, int height);
    void render(const std::vector<HeartParticle>& particles, const HeartConfig& config, float elapsed_seconds) const;

  private:
    void draw_heart(const HeartParticle& particle, float pulse_scale) const;

    int viewport_width_ = 1;
    int viewport_height_ = 1;
};

}  // namespace heart_a_mari
