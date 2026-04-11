#include "heart_a_mari/renderer_gl.hpp"

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <cmath>

namespace heart_a_mari {
namespace {

constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 2.0f * kPi;
constexpr float kNormalizedDepthNear = -1.0f;
constexpr float kNormalizedDepthFar = 1.0f;

constexpr float kBackgroundRed = 0.04f;
constexpr float kBackgroundGreen = 0.02f;
constexpr float kBackgroundBlue = 0.05f;
constexpr float kBackgroundAlpha = 1.0f;

constexpr float kBasePulseScale = 1.0f;
constexpr float kGlobalPulseAmplitude = 0.06f;
constexpr float kGlobalPulseFrequency = 2.0f;
constexpr float kParticlePulseAmplitude = 0.03f;

constexpr float kRainLineRed = 1.0f;
constexpr float kRainLineGreen = 1.0f;
constexpr float kRainLineBlue = 1.0f;
constexpr float kRainLineAlpha = 0.03f;
constexpr int kRainLineSpacingPx = 64;
constexpr int kRainLineDriftPx = 16;

constexpr float kUnitScaleZ = 1.0f;
constexpr float kHeartAnchorY = -0.35f;
constexpr int kHeartCurveSteps = 96;
constexpr float kHeartLineAlphaScale = 0.14f;

constexpr float kHeartXNumerator = 16.0f;
constexpr float kHeartXExponent = 3.0f;
constexpr float kHeartShapeDenominator = 18.0f;
constexpr float kHeartYCos1Coeff = 13.0f;
constexpr float kHeartYCos2Coeff = 5.0f;
constexpr float kHeartYCos3Coeff = 2.0f;
constexpr float kHeartYCos4Coeff = 1.0f;

constexpr float kOrigin = 0.0f;

float heart_curve_x(float angle_radians) {
    return kHeartXNumerator * std::pow(std::sin(angle_radians), kHeartXExponent) / kHeartShapeDenominator;
}

float heart_curve_y(float angle_radians) {
    return (kHeartYCos1Coeff * std::cos(angle_radians) - kHeartYCos2Coeff * std::cos(2.0f * angle_radians) -
            kHeartYCos3Coeff * std::cos(3.0f * angle_radians) - kHeartYCos4Coeff * std::cos(4.0f * angle_radians)) /
           kHeartShapeDenominator;
}

}  // namespace

void HeartRendererGL::resize(int width, int height) {
    viewport_width_ = std::max(width, 1);
    viewport_height_ = std::max(height, 1);
}

void HeartRendererGL::render(const std::vector<HeartParticle>& particles, const HeartConfig& config, float elapsed_seconds) const {
    glViewport(0, 0, viewport_width_, viewport_height_);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(kOrigin, viewport_width_, kOrigin, viewport_height_, kNormalizedDepthNear, kNormalizedDepthFar);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glClearColor(kBackgroundRed, kBackgroundGreen, kBackgroundBlue, kBackgroundAlpha);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    const float pulse_scale = kBasePulseScale + kGlobalPulseAmplitude * std::sin(elapsed_seconds * kGlobalPulseFrequency);
    for (const auto& particle : particles) {
        draw_heart(particle, pulse_scale + kParticlePulseAmplitude * std::sin(elapsed_seconds + particle.pulse));
    }

    if (config.motion_mode == MotionMode::Rain) {
        glColor4f(kRainLineRed, kRainLineGreen, kRainLineBlue, kRainLineAlpha);
        glBegin(GL_LINES);
        for (int x = 0; x < viewport_width_; x += kRainLineSpacingPx) {
            glVertex2f(static_cast<float>(x), static_cast<float>(viewport_height_));
            glVertex2f(static_cast<float>(x + kRainLineDriftPx), kOrigin);
        }
        glEnd();
    }
}

void HeartRendererGL::draw_heart(const HeartParticle& particle, float pulse_scale) const {
    glPushMatrix();
    glTranslatef(particle.position.x, particle.position.y, kOrigin);
    glRotatef(particle.rotation_degrees, kOrigin, kOrigin, kUnitScaleZ);
    glScalef(particle.size * pulse_scale, particle.size * pulse_scale, kUnitScaleZ);

    glColor4f(particle.color.r, particle.color.g, particle.color.b, particle.color.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(kOrigin, kHeartAnchorY);
    for (int step = 0; step <= kHeartCurveSteps; ++step) {
        const float t = (static_cast<float>(step) / static_cast<float>(kHeartCurveSteps)) * kTwoPi;
        glVertex2f(heart_curve_x(t), heart_curve_y(t));
    }
    glEnd();

    glColor4f(kRainLineRed, kRainLineGreen, kRainLineBlue, particle.color.a * kHeartLineAlphaScale);
    glBegin(GL_LINE_STRIP);
    for (int step = 0; step <= kHeartCurveSteps; ++step) {
        const float t = (static_cast<float>(step) / static_cast<float>(kHeartCurveSteps)) * kTwoPi;
        glVertex2f(heart_curve_x(t), heart_curve_y(t));
    }
    glEnd();
    glPopMatrix();
}

}  // namespace heart_a_mari
