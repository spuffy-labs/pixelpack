#include "cli/run.hpp"
#include <iostream>
#include <string>
#include <vector>

int main(const int argc, char **const argv)
{
    const std::vector<std::string> arguments {argc > 0 ? argv + 1 : argv, argv + argc};
    return pixelpack::cli::Run(arguments, std::cout, std::cerr);
}
