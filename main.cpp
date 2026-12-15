#include "window.h"

#include <exception>
#include <iostream>

int main(int, char** argv) {
    try {
        Window window;
        return window.run(argv[0]);
    } catch (const std::exception& error) {
        std::cerr << "application error: " << error.what() << '\n';
        return 1;
    }
}
