#include "heart_a_mari/palette.hpp"

namespace heart_a_mari {

const std::vector<Color>& default_palette() {
    static const std::vector<Color> palette = {
        {0.6667f, 0.8000f, 0.5882f, 1.0f},  // #AACC96
        {0.1451f, 0.3255f, 0.2471f, 1.0f},  // #25533F
        {0.9569f, 0.7451f, 0.6824f, 1.0f},  // #F4BEAE
        {0.3216f, 0.6471f, 0.8078f, 1.0f},  // #52A5CE
        {1.0000f, 0.4824f, 0.6745f, 1.0f},  // #FF7BAC
        {0.5294f, 0.3765f, 0.1608f, 1.0f},  // #876029
        {0.4275f, 0.1216f, 0.2588f, 1.0f},  // #6D1F42
        {0.8275f, 0.7137f, 0.8275f, 1.0f},  // #D3B6D3
        {0.9373f, 0.8078f, 0.4824f, 1.0f},  // #EFCE7B
        {0.7216f, 0.8078f, 0.9098f, 1.0f},  // #B8CEE8
        {0.9373f, 0.4353f, 0.2353f, 1.0f},  // #EF6F3C
        {0.6863f, 0.6706f, 0.1373f, 1.0f},  // #AFAB23
    };
    return palette;
}

Color palette_color(std::size_t index) {
    const auto& palette = default_palette();
    return palette[index % palette.size()];
}

}  // namespace heart_a_mari
