#!/bin/bash

# ProfileManager - Build and Run Script
# Usage: ./build_and_run.sh [demo|test|all|clean]

set -e  # Exit on any error

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_header() {
    echo -e "${BLUE}=== $1 ===${NC}"
}

print_success() {
    echo -e "${GREEN}✅ $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}⚠️  $1${NC}"
}

print_error() {
    echo -e "${RED}❌ $1${NC}"
}

# Clean build artifacts
clean() {
    print_header "Cleaning Build Artifacts"
    rm -rf build/ demo test_profile_manager
    print_success "Clean completed"
}

# Build with direct g++ compilation
build_direct() {
    print_header "Building with Direct Compilation"
    
    echo "Building demo..."
    g++ -std=c++17 -I./src -o demo examples/demo.cpp
    print_success "Demo built successfully"
    
    echo "Building tests..."
    g++ -std=c++17 -I./src -o test_profile_manager tests/test_profile_manager.cpp
    print_success "Tests built successfully"
}

# Build with CMake
build_cmake() {
    print_header "Building with CMake"
    
    echo "Configuring CMake..."
    cmake -B build -S . > /dev/null
    print_success "CMake configured"
    
    echo "Building..."
    cmake --build build
    print_success "CMake build completed"
}

# Run demo
run_demo() {
    print_header "Running Demo"
    
    if [ -f "./build/demo" ]; then
        ./build/demo
    elif [ -f "./demo" ]; then
        ./demo
    else
        print_error "Demo executable not found. Please build first."
        exit 1
    fi
    
    print_success "Demo completed successfully"
}

# Run tests
run_tests() {
    print_header "Running Tests"
    
    if [ -f "./build/test_profile_manager" ]; then
        ./build/test_profile_manager
    elif [ -f "./test_profile_manager" ]; then
        ./test_profile_manager
    else
        print_error "Test executable not found. Please build first."
        exit 1
    fi
    
    print_success "All tests passed"
}

# Build and run everything
build_and_run_all() {
    print_header "ProfileManager - Complete Build and Test"
    
    # Try CMake first, fall back to direct compilation
    if command -v cmake &> /dev/null; then
        build_cmake
    else
        print_warning "CMake not found, using direct compilation"
        build_direct
    fi
    
    echo
    run_demo
    echo
    run_tests
    
    echo
    print_success "🚀 ProfileManager - All builds and tests completed successfully!"
}

# Show usage
show_usage() {
    echo "ProfileManager - Build and Run Script"
    echo
    echo "Usage: $0 [COMMAND]"
    echo
    echo "Commands:"
    echo "  demo     - Build and run demo only"
    echo "  test     - Build and run tests only"
    echo "  all      - Build and run everything (default)"
    echo "  clean    - Clean build artifacts"
    echo "  help     - Show this help message"
    echo
    echo "Examples:"
    echo "  $0           # Build and run everything"
    echo "  $0 demo      # Build and run demo only"
    echo "  $0 test      # Build and run tests only"
    echo "  $0 clean     # Clean build artifacts"
}

# Main execution
case "${1:-all}" in
    demo)
        if command -v cmake &> /dev/null; then
            build_cmake
        else
            build_direct
        fi
        run_demo
        ;;
    test)
        if command -v cmake &> /dev/null; then
            build_cmake
        else
            build_direct
        fi
        run_tests
        ;;
    all)
        build_and_run_all
        ;;
    clean)
        clean
        ;;
    help|--help|-h)
        show_usage
        ;;
    *)
        print_error "Unknown command: $1"
        show_usage
        exit 1
        ;;
esac