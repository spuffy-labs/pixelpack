#include "core/image/image.hpp"
#include "gui/app/application.hpp"
#include "gui/app/preferences.hpp"
#include "gui/assets/assets.hpp"
#include <array>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iostream>
#include <print>
#include <span>
#include <utility>
#include <vector>

namespace
{
    constexpr auto kGlVersionMajor {3};
    constexpr auto kGlVersionMinor {3};
    constexpr auto kGlslVersion {"#version 330 core"};
    constexpr auto kWindowWidth {1280};
    constexpr auto kWindowHeight {800};
    constexpr auto kMinWindowWidth {900};
    constexpr auto kMinWindowHeight {560};
    constexpr auto kClearColor {ImVec4 {0.95F, 0.93F, 0.89F, 1.0F}};

    [[nodiscard]] pixelpack::gui::Application *GetApplication(GLFWwindow *const window) noexcept
    {
        return static_cast<pixelpack::gui::Application *>(glfwGetWindowUserPointer(window));
    }

    void ResetCursor(GLFWwindow *const window) noexcept
    {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }

    void SetWindowIcon(GLFWwindow *const window)
    {
        const std::array<std::span<const std::uint8_t>, 3> sources
        {
            pixelpack::gui::assets::GetWindowIcon32(),
            pixelpack::gui::assets::GetWindowIcon64(),
            pixelpack::gui::assets::GetWindowIcon256(),
        };

        std::vector<pixelpack::Image> images {};
        std::vector<GLFWimage> icons {};
        images.reserve(sources.size());
        icons.reserve(sources.size());

        for (const auto &source : sources)
        {
            if (auto image {pixelpack::DecodeImage(source)})
            {
                images.push_back(std::move(*image));
                icons.push_back(GLFWimage {images.back().w, images.back().h, images.back().pixels.data()});
            }
        }

        glfwSetWindowIcon(window, static_cast<int>(icons.size()), icons.data());
    }

    void OnClose(GLFWwindow *const window)
    {
        if (!GetApplication(window)->RequestQuit())
        {
            glfwSetWindowShouldClose(window, GLFW_FALSE);
        }
    }

    void OnFocus(GLFWwindow *const window, const int isFocused)
    {
        if (isFocused)
        {
            ResetCursor(window);
            GetApplication(window)->OnFocus();
        }
    }

    void OnCursorEnter(GLFWwindow *const window, const int isEntered) noexcept
    {
        if (isEntered)
        {
            ResetCursor(window);
        }
    }

    void OnDrop(GLFWwindow *const window, const int count, const char **const paths)
    {
        std::vector<std::filesystem::path> dropped {};

        for (int idx {0}; idx < count; ++idx)
        {
            dropped.emplace_back(reinterpret_cast<const char8_t *>(paths[idx]));
        }

        GetApplication(window)->OnDrop(dropped);
    }

    void InitializeImGui(GLFWwindow *const window, pixelpack::gui::Application &app)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        auto &io {ImGui::GetIO()};
        io.IniFilename = nullptr;

        pixelpack::gui::ApplyTheme(pixelpack::gui::LoadPreferences().theme);
        glfwSetWindowUserPointer(window, &app);
        glfwSetDropCallback(window, OnDrop);
        glfwSetWindowCloseCallback(window, OnClose);
        glfwSetWindowFocusCallback(window, OnFocus);
        glfwSetCursorEnterCallback(window, OnCursorEnter);
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init(kGlslVersion);
    }

    void ShutdownImGui()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void UpdateWindow(GLFWwindow *const window, const pixelpack::gui::Application &app, std::string &title)
    {
        if (const auto current {app.GetWindowTitle()}; current != title)
        {
            title = current;
            glfwSetWindowTitle(window, title.c_str());
        }

        if (app.ShouldQuit())
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }

    void RenderFrame(GLFWwindow *const window)
    {
        auto w {0};
        auto h {0};
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(kClearColor.x, kClearColor.y, kClearColor.z, kClearColor.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    void RunLoop(GLFWwindow *const window)
    {
        pixelpack::gui::Application app {};
        std::string title {};

        InitializeImGui(window, app);

        while (!glfwWindowShouldClose(window))
        {
            glfwPollEvents();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            app.Draw();
            ImGui::Render();
            UpdateWindow(window, app, title);
            RenderFrame(window);
        }

        ShutdownImGui();
    }
}

int main()
{
    if (!glfwInit()) [[unlikely]]
    {
        std::println(std::cerr, "error: cannot initialize GLFW");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, kGlVersionMajor);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, kGlVersionMinor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    auto *const window {glfwCreateWindow(kWindowWidth, kWindowHeight, "PixelPack", nullptr, nullptr)};

    if (!window) [[unlikely]]
    {
        std::println(std::cerr, "error: cannot create a window with an OpenGL 3.3 context");
        glfwTerminate();
        return 1;
    }

    SetWindowIcon(window);
    glfwSetWindowSizeLimits(window, kMinWindowWidth, kMinWindowHeight, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!pixelpack::gui::LoadOpenGl()) [[unlikely]]
    {
        std::println(std::cerr, "error: cannot load OpenGL");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    RunLoop(window);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
