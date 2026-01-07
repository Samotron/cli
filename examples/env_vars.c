/*
 * Environment Variables Example
 * Demonstrates how options can fallback to environment variables
 */

#include <stdio.h>
#include <stdlib.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

int edit_handler(cli_ctx *c) {
    const char *file = cli_arg(c, 0);
    const char *editor = cli_opt_str(c, "--editor");
    
    if (!file) {
        cli_error(c, "Please specify a file to edit\n");
        return 1;
    }
    
    cli_print(c, "Opening '%s' with %s\n", file, editor);
    
    /* Show where the value came from by checking if env var is set */
    const char *editor_env = getenv("EDITOR");
    if (editor_env && !cli_opt_present(c, "--editor")) {
        cli_print(c, "(editor from $EDITOR environment variable)\n");
    }
    
    return 0;
}

int config_handler(cli_ctx *c) {
    const char *user = cli_opt_str(c, "--user");
    const char *email = cli_opt_str(c, "--email");
    const char *home = cli_opt_str(c, "--home");
    
    cli_print(c, "Configuration:\n");
    cli_print(c, "  User:  %s\n", user ? user : "(not set)");
    cli_print(c, "  Email: %s\n", email ? email : "(not set)");
    cli_print(c, "  Home:  %s\n", home ? home : "(not set)");
    
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "envars",
        .version = "2026.1.1",
        .description = "Demonstrate environment variable fallback",
        CLI_COMMANDS(
            {
                .route = "edit",
                .summary = "Edit a file",
                .description = "Opens a file in the configured editor. "
                               "Uses $EDITOR environment variable if --editor not specified.",
                .handler = edit_handler,
                .options = (cli_option[]){
                    { 
                        .long_name = "--editor", 
                        .short_name = "-e",
                        .type = CLI_TYPE_STRING, 
                        .description = "Editor to use",
                        .env_var = "EDITOR",      /* Falls back to $EDITOR */
                        .default_val = "vim",      /* Final fallback */
                    },
                },
                .options_count = 1,
            },
            {
                .route = "config",
                .summary = "Show configuration",
                .description = "Display current configuration values from options, "
                               "environment variables, or defaults.",
                .handler = config_handler,
                .options = (cli_option[]){
                    { 
                        .long_name = "--user", 
                        .type = CLI_TYPE_STRING,
                        .description = "User name",
                        .env_var = "USER",
                    },
                    {
                        .long_name = "--email",
                        .type = CLI_TYPE_STRING,
                        .description = "User email",
                        .env_var = "EMAIL",
                        .default_val = "user@example.com",
                    },
                    {
                        .long_name = "--home",
                        .type = CLI_TYPE_STRING,
                        .description = "Home directory",
                        .env_var = "HOME",
                    },
                },
                .options_count = 3,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
