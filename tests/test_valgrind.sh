#!/bin/bash
# Valgrind Memory Testing for cli.h
# Tests zero-allocation mode and verifies no memory leaks

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Check if valgrind is installed
if ! command -v valgrind &> /dev/null; then
    echo -e "${RED}Error: valgrind is not installed${NC}"
    echo "Install with: sudo apt-get install valgrind (Ubuntu/Debian)"
    echo "           or: brew install valgrind (macOS)"
    exit 1
fi

# Check if glibc debug symbols are available
echo "Checking valgrind requirements..."
valgrind --version > /dev/null 2>&1
if valgrind ls > /dev/null 2>&1; then
    echo -e "${GREEN}✓ Valgrind is working${NC}"
else
    echo -e "${YELLOW}Warning: Valgrind may need glibc debug symbols${NC}"
    echo "If tests fail, install debug symbols with:"
    echo "  Ubuntu/Debian: sudo apt-get install libc6-dbg"
    echo "  Fedora/RHEL:   sudo dnf install glibc-debuginfo"
    echo ""
    echo "Attempting tests anyway..."
fi
echo ""

echo "========================================="
echo "  Valgrind Memory Testing for cli.h"
echo "========================================="
echo ""

# Build everything first
echo "Building examples and tests..."
zig build > /dev/null 2>&1 || {
    echo -e "${RED}Build failed!${NC}"
    exit 1
}
echo -e "${GREEN}✓ Build successful${NC}"
echo ""

# Valgrind options
VALGRIND_OPTS="--leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 --quiet"
PASSED=0
FAILED=0

# Function to run a test
run_test() {
    local name="$1"
    local cmd="$2"
    
    echo -n "Testing: $name... "
    if valgrind $VALGRIND_OPTS $cmd > /dev/null 2>&1; then
        echo -e "${GREEN}✓ PASS${NC}"
        ((PASSED++))
    else
        echo -e "${RED}✗ FAIL${NC}"
        echo "  Command: $cmd"
        valgrind $VALGRIND_OPTS $cmd 2>&1 | grep -A5 "LEAK SUMMARY"
        ((FAILED++))
    fi
}

echo "=== Testing Zero-Allocation Mode ==="
echo "(These should show 0 heap allocations)"
echo ""

# Test minimal example
run_test "minimal greet" "./zig-out/bin/minimal greet --name Test"
run_test "minimal help" "./zig-out/bin/minimal --help"

# Test git_like example
run_test "git init" "./zig-out/bin/git_like init --bare"
run_test "git status" "./zig-out/bin/git_like status"
run_test "git commit" "./zig-out/bin/git_like commit -m 'Test commit'"

# Test aliases example
run_test "aliases status" "./zig-out/bin/aliases status"
run_test "aliases st (alias)" "./zig-out/bin/aliases st --short"
run_test "aliases co (alias)" "./zig-out/bin/aliases co main"

# Test geo example
run_test "geo borehole add" "./zig-out/bin/geo borehole add BH001 --depth 100"
run_test "geo borehole list" "./zig-out/bin/geo borehole list"

# Test middleware example
run_test "middleware deploy" "./zig-out/bin/middleware deploy production"
run_test "middleware build" "./zig-out/bin/middleware build"

# Test mount example
run_test "mount db migrate" "./zig-out/bin/mount db migrate"
run_test "mount server start" "./zig-out/bin/mount server start --port 3000"

# Test completion generation (should allocate no memory)
run_test "completion bash" "./zig-out/bin/geo --completion-bash"
run_test "completion zsh" "./zig-out/bin/geo --completion-zsh"
run_test "completion fish" "./zig-out/bin/geo --completion-fish"

# Test error conditions
echo ""
echo "=== Testing Error Conditions ==="
echo ""
run_test "unknown command" "./zig-out/bin/minimal unknown" || true
run_test "unknown option" "./zig-out/bin/minimal greet --invalid" || true

echo ""
echo "========================================="
echo "  Test Results"
echo "========================================="
echo -e "${GREEN}Passed: $PASSED${NC}"
if [ $FAILED -gt 0 ]; then
    echo -e "${RED}Failed: $FAILED${NC}"
    echo ""
    echo "Some tests failed. Run individual tests with:"
    echo "  valgrind --leak-check=full ./zig-out/bin/minimal greet"
    exit 1
else
    echo -e "${YELLOW}Failed: $FAILED${NC}"
    echo ""
    echo -e "${GREEN}✓ All memory tests passed!${NC}"
    echo ""
    echo "Summary:"
    echo "  - Zero memory leaks detected"
    echo "  - Zero invalid memory accesses"
    echo "  - All examples run clean under valgrind"
fi
