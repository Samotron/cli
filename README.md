# cli.h

A **Hono-style CLI framework for C** - declarative, fast, and fun!

[![Tests](https://img.shields.io/badge/tests-29%2F29%20passing-brightgreen)]()
[![License](https://img.shields.io/badge/license-MIT-blue)]()

## Features

- **Route-based command dispatch** - Commands like `git commit -m "msg"` or `geo borehole add :id`
- **Command aliases** - Multiple names for the same command (`st`, `stat` → `status`)
- **Zero-allocation by default** - No hidden malloc calls
- **Auto-generated help** - With ANSI colors and smart formatting
- **Command groups** - Organize commands into logical categories in help output
- **Enhanced error messages** - Smart command suggestions for typos
- **Shell completion** - Generate bash, zsh, and fish completion scripts
- **Type-safe option parsing** - Bool, int, float, string, enum support
- **Environment variable fallback** - Options can fall back to env vars
- **Variadic arguments** - Commands that accept multiple positional args
- **Flexible option placement** - Global options before or after commands
- **Cross-platform** - Linux, macOS, Windows (C11/GNU11)
- **Single-header library** - Just include `cli.h`
- **Arena allocator** - Optional, with explicit control
- **Middleware pipeline** - For logging, timing, validation, and custom middleware
- **Sub-app mounting** - Compose large CLIs from smaller apps
- **Built-in middleware** - `cli_mw_logging`, `cli_mw_timing`, `cli_mw_validate`

## Quick Start

```c
#define CLI_IMPLEMENTATION
#include "cli.h"

int greet_handler(cli_ctx *c) {
    const char *name = cli_opt_str(c, "--name");
    cli_print(c, "Hello, %s!\n", name ? name : "world");
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "hello",
        .version = "2026.1.1",
        CLI_COMMANDS(
            {
                .route = "greet",
                .summary = "Say hello",
                .handler = greet_handler,
                .options = (cli_option[]){
                    { .long_name = "--name", .short_name = "-n",
                      .type = CLI_TYPE_STRING, .description = "Name to greet" },
                },
                .options_count = 1,
            },
        ),
    };
    return cli_run(&app, argc, argv);
}
```

**Output:**

```
$ ./hello --help
hello v2026.1.1

USAGE:
    hello <COMMAND> [OPTIONS]

COMMANDS:
    greet    Say hello

    -h, --help      Print help
    -V, --version   Print version

$ ./hello greet --name Alice
Hello, Alice!
```

## Installation

There are several ways to add cli.h to your project:

### Method 1: Zig Fetch (Recommended)

Add cli.h as a dependency using Zig's package manager:

```bash
# Add to your project (once published)
zig fetch --save https://github.com/yourusername/cli.h/archive/refs/tags/2026.1.1.tar.gz
```

Then in your `build.zig`:

```zig
const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});
    
    // Get the cli dependency
    const cli_dep = b.dependency("cli", .{
        .target = target,
        .optimize = optimize,
    });
    
    const exe = b.addExecutable(.{
        .name = "myapp",
        .target = target,
        .optimize = optimize,
    });
    
    // Add your C source files
    exe.addCSourceFile(.{
        .file = b.path("src/main.c"),
        .flags = &.{"-std=gnu11"},
    });
    
    // Add cli.h to include path
    exe.addIncludePath(cli_dep.path("."));
    exe.linkLibC();
    
    b.installArtifact(exe);
}
```

In your C code:
```c
#define CLI_IMPLEMENTATION
#include "cli.h"
```

### Method 2: Git Submodule

```bash
# Add as a submodule
git submodule add https://github.com/yourusername/cli.h.git vendor/cli.h
git submodule update --init --recursive

# In your build system, add vendor/cli.h to include path
gcc -I./vendor/cli.h -std=gnu11 -o myapp src/main.c
```

### Method 3: Copy Header Directly

The simplest method - just copy the single header file:

```bash
# Download cli.h
curl -O https://raw.githubusercontent.com/yourusername/cli.h/main/cli.h

# Or with wget
wget https://raw.githubusercontent.com/yourusername/cli.h/main/cli.h

# Move it to your include directory
mv cli.h include/
```

Then include it in your project:
```c
#define CLI_IMPLEMENTATION
#include "cli.h"
```

### Method 4: System-wide Installation

Install cli.h system-wide (requires sudo):

```bash
# Copy header to system include directory
sudo cp cli.h /usr/local/include/

# Now available from any project
#include <cli.h>
```

### Method 5: CMake FetchContent

If using CMake, add this to your `CMakeLists.txt`:

```cmake
include(FetchContent)

FetchContent_Declare(
  cli.h
  GIT_REPOSITORY https://github.com/yourusername/cli.h.git
  GIT_TAG        2026.1.1
)

FetchContent_MakeAvailable(cli.h)

add_executable(myapp src/main.c)
target_include_directories(myapp PRIVATE ${cli.h_SOURCE_DIR})
target_compile_options(myapp PRIVATE -std=gnu11)
```

### Method 6: Package Managers

**Homebrew (macOS/Linux):**
```bash
# Once published to homebrew
brew install cli.h
```

**APT (Debian/Ubuntu):**
```bash
# Once published to apt repository
sudo apt-get install libcli-h-dev
```

### Usage Notes

**Important:** Define `CLI_IMPLEMENTATION` in exactly **one** C file before including `cli.h`:

```c
// main.c - Define implementation here
#define CLI_IMPLEMENTATION
#include "cli.h"

// other_file.c - Just include the header
#include "cli.h"
```

This is a header-only library using the [stb-style](https://github.com/nothings/stb) pattern.

**See [INTEGRATION_GUIDE.md](INTEGRATION_GUIDE.md) for complete examples of each method.**

## Building

### With Zig (recommended)

```bash
zig build        # Build everything
zig build test   # Run tests
zig build examples  # Build examples only
```

### With Make/GCC

```bash
gcc -std=gnu11 -Wall -Wextra -o myapp myapp.c
```

## Examples

The `examples/` directory contains nine complete examples:

| Example | Description | Features Demonstrated |
|---------|-------------|----------------------|
| `minimal.c` | Simplest possible CLI | Basic commands and options |
| `git_like.c` | Git-style commands | Multi-level commands, route matching |
| `geo.c` | Borehole management | Route parameters, enums |
| `middleware.c` | Middleware pipeline | Logging, timing middleware |
| `mount.c` | Sub-app mounting | Composed CLIs |
| `aliases.c` | Command aliases | Multiple command names |
| `env_vars.c` | Environment variables | Env var fallback for options |
| `variadic.c` | Variadic arguments | Multiple positional args |
| `groups.c` | Command groups | Organized help output |

### Running Examples

```bash
# Minimal example
./zig-out/bin/minimal greet --name World

# Git-like example
./zig-out/bin/git_like commit -m "Initial commit"
./zig-out/bin/git_like status --short

# Geo example
./zig-out/bin/geo borehole add BH001 --depth 100.5
./zig-out/bin/geo borehole list

# Middleware example  
./zig-out/bin/middleware deploy production
./zig-out/bin/middleware fail  # See error logging

# Mount example
./zig-out/bin/mount --help
./zig-out/bin/mount db migrate
./zig-out/bin/mount server start --port 3000

# Aliases example
./zig-out/bin/aliases st --short

# Environment variables example
EDITOR=emacs ./zig-out/bin/env_vars edit test.txt

# Variadic arguments example
./zig-out/bin/variadic remove file1.txt file2.txt file3.txt

# Command groups example
./zig-out/bin/groups --help
```

## API Overview

### Application Definition

```c
cli_app app = {
    .name = "myapp",
    .version = "2026.1.1",
    .description = "My application",
    .global_options = (cli_option[]){ /* ... */ },
    .global_options_count = N,
    CLI_COMMANDS(
        { /* command 1 */ },
        { /* command 2 */ },
    ),
};
```

### Routes

Routes use **space-separated** segments with named parameters:

```c
.route = "user add"           // Static: user add
.route = "user delete :id"    // With param: user delete 123
.route = "borehole add :id"   // Multi-level: borehole add BH001
```

### Options

```c
.options = (cli_option[]){
    { .long_name = "--verbose", .short_name = "-v",
      .type = CLI_TYPE_BOOL, .description = "Verbose output" },
    { .long_name = "--count", .short_name = "-c",
      .type = CLI_TYPE_INT, .description = "Count", .default_val = "10" },
    { .long_name = "--depth", .short_name = "-d",
      .type = CLI_TYPE_FLOAT, .description = "Depth in meters", .required = true },
    { .long_name = "--name",
      .type = CLI_TYPE_STRING, .description = "Name" },
    { .long_name = "--format",
      .type = CLI_TYPE_ENUM, .description = "Output format",
      .enum_values = (const char*[]){"json", "csv", "table", NULL},
      .default_val = "table" },
},
.options_count = 5,
```

**Supported formats:**
- `--flag` (boolean)
- `--key=value`
- `--key value`
- `-f` (short)
- `-abc` (combined shorts)
- `--` (stop parsing)

### Context Access

```c
int handler(cli_ctx *c) {
    // Route params (:id)
    const char *id = cli_param_str(c, "id");
    
    // Options
    bool verbose = cli_opt_bool(c, "--verbose");
    int64_t count = cli_opt_int(c, "--count");
    double depth = cli_opt_float(c, "--depth");
    const char *name = cli_opt_str(c, "--name");
    
    // Positional args
    size_t nargs = cli_nargs(c);
    const char *arg = cli_arg(c, 0);
    
    // Output
    cli_print(c, "Processing %s\n", id);
    cli_error(c, "Error: %s\n", "something went wrong");
    
    // Error handling
    cli_set_error(c, "Invalid input: %s", input);
    return 1;
}
```

### Command Aliases

Commands can have multiple names for convenient access:

```c
{
    .route = "status",
    .aliases = "st,stat",  // Both 'st' and 'stat' work as aliases
    .summary = "Show repository status",
    .handler = status_handler,
}
```

**Usage:**
```bash
./myapp status       # Primary command
./myapp st           # Alias 1
./myapp stat         # Alias 2
```

**Notes:**
- Aliases are comma-separated with no spaces
- Only checked for the first route segment (not nested commands)
- Shown in help output as "Aliases: st, stat"

### Environment Variables

Options can automatically fall back to environment variables:

```c
.options = (cli_option[]){
    { 
        .long_name = "--editor",
        .type = CLI_TYPE_STRING,
        .env_var = "EDITOR",        // Falls back to $EDITOR
        .default_val = "vim",       // Final fallback
        .description = "Text editor to use",
    },
},
```

**Precedence (highest to lowest):**
1. Command-line argument: `--editor nano`
2. Environment variable: `$EDITOR`
3. Default value: `"vim"`

**Example:**
```bash
export EDITOR=emacs
./myapp edit file.txt           # Uses emacs
./myapp edit file.txt --editor nano  # Uses nano (overrides env)
```

### Variadic Arguments

Commands can accept multiple positional arguments:

```c
{
    .route = "remove",
    .summary = "Remove multiple files",
    .handler = remove_handler,
    .args = (cli_arg_def[]){
        { .name = "files", .variadic = true, .required = true },
    },
    .args_count = 1,
}

int remove_handler(cli_ctx *c) {
    size_t nfiles = cli_nargs(c);
    for (size_t i = 0; i < nfiles; i++) {
        const char *file = cli_arg(c, i);
        cli_print(c, "Removing %s\n", file);
    }
    return 0;
}
```

**Usage:**
```bash
./myapp remove file1.txt file2.txt file3.txt
```

**Notes:**
- Only the last argument can be variadic
- Help output shows `<files>...` notation
- Subject to `CLI_MAX_ARGS` limit (default: 64)

### Command Groups

Organize commands into logical categories in help output:

```c
cli_app app = {
    .name = "myapp",
    CLI_COMMANDS(
        // Group 1: Main commands (indices 0-2)
        { .route = "init", .summary = "Initialize repository" },
        { .route = "status", .summary = "Show status" },
        { .route = "commit", .summary = "Commit changes" },
        
        // Group 2: Configuration (indices 3-4)
        { .route = "config get", .summary = "Get config value" },
        { .route = "config set", .summary = "Set config value" },
    ),
    CLI_COMMAND_GROUPS(
        { .name = "MAIN COMMANDS", .description = "Essential operations", 
          .start_idx = 0, .count = 3 },
        { .name = "CONFIGURATION", .description = "Manage settings",
          .start_idx = 3, .count = 2 },
    ),
};
```

**Output:**
```
MAIN COMMANDS:
  Essential operations

  init       Initialize repository
  status     Show status
  commit     Commit changes

CONFIGURATION:
  Manage settings

  config get    Get config value
  config set    Set config value
```

**Notes:**
- Groups are purely for display organization
- Description is optional
- Commands must be ordered by group in the array

### Enhanced Error Messages

Automatic command suggestions for typos:

```bash
$ ./myapp comit -m "message"
Error: Unknown command 'comit'

Did you mean:
  commit
  config
  init
```

**Features:**
- Suggests up to 3 similar commands
- Uses string similarity matching
- Checks both command names and aliases
- Color-coded suggestions (if colors enabled)

### Memory Control

#### Zero-allocation (default)

```c
// No malloc calls - uses fixed-size arrays
cli_run(&app, argc, argv);
```

**Compile-time limits:**
```c
#define CLI_MAX_PARAMS    16  // Route params
#define CLI_MAX_OPTIONS   32  // Options
#define CLI_MAX_ARGS      64  // Positional args
#define CLI_MAX_COMMANDS  128 // Commands
```

#### Arena allocator

```c
uint8_t buf[4096];
cli_arena arena = cli_arena_init(buf, sizeof(buf));
cli_allocator alloc = cli_allocator_from_arena(&arena);

cli_run_opts opts = { .alloc = &alloc };
cli_run_ex(&app, argc, argv, &opts);
```

### Colors

Auto-detected by default, or controlled via:

```c
cli_run_opts opts = {
    .color = CLI_COLOR_ALWAYS,  // or AUTO, NEVER
};
```

**ANSI codes used:**
- **Bold** - Command names, section headers
- **Cyan** - Option names
- **Yellow** - Argument placeholders
- **Red** - Errors
- **Green** - Defaults

### Middleware

Middleware functions wrap command handlers for cross-cutting concerns:

```c
int custom_auth(cli_ctx *ctx, cli_handler_fn next) {
    if (!cli_opt_bool(ctx, "--auth")) {
        cli_error(ctx, "Authentication required\n");
        return 1;
    }
    return next(ctx);  // Call next middleware or handler
}

cli_app app = {
    .name = "myapp",
    .middleware = (cli_middleware_fn[]){ 
        cli_mw_logging,    // Built-in: logs command execution
        cli_mw_timing,     // Built-in: measures execution time  
        custom_auth,       // Custom middleware
        NULL 
    },
    .middleware_count = 3,
    // ... commands ...
};
```

**Built-in middleware:**
- `cli_mw_logging` - Logs command execution and results
- `cli_mw_timing` - Measures and reports execution time
- `cli_mw_validate` - Validates required options are present

### Sub-App Mounting

Compose large CLIs from smaller, focused apps:

```c
// Database sub-app
cli_app db_app = {
    .name = "db",
    .description = "Database management",
    CLI_COMMANDS(
        { .route = "migrate", .handler = db_migrate },
        { .route = "seed", .handler = db_seed },
    ),
};

// Main app with mounted sub-app
cli_app app = {
    .name = "devtool",
    CLI_COMMANDS(
        { .route = "build", .handler = build },
    ),
    .mounts = (cli_mount[]){
        { .prefix = "db", .app = &db_app },  // devtool db migrate
        { .prefix = "cache", .app = &cache_app },
    },
    .mounts_count = 2,
};
```

Mounted sub-apps:
- Automatically appear in help
- Strip prefix before routing
- Can have their own middleware

### Shell Completion

Generate completion scripts for popular shells:

```bash
# Generate completion script
./myapp --completion-bash > myapp-completion.bash
./myapp --completion-zsh > _myapp
./myapp --completion-fish > myapp.fish

# Install (bash example)
source myapp-completion.bash
# or copy to: /etc/bash_completion.d/myapp

# Install (zsh example)  
cp _myapp /usr/local/share/zsh/site-functions/

# Install (fish example)
cp myapp.fish ~/.config/fish/completions/
```

The completion scripts support:
- Command and sub-command completion
- Global option completion
- Mounted sub-app completion
- Descriptions for commands (zsh/fish)

## Tests

29 tests covering all 11 implemented phases:

```
Phase 1: Data Model           ✓ 3/3
Phase 2: Routing               ✓ 3/3  
Phase 3: Context               ✓ 1/1
Phase 4: Memory                ✓ 3/3
Phase 5: Option Parsing        ✓ 7/7
Phase 6: Help Generation       ✓ 1/1
Phase 7: Middleware            ✓ 2/2
Phase 8: Sub-App Mounting      ✓ 2/2
Phase 9: Command Aliases       ✓ 2/2
Phase 10: Variadic Arguments   ✓ 2/2
Phase 11: Environment Variables ✓ 3/3
```

Run with: `zig build test`

## Project Status

### Completed (Phases 1-8 + Enhancements)

✅ Static data model  
✅ Route tokenization & matching  
✅ Context object & accessors  
✅ Arena allocator  
✅ Option parsing (all formats including `-d100`)  
✅ Auto-generated help with colors  
✅ Middleware pipeline  
✅ Sub-app mounting  
✅ Shell completion generation (bash/zsh/fish)  
✅ Global options before commands (`--opt cmd` or `cmd --opt`)  
✅ Command aliases  
✅ Environment variable fallback  
✅ Variadic arguments  
✅ Command groups  
✅ Enhanced error messages with suggestions  

### Future Enhancements

- Windows compatibility verification (test script created: `tests/test_windows.bat`)
- Additional built-in middleware
- Async command handlers

## Memory Verification

The zero-allocation claims have been verified using Valgrind Massif profiling.

**Result:** cli.h allocates **0 bytes** on the heap ✅

See [MEMORY_VERIFICATION.md](MEMORY_VERIFICATION.md) for detailed analysis.

**Quick test:**
```bash
./tests/test_memory_quick.sh
```

## Design Philosophy

Inspired by **Rust's clap** and **Go's urfave/cli**, but adapted for C:

1. **Declarative** - Commands are data, not code
2. **Zero-cost** - No hidden allocations
3. **Explicit** - Memory and errors are visible
4. **Composable** - Build complex CLIs from simple parts
5. **Debuggable** - Static structures, no magic

## Size

| Component | Lines of Code |
|-----------|--------------|
| `cli.h` (total) | ~2,018 |
| Core structures | ~200 |
| Routing engine | ~250 |
| Option parsing | ~500 |
| Help generation | ~380 |
| Completion generation | ~170 |
| Middleware | ~120 |
| Tests | ~600 |
| Examples | ~750 |

## License

MIT

## Acknowledgments

- **Plan** - Based on the original PLAN.md design document
- **Inspiration** - clap (Rust), urfave/cli (Go), Hono (TypeScript)
- **Build system** - Zig (the best C compiler)
