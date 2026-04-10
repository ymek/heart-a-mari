#pragma once

#include <cstddef>
#include <vector>

#include "heart_a_mari/types.hpp"

namespace heart_a_mari {

const std::vector<Color>& default_palette();
Color palette_color(std::size_t index);

}  // namespace heart_a_mari
