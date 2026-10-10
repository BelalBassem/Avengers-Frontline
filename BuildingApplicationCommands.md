# Configure the project and generate build files.
cmake -S . -B build/cmake \
    -DCMAKE_PREFIX_PATH="$(brew --prefix glfw)"

# Compile and link all listed implementation files.
cmake --build build/cmake --parallel

# Run the executable.
./build/cmake/Template