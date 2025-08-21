#!/bin/bash

# ArbiZero Modular Build Script
echo "=== ArbiZero Modular Framework Build Script ==="

# Check if build directory exists, create if not
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

if [ $? -ne 0 ]; then
    echo "❌ CMake configuration failed!"
    exit 1
fi

echo "Building project..."
make -j$(nproc)

if [ $? -ne 0 ]; then
    echo "❌ Build failed!"
    exit 1
fi

echo "✅ Build completed successfully!"
echo ""
echo "Available executables:"
echo "  - arbizero (legacy version)"  
echo "  - arbizero_modular (new modular framework)"
echo ""
echo "To run the modular version:"
echo "  ./arbizero_modular --config ../config_modular.json --interactive"
echo ""
echo "To test connectivity:"
echo "  ./arbizero_modular --config ../config_modular.json --test-only"
