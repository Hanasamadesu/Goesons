#pragma once

#include <GLES3/gl3.h>
#include <android/asset_manager.h>
#include <cstdint>
#include <vector>

class Renderer {
public:
    bool init(AAssetManager* asset_manager);
    void resize(int width, int height);
    void render(float yaw, float pitch);
    void destroy();

    // Helper for loading files placed under app/src/main/assets/
    std::vector<uint8_t> loadAsset(const char* path) const;

private:
    static GLuint compileShader(GLenum type, const char* src);
    static GLuint createProgram(const char* vs_src, const char* fs_src);

    AAssetManager* asset_manager_ = nullptr;
    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLint u_mvp_ = -1;
    GLint u_model_ = -1;
    GLint u_light_dir_ = -1;
    GLint u_cube_ = -1;
    GLint u_is_floor_ = -1;
    int width_ = 1;
    int height_ = 1;
};
