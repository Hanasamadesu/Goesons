#include "renderer.h"
#include "math3d.h"

#include <android/log.h>
#include <cstddef>
#include <string>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MyGame", __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MyGame", __VA_ARGS__)

namespace {

constexpr float kPi = 3.14159265359f;

struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b;
};

constexpr Vertex kCubeVertices[] = {
    // Front (+Z) - coral red
    {-0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.95f, 0.36f, 0.34f},
    { 0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.95f, 0.36f, 0.34f},
    { 0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.95f, 0.36f, 0.34f},
    {-0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.95f, 0.36f, 0.34f},

    // Back (-Z) - amber
    { 0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.96f, 0.72f, 0.26f},
    {-0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.96f, 0.72f, 0.26f},
    {-0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.96f, 0.72f, 0.26f},
    { 0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.96f, 0.72f, 0.26f},

    // Right (+X) - emerald
    { 0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.24f, 0.80f, 0.52f},
    { 0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.24f, 0.80f, 0.52f},
    { 0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.24f, 0.80f, 0.52f},
    { 0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.24f, 0.80f, 0.52f},

    // Left (-X) - sky blue
    {-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.26f, 0.64f, 0.96f},
    {-0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.26f, 0.64f, 0.96f},
    {-0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.26f, 0.64f, 0.96f},
    {-0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.26f, 0.64f, 0.96f},

    // Top (+Y) - lavender
    {-0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.67f, 0.49f, 0.95f},
    { 0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.67f, 0.49f, 0.95f},
    { 0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.67f, 0.49f, 0.95f},
    {-0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.67f, 0.49f, 0.95f},

    // Bottom (-Y) - teal
    {-0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.20f, 0.78f, 0.78f},
    { 0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.20f, 0.78f, 0.78f},
    { 0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.20f, 0.78f, 0.78f},
    {-0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.20f, 0.78f, 0.78f},

    // Floor - light grey
    {-3.0f, -1.1f,  3.0f,  0.0f,  1.0f,  0.0f,  0.72f, 0.72f, 0.76f},
    { 3.0f, -1.1f,  3.0f,  0.0f,  1.0f,  0.0f,  0.72f, 0.72f, 0.76f},
    { 3.0f, -1.1f, -3.0f,  0.0f,  1.0f,  0.0f,  0.72f, 0.72f, 0.76f},
    {-3.0f, -1.1f, -3.0f,  0.0f,  1.0f,  0.0f,  0.72f, 0.72f, 0.76f},
};

constexpr uint16_t kCubeIndices[] = {
     0,  1,  2,   0,  2,  3,  // Front
     4,  5,  6,   4,  6,  7,  // Back
     8,  9, 10,   8, 10, 11,  // Right
    12, 13, 14,  12, 14, 15,  // Left
    16, 17, 18,  16, 18, 19,  // Top
    20, 21, 22,  20, 22, 23,  // Bottom
    24, 25, 26,  24, 26, 27,  // Floor
};

}  // namespace

GLuint Renderer::compileShader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        std::string log(len > 0 ? len : 1, '\0');
        glGetShaderInfoLog(shader, len, nullptr, log.data());
        LOGE("Shader compile error: %s", log.c_str());
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint Renderer::createProgram(const char* vs_src, const char* fs_src) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vs_src);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fs_src);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);
        std::string log(len > 0 ? len : 1, '\0');
        glGetProgramInfoLog(program, len, nullptr, log.data());
        LOGE("Program link error: %s", log.c_str());
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

bool Renderer::init(AAssetManager* asset_manager) {
    destroy();
    asset_manager_ = asset_manager;

    // Shaders live in app/src/main/assets/
    const std::vector<uint8_t> vs = loadAsset("shader.vert");
    const std::vector<uint8_t> fs = loadAsset("shader.frag");
    if (vs.empty() || fs.empty()) return false;
    // The files aren't null-terminated, so copy them into strings
    program_ = createProgram(std::string(vs.begin(), vs.end()).c_str(),
                             std::string(fs.begin(), fs.end()).c_str());
    if (!program_) return false;

    u_mvp_ = glGetUniformLocation(program_, "uMVP");
    u_model_ = glGetUniformLocation(program_, "uModel");
    u_light_dir_ = glGetUniformLocation(program_, "uLightDir");
    u_cube_ = glGetUniformLocation(program_, "uCube");
    u_is_floor_ = glGetUniformLocation(program_, "uIsFloor");

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kCubeVertices), kCubeVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kCubeIndices), kCubeIndices, GL_STATIC_DRAW);

    constexpr GLsizei stride = sizeof(Vertex);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(Vertex, px)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(Vertex, nx)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(Vertex, r)));

    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glClearColor(0.08f, 0.09f, 0.12f, 1.0f);

    const char* gl_version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    LOGI("Renderer ready (GL: %s)", gl_version ? gl_version : "unknown");
    return true;
}

void Renderer::resize(int width, int height) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
    glViewport(0, 0, width_, height_);
}

void Renderer::render(float yaw, float pitch) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!program_) return;

    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const math3d::Mat4 proj = math3d::perspective(60.0f * (kPi / 180.0f), aspect, 0.1f, 100.0f);
    // Look down a little so the floor is visible
    const math3d::Mat4 view = math3d::multiply(math3d::translate(0.0f, 0.0f, -3.5f),
                                               math3d::rotateX(0.45f));
    const math3d::Mat4 model = math3d::multiply(math3d::rotateY(yaw), math3d::rotateX(pitch));
    const math3d::Mat4 mvp = math3d::multiply(proj, math3d::multiply(view, model));

    glUseProgram(program_);
    glUniformMatrix4fv(u_mvp_, 1, GL_FALSE, mvp.m);
    glUniformMatrix4fv(u_model_, 1, GL_FALSE, model.m);
    glUniform3f(u_light_dir_, 0.4f, 0.8f, 0.6f);

    glBindVertexArray(vao_);
    glUniformMatrix4fv(u_cube_, 1, GL_FALSE, model.m);
    glUniform1i(u_is_floor_, 0);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, nullptr);

    // The floor doesn't rotate with the cube
    const math3d::Mat4 floor_mvp = math3d::multiply(proj, view);
    const math3d::Mat4 fixed = math3d::identity();
    glUniformMatrix4fv(u_mvp_, 1, GL_FALSE, floor_mvp.m);
    glUniformMatrix4fv(u_model_, 1, GL_FALSE, fixed.m);
    glUniform1i(u_is_floor_, 1);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT,
                   reinterpret_cast<const void*>(36 * sizeof(uint16_t)));
    glBindVertexArray(0);
}

void Renderer::destroy() {
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (program_) glDeleteProgram(program_);
    ebo_ = 0;
    vbo_ = 0;
    vao_ = 0;
    program_ = 0;
    u_mvp_ = -1;
    u_model_ = -1;
    u_light_dir_ = -1;
    u_cube_ = -1;
    u_is_floor_ = -1;
}

std::vector<uint8_t> Renderer::loadAsset(const char* path) const {
    if (!asset_manager_ || !path) return {};
    AAsset* asset = AAssetManager_open(asset_manager_, path, AASSET_MODE_BUFFER);
    if (!asset) {
        LOGE("Missing asset: %s", path);
        return {};
    }

    const int64_t length = AAsset_getLength64(asset);
    if (length <= 0) {
        AAsset_close(asset);
        return {};
    }

    std::vector<uint8_t> data(static_cast<size_t>(length));
    size_t offset = 0;
    while (offset < data.size()) {
        const int n = AAsset_read(asset, data.data() + offset, data.size() - offset);
        if (n <= 0) {
            AAsset_close(asset);
            return {};
        }
        offset += static_cast<size_t>(n);
    }

    AAsset_close(asset);
    return data;
}
