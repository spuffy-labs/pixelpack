#define GLAD_GL_IMPLEMENTATION
#include "gui/platform/gl_texture.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>

namespace pixelpack::gui
{
    GlTexture::~GlTexture()
    {
        if (id != 0)
        {
            glDeleteTextures(1, &id);
        }
    }

    unsigned int GlTexture::GetId() const noexcept
    {
        return id;
    }

    bool GlTexture::Upload(const Image &image, const Wrap wrap)
    {
        GLint maxSize {0};
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);

        if (image.w > maxSize || image.h > maxSize)
        {
            return false;
        }

        if (id == 0)
        {
            glGenTextures(1, &id);
        }

        const auto mode {wrap == Wrap::mirroredRepeat ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE};

        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, mode);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, mode);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image.w, image.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
        return true;
    }

    bool LoadOpenGl()
    {
        return gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)) != 0;
    }
}
