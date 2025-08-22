#!/bin/bash

# ArbiZero Quick Setup Script
# This script helps you quickly set up and test the ArbiZero trading bot

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_title() {
    echo -e "${BLUE}================================${NC}"
    echo -e "${BLUE} ArbiZero Quick Setup${NC}"
    echo -e "${BLUE}================================${NC}"
    echo ""
}

PROJECT_DIR="/home/ubuntu/ArbiZero"

print_title

# Step 1: Check prerequisites
print_status "Step 1: Checking prerequisites..."

if [ ! -f "$PROJECT_DIR/build/arbizero" ]; then
    print_error "ArbiZero executable not found! Please build the project first."
    print_status "Run: cd $PROJECT_DIR && ./build.sh"
    exit 1
fi

if [ ! -f "$PROJECT_DIR/config.json" ]; then
    print_error "Configuration file not found!"
    exit 1
fi

if [ ! -f "$PROJECT_DIR/auth/zhou.api.txt" ] || [ ! -f "$PROJECT_DIR/auth/zhou.prv.txt" ]; then
    print_warning "API key files not found in auth/ directory"
    print_status "Make sure you have zhou.api.txt and zhou.prv.txt in the auth/ directory"
fi

# Step 2: Create logs directory
print_status "Step 2: Creating logs directory..."
mkdir -p "$PROJECT_DIR/logs"

# Step 3: Test run (optional)
echo ""
read -p "Do you want to test the program before installing the service? (y/n): " test_run

if [[ $test_run =~ ^[Yy]$ ]]; then
    print_status "Step 3: Testing ArbiZero..."
    print_status "Running ArbiZero for 10 seconds..."
    cd "$PROJECT_DIR"
    timeout 10s ./build/arbizero || true
    echo ""
    print_status "Test completed. Check the output above for any errors."
fi

# Step 4: Choose service to install
echo ""
echo "Which service would you like to install?"
echo "1) arbizero (main version)"
echo "2) arbizero-modular (modular version)"  
echo "3) both services"
read -p "Enter your choice (1-3): " choice

case $choice in
    1)
        service_choice="arbizero"
        ;;
    2)
        service_choice="arbizero-modular"
        ;;
    3)
        service_choice="both"
        ;;
    *)
        print_error "Invalid choice!"
        exit 1
        ;;
esac

# Step 5: Install service
print_status "Step 4: Installing systemd service..."
./install_service.sh "$service_choice"

# Step 6: Choose whether to start immediately
echo ""
read -p "Do you want to start the service now? (y/n): " start_now

if [[ $start_now =~ ^[Yy]$ ]]; then
    if [ "$service_choice" = "both" ]; then
        echo "Which service to start?"
        echo "1) arbizero"
        echo "2) arbizero-modular"
        read -p "Enter your choice (1-2): " start_choice
        case $start_choice in
            1) service_to_start="arbizero" ;;
            2) service_to_start="arbizero-modular" ;;
            *) print_error "Invalid choice!"; exit 1 ;;
        esac
    else
        service_to_start="$service_choice"
    fi
    
    print_status "Starting $service_to_start service..."
    ./manage_service.sh "$service_to_start" start
fi

# Step 7: Show next steps
echo ""
print_status "Setup completed successfully!"
print_status ""
print_status "Next steps:"
print_status "1. Monitor logs: ./manage_service.sh [service-name] follow"
print_status "2. Check status: ./manage_service.sh [service-name] status"
print_status "3. Stop service: ./manage_service.sh [service-name] stop"
print_status "4. Restart service: ./manage_service.sh [service-name] restart"
print_status ""
print_status "For help: ./manage_service.sh"
print_status ""
print_warning "Important: Make sure your API keys are valid and trading mode is set correctly!"
print_warning "Check config.json trading_mode setting (test/live)"
