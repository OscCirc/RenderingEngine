#include "viewer.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    try
    {
        const std::string modelPath = argc > 1 ? argv[1] : (std::filesystem::path(OPENGL_PRACTICE_SOURCE_DIR)
            / "resources/models/demo/cube.obj").string();
        runModelViewer(modelPath);
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
