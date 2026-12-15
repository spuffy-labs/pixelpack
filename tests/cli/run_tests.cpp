#include "cli/run.hpp"
#include "core/version.hpp"
#include "support/pipeline_fixtures.hpp"
#include <nlohmann/json.hpp>
#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    using pixelpack::test::ReadText;
    using pixelpack::test::TempDir;
    using pixelpack::test::WriteSampleSprites;
    using pixelpack::test::WriteSprite;
    using pixelpack::test::WriteText;

    struct CliResult
    {
        int code {0};
        std::string out {};
        std::string err {};
    };

    struct InvalidCase
    {
        std::vector<std::string> options {};
        std::string message {};
    };

    [[nodiscard]] CliResult RunCli(const std::vector<std::string> &arguments)
    {
        std::ostringstream out {};
        std::ostringstream err {};
        const auto code {pixelpack::cli::Run(arguments, out, err)};
        return {.code = code, .out = out.str(), .err = err.str()};
    }

    [[nodiscard]] std::vector<std::string> MakePackArguments(const std::filesystem::path &input, const std::filesystem::path &output, const std::vector<std::string> &options = {})
    {
        std::vector<std::string> arguments {"pack", input.string(), "-o", output.string()};
        arguments.insert(arguments.end(), options.begin(), options.end());
        return arguments;
    }
}

TEST_CASE("The version flag prints the version")
{
    const auto result {RunCli({"--version"})};
    CHECK(result.code == 0);
    CHECK(result.out == std::string {pixelpack::GetVersion()} + "\n");
    CHECK(result.err.empty());
}

TEST_CASE("Help lists the options of the pack command")
{
    const auto result {RunCli({"pack", "--help"})};
    CHECK(result.code == 0);
    CHECK(result.out.contains("--max-size"));
    CHECK(result.out.contains("--nine-slice"));
    CHECK(result.err.empty());
}

TEST_CASE("A missing command is an error")
{
    const auto result {RunCli({})};
    CHECK(result.code != 0);
    CHECK(result.err.contains("A subcommand is required"));
    CHECK(result.out.empty());
}

TEST_CASE("Pack writes the atlas and the data file")
{
    const TempDir dir {"pixelpack-cli-pack"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto result {RunCli(MakePackArguments(dir.GetPath() / "in", dir.GetPath() / "out" / "atlas"))};
    CHECK(result.code == 0);
    CHECK(result.out.contains("Packed 2 sprites (0 stacked) into 1 atlas(es)"));
    CHECK(result.err.empty());
    CHECK(std::filesystem::exists(dir.GetPath() / "out" / "atlas.png"));
    CHECK(std::filesystem::exists(dir.GetPath() / "out" / "atlas.json"));
}

TEST_CASE("Pack disables sprites and reports them")
{
    const TempDir dir {"pixelpack-cli-disable"};
    const auto input {dir.GetPath() / "in"};
    WriteSampleSprites(input);

    const auto placeholder {RunCli(MakePackArguments(input, dir.GetPath() / "out" / "atlas", {"--disable", (input / "sub").string()}))};
    CHECK(placeholder.code == 0);
    CHECK(placeholder.out.contains("Packed 1 sprites (0 stacked, 1 disabled) into 1 atlas(es)"));
    CHECK(ReadText(dir.GetPath() / "out" / "atlas.json").contains("\"placeholder\": true"));

    const auto removed {RunCli(MakePackArguments(input, dir.GetPath() / "out" / "atlas", {"--disable", (input / "sub").string(), "--disabled-mode", "remove"}))};
    CHECK(removed.code == 0);
    CHECK(removed.out.contains("Packed 1 sprites (0 stacked, 1 disabled) into 1 atlas(es)"));
    CHECK_FALSE(ReadText(dir.GetPath() / "out" / "atlas.json").contains("b.PNG"));
}

TEST_CASE("Pack without a smart folder fails")
{
    const TempDir dir {"pixelpack-cli-no-input"};
    const auto result {RunCli({"pack", "-o", (dir.GetPath() / "atlas").string()})};
    CHECK(result.code == 1);
    CHECK(result.err.contains("no smart folder specified"));
    CHECK(result.out.empty());
}

TEST_CASE("A smart folder that does not exist is rejected")
{
    const TempDir dir {"pixelpack-cli-missing-folder"};
    const auto result {RunCli({"pack", (dir.GetPath() / "missing").string()})};
    CHECK(result.code != 0);
    CHECK(result.err.contains("Directory does not exist"));
}

TEST_CASE("Unknown options and out-of-range numbers are rejected")
{
    const TempDir dir {"pixelpack-cli-invalid-options"};
    WriteSampleSprites(dir.GetPath() / "in");

    const std::vector<InvalidCase> cases
    {
        {.options = {"--nope"}, .message = "--nope"},
        {.options = {"--scale", "200"}, .message = "not in range"},
        {.options = {"--max-size", "0"}, .message = "--max-size"},
        {.options = {"--extrude", "1000"}, .message = "not in range"}
    };

    for (const auto &invalid : cases)
    {
        CAPTURE(invalid.options.front());

        const auto result {RunCli(MakePackArguments(dir.GetPath() / "in", dir.GetPath() / "atlas", invalid.options))};
        CHECK(result.code != 0);
        CHECK(result.err.contains(invalid.message));
        CHECK_FALSE(std::filesystem::exists(dir.GetPath() / "atlas.png"));
    }
}

TEST_CASE("Invalid names and rules report the offending value")
{
    const TempDir dir {"pixelpack-cli-invalid-values"};
    WriteSampleSprites(dir.GetPath() / "in");

    const std::vector<InvalidCase> cases
    {
        {.options = {"--format", "xyz"}, .message = "unknown format 'xyz'"},
        {.options = {"--data-format", "xyz"}, .message = "xyz"},
        {.options = {"--texture-format", "xyz"}, .message = "xyz"},
        {.options = {"--placing-method", "xyz"}, .message = "xyz"},
        {.options = {"--sprite-scale", "a.png"}, .message = "invalid sprite scale 'a.png'"},
        {.options = {"--sprite-scale", "a.png=2"}, .message = "a.png=2"},
        {.options = {"--nine-slice", "a.png=1,2"}, .message = "invalid 9-slice 'a.png=1,2'"},
        {.options = {"--nine-slice", "a.png=-1,0,0,0"}, .message = "cannot be negative"}
    };

    for (const auto &invalid : cases)
    {
        CAPTURE(invalid.options.front());
        CAPTURE(invalid.options.back());

        const auto result {RunCli(MakePackArguments(dir.GetPath() / "in", dir.GetPath() / "atlas", invalid.options))};
        CHECK(result.code == 1);
        CHECK(result.err.starts_with("error: "));
        CHECK(result.err.contains(invalid.message));
        CHECK(result.out.empty());
    }
}

TEST_CASE("A sprite larger than the atlas is reported")
{
    const TempDir dir {"pixelpack-cli-too-big"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto result {RunCli(MakePackArguments(dir.GetPath() / "in", dir.GetPath() / "atlas", {"--max-size", "4"}))};
    CHECK(result.code == 1);
    CHECK(result.err.contains("exceeds the atlas size"));
    CHECK(result.out.empty());
}

TEST_CASE("Command-line options override the project file")
{
    const TempDir dir {"pixelpack-cli-project"};
    WriteSampleSprites(dir.GetPath() / "in");
    const auto project {dir.GetPath() / "hero.pixp"};
    WriteText(project, "smart-folders = [\"in\"]\noutput = \"out/atlas\"\nformat = \"hash\"\n");

    const auto fromProject {RunCli({"pack", "-p", project.string()})};
    REQUIRE(fromProject.code == 0);
    CHECK(nlohmann::json::parse(ReadText(dir.GetPath() / "out" / "atlas.json"))["frames"].is_object());

    const auto overridden {RunCli({"pack", "-p", project.string(), "--format", "array"})};
    REQUIRE(overridden.code == 0);
    CHECK(nlohmann::json::parse(ReadText(dir.GetPath() / "out" / "atlas.json"))["frames"].is_array());
}

TEST_CASE("A project file that does not exist is rejected")
{
    const TempDir dir {"pixelpack-cli-missing-project"};
    const auto result {RunCli({"pack", "-p", (dir.GetPath() / "missing.pixp").string()})};
    CHECK(result.code != 0);
    CHECK(result.err.contains("File does not exist"));
}

TEST_CASE("A project file with an unknown key is rejected")
{
    const TempDir dir {"pixelpack-cli-unknown-key"};
    const auto project {dir.GetPath() / "hero.pixp"};
    WriteText(project, "input = \"in\"\n");

    const auto result {RunCli({"pack", "-p", project.string()})};

    CHECK(result.code == 1);
    CHECK(result.err.contains("unknown key 'input'"));
}

TEST_CASE("Sprite scale and 9-slice rules reach the data file")
{
    const TempDir dir {"pixelpack-cli-rules"};
    const auto input {dir.GetPath() / "in"};
    WriteSprite(input / "a.png", 16, 16, 10);
    WriteSprite(input / "b.png", 16, 16, 20);

    const auto result {RunCli(MakePackArguments(input, dir.GetPath() / "atlas", {"--format", "hash", "--sprite-scale", (input / "a.png").string() + "=0.5", "--nine-slice", (input / "b.png").string() + "=2,2,2,2"}))};
    REQUIRE(result.code == 0);

    const auto document = nlohmann::json::parse(ReadText(dir.GetPath() / "atlas.json"));
    const auto &frames {document["frames"]};
    CHECK(frames["a.png"]["scale"] == 0.5);
    CHECK(frames["a.png"]["sourceSize"]["w"] == 8);
    CHECK_FALSE(frames["b.png"].contains("scale"));
    CHECK(frames["b.png"]["nineSlice"]["borders"]["left"] == 2);
}

TEST_CASE("9-slice borders larger than the sprite are reported")
{
    const TempDir dir {"pixelpack-cli-oversized-slice"};
    const auto input {dir.GetPath() / "in"};
    WriteSprite(input / "a.png", 16, 16, 10);

    const auto result {RunCli(MakePackArguments(input, dir.GetPath() / "atlas", {"--nine-slice", (input / "a.png").string() + "=100,0,100,0"}))};
    CHECK(result.code == 1);
    CHECK(result.err.contains("the 9-slice borders do not fit in the 16x16 image"));
    CHECK(result.out.empty());
}

TEST_CASE("Multipack writes one file per atlas")
{
    const TempDir dir {"pixelpack-cli-multipack"};
    const auto input {dir.GetPath() / "in"};

    for (const std::uint8_t value : std::array<std::uint8_t, 3> {10, 20, 30})
    {
        WriteSprite(input / (std::to_string(value) + ".png"), 16, 16, value);
    }

    const auto result {RunCli(MakePackArguments(input, dir.GetPath() / "atlas", {"--multipack", "--max-size", "16"}))};
    REQUIRE(result.code == 0);
    CHECK(result.out.contains("into 3 atlas(es)"));

    for (const auto idx : {0, 1, 2})
    {
        CHECK(std::filesystem::exists(dir.GetPath() / ("atlas-" + std::to_string(idx) + ".png")));
    }
}
