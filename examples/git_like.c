/*
 * Git-like CLI Example
 * Demonstrates multi-level commands like: git commit -m "message"
 */

#include <stdio.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

int init_handler(cli_ctx *c) {
    bool bare = cli_opt_bool(c, "--bare");
    cli_print(c, "Initialized %sgit repository\n", bare ? "bare " : "");
    return 0;
}

int add_handler(cli_ctx *c) {
    size_t nargs = cli_nargs(c);
    if (nargs == 0) {
        cli_error(c, "Nothing specified, nothing added.\n");
        return 1;
    }
    
    for (size_t i = 0; i < nargs; i++) {
        cli_print(c, "Added: %s\n", cli_arg(c, i));
    }
    return 0;
}

int commit_handler(cli_ctx *c) {
    const char *msg = cli_opt_str(c, "--message");
    bool amend = cli_opt_bool(c, "--amend");
    
    if (!msg && !amend) {
        cli_error(c, "No commit message provided\n");
        return 1;
    }
    
    if (amend) {
        cli_print(c, "Amended previous commit\n");
    } else {
        cli_print(c, "Created commit: %s\n", msg);
    }
    return 0;
}

int push_handler(cli_ctx *c) {
    const char *remote = cli_arg(c, 0);
    const char *branch = cli_arg(c, 1);
    bool force = cli_opt_bool(c, "--force");
    
    cli_print(c, "Pushing to %s/%s%s\n", 
              remote ? remote : "origin",
              branch ? branch : "main",
              force ? " (forced)" : "");
    return 0;
}

int status_handler(cli_ctx *c) {
    bool short_format = cli_opt_bool(c, "--short");
    
    if (short_format) {
        cli_print(c, "M  file1.c\nA  file2.c\n");
    } else {
        cli_print(c, "On branch main\n");
        cli_print(c, "Changes not staged for commit:\n");
        cli_print(c, "  modified:   file1.c\n");
        cli_print(c, "  new file:   file2.c\n");
    }
    return 0;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "git",
        .version = "2026.1.1",
        .description = "A git-like CLI demonstration",
        CLI_COMMANDS(
            {
                .route = "init",
                .summary = "Initialize a new repository",
                .handler = init_handler,
                .options = (cli_option[]){
                    { .long_name = "--bare", .type = CLI_TYPE_BOOL, 
                      .description = "Create a bare repository" },
                },
                .options_count = 1,
            },
            {
                .route = "add",
                .summary = "Add files to staging area",
                .handler = add_handler,
            },
            {
                .route = "commit",
                .summary = "Record changes to the repository",
                .handler = commit_handler,
                .options = (cli_option[]){
                    { .long_name = "--message", .short_name = "-m", 
                      .type = CLI_TYPE_STRING, .description = "Commit message" },
                    { .long_name = "--amend", .type = CLI_TYPE_BOOL,
                      .description = "Amend previous commit" },
                },
                .options_count = 2,
            },
            {
                .route = "push",
                .summary = "Update remote refs",
                .handler = push_handler,
                .options = (cli_option[]){
                    { .long_name = "--force", .short_name = "-f",
                      .type = CLI_TYPE_BOOL, .description = "Force push" },
                },
                .options_count = 1,
            },
            {
                .route = "status",
                .summary = "Show working tree status",
                .handler = status_handler,
                .options = (cli_option[]){
                    { .long_name = "--short", .short_name = "-s",
                      .type = CLI_TYPE_BOOL, .description = "Short format" },
                },
                .options_count = 1,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
