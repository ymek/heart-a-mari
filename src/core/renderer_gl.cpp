#include "heart_a_mari/renderer_gl.hpp"

#if !defined(__APPLE__)
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#include <algorithm>
#include <cmath>
#include <vector>

namespace heart_a_mari {

#if defined(__APPLE__)

HeartRendererGL::~HeartRendererGL() = default;

void HeartRendererGL::resize(int width, int height) {
    viewport_width_ = std::max(width, 1);
    viewport_height_ = std::max(height, 1);
}

void HeartRendererGL::render(const std::vector<HeartParticle>&, const HeartConfig&, float) const {
    // macOS rendering is handled in src/platform/macos/HeartAMariSaver.mm via CoreGraphics.
}

bool HeartRendererGL::initialize_if_needed() const { return true; }
bool HeartRendererGL::initialize_program() const { return true; }
void HeartRendererGL::append_heart_fill_triangles(const HeartParticle&, float, std::vector<Vertex>&) const {}
void HeartRendererGL::append_heart_outline_segments(const HeartParticle&, float, std::vector<Vertex>&) const {}
void HeartRendererGL::append_rain_overlay(std::vector<Vertex>&) const {}
void HeartRendererGL::upload_and_draw(unsigned int, const std::vector<Vertex>&) const {}
void HeartRendererGL::to_heart_local(float, float*, float*) {}
void HeartRendererGL::rotate_point(float, float, float, float*, float*) {}
float HeartRendererGL::pulse_scale_for_time(float, float) { return 1.0f; }

#else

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

constexpr float kRainLineAlpha = 0.03f;
constexpr int kRainLineSpacingPixels = 64;
constexpr int kRainLineDriftPixels = 16;

constexpr float kHeartOutlineAlphaScale = 0.14f;

constexpr const char* kVertexShaderSource = R"GLSL(
#version 150 core
in vec2 aPosition;
in vec4 aColor;

uniform vec2 uViewport;
out vec4 vColor;

void main() {
    vec2 clip = vec2((aPosition.x / uViewport.x) * 2.0 - 1.0,
                     (aPosition.y / uViewport.y) * 2.0 - 1.0);
    gl_Position = vec4(clip, 0.0, 1.0);
    vColor = aColor;
}
)GLSL";

constexpr const char* kFragmentShaderSource = R"GLSL(
#version 150 core
in vec4 vColor;
out vec4 fragColor;

void main() {
    fragColor = vColor;
}
)GLSL";

unsigned int compile_shader(unsigned int type, const char* source) {
    const unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int compile_status = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_status);
    if (compile_status == GL_FALSE) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

}  // namespace

HeartRendererGL::~HeartRendererGL() {
    if (shader_program_ != 0U) {
        glDeleteProgram(shader_program_);
    }
    if (vbo_ != 0U) {
        glDeleteBuffers(1, &vbo_);
    }
    if (vao_ != 0U) {
        glDeleteVertexArrays(1, &vao_);
    }
}

void HeartRendererGL::resize(int width, int height) {
    viewport_width_ = std::max(width, 1);
    viewport_height_ = std::max(height, 1);
}

void HeartRendererGL::render(const std::vector<HeartParticle>& particles, const HeartConfig& config, float elapsed_seconds) const {
    if (!initialize_if_needed()) {
        return;
    }

    glViewport(0, 0, viewport_width_, viewport_height_);
    glClearColor(config.background_color.r, config.background_color.g, config.background_color.b, config.background_color.a);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    std::vector<Vertex> fill_vertices;
    std::vector<Vertex> outline_vertices;
    std::vector<Vertex> rain_vertices;

    fill_vertices.reserve(particles.size() * static_cast<std::size_t>(kHeartCurveSteps) * 3U);
    outline_vertices.reserve(particles.size() * static_cast<std::size_t>(kHeartCurveSteps) * 2U);

    for (const auto& particle : particles) {
        const float pulse = pulse_scale_for_time(elapsed_seconds, particle.pulse);
        append_heart_fill_triangles(particle, pulse, fill_vertices);
        append_heart_outline_segments(particle, pulse, outline_vertices);
    }

    upload_and_draw(GL_TRIANGLES, fill_vertices);
    upload_and_draw(GL_LINES, outline_vertices);

    if (config.motion_mode == MotionMode::Rain) {
        append_rain_overlay(rain_vertices);
        upload_and_draw(GL_LINES, rain_vertices);
    }
}

bool HeartRendererGL::initialize_if_needed() const {
    if (initialized_) {
        return true;
    }

    if (!initialize_program()) {
        return false;
    }

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

    const int position_location = glGetAttribLocation(shader_program_, "aPosition");
    const int color_location = glGetAttribLocation(shader_program_, "aColor");
    if (position_location < 0 || color_location < 0) {
        return false;
    }

    glEnableVertexAttribArray(static_cast<unsigned int>(position_location));
    glVertexAttribPointer(static_cast<unsigned int>(position_location), 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, x)));

    glEnableVertexAttribArray(static_cast<unsigned int>(color_location));
    glVertexAttribPointer(static_cast<unsigned int>(color_location), 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, r)));

    viewport_uniform_ = glGetUniformLocation(shader_program_, "uViewport");
    initialized_ = viewport_uniform_ >= 0;
    return initialized_;
}

bool HeartRendererGL::initialize_program() const {
    const unsigned int vertex_shader = compile_shader(GL_VERTEX_SHADER, kVertexShaderSource);
    if (vertex_shader == 0U) {
        return false;
    }

    const unsigned int fragment_shader = compile_shader(GL_FRAGMENT_SHADER, kFragmentShaderSource);
    if (fragment_shader == 0U) {
        glDeleteShader(vertex_shader);
        return false;
    }

    shader_program_ = glCreateProgram();
    glAttachShader(shader_program_, vertex_shader);
    glAttachShader(shader_program_, fragment_shader);
    glLinkProgram(shader_program_);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    int link_status = 0;
    glGetProgramiv(shader_program_, GL_LINK_STATUS, &link_status);
    if (link_status == GL_FALSE) {
        glDeleteProgram(shader_program_);
        shader_program_ = 0;
        return false;
    }

    return true;
}

void HeartRendererGL::append_heart_fill_triangles(const HeartParticle& particle, float pulse_scale,
                                                  std::vector<Vertex>& out_vertices) const {
    const float scale = particle.size * pulse_scale;
    const float radians = particle.rotation_degrees * (kPi / 180.0f);

    float center_local_x = 0.0f;
    float center_local_y = kHeartAnchorY;
    rotate_point(center_local_x * scale, center_local_y * scale, radians, &center_local_x, &center_local_y);

    const Vertex center = {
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
        out_vertices.push_back(Vertex{particle.position.x + x0, particle.position.y + y0, particle.color.r, particle.color.g,
                                      particle.color.b, particle.color.a});
        out_vertices.push_back(Vertex{particle.position.x + x1, particle.position.y + y1, particle.color.r, particle.color.g,
                                      particle.color.b, particle.color.a});
    }
}

void HeartRendererGL::append_heart_outline_segments(const HeartParticle& particle, float pulse_scale,
                                                    std::vector<Vertex>& out_vertices) const {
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

        out_vertices.push_back(Vertex{particle.position.x + x0, particle.position.y + y0, 1.0f, 1.0f, 1.0f, alpha});
        out_vertices.push_back(Vertex{particle.position.x + x1, particle.position.y + y1, 1.0f, 1.0f, 1.0f, alpha});
    }
}

void HeartRendererGL::append_rain_overlay(std::vector<Vertex>& out_vertices) const {
    out_vertices.reserve(static_cast<std::size_t>(viewport_width_ / kRainLineSpacingPixels + 2) * 2U);
    for (int x = 0; x < viewport_width_; x += kRainLineSpacingPixels) {
        out_vertices.push_back(Vertex{static_cast<float>(x), static_cast<float>(viewport_height_), 1.0f, 1.0f, 1.0f, kRainLineAlpha});
        out_vertices.push_back(Vertex{static_cast<float>(x + kRainLineDriftPixels), 0.0f, 1.0f, 1.0f, 1.0f, kRainLineAlpha});
    }
}

void HeartRendererGL::upload_and_draw(unsigned int mode, const std::vector<Vertex>& vertices) const {
    if (vertices.empty()) {
        return;
    }

    glUseProgram(shader_program_);
    glUniform2f(viewport_uniform_, static_cast<float>(viewport_width_), static_cast<float>(viewport_height_));

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(mode, 0, static_cast<int>(vertices.size()));
}

void HeartRendererGL::to_heart_local(float angle_radians, float* x, float* y) {
    *x = kHeartXNumerator * std::pow(std::sin(angle_radians), kHeartXExponent) / kHeartShapeDenominator;
    *y = (kHeartYCos1Coeff * std::cos(angle_radians) - kHeartYCos2Coeff * std::cos(2.0f * angle_radians) -
          kHeartYCos3Coeff * std::cos(3.0f * angle_radians) - kHeartYCos4Coeff * std::cos(4.0f * angle_radians)) /
         kHeartShapeDenominator;
}

void HeartRendererGL::rotate_point(float in_x, float in_y, float radians, float* out_x, float* out_y) {
    const float cos_r = std::cos(radians);
    const float sin_r = std::sin(radians);
    *out_x = (in_x * cos_r) - (in_y * sin_r);
    *out_y = (in_x * sin_r) + (in_y * cos_r);
}

float HeartRendererGL::pulse_scale_for_time(float elapsed_seconds, float particle_pulse) {
    const float global_scale = kGlobalPulseBase + kGlobalPulseAmplitude * std::sin(elapsed_seconds * kGlobalPulseFrequency);
    return global_scale + kParticlePulseAmplitude * std::sin(elapsed_seconds + particle_pulse);
}

#endif

}  // namespace heart_a_mari
