/*
 * Sub-App Mounting Example
 * 
 * Demonstrates how to compose multiple CLI apps using mounting.
 * This creates a monorepo-style CLI where different sub-commands
 * are organized into separate "apps" that can be developed independently.
 */

#include <stdio.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

/*----------------------------------------------------------------------------
 * Database Sub-App
 *----------------------------------------------------------------------------*/

static int db_migrate_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_println(ctx, "Running database migrations...");
    cli_println(ctx, "✓ Migration complete");
    return 0;
}

static int db_seed_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_println(ctx, "Seeding database with test data...");
    cli_println(ctx, "✓ Seed complete");
    return 0;
}

static int db_reset_handler(cli_ctx *ctx) {
    bool force = cli_opt_bool(ctx, "--force");
    if (!force) {
        cli_error(ctx, "This will delete all data. Use --force to proceed.\n");
        return 1;
    }
    cli_println(ctx, "Resetting database...");
    cli_println(ctx, "✓ Database reset");
    return 0;
}

static cli_app db_app = {
    .name = "db",
    .description = "Database management commands",
    .commands = (cli_command[]){
        {
            .route = "migrate",
            .summary = "Run database migrations",
            .handler = db_migrate_handler,
        },
        {
            .route = "seed",
            .summary = "Seed database with test data",
            .handler = db_seed_handler,
        },
        {
            .route = "reset",
            .summary = "Reset database (destructive)",
            .handler = db_reset_handler,
            .options = (cli_option[]){
                { .long_name = "--force", .type = CLI_TYPE_BOOL,
                  .description = "Force reset without confirmation" },
            },
            .options_count = 1,
        },
    },
    .commands_count = 3,
};

/*----------------------------------------------------------------------------
 * Cache Sub-App
 *----------------------------------------------------------------------------*/

static int cache_clear_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_println(ctx, "Clearing cache...");
    cli_println(ctx, "✓ Cache cleared");
    return 0;
}

static int cache_stats_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_println(ctx, "Cache Statistics:");
    cli_println(ctx, "  Size: 42 MB");
    cli_println(ctx, "  Items: 1,234");
    cli_println(ctx, "  Hit rate: 87.5%%");
    return 0;
}

static cli_app cache_app = {
    .name = "cache",
    .description = "Cache management commands",
    .commands = (cli_command[]){
        {
            .route = "clear",
            .summary = "Clear all cached data",
            .handler = cache_clear_handler,
        },
        {
            .route = "stats",
            .summary = "Show cache statistics",
            .handler = cache_stats_handler,
        },
    },
    .commands_count = 2,
};

/*----------------------------------------------------------------------------
 * Server Sub-App
 *----------------------------------------------------------------------------*/

static int server_start_handler(cli_ctx *ctx) {
    const char *port = cli_opt_str(ctx, "--port");
    cli_println(ctx, "Starting server on port %s...", port ? port : "8080");
    cli_println(ctx, "✓ Server running");
    return 0;
}

static int server_stop_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_println(ctx, "Stopping server...");
    cli_println(ctx, "✓ Server stopped");
    return 0;
}

static cli_app server_app = {
    .name = "server",
    .description = "Server management commands",
    .commands = (cli_command[]){
        {
            .route = "start",
            .summary = "Start the development server",
            .handler = server_start_handler,
            .options = (cli_option[]){
                { .long_name = "--port", .short_name = "-p",
                  .type = CLI_TYPE_STRING,
                  .description = "Port to listen on",
                  .default_val = "8080" },
            },
            .options_count = 1,
        },
        {
            .route = "stop",
            .summary = "Stop the development server",
            .handler = server_stop_handler,
        },
    },
    .commands_count = 2,
};

/*----------------------------------------------------------------------------
 * Main App with Mounted Sub-Apps
 *----------------------------------------------------------------------------*/

static int build_handler(cli_ctx *ctx) {
    bool prod = cli_opt_bool(ctx, "--prod");
    cli_println(ctx, "Building application (%s mode)...", prod ? "production" : "development");
    cli_println(ctx, "✓ Build complete");
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "devtool",
        .version = "2026.1.1",
        .description = "Development tooling CLI with mounted sub-apps\n\n"
                      "This demonstrates how to compose multiple CLI apps:\n"
                      "  • db     - Database operations\n"
                      "  • cache  - Cache management\n"
                      "  • server - Server control",
        
        /* Main app commands */
        .commands = (cli_command[]){
            {
                .route = "build",
                .summary = "Build the application",
                .handler = build_handler,
                .options = (cli_option[]){
                    { .long_name = "--prod", .type = CLI_TYPE_BOOL,
                      .description = "Build for production" },
                },
                .options_count = 1,
            },
        },
        .commands_count = 1,
        
        /* Mount sub-apps */
        .mounts = (cli_mount[]){
            { .prefix = "db", .app = &db_app },
            { .prefix = "cache", .app = &cache_app },
            { .prefix = "server", .app = &server_app },
        },
        .mounts_count = 3,
    };
    
    return cli_run(&app, argc, argv);
}
