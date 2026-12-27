#include "gui/platform/release_feed.hpp"
#include "core/version.hpp"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#include <memory>
#else
#include <sys/wait.h>
#include <cstdio>
#endif
#include <array>
#include <format>

namespace pixelpack::gui
{
    namespace
    {
        constexpr std::size_t kChunkSize {4096};
        constexpr auto kUnreachable {"Cannot reach GitHub"};
        constexpr auto kRefused {"GitHub refused the request"};

#ifdef _WIN32
        constexpr auto kHost {L"api.github.com"};
        constexpr auto kPath {L"/repos/spuffy-labs/pixelpack/releases/latest"};
        constexpr auto kConnectTimeout {5000};
        constexpr auto kTransferTimeout {10000};

        struct HandleCloser
        {
            void operator () (void *const handle) const noexcept
            {
                WinHttpCloseHandle(handle);
            }
        };

        using Handle = std::unique_ptr<void, HandleCloser>;

        [[nodiscard]] DWORD ReadStatusCode(const Handle &request) noexcept
        {
            DWORD code {0};
            DWORD size {sizeof(code)};
            WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX);
            return code;
        }

        [[nodiscard]] std::expected<std::string, std::string> ReadBody(const Handle &request)
        {
            std::array<char, kChunkSize> chunk {};
            std::string body {};
            DWORD count {0};

            do
            {
                if (!WinHttpReadData(request.get(), chunk.data(), static_cast<DWORD>(chunk.size()), &count))
                {
                    return std::unexpected {kUnreachable};
                }

                body.append(chunk.data(), count);
            }
            while (count > 0);

            return body;
        }
#else
        constexpr auto kUrl {"https://api.github.com/repos/spuffy-labs/pixelpack/releases/latest"};
        constexpr auto kHttpErrorExit {22};
        constexpr auto kNotFoundExit {127};

        [[nodiscard]] const char *DescribeFailure(const int exitCode) noexcept
        {
            switch (exitCode)
            {
            case kHttpErrorExit: return kRefused;
            case kNotFoundExit: return "Install curl to check for updates";
            default: return kUnreachable;
            }
        }
#endif
    }

    std::expected<std::string, std::string> FetchLatestRelease()
    {
#ifdef _WIN32
        const auto version {GetVersion()};
        const auto agent {std::format(L"PixelPack/{}", std::wstring {version.begin(), version.end()})};
        const Handle session {WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};

        if (!session || !WinHttpSetTimeouts(session.get(), kConnectTimeout, kConnectTimeout, kTransferTimeout, kTransferTimeout))
        {
            return std::unexpected {kUnreachable};
        }

        const Handle connection {WinHttpConnect(session.get(), kHost, INTERNET_DEFAULT_HTTPS_PORT, 0)};

        if (!connection)
        {
            return std::unexpected {kUnreachable};
        }

        const Handle request {WinHttpOpenRequest(connection.get(), L"GET", kPath, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)};

        if (!request || !WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(request.get(), nullptr))
        {
            return std::unexpected {kUnreachable};
        }

        if (ReadStatusCode(request) != HTTP_STATUS_OK)
        {
            return std::unexpected {kRefused};
        }

        return ReadBody(request);
#else
        const auto command {std::format("curl -fsSL --proto '=https' --connect-timeout 5 --max-time 10 -A 'PixelPack/{}' '{}' 2>/dev/null", GetVersion(), kUrl)};
        auto *const pipe {popen(command.c_str(), "re")};

        if (!pipe)
        {
            return std::unexpected {kUnreachable};
        }

        std::array<char, kChunkSize> chunk {};
        std::string body {};

        while (const auto count {std::fread(chunk.data(), 1, chunk.size(), pipe)})
        {
            body.append(chunk.data(), count);
        }

        const auto status {pclose(pipe)};

        if (status != 0)
        {
            return std::unexpected {DescribeFailure(WIFEXITED(status) ? WEXITSTATUS(status) : status)};
        }

        return body;
#endif
    }
}
