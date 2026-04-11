#include "heart_a_mari/mesh_builder.hpp"

#include <cmath>

namespace heart_a_mari {
namespace {

constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 2.0f * kPi;
constexpr int kHeartCurveSteps = 96;
constexpr float kHeartAnchorY = -0.35f;
constexpr float kHeartShapeDenominator = 18.0f;
constexpr float kHeartXNumerator = 16.0f;
constexpr float kHeartXExponent = 3.0f;
constexpr float kHeartYCos1Coeff = 13.0f;
constexpr float kHeartYCos2Coeff = 5.0f;
constexpr float kHeartYCos3Coeff = 2.0f;
constexpr float kHeartYCos4Coeff = 1.0f;

constexpr float kGlobalPulseBase = 1.0f;
constexpr float kGlobalPulseAmplitude = 0.06f;
constexpr float kGlobalPulseFrequency = 2.0f;
constexpr float kParticlePulseAmplitude = 0.03f;
constexpr float kHeartOutlineAlphaScale = 0.14f;

constexpr float kRainLineAlpha = 0.03f;
constexpr int kRainLineSpacingPixels = 64;
constexpr int kRainLineDriftPixels = 16;

void to_heart_local(float angle_radians, float* x, float* y) {
    *x = kHeartXNumerator * std::pow(std::sin(angle_radians), kHeartXExponent) / kHeartShapeDenominator;
    *y = (kHeartYCos1Coeff * std::cos(angle_radians) - kHeartYCos2Coeff * std::cos(2.0f * angle_radians) -
          kHeartYCos3Coeff * std::cos(3.0f * angle_radians) - kHeartYCos4Coeff * std::cos(4.0f * angle_radians)) /
         kHeartShapeDenominator;
}

void rotate_point(float in_x, float in_y, float radians, float* out_x, float* out_y) {
    const float cos_r = std::cos(radians);
    const float sin_r = std::sin(radians);
    *out_x = (in_x * cos_r) - (in_y * sin_r);
    *out_y = (in_x * sin_r) + (in_y * cos_r);
}

float pulse_scale_for_time(float elapsed_seconds, float particle_pulse) {
    const float global_scale = kGlobalPulseBase + kGlobalPulseAmplitude * std::sin(elapsed_seconds * kGlobalPulseFrequency);
    return global_scale + kParticlePulseAmplitude * std::sin(elapsed_seconds + particle_pulse);
}

void append_heart_fill_triangles(const HeartParticle& particle, float pulse_scale, std::vector<MeshVertex>& out_vertices) {
    const float scale = particle.size * pulse_scale;
    const float radians = particle.rotation_degrees * (kPi / 180.0f);

    float center_local_x = 0.0f;
    float center_local_y = kHeartAnchorY;
    rotate_point(center_local_x * scale, center_local_y * scale, radians, &center_local_x, &center_local_y);

    const MeshVertex center = {
        particle.position.x + center_local_x,
        particle.position.y + center_local_y,
        particle.color.r,
        particle.color.g,
        particle.color.b,
        particle.color.a,
    };

    for (int step = 0; step < kHeartCurveSteps; ++step) {
        const float t0 = (static_cast<float>(step) / static_cast<float>(kHeartCurveSteps)) * kTwoPi;
        const float t1 = (static_cast<float>(step + 1) / static_cast<float>(kHeartCurveSteps)) * kTwoPi;

        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
        to_heart_local(t0, &x0, &y0);
        to_heart_local(t1, &x1, &y1);

        rotate_point(x0 * scale, y0 * scale, radians, &x0, &y0);
        rotate_point(x1 * scale, y1 * scale, radians, &x1, &y1);

        out_vertices.push_back(center);
        out_vertices.push_back(MeshVertex{particle.position.x + x0, particle.position.y + y0, particle.color.r, particle.color.g,
                                          particle.color.b, particle.color.a});
        out_vertices.push_back(MeshVertex{particle.position.x + x1, particle.position.y + y1, particle.color.r, particle.color.g,
                                          particle.color.b, particle.color.a});
    }
}

void append_heart_outline_segments(const HeartParticle& particle, float pulse_scale, std::vector<MeshVertex>& out_vertices) {
    const float scale = particle.size * pulse_scale;
    const float radians = particle.rotation_degrees * (kPi / 180.0f);
    const float alpha = particle.color.a * kHeartOutlineAlphaScale;

    for (int step = 0; step < kHeartCurveSteps; ++step) {
        const float t0 = (static_cast<float>(step) / static_cast<float>(kHeartCurveSteps)) * kTwoPi;
        const float t1 = (static_cast<float>(step + 1) / static_cast<float>(kHeartCurveSteps)) * kTwoPi;

        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
        to_heart_local(t0, &x0, &y0);
        to_heart_local(t1, &x1, &y1);

        rotate_point(x0 * scale, y0 * scale, radians, &x0, &y0);
        rotate_point(x1 * scale, y1 * scale, radians, &x1, &y1);

        out_vertices.push_back(MeshVertex{particle.position.x + x0, particle.position.y + y0, 1.0f, 1.0f, 1.0f, alpha});
        out_vertices.push_back(MeshVertex{particle.position.x + x1, particle.position.y + y1, 1.0f, 1.0f, 1.0f, alpha});
    }
}

void append_rain_overlay(int viewport_width, int viewport_height, std::vector<MeshVertex>& out_vertices) {
    out_vertices.reserve(out_vertices.size() + static_cast<std::size_t>(viewport_width / kRainLineSpacingPixels + 2) * 2U);
    for (int x = 0; x < viewport_width; x += kRainLineSpacingPixels) {
        out_vertices.push_back(MeshVertex{static_cast<float>(x), static_cast<float>(viewport_height), 1.0f, 1.0f, 1.0f, kRainLineAlpha});
        out_vertices.push_back(MeshVertex{static_cast<float>(x + kRainLineDriftPixels), 0.0f, 1.0f, 1.0f, 1.0f, kRainLineAlpha});
    }
}

}  // namespace

FrameMesh build_frame_mesh(const std::vector<HeartParticle>& particles,
                           const HeartConfig& config,
                           int viewport_width,
                           int viewport_height,
                           float elapsed_seconds) {
    FrameMesh mesh;
    mesh.triangle_vertices.reserve(particles.size() * static_cast<std::size_t>(kHeartCurveSteps) * 3U);
    mesh.line_vertices.reserve(particles.size() * static_cast<std::size_t>(kHeartCurveSteps) * 2U);

    for (const auto& particle : particles) {
        const float pulse = pulse_scale_for_time(elapsed_seconds, particle.pulse);
        append_heart_fill_triangles(particle, pulse, mesh.triangle_vertices);
        append_heart_outline_segments(particle, pulse, mesh.line_vertices);
    }

    if (config.motion_mode == MotionMode::Rain) {
        append_rain_overlay(viewport_width, viewport_height, mesh.line_vertices);
    }

    return mesh;
}

}  // namespace heart_a_mari
