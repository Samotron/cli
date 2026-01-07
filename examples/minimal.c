/*
 * Minimal Example - The simplest possible CLI
 */

#include <stdio.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

int hello_handler(cli_ctx *c) {
    const char *name = cli_opt_str(c, "--name");
    if (name) {
        cli_print(c, "Hello, %s!\n", name);
    } else {
        cli_print(c, "Hello, world!\n");
    }
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "minimal",
        .version = "2026.1.1",
        .description = "A minimal CLI example",
        CLI_COMMANDS(
            {
                .route = "greet",
                .summary = "Say hello",
                .handler = hello_handler,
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
