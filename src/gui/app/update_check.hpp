#pragma once

#include <expected>
#include <future>
#include <string>

namespace pixelpack::gui
{
    enum class UpdateStatus
    {
        idle,
        checking,
        current,
        available,
        failed
    };

    class UpdateCheck
    {
    public:

        [[nodiscard]] UpdateStatus GetStatus() const noexcept;
        [[nodiscard]] const std::string &GetLatestVersion() const noexcept;
        [[nodiscard]] const std::string &GetError() const noexcept;
        void Start();
        void Update();

    private:

        UpdateStatus status {UpdateStatus::idle};
        std::string latestVersion {};
        std::string error {};
        std::future<std::expected<std::string, std::string>> job {};
    };
}
