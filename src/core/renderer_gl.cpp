#include "heart_a_mari/renderer_gl.hpp"

#if !defined(__APPLE__)
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#include <algorithm>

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

#else

namespace {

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

    const FrameMesh frame_mesh = build_frame_mesh(particles, config, viewport_width_, viewport_height_, elapsed_seconds);
    upload_and_draw(GL_TRIANGLES, frame_mesh.triangle_vertices);
    upload_and_draw(GL_LINES, frame_mesh.line_vertices);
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
    glVertexAttribPointer(static_cast<unsigned int>(position_location), 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex),
                          reinterpret_cast<const void*>(offsetof(MeshVertex, x)));

    glEnableVertexAttribArray(static_cast<unsigned int>(color_location));
    glVertexAttribPointer(static_cast<unsigned int>(color_location), 4, GL_FLOAT, GL_FALSE, sizeof(MeshVertex),
                          reinterpret_cast<const void*>(offsetof(MeshVertex, r)));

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

void HeartRendererGL::upload_and_draw(unsigned int mode, const std::vector<MeshVertex>& vertices) const {
    if (vertices.empty()) {
        return;
    }

    glUseProgram(shader_program_);
    glUniform2f(viewport_uniform_, static_cast<float>(viewport_width_), static_cast<float>(viewport_height_));

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(MeshVertex)), vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(mode, 0, static_cast<int>(vertices.size()));
}

#endif

}  // namespace heart_a_mari
