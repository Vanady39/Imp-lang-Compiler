#include "runners/runner.h"

#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <source-file>\n";
        return 1;
    }

    return runSourceFile(argv[1], {}, IMP_RUNNER_OUTPUT, Stage::Codegen);
}
