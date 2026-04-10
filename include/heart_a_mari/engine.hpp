#pragma once

#include <cstdint>
#include <string>

#include "heart_a_mari/renderer_gl.hpp"
#include "heart_a_mari/simulator.hpp"

namespace heart_a_mari {

class HeartAMariEngine {
  public:
    explicit HeartAMariEngine(std::uint32_t seed = 1337u);

    void resize(int width, int height);
    void set_config(const HeartConfig& config);
    const HeartConfig& config() const;
    void update(float delta_seconds);
    void render(float elapsed_seconds) const;
    std::string serialize_config() const;
    void merge_config_text(const std::string& text);
    const std::vector<HeartParticle>& particles() const;

  private:
    HeartSimulator simulator_;
    HeartRendererGL renderer_;
};

}  // namespace heart_a_mari
