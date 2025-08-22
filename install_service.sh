#!/bin/bash

# ArbiZero Systemd Service Installation Script
# Usage: ./install_service.sh [service_name]
# service_name can be: arbizero, arbizero-modular, or both

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

PROJECT_DIR="/home/ubuntu/ArbiZero"
SYSTEMD_DIR="/etc/systemd/system"

print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

install_service() {
    local service_name=$1
    local service_file="${PROJECT_DIR}/${service_name}.service"
    
    if [ ! -f "$service_file" ]; then
        print_error "Service file $service_file not found!"
        return 1
    fi
    
    print_status "Installing $service_name service..."
    
    # Copy service file to systemd directory
    sudo cp "$service_file" "$SYSTEMD_DIR/"
    
    # Set proper permissions
    sudo chmod 644 "$SYSTEMD_DIR/${service_name}.service"
    
    # Reload systemd daemon
    sudo systemctl daemon-reload
    
    # Enable service
    sudo systemctl enable "$service_name"
    
    print_status "$service_name service installed and enabled successfully!"
}

# Ensure logs directory exists
mkdir -p "$PROJECT_DIR/logs"

# Check if running as root
if [ "$EUID" -eq 0 ]; then
    print_warning "Running as root. Consider running as regular user with sudo."
fi

# Parse command line arguments
if [ $# -eq 0 ]; then
    echo "Usage: $0 [arbizero|arbizero-modular|both]"
    echo ""
    echo "Available services:"
    echo "  arbizero         - Install main ArbiZero service"
    echo "  arbizero-modular - Install modular ArbiZero service"
    echo "  both            - Install both services"
    exit 1
fi

case "$1" in
    "arbizero")
        install_service "arbizero"
        ;;
    "arbizero-modular")
        install_service "arbizero-modular"
        ;;
    "both")
        install_service "arbizero"
        install_service "arbizero-modular"
        ;;
    *)
        print_error "Unknown service: $1"
        print_status "Available options: arbizero, arbizero-modular, both"
        exit 1
        ;;
esac

print_status "Installation completed!"
print_status ""
print_status "Common commands:"
print_status "  Start service:    sudo systemctl start [service-name]"
print_status "  Stop service:     sudo systemctl stop [service-name]"
print_status "  Restart service:  sudo systemctl restart [service-name]"
print_status "  Check status:     sudo systemctl status [service-name]"
print_status "  View logs:        sudo journalctl -u [service-name] -f"
print_status "  Enable startup:   sudo systemctl enable [service-name]"
print_status "  Disable startup:  sudo systemctl disable [service-name]"
