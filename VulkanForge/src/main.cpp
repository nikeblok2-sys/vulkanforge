#include "engine/Application.h"

#include <exception>
#include <iostream>

int main() {
    try {
        forge::Application app;
        app.run();
    } catch (const std::exception& exception) {
        std::cerr << "Fatal error: " << exception.what() << '\n';
        return 1;
    }

    return 0;
}
