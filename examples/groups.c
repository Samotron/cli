/*
 * Command Groups Example
 * Demonstrates organizing commands into logical groups for better help output
 */

#include <stdio.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

/* Main commands */
int status_handler(cli_ctx *c) {
    cli_print(c, "Everything is working fine!\n");
    return 0;
}

int build_handler(cli_ctx *c) {
    cli_print(c, "Building project...\n");
    return 0;
}

int test_handler(cli_ctx *c) {
    cli_print(c, "Running tests...\n");
    return 0;
}

/* Configuration commands */
int config_set_handler(cli_ctx *c) {
    const char *key = cli_arg(c, 0);
    const char *value = cli_arg(c, 1);
    cli_print(c, "Setting %s = %s\n", key ? key : "?", value ? value : "?");
    return 0;
}

int config_get_handler(cli_ctx *c) {
    const char *key = cli_arg(c, 0);
    cli_print(c, "Getting value for %s\n", key ? key : "all");
    return 0;
}

/* Advanced commands */
int diagnose_handler(cli_ctx *c) {
    cli_print(c, "Running diagnostics...\n");
    return 0;
}

int benchmark_handler(cli_ctx *c) {
    cli_print(c, "Running benchmarks...\n");
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "devtool",
        .version = "2026.1.1",
        .description = "A development tool with grouped commands",
        
        /* Define commands in order */
        CLI_COMMANDS(
            /* Group 0: Main commands (indices 0-2) */
            {
                .route = "status",
                .summary = "Show project status",
                .handler = status_handler,
            },
            {
                .route = "build",
                .summary = "Build the project",
                .handler = build_handler,
            },
            {
                .route = "test",
                .summary = "Run tests",
                .handler = test_handler,
            },
            
            /* Group 1: Configuration (indices 3-4) */
            {
                .route = "config set",
                .summary = "Set a configuration value",
                .handler = config_set_handler,
            },
            {
                .route = "config get",
                .summary = "Get a configuration value",
                .handler = config_get_handler,
            },
            
            /* Group 2: Advanced (indices 5-6) */
            {
                .route = "diagnose",
                .summary = "Run system diagnostics",
                .handler = diagnose_handler,
            },
            {
                .route = "benchmark",
                .summary = "Run performance benchmarks",
                .handler = benchmark_handler,
            },
        ),
        
        /* Define command groups */
        CLI_COMMAND_GROUPS(
            {
                .name = "MAIN COMMANDS",
                .description = "Essential commands for everyday use",
                .start_idx = 0,
                .count = 3,
            },
            {
                .name = "CONFIGURATION",
                .description = "Manage configuration settings",
                .start_idx = 3,
                .count = 2,
            },
            {
                .name = "ADVANCED",
                .start_idx = 5,
                .count = 2,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
