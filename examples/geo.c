/*
 * Geo Borehole Management CLI
 * Example from the original PLAN.md
 */

#include <stdio.h>
#include <string.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

/* Simulated database */
typedef struct {
    char id[32];
    double depth;
    char location[64];
} borehole_t;

static borehole_t boreholes[100];
static size_t borehole_count = 0;

int add_borehole(cli_ctx *c) {
    const char *id = cli_param_str(c, "id");
    double depth = cli_opt_float(c, "--depth");
    const char *location = cli_opt_str(c, "--location");
    const char *format = cli_opt_str(c, "--format");
    
    if (borehole_count >= 100) {
        cli_error(c, "Maximum boreholes reached\n");
        return 1;
    }
    
    /* Add to database */
    borehole_t *bh = &boreholes[borehole_count++];
    snprintf(bh->id, sizeof(bh->id), "%s", id);
    bh->depth = depth;
    if (location) {
        snprintf(bh->location, sizeof(bh->location), "%s", location);
    }
    
    /* Output in requested format */
    if (strcmp(format, "json") == 0) {
        cli_print(c, "{\n");
        cli_print(c, "  \"id\": \"%s\",\n", id);
        cli_print(c, "  \"depth\": %.1f,\n", depth);
        if (location) {
            cli_print(c, "  \"location\": \"%s\"\n", location);
        }
        cli_print(c, "}\n");
    } else {
        cli_print(c, "Added borehole %s with depth %.1fm", id, depth);
        if (location) {
            cli_print(c, " at %s", location);
        }
        cli_print(c, "\n");
    }
    
    return 0;
}

int list_boreholes(cli_ctx *c) {
    bool verbose = cli_opt_bool(c, "--verbose");
    const char *format = cli_opt_str(c, "--format");
    
    if (borehole_count == 0) {
        cli_print(c, "No boreholes found\n");
        return 0;
    }
    
    if (strcmp(format, "json") == 0) {
        cli_print(c, "[\n");
        for (size_t i = 0; i < borehole_count; i++) {
            borehole_t *bh = &boreholes[i];
            cli_print(c, "  {\"id\": \"%s\", \"depth\": %.1f}%s\n",
                     bh->id, bh->depth, i < borehole_count - 1 ? "," : "");
        }
        cli_print(c, "]\n");
    } else if (strcmp(format, "csv") == 0) {
        cli_print(c, "id,depth,location\n");
        for (size_t i = 0; i < borehole_count; i++) {
            borehole_t *bh = &boreholes[i];
            cli_print(c, "%s,%.1f,%s\n", bh->id, bh->depth, bh->location);
        }
    } else {
        /* Table format */
        cli_print(c, "Boreholes (%zu):\n", borehole_count);
        for (size_t i = 0; i < borehole_count; i++) {
            borehole_t *bh = &boreholes[i];
            cli_print(c, "  %s: %.1fm", bh->id, bh->depth);
            if (verbose && bh->location[0]) {
                cli_print(c, " (%s)", bh->location);
            }
            cli_print(c, "\n");
        }
    }
    
    return 0;
}

int delete_borehole(cli_ctx *c) {
    const char *id = cli_param_str(c, "id");
    
    /* Find borehole */
    for (size_t i = 0; i < borehole_count; i++) {
        if (strcmp(boreholes[i].id, id) == 0) {
            /* Remove by shifting */
            for (size_t j = i; j < borehole_count - 1; j++) {
                boreholes[j] = boreholes[j + 1];
            }
            borehole_count--;
            cli_print(c, "Deleted borehole %s\n", id);
            return 0;
        }
    }
    
    cli_error(c, "Borehole not found: %s\n", id);
    return 1;
}

int main(int argc, char **argv) {
    cli_app app = {
        .name = "geo",
        .version = "2026.1.1",
        .description = "Geology data management CLI",
        .global_options = (cli_option[]){
            { .long_name = "--verbose", .short_name = "-v",
              .type = CLI_TYPE_BOOL, .description = "Enable verbose output" },
            { .long_name = "--format", .short_name = "-f",
              .type = CLI_TYPE_STRING, .description = "Output format",
              .enum_values = (const char*[]){"json", "csv", "table", NULL},
              .default_val = "table" },
        },
        .global_options_count = 2,
        CLI_COMMANDS(
            {
                .route = "borehole add :id",
                .summary = "Add a new borehole",
                .description = "Create a new borehole record with depth and optional location",
                .handler = add_borehole,
                .options = (cli_option[]){
                    { .long_name = "--depth", .short_name = "-d",
                      .type = CLI_TYPE_FLOAT, .description = "Total depth in meters",
                      .required = true, .value_name = "METERS" },
                    { .long_name = "--location", .short_name = "-l",
                      .type = CLI_TYPE_STRING, .description = "GPS coordinates",
                      .value_name = "COORDS" },
                },
                .options_count = 2,
            },
            {
                .route = "borehole list",
                .summary = "List all boreholes",
                .description = "Display all registered boreholes in the selected format",
                .handler = list_boreholes,
            },
            {
                .route = "borehole delete :id",
                .summary = "Delete a borehole",
                .handler = delete_borehole,
            },
        ),
    };
    
    return cli_run(&app, argc, argv);
}
