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

}  // namespace

void HeartRendererGL::resize(int width, int height) {
    viewport_width_ = std::max(width, 1);
    viewport_height_ = std::max(height, 1);
}

void HeartRendererGL::render(const std::vector<HeartParticle>& particles, const HeartConfig& config, float elapsed_seconds) const {
    glViewport(0, 0, viewport_width_, viewport_height_);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, viewport_width_, 0.0, viewport_height_, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glClearColor(0.04f, 0.02f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    const float pulse_scale = 1.0f + 0.06f * std::sin(elapsed_seconds * 2.0f);
    for (const auto& particle : particles) {
        draw_heart(particle, pulse_scale + 0.03f * std::sin(elapsed_seconds + particle.pulse));
    }

    if (config.motion_mode == MotionMode::Rain) {
        glColor4f(1.0f, 1.0f, 1.0f, 0.03f);
        glBegin(GL_LINES);
        for (int x = 0; x < viewport_width_; x += 64) {
            glVertex2f(static_cast<float>(x), static_cast<float>(viewport_height_));
            glVertex2f(static_cast<float>(x + 16), 0.0f);
        }
        glEnd();
    }
}

void HeartRendererGL::draw_heart(const HeartParticle& particle, float pulse_scale) const {
    glPushMatrix();
    glTranslatef(particle.position.x, particle.position.y, 0.0f);
    glRotatef(particle.rotation_degrees, 0.0f, 0.0f, 1.0f);
    glScalef(particle.size * pulse_scale, particle.size * pulse_scale, 1.0f);

    glColor4f(particle.color.r, particle.color.g, particle.color.b, particle.color.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0.0f, -0.35f);
    for (int step = 0; step <= 96; ++step) {
        const float t = (static_cast<float>(step) / 96.0f) * kPi * 2.0f;
        const float x = 16.0f * std::pow(std::sin(t), 3.0f) / 18.0f;
        const float y = (13.0f * std::cos(t) - 5.0f * std::cos(2.0f * t) - 2.0f * std::cos(3.0f * t) - std::cos(4.0f * t)) / 18.0f;
        glVertex2f(x, y);
    }
    glEnd();

    glColor4f(1.0f, 1.0f, 1.0f, particle.color.a * 0.14f);
    glBegin(GL_LINE_STRIP);
    for (int step = 0; step <= 96; ++step) {
        const float t = (static_cast<float>(step) / 96.0f) * kPi * 2.0f;
        const float x = 16.0f * std::pow(std::sin(t), 3.0f) / 18.0f;
        const float y = (13.0f * std::cos(t) - 5.0f * std::cos(2.0f * t) - 2.0f * std::cos(3.0f * t) - std::cos(4.0f * t)) / 18.0f;
        glVertex2f(x, y);
    }
    glEnd();
    glPopMatrix();
}

}  // namespace heart_a_mari
