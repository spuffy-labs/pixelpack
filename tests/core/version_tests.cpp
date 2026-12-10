#include "core/version.hpp"
#include <doctest/doctest.h>

TEST_CASE("GetVersion returns a non-empty version")
{
    CHECK_FALSE(pixelpack::GetVersion().empty());
}
