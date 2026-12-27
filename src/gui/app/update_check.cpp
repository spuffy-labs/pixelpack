#include "gui/app/update_check.hpp"
#include "core/version.hpp"
#include "gui/platform/release_feed.hpp"
#include <chrono>
#include <thread>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] std::expected<std::string, std::string> FetchLatestVersion()
        {
            return FetchLatestRelease().and_then(ParseReleaseVersion);
        }
    }

    UpdateStatus UpdateCheck::GetStatus() const noexcept
    {
        return status;
    }

    const std::string &UpdateCheck::GetLatestVersion() const noexcept
    {
        return latestVersion;
    }

    const std::string &UpdateCheck::GetError() const noexcept
    {
        return error;
    }

    void UpdateCheck::Start()
    {
        if (job.valid())
        {
            return;
        }

        std::packaged_task<std::expected<std::string, std::string>()> task {FetchLatestVersion};
        job = task.get_future();
        status = UpdateStatus::checking;
        std::thread {std::move(task)}.detach();
    }

    void UpdateCheck::Update()
    {
        using namespace std::chrono_literals;

        if (!job.valid() || job.wait_for(0s) != std::future_status::ready)
        {
            return;
        }

        auto result {job.get()};

        if (!result)
        {
            error = std::move(result.error());
            status = UpdateStatus::failed;
            return;
        }

        latestVersion = std::move(*result);
        status = IsNewerVersion(latestVersion, GetVersion()) ? UpdateStatus::available : UpdateStatus::current;
    }
}
