#!/bin/bash

# MicroEden Deployment Script
# Builds and flashes all controllers or individual controllers

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Script directory
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

echo -e "${BLUE}=== MicroEden Deployment Script ===${NC}"
echo "Project root: $PROJECT_ROOT"
echo ""

# Function to check if PlatformIO is installed
check_platformio() {
    if ! command -v pio &> /dev/null; then
        echo -e "${RED}ERROR: PlatformIO CLI not found${NC}"
        echo "Please install PlatformIO: https://platformio.org/install/cli"
        exit 1
    fi
    echo -e "${GREEN}✓ PlatformIO found${NC}"
}

# Function to build and upload a controller
deploy_controller() {
    local name=$1
    local dir=$2
    local env=$3

    echo ""
    echo -e "${BLUE}=== Deploying $name ===${NC}"
    echo "Directory: $dir"
    echo "Environment: $env"

    cd "$PROJECT_ROOT/$dir"

    echo -e "${YELLOW}Building...${NC}"
    if pio run -e "$env"; then
        echo -e "${GREEN}✓ Build successful${NC}"
    else
        echo -e "${RED}✗ Build failed${NC}"
        return 1
    fi

    echo -e "${YELLOW}Uploading...${NC}"
    if pio run -t upload -e "$env"; then
        echo -e "${GREEN}✓ Upload successful${NC}"
    else
        echo -e "${RED}✗ Upload failed${NC}"
        return 1
    fi

    echo -e "${GREEN}✓ $name deployed successfully${NC}"
}

# Function to open serial monitor
monitor_controller() {
    local name=$1
    local dir=$2
    local env=$3

    echo ""
    echo -e "${BLUE}=== Opening Serial Monitor for $name ===${NC}"
    echo "Press Ctrl+C to exit"
    echo ""

    cd "$PROJECT_ROOT/$dir"
    pio device monitor -e "$env"
}

# Show usage
show_usage() {
    echo "Usage: $0 [OPTION]"
    echo ""
    echo "Options:"
    echo "  all          Deploy all three controllers"
    echo "  main         Deploy main controller only"
    echo "  relay        Deploy relay controller only"
    echo "  remote       Deploy remote controller only"
    echo "  monitor-main     Open serial monitor for main controller"
    echo "  monitor-relay    Open serial monitor for relay controller"
    echo "  monitor-remote   Open serial monitor for remote controller"
    echo "  clean        Clean all build artifacts"
    echo "  help         Show this help message"
    echo ""
    echo "Examples:"
    echo "  $0 all                Deploy all controllers"
    echo "  $0 main               Deploy main controller"
    echo "  $0 monitor-relay      Monitor relay controller serial output"
}

# Main script
check_platformio

case "${1:-help}" in
    all)
        echo -e "${BLUE}Deploying all controllers...${NC}"
        deploy_controller "Main Controller" "main-controller" "freenove_esp32_s3_wroom"
        deploy_controller "Relay Controller" "relay-controller" "wt32-eth01"
        deploy_controller "Remote Controller" "remote-controller" "az-delivery-devkit-v4"
        echo ""
        echo -e "${GREEN}========================================${NC}"
        echo -e "${GREEN}✓ All controllers deployed successfully${NC}"
        echo -e "${GREEN}========================================${NC}"
        ;;

    main)
        deploy_controller "Main Controller" "main-controller" "freenove_esp32_s3_wroom"
        ;;

    relay)
        deploy_controller "Relay Controller" "relay-controller" "wt32-eth01"
        ;;

    remote)
        deploy_controller "Remote Controller" "remote-controller" "az-delivery-devkit-v4"
        ;;

    monitor-main)
        monitor_controller "Main Controller" "main-controller" "freenove_esp32_s3_wroom"
        ;;

    monitor-relay)
        monitor_controller "Relay Controller" "relay-controller" "wt32-eth01"
        ;;

    monitor-remote)
        monitor_controller "Remote Controller" "remote-controller" "az-delivery-devkit-v4"
        ;;

    clean)
        echo -e "${BLUE}Cleaning build artifacts...${NC}"
        cd "$PROJECT_ROOT/main-controller" && pio run -t clean
        cd "$PROJECT_ROOT/relay-controller" && pio run -t clean
        cd "$PROJECT_ROOT/remote-controller" && pio run -t clean
        echo -e "${GREEN}✓ Cleanup complete${NC}"
        ;;

    help|--help|-h)
        show_usage
        ;;

    *)
        echo -e "${RED}ERROR: Unknown option '$1'${NC}"
        echo ""
        show_usage
        exit 1
        ;;
esac
