/*
 * Variadic Arguments Example
 * Demonstrates commands that accept multiple positional arguments
 */

#include <stdio.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

int remove_handler(cli_ctx *c) {
    size_t nargs = cli_nargs(c);
    
    if (nargs == 0) {
        cli_error(c, "error: no files specified\n");
        return 1;
    }
    
    bool force = cli_opt_bool(c, "--force");
    bool verbose = cli_opt_bool(c, "--verbose");
    
    if (verbose) {
        cli_print(c, "Removing %zu file(s)%s:\n", nargs, force ? " (forced)" : "");
    }
    
    for (size_t i = 0; i < nargs; i++) {
        const char *file = cli_arg(c, i);
        if (verbose || force) {
            cli_print(c, "  removed '%s'\n", file);
        }
    }
    
    if (!verbose && !force) {
        cli_print(c, "Removed %zu file(s)\n", nargs);
    }
    
    return 0;
}

int copy_handler(cli_ctx *c) {
    size_t nargs = cli_nargs(c);
    
    if (nargs < 2) {
        cli_error(c, "error: copy requires at least 2 arguments (source(s) and destination)\n");
        return 1;
    }
    
    /* Last argument is destination */
    const char *dest = cli_arg(c, nargs - 1);
    bool verbose = cli_opt_bool(c, "--verbose");
    
    cli_print(c, "Copying %zu file(s) to '%s':\n", nargs - 1, dest);
    
    for (size_t i = 0; i < nargs - 1; i++) {
        const char *src = cli_arg(c, i);
        cli_print(c, "  '%s' -> '%s'\n", src, dest);
    }
    
    return 0;
}

int concat_handler(cli_ctx *c) {
    size_t nargs = cli_nargs(c);
    
    if (nargs == 0) {
        cli_error(c, "error: no files specified\n");
        return 1;
    }
    
    cli_print(c, "Concatenating %zu file(s):\n", nargs);
    for (size_t i = 0; i < nargs; i++) {
        cli_print(c, "  %s\n", cli_arg(c, i));
    }
    
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "variadic",
        .version = "2026.1.1",
        .description = "Demonstrate variadic argument support",
        CLI_COMMANDS(
            {
                .route = "remove",
                .summary = "Remove one or more files",
                .handler = remove_handler,
                .args = (cli_arg_def[]){
                    { 
                        .name = "files", 
                        .description = "Files to remove",
                        .required = true,
                        .variadic = true,  /* Accept multiple files */
                    },
                },
                .args_count = 1,
                .options = (cli_option[]){
                    { .long_name = "--force", .short_name = "-f",
                      .type = CLI_TYPE_BOOL, .description = "Force removal" },
                    { .long_name = "--verbose", .short_name = "-v",
                      .type = CLI_TYPE_BOOL, .description = "Verbose output" },
                },
                .options_count = 2,
            },
            {
                .route = "copy",
                .summary = "Copy files to destination",
                .description = "Copy one or more source files to a destination",
                .handler = copy_handler,
                .args = (cli_arg_def[]){
                    { 
                        .name = "sources", 
                        .description = "Source file(s)",
                        .required = true,
                        .variadic = true,
                    },
                    { 
                        .name = "destination", 
                        .description = "Destination path",
                        .required = true,
                    },
                },
                .args_count = 2,
                .options = (cli_option[]){
                    { .long_name = "--verbose", .short_name = "-v",
                      .type = CLI_TYPE_BOOL, .description = "Verbose output" },
                },
                .options_count = 1,
            },
            {
                .route = "concat",
                .summary = "Concatenate files",
                .handler = concat_handler,
                .args = (cli_arg_def[]){
                    { 
                        .name = "files", 
                        .description = "Files to concatenate",
                        .required = true,
                        .variadic = true,
                    },
                },
                .args_count = 1,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
