#include "core/pipeline/file_tree.hpp"
#include <doctest/doctest.h>

TEST_CASE("BuildFileTree groups the names by folder")
{
    const std::vector<std::string> names {"a.png", "sub/b.png", "sub/deep/c.png", "sub/deep/d.png", "z/e.png"};

    const auto tree {pixelpack::BuildFileTree(names)};

    CHECK(tree.files == std::vector<std::string> {"a.png"});
    REQUIRE(tree.folders.size() == 2);
    CHECK(tree.folders[0].name == "sub");
    CHECK(tree.folders[0].files == std::vector<std::string> {"b.png"});
    REQUIRE(tree.folders[0].folders.size() == 1);
    CHECK(tree.folders[0].folders[0].name == "deep");
    CHECK(tree.folders[0].folders[0].files == std::vector<std::string> {"c.png", "d.png"});
    CHECK(tree.folders[1].name == "z");
}

TEST_CASE("BuildFileTree of no names is empty")
{
    const auto tree {pixelpack::BuildFileTree({})};

    CHECK(tree.files.empty());
    CHECK(tree.folders.empty());
}
