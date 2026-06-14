#include <iostream>

#include "app/ImageLabApp.h"

int main() {
    imagelab::ImageLabApp app;
    app.run(std::cin, std::cout);
    return 0;
}
