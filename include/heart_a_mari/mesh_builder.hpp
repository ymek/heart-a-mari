#pragma once

#include <vector>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/simulator.hpp"

namespace heart_a_mari {

struct MeshVertex {
    float x = 0.0f;
    float y = 0.0f;
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

struct FrameMesh {
    std::vector<MeshVertex> triangle_vertices;
    std::vector<MeshVertex> line_vertices;
};

FrameMesh build_frame_mesh(const std::vector<HeartParticle>& particles,
                           const HeartConfig& config,
                           int viewport_width,
                           int viewport_height,
                           float elapsed_seconds);

}  // namespace heart_a_mari
