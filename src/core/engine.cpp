#include "heart_a_mari/engine.hpp"

#include "heart_a_mari/config.hpp"

namespace heart_a_mari {

HeartAMariEngine::HeartAMariEngine(std::uint32_t seed) : simulator_(seed) {}

void HeartAMariEngine::resize(int width, int height) {
    simulator_.resize(width, height);
    renderer_.resize(width, height);
}

void HeartAMariEngine::set_config(const HeartConfig& config) {
    simulator_.set_config(config);
}

const HeartConfig& HeartAMariEngine::config() const {
    return simulator_.config();
}

void HeartAMariEngine::update(float delta_seconds) {
    simulator_.step(delta_seconds);
}

void HeartAMariEngine::render(float elapsed_seconds) const {
    renderer_.render(simulator_.particles(), simulator_.config(), elapsed_seconds);
}

std::string HeartAMariEngine::serialize_config() const {
    return heart_a_mari::serialize_config(simulator_.config());
}

void HeartAMariEngine::merge_config_text(const std::string& text) {
    set_config(heart_a_mari::merge_config_text(simulator_.config(), text));
}

const std::vector<HeartParticle>& HeartAMariEngine::particles() const {
    return simulator_.particles();
}

}  // namespace heart_a_mari
