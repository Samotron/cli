#!/bin/bash

echo "========================================="
echo "  cli.h Demo - Full Feature Showcase"
echo "========================================="
echo

echo "1. Running tests..."
zig build test 2>&1 | grep -A3 "All tests passed"
echo

echo "2. Minimal example - greet command"
echo "$ ./zig-out/bin/minimal greet --name 'Hono CLI'"
./zig-out/bin/minimal greet --name 'Hono CLI'
echo

echo "3. Git-like example - commit"
echo "$ ./zig-out/bin/git_like commit -m 'Initial commit'"
./zig-out/bin/git_like commit -m 'Initial commit'
echo

echo "4. Geo example - borehole management"
echo "$ ./zig-out/bin/geo borehole add BH001 --depth 100.5"
./zig-out/bin/geo borehole add BH001 --depth 100.5
echo

echo "5. Global options BEFORE command"
echo "$ ./zig-out/bin/geo --format=json borehole add BH002 --depth 50"
./zig-out/bin/geo --format=json borehole add BH002 --depth 50
echo

echo "6. Combined short flags with values"
echo "$ ./zig-out/bin/geo borehole add BH003 -d75"
./zig-out/bin/geo borehole add BH003 -d75
echo

echo "7. Middleware example - logging & timing"
echo "$ ./zig-out/bin/middleware deploy production"
./zig-out/bin/middleware deploy production
echo

echo "8. Sub-app mounting example"
echo "$ ./zig-out/bin/mount db migrate"
./zig-out/bin/mount db migrate
echo

echo "9. Shell completion generation (bash)"
echo "$ ./zig-out/bin/geo --completion-bash | head -15"
./zig-out/bin/geo --completion-bash | head -15
echo "... (truncated)"
echo

echo "10. Help output with colors"
echo "$ ./zig-out/bin/mount --help"
./zig-out/bin/mount --help
echo

echo "11. Command aliases - using 'st' instead of 'status'"
echo "$ ./zig-out/bin/aliases st --short"
./zig-out/bin/aliases st --short
echo

echo "12. Environment variable fallback"
echo "$ EDITOR=emacs ./zig-out/bin/env_vars config show"
EDITOR=emacs ./zig-out/bin/env_vars config show
echo

echo "13. Variadic arguments - multiple files"
echo "$ ./zig-out/bin/variadic remove file1.txt file2.txt file3.txt"
./zig-out/bin/variadic remove file1.txt file2.txt file3.txt
echo

echo "14. Command groups - organized help"
echo "$ ./zig-out/bin/groups --help"
./zig-out/bin/groups --help
echo

echo "15. Enhanced error messages - typo suggestions"
echo "$ ./zig-out/bin/aliases comit -m 'test'"
./zig-out/bin/aliases comit -m 'test' 2>&1 || true
echo

echo
echo "========================================="
echo "  ✓ All features demonstrated!"
echo "  Check README.md for more info."
echo "========================================="
