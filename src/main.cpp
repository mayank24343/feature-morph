#include <exception>
#include <iostream>
#include <string>

#include "core/Application.h"

int main(int argc, char** argv) {
    const std::string imageAPath =
        (argc >= 2) ? argv[1] : "assets/images/sample.ppm";
    const std::string imageBPath =
        (argc >= 3) ? argv[2] : "assets/images/sample_b.ppm";

    try {
        morph::Application application(imageAPath, imageBPath);
        application.run();
    } catch (const std::exception& exception) {
        std::cerr << "Fatal error: " << exception.what() << '\n';
        return 1;
    }
    return 0;
}
