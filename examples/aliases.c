/*
 * Aliases Example - Demonstrate command aliases
 * Shows how commands can have multiple names
 */

#include <stdio.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

int status_handler(cli_ctx *c) {
    bool short_format = cli_opt_bool(c, "--short");
    
    if (short_format) {
        cli_print(c, "M  file1.c\nA  file2.c\n");
    } else {
        cli_print(c, "On branch main\n");
        cli_print(c, "Changes not staged:\n");
        cli_print(c, "  modified:   file1.c\n");
        cli_print(c, "  added:      file2.c\n");
    }
    return 0;
}

int checkout_handler(cli_ctx *c) {
    const char *branch = cli_arg(c, 0);
    if (!branch) {
        cli_error(c, "Please specify a branch name\n");
        return 1;
    }
    cli_print(c, "Switched to branch '%s'\n", branch);
    return 0;
}

int remove_handler(cli_ctx *c) {
    size_t nargs = cli_nargs(c);
    if (nargs == 0) {
        cli_error(c, "Nothing specified, nothing removed.\n");
        return 1;
    }
    
    bool force = cli_opt_bool(c, "--force");
    for (size_t i = 0; i < nargs; i++) {
        cli_print(c, "Removed%s: %s\n", force ? " (forced)" : "", cli_arg(c, i));
    }
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "aliases",
        .version = "2026.1.1",
        .description = "CLI with command aliases demonstration",
        CLI_COMMANDS(
            {
                .route = "status",
                .aliases = "st,stat",  /* Can use 'st' or 'stat' as shortcuts */
                .summary = "Show working tree status",
                .handler = status_handler,
                .options = (cli_option[]){
                    { .long_name = "--short", .short_name = "-s",
                      .type = CLI_TYPE_BOOL, .description = "Short format" },
                },
                .options_count = 1,
            },
            {
                .route = "checkout",
                .aliases = "co,sw,switch",  /* Multiple aliases! */
                .summary = "Switch branches",
                .handler = checkout_handler,
            },
            {
                .route = "remove",
                .aliases = "rm,del",
                .summary = "Remove files",
                .handler = remove_handler,
                .options = (cli_option[]){
                    { .long_name = "--force", .short_name = "-f",
                      .type = CLI_TYPE_BOOL, .description = "Force removal" },
                },
                .options_count = 1,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
