/*
 * Middleware Example
 * 
 * Demonstrates the use of built-in middleware:
 * - cli_mw_logging: Logs command execution
 * - cli_mw_timing: Measures execution time
 */

#include <stdio.h>
#include <unistd.h>  /* For sleep() */

#define CLI_IMPLEMENTATION
#include "cli.h"

/*----------------------------------------------------------------------------
 * Command Handlers
 *----------------------------------------------------------------------------*/

static int hello_handler(cli_ctx *ctx) {
    const char *name = cli_opt_str(ctx, "--name");
    if (name) {
        cli_println(ctx, "Hello, %s!", name);
    } else {
        cli_println(ctx, "Hello, World!");
    }
    return 0;
}

static int deploy_handler(cli_ctx *ctx) {
    const char *env = cli_param_str(ctx, "env");
    cli_println(ctx, "Deploying to %s environment...", env);
    
    /* Simulate work */
    sleep(1);
    
    cli_println(ctx, "Deployment complete!");
    return 0;
}

static int status_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_println(ctx, "System status: OK");
    cli_println(ctx, "Uptime: 42 days");
    cli_println(ctx, "Load: 0.15, 0.10, 0.05");
    return 0;
}

static int fail_handler(cli_ctx *ctx) {
    (void)ctx;
    cli_error(ctx, "This command intentionally fails\n");
    return 1;
}

/*----------------------------------------------------------------------------
 * Application Setup
 *----------------------------------------------------------------------------*/

int main(int argc, char **argv) {
    cli_app app = {
        .name = "mwdemo",
        .version = "2026.1.1",
        .description = "Middleware demonstration CLI\n\n"
                      "This example shows how middleware wraps all commands:\n"
                      "  • cli_mw_logging - Logs command execution and results\n"
                      "  • cli_mw_timing  - Measures and reports execution time",
        
        /* Global middleware - applies to all commands */
        .middleware = (cli_middleware_fn[]){ 
            cli_mw_logging,   /* Log all command executions */
            cli_mw_timing,    /* Time all commands */
            NULL 
        },
        .middleware_count = 2,
        
        CLI_COMMANDS(
            {
                .route = "hello",
                .summary = "Say hello",
                .handler = hello_handler,
                .options = (cli_option[]){
                    { .long_name = "--name", .short_name = "-n", 
                      .type = CLI_TYPE_STRING, 
                      .description = "Name to greet" },
                },
                .options_count = 1,
            },
            {
                .route = "deploy :env",
                .summary = "Deploy to environment (simulates 1s work)",
                .handler = deploy_handler,
            },
            {
                .route = "status",
                .summary = "Show system status (fast command)",
                .handler = status_handler,
            },
            {
                .route = "fail",
                .summary = "A command that fails (to test error logging)",
                .handler = fail_handler,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
