#!/bin/bash

# ArbiZero Build Script

echo "=== Building ArbiZero Trading Bot ==="

# Check if required dependencies are installed
check_dependency() {
    if ! command -v $1 &> /dev/null; then
        echo "Error: $1 is not installed. Please install it first."
        exit 1
    fi
}

echo "Checking dependencies..."
check_dependency "cmake"
check_dependency "g++"
check_dependency "pkg-config"

# Check for required libraries
echo "Checking required libraries..."

# Check for libcurl
if ! pkg-config --exists libcurl; then
    echo "Error: libcurl-dev is not installed. Please install it:"
    echo "  sudo apt-get install libcurl4-openssl-dev"
    exit 1
fi

# Check for OpenSSL
if ! pkg-config --exists openssl; then
    echo "Error: OpenSSL development libraries are not installed. Please install them:"
    echo "  sudo apt-get install libssl-dev"
    exit 1
fi

# Check for jsoncpp
if ! pkg-config --exists jsoncpp; then
    echo "Warning: jsoncpp not found. Attempting to install..."
    sudo apt-get update
    sudo apt-get install -y libjsoncpp-dev
fi

# Create build directory
echo "Creating build directory..."
mkdir -p build
cd build

# Configure with CMake
echo "Configuring build with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

if [ $? -ne 0 ]; then
    echo "Error: CMake configuration failed"
    exit 1
fi

# Build the project
echo "Building project..."
make -j$(nproc)

if [ $? -ne 0 ]; then
    echo "Error: Build failed"
    exit 1
fi

echo "=== Build completed successfully! ==="
echo "Executable created: ./build/arbizero"
echo ""
echo "Before running the bot:"
echo "1. Update auth/zhou.api.txt with your Binance API key"
echo "2. Update auth/zhou.prv.txt with your Binance secret key"
echo ""
echo "To run the bot:"
echo "  ./build/arbizero --test-only    (test connectivity)"
echo "  ./build/arbizero                (start trading)"
