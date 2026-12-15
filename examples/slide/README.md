# Sliding contact

From the repository root run `./examples/slide/run.sh` with a C++17 compiler installed. The script copies one header and one translation unit to a new temporary directory, builds there and runs it. The path of an alternative motion module may be passed as the first argument.

For a persistent project copy `native/motion/contact.hpp` beside `main.cpp`. Then compile with `c++ -std=c++17 -O2 main.cpp -o slide` or use CMake. There are no engine, art, rules, menu or combat dependencies. The process exits after checking 600 steps.
