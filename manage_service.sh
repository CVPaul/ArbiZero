#!/bin/bash

# ArbiZero Service Management Script
# Usage: ./manage_service.sh [service_name] [action]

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

print_info() {
    echo -e "${BLUE}[DEBUG]${NC} $1"
}

show_usage() {
    echo "ArbiZero Service Manager"
    echo ""
    echo "Usage: $0 [service_name] [action]"
    echo ""
    echo "Services:"
    echo "  arbizero         - Main ArbiZero trading bot"
    echo "  arbizero-modular - Modular ArbiZero trading bot"
    echo ""
    echo "Actions:"
    echo "  start    - Start the service"
    echo "  stop     - Stop the service"
    echo "  restart  - Restart the service"
    echo "  status   - Show service status"
    echo "  logs     - Show recent logs"
    echo "  follow   - Follow live logs"
    echo "  enable   - Enable service on startup"
    echo "  disable  - Disable service on startup"
    echo "  install  - Install service files"
    echo ""
    echo "Examples:"
    echo "  $0 arbizero start"
    echo "  $0 arbizero-modular logs"
    echo "  $0 arbizero follow"
}

check_service_exists() {
    local service_name=$1
    if ! systemctl list-unit-files | grep -q "^${service_name}.service"; then
        print_error "Service $service_name is not installed!"
        print_status "Run: ./install_service.sh $service_name"
        return 1
    fi
    return 0
}

manage_service() {
    local service_name=$1
    local action=$2
    
    case "$action" in
        "start")
            print_status "Starting $service_name..."
            sudo systemctl start "$service_name"
            sudo systemctl status "$service_name" --no-pager -l
            ;;
        "stop")
            print_status "Stopping $service_name..."
            sudo systemctl stop "$service_name"
            sudo systemctl status "$service_name" --no-pager -l
            ;;
        "restart")
            print_status "Restarting $service_name..."
            sudo systemctl restart "$service_name"
            sudo systemctl status "$service_name" --no-pager -l
            ;;
        "status")
            print_status "Checking status of $service_name..."
            sudo systemctl status "$service_name" --no-pager -l
            ;;
        "logs")
            print_status "Showing recent logs for $service_name..."
            sudo journalctl -u "$service_name" --no-pager -n 50
            ;;
        "follow")
            print_status "Following live logs for $service_name (Ctrl+C to exit)..."
            sudo journalctl -u "$service_name" -f
            ;;
        "enable")
            print_status "Enabling $service_name on startup..."
            sudo systemctl enable "$service_name"
            print_status "$service_name will now start on boot"
            ;;
        "disable")
            print_status "Disabling $service_name on startup..."
            sudo systemctl disable "$service_name"
            print_status "$service_name will no longer start on boot"
            ;;
        "install")
            print_status "Installing $service_name..."
            ./install_service.sh "$service_name"
            ;;
        *)
            print_error "Unknown action: $action"
            show_usage
            exit 1
            ;;
    esac
}

# Parse command line arguments
if [ $# -lt 2 ]; then
    show_usage
    exit 1
fi

service_name=$1
action=$2

# Validate service name
case "$service_name" in
    "arbizero"|"arbizero-modular")
        # Valid service names
        ;;
    *)
        print_error "Invalid service name: $service_name"
        show_usage
        exit 1
        ;;
esac

# Check if service is installed (except for install action)
if [ "$action" != "install" ]; then
    if ! check_service_exists "$service_name"; then
        exit 1
    fi
fi

# Execute the action
manage_service "$service_name" "$action"
