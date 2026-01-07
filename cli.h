/*
 * cli.h - A Hono-style CLI framework for C
 *
 * Single-header library. Define CLI_IMPLEMENTATION in ONE source file before including.
 *
 * Features:
 *   - Route-based command dispatch
 *   - Middleware pipeline
 *   - Auto-generated help with colors
 *   - Zero-allocation by default (configurable)
 *   - Cross-platform (Linux, macOS, Windows)
 *
 * License: MIT
 *
 * Usage:
 *   #define CLI_IMPLEMENTATION
 *   #include "cli.h"
 */

#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Configuration - Override these before including cli.h
 *============================================================================*/

#ifndef CLI_MAX_PARAMS
#define CLI_MAX_PARAMS 16
#endif

#ifndef CLI_MAX_OPTIONS
#define CLI_MAX_OPTIONS 32
#endif

#ifndef CLI_MAX_ARGS
#define CLI_MAX_ARGS 64
#endif

#ifndef CLI_MAX_COMMANDS
#define CLI_MAX_COMMANDS 128
#endif

#ifndef CLI_MAX_MIDDLEWARE
#define CLI_MAX_MIDDLEWARE 8
#endif

#ifndef CLI_MAX_MOUNTS
#define CLI_MAX_MOUNTS 16
#endif

#ifndef CLI_MAX_ROUTE_SEGMENTS
#define CLI_MAX_ROUTE_SEGMENTS 16
#endif

#ifndef CLI_MAX_ERROR_LEN
#define CLI_MAX_ERROR_LEN 256
#endif

/*============================================================================
 * Forward Declarations
 *============================================================================*/

typedef struct cli_app cli_app;
typedef struct cli_command cli_command;
typedef struct cli_option cli_option;
typedef struct cli_arg_def cli_arg_def;
typedef struct cli_ctx cli_ctx;
typedef struct cli_allocator cli_allocator;
typedef struct cli_arena cli_arena;

/*============================================================================
 * Type Definitions
 *============================================================================*/

/* Option value types */
typedef enum cli_type {
    CLI_TYPE_BOOL,
    CLI_TYPE_INT,
    CLI_TYPE_FLOAT,
    CLI_TYPE_STRING,
    CLI_TYPE_ENUM,
    CLI_TYPE_COUNT, /* For -vvv style counting */
} cli_type;

/* Color output mode */
typedef enum cli_color_mode {
    CLI_COLOR_AUTO,   /* Detect TTY */
    CLI_COLOR_ALWAYS,
    CLI_COLOR_NEVER,
} cli_color_mode;

/* String view (non-owning) */
typedef struct cli_str {
    const char *ptr;
    size_t len;
} cli_str;

/* Handler function signature */
typedef int (*cli_handler_fn)(cli_ctx *ctx);

/* Middleware function signature */
typedef int (*cli_middleware_fn)(cli_ctx *ctx, cli_handler_fn next);

/*============================================================================
 * Option Definition
 *============================================================================*/

struct cli_option {
    const char *long_name;      /* "--depth" */
    const char *short_name;     /* "-d" (optional, can be NULL) */
    cli_type type;              /* CLI_TYPE_* */
    const char *description;    /* Help text */
    const char *default_val;    /* Default as string (parsed later) */
    const char *env_var;        /* Environment variable (optional) */
    const char *value_name;     /* Placeholder in help, e.g., "FILE" */
    const char **enum_values;   /* NULL-terminated array for CLI_TYPE_ENUM */
    bool required;
    bool hidden;                /* Hide from help */
};

/*============================================================================
 * Argument Definition (positional)
 *============================================================================*/

struct cli_arg_def {
    const char *name;           /* "file", "id" */
    const char *description;
    bool required;
    bool variadic;              /* Consumes remaining args */
};

/*============================================================================
 * Command Definition
 *============================================================================*/

struct cli_command {
    const char *route;              /* "borehole add :id" */
    const char *summary;            /* Short one-line description */
    const char *description;        /* Long description (optional) */
    cli_handler_fn handler;
    const cli_option *options;      /* Array of options */
    size_t options_count;
    const cli_arg_def *args;        /* Array of positional args */
    size_t args_count;
    const char *aliases;            /* Comma-separated aliases */
    bool hidden;                    /* Hide from help */
};

/*============================================================================
 * Mount Point (for sub-apps)
 *============================================================================*/

typedef struct cli_mount {
    const char *prefix;
    const cli_app *app;
} cli_mount;

/*============================================================================
 * Command Group (for organizing help output)
 *============================================================================*/

typedef struct cli_command_group {
    const char *name;           /* "Main Commands", "Advanced", etc. */
    const char *description;    /* Optional description */
    size_t start_idx;           /* Index of first command in this group */
    size_t count;               /* Number of commands in group */
} cli_command_group;

/*============================================================================
 * Application Definition
 *============================================================================*/

struct cli_app {
    const char *name;
    const char *version;
    const char *description;
    const char *author;
    
    const cli_command *commands;
    size_t commands_count;
    
    const cli_option *global_options;
    size_t global_options_count;
    
    cli_middleware_fn *middleware;
    size_t middleware_count;
    
    const cli_mount *mounts;
    size_t mounts_count;
    
    const cli_command_group *groups;
    size_t groups_count;
    
    cli_color_mode color;
};

/*============================================================================
 * Memory Management
 *============================================================================*/

struct cli_allocator {
    void *(*alloc)(size_t size, void *user_ctx);
    void (*free)(void *ptr, void *user_ctx);
    void *user_ctx;
};

struct cli_arena {
    uint8_t *buf;
    size_t cap;
    size_t pos;
};

/* Arena functions */
cli_arena cli_arena_init(void *buf, size_t size);
void *cli_arena_alloc(cli_arena *a, size_t size);
void cli_arena_reset(cli_arena *a);
size_t cli_arena_used(const cli_arena *a);

/* Create allocator from arena */
cli_allocator cli_allocator_from_arena(cli_arena *arena);

/*============================================================================
 * Parsed Values (internal, but exposed for advanced use)
 *============================================================================*/

typedef struct cli_param {
    cli_str name;
    cli_str value;
} cli_param;

typedef struct cli_opt_value {
    const cli_option *def;
    cli_str raw;
    bool present;
    bool from_env;
    union {
        bool b;
        int64_t i;
        double f;
        cli_str s;
        int count;  /* For CLI_TYPE_COUNT */
    } val;
} cli_opt_value;

/*============================================================================
 * Runtime Context
 *============================================================================*/

struct cli_ctx {
    /* App & command */
    const cli_app *app;
    const cli_command *cmd;
    
    /* Route params (:id etc.) */
    cli_param params[CLI_MAX_PARAMS];
    size_t params_count;
    
    /* Parsed options */
    cli_opt_value options[CLI_MAX_OPTIONS];
    size_t options_count;
    
    /* Positional args (after options) */
    const char *args[CLI_MAX_ARGS];
    size_t args_count;
    
    /* Raw argv */
    int argc;
    const char **argv;
    
    /* I/O */
    FILE *out;
    FILE *err;
    
    /* Memory */
    cli_allocator *alloc;
    
    /* User data */
    void *user_data;
    
    /* Color mode (resolved) */
    bool use_color;
    
    /* Error state */
    char error[CLI_MAX_ERROR_LEN];
    int exit_code;
    
    /* Internal: remaining argv after route match */
    int _arg_offset;
};

/*============================================================================
 * Run Options
 *============================================================================*/

typedef struct cli_run_opts {
    cli_allocator *alloc;
    FILE *out;
    FILE *err;
    void *user_data;
    cli_color_mode color;
} cli_run_opts;

/*============================================================================
 * Public API
 *============================================================================*/

/* Main entry points */
int cli_run(cli_app *app, int argc, char **argv);
int cli_run_ex(cli_app *app, int argc, char **argv, cli_run_opts *opts);

/* Parameter access (from route :id) */
const char *cli_param_str(cli_ctx *ctx, const char *name);
cli_str cli_param_get(cli_ctx *ctx, const char *name);
bool cli_param_exists(cli_ctx *ctx, const char *name);

/* Option access */
bool cli_opt_bool(cli_ctx *ctx, const char *name);
int64_t cli_opt_int(cli_ctx *ctx, const char *name);
double cli_opt_float(cli_ctx *ctx, const char *name);
const char *cli_opt_str(cli_ctx *ctx, const char *name);
int cli_opt_count(cli_ctx *ctx, const char *name);
bool cli_opt_present(cli_ctx *ctx, const char *name);

/* Positional args access */
size_t cli_nargs(cli_ctx *ctx);
const char *cli_arg(cli_ctx *ctx, size_t index);

/* Output helpers */
int cli_print(cli_ctx *ctx, const char *fmt, ...);
int cli_error(cli_ctx *ctx, const char *fmt, ...);
int cli_println(cli_ctx *ctx, const char *fmt, ...);

/* Error handling */
void cli_set_error(cli_ctx *ctx, const char *fmt, ...);
const char *cli_get_error(cli_ctx *ctx);

/* Help generation */
void cli_print_help(cli_ctx *ctx);
void cli_print_version(cli_ctx *ctx);

/* Shell completion generation */
void cli_print_completion_bash(cli_ctx *ctx);
void cli_print_completion_zsh(cli_ctx *ctx);
void cli_print_completion_fish(cli_ctx *ctx);

/* Built-in middleware */
int cli_mw_logging(cli_ctx *ctx, cli_handler_fn next);
int cli_mw_timing(cli_ctx *ctx, cli_handler_fn next);
int cli_mw_validate(cli_ctx *ctx, cli_handler_fn next);

/* Mounting sub-apps (dynamic) */
void cli_mount_app(cli_app *parent, const char *prefix, const cli_app *child);

/*============================================================================
 * Declaration Macros
 *============================================================================*/

/* Count array elements */
#define CLI__COUNT_ARRAY(arr) (sizeof(arr) / sizeof((arr)[0]))

/* Command array builder */
#define CLI_COMMANDS(...) \
    .commands = (cli_command[]){ __VA_ARGS__ }, \
    .commands_count = CLI__COUNT_ARRAY(((cli_command[]){ __VA_ARGS__ }))

/* Option array builder */
#define CLI_OPTIONS(...) \
    .options = (cli_option[]){ __VA_ARGS__ }, \
    .options_count = CLI__COUNT_ARRAY(((cli_option[]){ __VA_ARGS__ }))

/* Global options */
#define CLI_GLOBAL_OPTIONS(...) \
    .global_options = (const cli_option[]){ __VA_ARGS__ }, \
    .global_options_count = CLI__COUNT_ARRAY(((const cli_option[]){ __VA_ARGS__ }))

/* Args array builder */
#define CLI_ARGS(...) \
    .args = (const cli_arg_def[]){ __VA_ARGS__ }, \
    .args_count = CLI__COUNT_ARRAY(((const cli_arg_def[]){ __VA_ARGS__ }))

/* Mount array builder */
#define CLI_MOUNTS(...) \
    .mounts = (const cli_mount[]){ __VA_ARGS__ }, \
    .mounts_count = CLI__COUNT_ARRAY(((const cli_mount[]){ __VA_ARGS__ }))

/* Command groups builder */
#define CLI_COMMAND_GROUPS(...) \
    .groups = (const cli_command_group[]){ __VA_ARGS__ }, \
    .groups_count = CLI__COUNT_ARRAY(((const cli_command_group[]){ __VA_ARGS__ }))

/* Middleware array builder */
#define CLI_MIDDLEWARE(...) \
    .middleware = (cli_middleware_fn[]){ __VA_ARGS__ }, \
    .middleware_count = CLI__COUNT_ARRAY(((cli_middleware_fn[]){ __VA_ARGS__ }))

/* Option type helpers */
#define CLI_FLAG(long_name, short_name, desc) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_BOOL, .description = desc }

#define CLI_OPT_BOOL(long_name, short_name, desc, ...) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_BOOL, .description = desc, ##__VA_ARGS__ }

#define CLI_OPT_INT(long_name, short_name, desc, ...) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_INT, .description = desc, ##__VA_ARGS__ }

#define CLI_OPT_FLOAT(long_name, short_name, desc, ...) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_FLOAT, .description = desc, ##__VA_ARGS__ }

#define CLI_OPT_STR(long_name, short_name, desc, ...) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_STRING, .description = desc, ##__VA_ARGS__ }

#define CLI_OPT_ENUM(long_name, short_name, desc, ...) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_ENUM, .description = desc, ##__VA_ARGS__ }

#define CLI_OPT_COUNT(long_name, short_name, desc, ...) \
    { .long_name = long_name, .short_name = short_name, .type = CLI_TYPE_COUNT, .description = desc, ##__VA_ARGS__ }

/* Positional arg helper */
#define CLI_ARG(arg_name, desc, ...) \
    { .name = arg_name, .description = desc, __VA_ARGS__ }

#ifdef __cplusplus
}
#endif

/*============================================================================
 * Implementation
 *============================================================================*/

#ifdef CLI_IMPLEMENTATION

#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#define cli__isatty(fd) _isatty(fd)
#define cli__fileno(f) _fileno(f)
#else
#include <sys/ioctl.h>
#include <unistd.h>
int fileno(FILE *stream);  /* Forward declare if needed */
#define cli__isatty(fd) isatty(fd)
#define cli__fileno(f) fileno(f)
#endif

/*----------------------------------------------------------------------------
 * ANSI Color Codes
 *----------------------------------------------------------------------------*/

#define CLI_COL_RESET   "\033[0m"
#define CLI_COL_BOLD    "\033[1m"
#define CLI_COL_DIM     "\033[2m"
#define CLI_COL_RED     "\033[31m"
#define CLI_COL_GREEN   "\033[32m"
#define CLI_COL_YELLOW  "\033[33m"
#define CLI_COL_BLUE    "\033[34m"
#define CLI_COL_MAGENTA "\033[35m"
#define CLI_COL_CYAN    "\033[36m"

/*----------------------------------------------------------------------------
 * Internal Helpers
 *----------------------------------------------------------------------------*/

static inline bool cli__str_eq(const char *a, const char *b) {
    if (!a || !b) return a == b;
    return strcmp(a, b) == 0;
}

static inline bool cli__str_eq_n(const char *a, const char *b, size_t n) {
    if (!a || !b) return a == b;
    return strncmp(a, b, n) == 0;
}

static inline size_t cli__strlen(const char *s) {
    return s ? strlen(s) : 0;
}

static inline bool cli__str_starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return false;
    size_t plen = strlen(prefix);
    return strncmp(s, prefix, plen) == 0;
}

static inline cli_str cli__str_from_cstr(const char *s) {
    return (cli_str){ .ptr = s, .len = s ? strlen(s) : 0 };
}

static inline bool cli__str_view_eq(cli_str a, const char *b) {
    if (!b) return a.ptr == NULL;
    size_t blen = strlen(b);
    if (a.len != blen) return false;
    return strncmp(a.ptr, b, a.len) == 0;
}

/* Check if output should use color */
static bool cli__should_use_color(FILE *f, cli_color_mode mode) {
    if (mode == CLI_COLOR_ALWAYS) return true;
    if (mode == CLI_COLOR_NEVER) return false;
    /* CLI_COLOR_AUTO - check if TTY */
    return cli__isatty(cli__fileno(f));
}

/* Get terminal width */
static int cli__get_terminal_width(void) {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        return csbi.srWindow.Right - csbi.srWindow.Left + 1;
    }
#else
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) {
        return w.ws_col;
    }
#endif
    /* Check COLUMNS env var */
    const char *cols = getenv("COLUMNS");
    if (cols) {
        int c = atoi(cols);
        if (c > 0) return c;
    }
    return 80; /* Default */
}

/*----------------------------------------------------------------------------
 * Arena Allocator
 *----------------------------------------------------------------------------*/

cli_arena cli_arena_init(void *buf, size_t size) {
    return (cli_arena){
        .buf = (uint8_t *)buf,
        .cap = size,
        .pos = 0,
    };
}

void *cli_arena_alloc(cli_arena *a, size_t size) {
    /* Align to 8 bytes */
    size_t aligned = (size + 7) & ~(size_t)7;
    if (a->pos + aligned > a->cap) {
        return NULL; /* OOM */
    }
    void *ptr = a->buf + a->pos;
    a->pos += aligned;
    return ptr;
}

void cli_arena_reset(cli_arena *a) {
    a->pos = 0;
}

size_t cli_arena_used(const cli_arena *a) {
    return a->pos;
}

static void *cli__arena_alloc_wrapper(size_t size, void *user_ctx) {
    return cli_arena_alloc((cli_arena *)user_ctx, size);
}

static void cli__arena_free_wrapper(void *ptr, void *user_ctx) {
    (void)ptr;
    (void)user_ctx;
    /* Arena doesn't free individual allocations */
}

cli_allocator cli_allocator_from_arena(cli_arena *arena) {
    return (cli_allocator){
        .alloc = cli__arena_alloc_wrapper,
        .free = cli__arena_free_wrapper,
        .user_ctx = arena,
    };
}

/*----------------------------------------------------------------------------
 * Route Tokenization and Matching
 *----------------------------------------------------------------------------*/

typedef enum {
    CLI__TOK_STATIC,
    CLI__TOK_PARAM,
} cli__tok_type;

typedef struct {
    cli__tok_type type;
    cli_str value;
} cli__route_token;

typedef struct {
    cli__route_token tokens[CLI_MAX_ROUTE_SEGMENTS];
    size_t count;
} cli__route;

/* Tokenize a route string like "borehole add :id" */
static cli__route cli__tokenize_route(const char *route) {
    cli__route r = {0};
    if (!route) return r;
    
    const char *p = route;
    while (*p && r.count < CLI_MAX_ROUTE_SEGMENTS) {
        /* Skip whitespace */
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        
        const char *start = p;
        
        /* Check if param */
        if (*p == ':') {
            p++; /* Skip ':' */
            start = p;
            while (*p && !isspace((unsigned char)*p)) p++;
            r.tokens[r.count++] = (cli__route_token){
                .type = CLI__TOK_PARAM,
                .value = { .ptr = start, .len = (size_t)(p - start) },
            };
        } else {
            /* Static segment */
            while (*p && !isspace((unsigned char)*p)) p++;
            r.tokens[r.count++] = (cli__route_token){
                .type = CLI__TOK_STATIC,
                .value = { .ptr = start, .len = (size_t)(p - start) },
            };
        }
    }
    return r;
}

/* Check if a command name matches any of the command's aliases */
static bool cli__matches_alias(const cli_command *cmd, const char *name) {
    if (!cmd->aliases || !name) return false;
    
    const char *p = cmd->aliases;
    while (*p) {
        /* Skip whitespace and commas */
        while (*p && (*p == ' ' || *p == ',')) p++;
        if (!*p) break;
        
        /* Find end of current alias */
        const char *alias_start = p;
        while (*p && *p != ',' && *p != ' ') p++;
        size_t alias_len = (size_t)(p - alias_start);
        
        /* Check if it matches */
        if (strlen(name) == alias_len && strncmp(name, alias_start, alias_len) == 0) {
            return true;
        }
    }
    return false;
}

/* Match argv against a route, extracting params */
typedef struct {
    const cli_command *cmd;
    cli_param params[CLI_MAX_PARAMS];
    size_t params_count;
    int consumed; /* Number of argv consumed */
    bool matched;
} cli__match_result;

static cli__match_result cli__match_route(const cli_command *cmd, 
                                          int argc, const char **argv) {
    cli__match_result result = {0};
    
    cli__route route = cli__tokenize_route(cmd->route);
    if (route.count == 0) return result;
    
    /* Just match without counting static tokens (unused for now) */
    (void)0; /* Suppress warning */
    
    int arg_idx = 0;
    for (size_t tok_idx = 0; tok_idx < route.count; tok_idx++) {
        if (arg_idx >= argc) return result; /* Not enough args */
        
        cli__route_token *tok = &route.tokens[tok_idx];
        const char *arg = argv[arg_idx];
        
        /* Skip options in matching phase */
        while (arg_idx < argc && argv[arg_idx][0] == '-') {
            arg_idx++;
            if (arg_idx >= argc) return result;
            arg = argv[arg_idx];
        }
        
        if (tok->type == CLI__TOK_STATIC) {
            /* Must match exactly, or check aliases for first segment */
            bool matches = cli__str_eq_n(arg, tok->value.ptr, tok->value.len) &&
                          arg[tok->value.len] == '\0';
            
            /* If first segment and no match, check aliases */
            if (!matches && tok_idx == 0 && cmd->aliases) {
                matches = cli__matches_alias(cmd, arg);
            }
            
            if (!matches) {
                return result;
            }
            arg_idx++;
        } else {
            /* Param - capture value */
            if (result.params_count >= CLI_MAX_PARAMS) return result;
            result.params[result.params_count++] = (cli_param){
                .name = tok->value,
                .value = cli__str_from_cstr(arg),
            };
            arg_idx++;
        }
    }
    
    result.cmd = cmd;
    result.consumed = arg_idx;
    result.matched = true;
    return result;
}

/* Find best matching command */
static cli__match_result cli__find_command(const cli_app *app, 
                                           int argc, const char **argv) {
    cli__match_result best = {0};
    
    /* First, check mounted sub-apps */
    for (size_t i = 0; i < app->mounts_count; i++) {
        const cli_mount *mount = &app->mounts[i];
        /* Check if argv[0] matches the mount prefix */
        if (argc > 0 && cli__str_eq(argv[0], mount->prefix)) {
            /* Found a mount, recursively search the child app */
            cli__match_result m = cli__find_command(mount->app, argc - 1, argv + 1);
            if (m.matched) {
                /* Add 1 to consumed for the prefix */
                m.consumed++;
                if (m.consumed > best.consumed) {
                    best = m;
                }
            }
        }
    }
    
    /* Then check local commands */
    for (size_t i = 0; i < app->commands_count; i++) {
        cli__match_result m = cli__match_route(&app->commands[i], argc, argv);
        if (m.matched && m.consumed > best.consumed) {
            best = m;
        }
    }
    
    return best;
}

/*----------------------------------------------------------------------------
 * Option Parsing
 *----------------------------------------------------------------------------*/

/* Find option definition by name */
static const cli_option *cli__find_option(cli_ctx *ctx, const char *name) {
    /* Check command options */
    if (ctx->cmd && ctx->cmd->options) {
        for (size_t i = 0; i < ctx->cmd->options_count; i++) {
            const cli_option *opt = &ctx->cmd->options[i];
            if (cli__str_eq(opt->long_name, name) || 
                cli__str_eq(opt->short_name, name)) {
                return opt;
            }
        }
    }
    /* Check global options */
    if (ctx->app->global_options) {
        for (size_t i = 0; i < ctx->app->global_options_count; i++) {
            const cli_option *opt = &ctx->app->global_options[i];
            if (cli__str_eq(opt->long_name, name) || 
                cli__str_eq(opt->short_name, name)) {
                return opt;
            }
        }
    }
    return NULL;
}

/* Parse a value string into the appropriate type */
static bool cli__parse_value(cli_opt_value *ov, const char *raw) {
    ov->raw = cli__str_from_cstr(raw);
    
    switch (ov->def->type) {
        case CLI_TYPE_BOOL:
            if (!raw || cli__str_eq(raw, "true") || cli__str_eq(raw, "1")) {
                ov->val.b = true;
            } else if (cli__str_eq(raw, "false") || cli__str_eq(raw, "0")) {
                ov->val.b = false;
            } else {
                ov->val.b = true; /* Flag present = true */
            }
            break;
            
        case CLI_TYPE_INT: {
            if (!raw) return false;
            char *end;
            ov->val.i = strtoll(raw, &end, 10);
            if (*end != '\0') return false;
            break;
        }
        
        case CLI_TYPE_FLOAT: {
            if (!raw) return false;
            char *end;
            ov->val.f = strtod(raw, &end);
            if (*end != '\0') return false;
            break;
        }
        
        case CLI_TYPE_STRING:
            ov->val.s = cli__str_from_cstr(raw);
            break;
            
        case CLI_TYPE_ENUM: {
            if (!raw || !ov->def->enum_values) return false;
            bool found = false;
            for (const char **ev = ov->def->enum_values; *ev; ev++) {
                if (cli__str_eq(raw, *ev)) {
                    found = true;
                    break;
                }
            }
            if (!found) return false;
            ov->val.s = cli__str_from_cstr(raw);
            break;
        }
        
        case CLI_TYPE_COUNT:
            ov->val.count++;
            break;
    }
    
    ov->present = true;
    return true;
}

/* Set option value in context */
static cli_opt_value *cli__get_or_create_opt_value(cli_ctx *ctx, 
                                                    const cli_option *def) {
    /* Check if already exists */
    for (size_t i = 0; i < ctx->options_count; i++) {
        if (ctx->options[i].def == def) {
            return &ctx->options[i];
        }
    }
    /* Create new */
    if (ctx->options_count >= CLI_MAX_OPTIONS) return NULL;
    cli_opt_value *ov = &ctx->options[ctx->options_count++];
    *ov = (cli_opt_value){ .def = def };
    return ov;
}

/* Find similar option name for suggestions */
static const char *cli__find_similar_option(cli_ctx *ctx, const char *name) {
    const char *best = NULL;
    int best_score = 0;
    
    /* Simple prefix matching for now */
    (void)name; /* Suppress unused warning for now */
    
    /* Check all options */
    const cli_option *all_opts[] = { ctx->cmd ? ctx->cmd->options : NULL, 
                                      ctx->app->global_options };
    size_t all_counts[] = { ctx->cmd ? ctx->cmd->options_count : 0,
                            ctx->app->global_options_count };
    
    for (int set = 0; set < 2; set++) {
        const cli_option *opts = all_opts[set];
        size_t count = all_counts[set];
        if (!opts) continue;
        
        for (size_t i = 0; i < count; i++) {
            const char *opt_name = opts[i].long_name;
            if (!opt_name) continue;
            
            /* Skip -- prefix for comparison */
            if (cli__str_starts_with(opt_name, "--")) opt_name += 2;
            if (cli__str_starts_with(name, "--")) name += 2;
            
            /* Simple common prefix length */
            size_t j = 0;
            while (opt_name[j] && name[j] && opt_name[j] == name[j]) j++;
            
            if ((int)j > best_score) {
                best_score = (int)j;
                best = opts[i].long_name;
            }
        }
    }
    
    return (best_score >= 2) ? best : NULL;
}

/* Parse all options from argv */
static bool cli__parse_options(cli_ctx *ctx, int argc, const char **argv, 
                               int start_idx) {
    bool stop_parsing = false;
    
    for (int i = start_idx; i < argc; i++) {
        const char *arg = argv[i];
        
        /* Check for -- (stop option parsing) */
        if (cli__str_eq(arg, "--")) {
            stop_parsing = true;
            continue;
        }
        
        if (stop_parsing || arg[0] != '-') {
            /* Positional argument */
            if (ctx->args_count >= CLI_MAX_ARGS) {
                cli_set_error(ctx, "too many arguments");
                return false;
            }
            ctx->args[ctx->args_count++] = arg;
            continue;
        }
        
        /* Long option */
        if (cli__str_starts_with(arg, "--")) {
            const char *eq = strchr(arg, '=');
            char opt_name[64];
            const char *opt_value = NULL;
            
            if (eq) {
                size_t name_len = (size_t)(eq - arg);
                if (name_len >= sizeof(opt_name)) name_len = sizeof(opt_name) - 1;
                strncpy(opt_name, arg, name_len);
                opt_name[name_len] = '\0';
                opt_value = eq + 1;
            } else {
                strncpy(opt_name, arg, sizeof(opt_name) - 1);
                opt_name[sizeof(opt_name) - 1] = '\0';
            }
            
            /* Check for --no-flag syntax */
            bool negated = false;
            const char *check_name = opt_name;
            if (cli__str_starts_with(opt_name, "--no-")) {
                char pos_name[64];
                snprintf(pos_name, sizeof(pos_name), "--%s", opt_name + 5);
                const cli_option *opt = cli__find_option(ctx, pos_name);
                if (opt && opt->type == CLI_TYPE_BOOL) {
                    check_name = pos_name;
                    negated = true;
                }
            }
            
            const cli_option *opt = cli__find_option(ctx, check_name);
            if (!opt) {
                const char *suggestion = cli__find_similar_option(ctx, opt_name);
                if (suggestion) {
                    cli_set_error(ctx, "unknown option '%s'\n\n    Did you mean '%s'?", 
                                  opt_name, suggestion);
                } else {
                    cli_set_error(ctx, "unknown option '%s'", opt_name);
                }
                return false;
            }
            
            cli_opt_value *ov = cli__get_or_create_opt_value(ctx, opt);
            if (!ov) {
                cli_set_error(ctx, "too many options");
                return false;
            }
            
            /* Get value if needed */
            if (opt->type != CLI_TYPE_BOOL && opt->type != CLI_TYPE_COUNT) {
                if (!opt_value) {
                    if (i + 1 >= argc) {
                        cli_set_error(ctx, "option '%s' requires a value", opt_name);
                        return false;
                    }
                    opt_value = argv[++i];
                }
            }
            
            if (negated) {
                ov->val.b = false;
                ov->present = true;
            } else if (!cli__parse_value(ov, opt_value)) {
                cli_set_error(ctx, "invalid value '%s' for option '%s'", 
                              opt_value, opt_name);
                return false;
            }
        }
        /* Short option(s) */
        else if (arg[0] == '-') {
            for (size_t j = 1; arg[j]; j++) {
                char short_name[3] = { '-', arg[j], '\0' };
                const cli_option *opt = cli__find_option(ctx, short_name);
                
                if (!opt) {
                    cli_set_error(ctx, "unknown option '-%c'", arg[j]);
                    return false;
                }
                
                cli_opt_value *ov = cli__get_or_create_opt_value(ctx, opt);
                if (!ov) {
                    cli_set_error(ctx, "too many options");
                    return false;
                }
                
                /* If option needs value */
                if (opt->type != CLI_TYPE_BOOL && opt->type != CLI_TYPE_COUNT) {
                    const char *opt_value = NULL;
                    
                    /* Value can be rest of this arg or next arg */
                    if (arg[j + 1]) {
                        opt_value = &arg[j + 1];
                    } else if (i + 1 < argc) {
                        opt_value = argv[++i];
                    } else {
                        cli_set_error(ctx, "option '-%c' requires a value", arg[j]);
                        return false;
                    }
                    
                    if (!cli__parse_value(ov, opt_value)) {
                        cli_set_error(ctx, "invalid value '%s' for option '-%c'", 
                                      opt_value, arg[j]);
                        return false;
                    }
                    break; /* Rest of arg consumed as value */
                }
                
                cli__parse_value(ov, NULL);
            }
        }
    }
    
    /* Apply defaults for missing options */
    const cli_option *all_opts[] = { ctx->cmd ? ctx->cmd->options : NULL, 
                                      ctx->app->global_options };
    size_t all_counts[] = { ctx->cmd ? ctx->cmd->options_count : 0,
                            ctx->app->global_options_count };
    
    for (int set = 0; set < 2; set++) {
        const cli_option *opts = all_opts[set];
        size_t count = all_counts[set];
        if (!opts) continue;
        
        for (size_t i = 0; i < count; i++) {
            const cli_option *opt = &opts[i];
            
            /* Check if already present */
            bool found = false;
            for (size_t j = 0; j < ctx->options_count; j++) {
                if (ctx->options[j].def == opt) {
                    found = true;
                    break;
                }
            }
            
            if (!found) {
                /* Check environment variable */
                const char *env_val = opt->env_var ? getenv(opt->env_var) : NULL;
                if (env_val) {
                    cli_opt_value *ov = cli__get_or_create_opt_value(ctx, opt);
                    if (ov) {
                        cli__parse_value(ov, env_val);
                        ov->from_env = true;
                    }
                }
                /* Apply default */
                else if (opt->default_val) {
                    cli_opt_value *ov = cli__get_or_create_opt_value(ctx, opt);
                    if (ov) {
                        cli__parse_value(ov, opt->default_val);
                    }
                }
                /* Check required */
                else if (opt->required) {
                    cli_set_error(ctx, "required option '%s' not provided", 
                                  opt->long_name);
                    return false;
                }
            }
        }
    }
    
    return true;
}

/*----------------------------------------------------------------------------
 * Context Access Functions
 *----------------------------------------------------------------------------*/

const char *cli_param_str(cli_ctx *ctx, const char *name) {
    cli_str s = cli_param_get(ctx, name);
    return s.ptr; /* Note: may not be null-terminated if from string view */
}

cli_str cli_param_get(cli_ctx *ctx, const char *name) {
    for (size_t i = 0; i < ctx->params_count; i++) {
        if (cli__str_view_eq(ctx->params[i].name, name)) {
            return ctx->params[i].value;
        }
    }
    return (cli_str){0};
}

bool cli_param_exists(cli_ctx *ctx, const char *name) {
    for (size_t i = 0; i < ctx->params_count; i++) {
        if (cli__str_view_eq(ctx->params[i].name, name)) {
            return true;
        }
    }
    return false;
}

static cli_opt_value *cli__find_opt_value(cli_ctx *ctx, const char *name) {
    for (size_t i = 0; i < ctx->options_count; i++) {
        if (cli__str_eq(ctx->options[i].def->long_name, name) ||
            cli__str_eq(ctx->options[i].def->short_name, name)) {
            return &ctx->options[i];
        }
    }
    return NULL;
}

bool cli_opt_bool(cli_ctx *ctx, const char *name) {
    cli_opt_value *ov = cli__find_opt_value(ctx, name);
    return ov ? ov->val.b : false;
}

int64_t cli_opt_int(cli_ctx *ctx, const char *name) {
    cli_opt_value *ov = cli__find_opt_value(ctx, name);
    return ov ? ov->val.i : 0;
}

double cli_opt_float(cli_ctx *ctx, const char *name) {
    cli_opt_value *ov = cli__find_opt_value(ctx, name);
    return ov ? ov->val.f : 0.0;
}

const char *cli_opt_str(cli_ctx *ctx, const char *name) {
    cli_opt_value *ov = cli__find_opt_value(ctx, name);
    return ov ? ov->val.s.ptr : NULL;
}

int cli_opt_count(cli_ctx *ctx, const char *name) {
    cli_opt_value *ov = cli__find_opt_value(ctx, name);
    return ov ? ov->val.count : 0;
}

bool cli_opt_present(cli_ctx *ctx, const char *name) {
    cli_opt_value *ov = cli__find_opt_value(ctx, name);
    return ov ? ov->present : false;
}

size_t cli_nargs(cli_ctx *ctx) {
    return ctx->args_count;
}

const char *cli_arg(cli_ctx *ctx, size_t index) {
    if (index >= ctx->args_count) return NULL;
    return ctx->args[index];
}

/*----------------------------------------------------------------------------
 * Output Functions
 *----------------------------------------------------------------------------*/

int cli_print(cli_ctx *ctx, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int n = vfprintf(ctx->out, fmt, args);
    va_end(args);
    return n;
}

int cli_println(cli_ctx *ctx, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int n = vfprintf(ctx->out, fmt, args);
    va_end(args);
    fprintf(ctx->out, "\n");
    return n + 1;
}

int cli_error(cli_ctx *ctx, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int n = vfprintf(ctx->err, fmt, args);
    va_end(args);
    return n;
}

void cli_set_error(cli_ctx *ctx, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(ctx->error, CLI_MAX_ERROR_LEN, fmt, args);
    va_end(args);
}

const char *cli_get_error(cli_ctx *ctx) {
    return ctx->error[0] ? ctx->error : NULL;
}

/*----------------------------------------------------------------------------
 * Help Generation
 *----------------------------------------------------------------------------*/

/* Color helpers */
#define CLI__COL(ctx, code) ((ctx)->use_color ? (code) : "")

static void cli__print_wrapped(cli_ctx *ctx, const char *text, int indent, 
                               int width) {
    if (!text) return;
    
    int col = indent;
    const char *p = text;
    
    /* Print initial indent */
    for (int i = 0; i < indent; i++) fputc(' ', ctx->out);
    
    while (*p) {
        /* Find next word */
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        
        const char *word_start = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        int word_len = (int)(p - word_start);
        
        /* Check if word fits on current line */
        if (col + word_len + 1 > width && col > indent) {
            fprintf(ctx->out, "\n");
            for (int i = 0; i < indent; i++) fputc(' ', ctx->out);
            col = indent;
        } else if (col > indent) {
            fputc(' ', ctx->out);
            col++;
        }
        
        fprintf(ctx->out, "%.*s", word_len, word_start);
        col += word_len;
    }
    fprintf(ctx->out, "\n");
}

static void cli__print_option_help(cli_ctx *ctx, const cli_option *opt, 
                                   int name_width) {
    char name_buf[64];
    int pos = 0;
    
    /* Build option name string */
    if (opt->short_name) {
        pos += snprintf(name_buf + pos, sizeof(name_buf) - pos, "%s%s%s, ",
                        CLI__COL(ctx, CLI_COL_CYAN),
                        opt->short_name,
                        CLI__COL(ctx, CLI_COL_RESET));
    } else {
        pos += snprintf(name_buf + pos, sizeof(name_buf) - pos, "    ");
    }
    
    pos += snprintf(name_buf + pos, sizeof(name_buf) - pos, "%s%s%s",
                    CLI__COL(ctx, CLI_COL_CYAN),
                    opt->long_name,
                    CLI__COL(ctx, CLI_COL_RESET));
    
    /* Value placeholder */
    if (opt->type != CLI_TYPE_BOOL && opt->type != CLI_TYPE_COUNT) {
        const char *val_name = opt->value_name ? opt->value_name : "VALUE";
        pos += snprintf(name_buf + pos, sizeof(name_buf) - pos, " %s<%s>%s",
                        CLI__COL(ctx, CLI_COL_YELLOW),
                        val_name,
                        CLI__COL(ctx, CLI_COL_RESET));
    }
    
    /* Calculate visible length (without ANSI codes) */
    int visible_len = 0;
    if (opt->short_name) visible_len += (int)strlen(opt->short_name) + 2;
    else visible_len += 4;
    visible_len += (int)strlen(opt->long_name);
    if (opt->type != CLI_TYPE_BOOL && opt->type != CLI_TYPE_COUNT) {
        const char *val_name = opt->value_name ? opt->value_name : "VALUE";
        visible_len += 3 + (int)strlen(val_name);
    }
    
    fprintf(ctx->out, "    %s", name_buf);
    
    /* Padding */
    for (int i = visible_len; i < name_width; i++) fputc(' ', ctx->out);
    
    /* Description */
    if (opt->description) {
        fprintf(ctx->out, "  %s", opt->description);
    }
    
    /* Default value */
    if (opt->default_val) {
        fprintf(ctx->out, " %s[default: %s]%s", 
                CLI__COL(ctx, CLI_COL_DIM),
                opt->default_val,
                CLI__COL(ctx, CLI_COL_RESET));
    }
    
    /* Required */
    if (opt->required) {
        fprintf(ctx->out, " %s[required]%s",
                CLI__COL(ctx, CLI_COL_RED),
                CLI__COL(ctx, CLI_COL_RESET));
    }
    
    fprintf(ctx->out, "\n");
    
    /* Enum values */
    if (opt->type == CLI_TYPE_ENUM && opt->enum_values) {
        fprintf(ctx->out, "    ");
        for (int i = 0; i < name_width + 2; i++) fputc(' ', ctx->out);
        fprintf(ctx->out, "%s[possible values: ", CLI__COL(ctx, CLI_COL_DIM));
        for (const char **ev = opt->enum_values; *ev; ev++) {
            if (ev != opt->enum_values) fprintf(ctx->out, ", ");
            fprintf(ctx->out, "%s", *ev);
        }
        fprintf(ctx->out, "]%s\n", CLI__COL(ctx, CLI_COL_RESET));
    }
}

void cli_print_help(cli_ctx *ctx) {
    int width = cli__get_terminal_width();
    (void)width; /* TODO: Use for wrapping */
    
    /* App name and version */
    fprintf(ctx->out, "%s%s%s", 
            CLI__COL(ctx, CLI_COL_BOLD),
            ctx->app->name,
            CLI__COL(ctx, CLI_COL_RESET));
    if (ctx->app->version) {
        fprintf(ctx->out, " %sv%s%s", 
                CLI__COL(ctx, CLI_COL_DIM),
                ctx->app->version,
                CLI__COL(ctx, CLI_COL_RESET));
    }
    fprintf(ctx->out, "\n");
    
    /* Description */
    if (ctx->app->description) {
        fprintf(ctx->out, "%s\n", ctx->app->description);
    }
    
    fprintf(ctx->out, "\n");
    
    /* Command-specific help */
    if (ctx->cmd) {
        /* Usage */
        fprintf(ctx->out, "%sUSAGE:%s\n", 
                CLI__COL(ctx, CLI_COL_YELLOW),
                CLI__COL(ctx, CLI_COL_RESET));
        fprintf(ctx->out, "    %s %s", ctx->app->name, ctx->cmd->route);
        
        /* Show positional arguments */
        if (ctx->cmd->args && ctx->cmd->args_count > 0) {
            for (size_t i = 0; i < ctx->cmd->args_count; i++) {
                const cli_arg_def *arg = &ctx->cmd->args[i];
                fprintf(ctx->out, " ");
                if (!arg->required) fprintf(ctx->out, "[");
                fprintf(ctx->out, "%s<%s>%s", 
                       CLI__COL(ctx, CLI_COL_YELLOW),
                       arg->name,
                       CLI__COL(ctx, CLI_COL_RESET));
                if (arg->variadic) fprintf(ctx->out, "...");
                if (!arg->required) fprintf(ctx->out, "]");
            }
        }
        
        if (ctx->cmd->options_count > 0 || ctx->app->global_options_count > 0) {
            fprintf(ctx->out, " [OPTIONS]");
        }
        fprintf(ctx->out, "\n\n");
        
        /* Long description */
        if (ctx->cmd->description) {
            fprintf(ctx->out, "%s\n\n", ctx->cmd->description);
        } else if (ctx->cmd->summary) {
            fprintf(ctx->out, "%s\n\n", ctx->cmd->summary);
        }
        
        /* Positional arguments section */
        if (ctx->cmd->args && ctx->cmd->args_count > 0) {
            fprintf(ctx->out, "%sARGUMENTS:%s\n",
                   CLI__COL(ctx, CLI_COL_YELLOW),
                   CLI__COL(ctx, CLI_COL_RESET));
            for (size_t i = 0; i < ctx->cmd->args_count; i++) {
                const cli_arg_def *arg = &ctx->cmd->args[i];
                fprintf(ctx->out, "    %s<%s>%s", 
                       CLI__COL(ctx, CLI_COL_CYAN),
                       arg->name,
                       CLI__COL(ctx, CLI_COL_RESET));
                if (arg->variadic) fprintf(ctx->out, "...");
                fprintf(ctx->out, "      %s", arg->description ? arg->description : "");
                if (arg->required) {
                    fprintf(ctx->out, " %s[required]%s",
                           CLI__COL(ctx, CLI_COL_RED),
                           CLI__COL(ctx, CLI_COL_RESET));
                }
                fprintf(ctx->out, "\n");
            }
            fprintf(ctx->out, "\n");
        }
        
        /* Command options */
        if (ctx->cmd->options_count > 0) {
            fprintf(ctx->out, "%sOPTIONS:%s\n",
                    CLI__COL(ctx, CLI_COL_YELLOW),
                    CLI__COL(ctx, CLI_COL_RESET));
            for (size_t i = 0; i < ctx->cmd->options_count; i++) {
                if (!ctx->cmd->options[i].hidden) {
                    cli__print_option_help(ctx, &ctx->cmd->options[i], 24);
                }
            }
            fprintf(ctx->out, "\n");
        }
    } else {
        /* Usage */
        fprintf(ctx->out, "%sUSAGE:%s\n",
                CLI__COL(ctx, CLI_COL_YELLOW),
                CLI__COL(ctx, CLI_COL_RESET));
        fprintf(ctx->out, "    %s <COMMAND> [OPTIONS]\n\n", ctx->app->name);
        
        /* Commands */
        if (ctx->app->commands_count > 0 || ctx->app->mounts_count > 0) {
            /* Find max command length */
            int max_len = 0;
            for (size_t i = 0; i < ctx->app->commands_count; i++) {
                if (!ctx->app->commands[i].hidden) {
                    int len = (int)strlen(ctx->app->commands[i].route);
                    if (len > max_len) max_len = len;
                }
            }
            /* Also check mount prefixes */
            for (size_t i = 0; i < ctx->app->mounts_count; i++) {
                int len = (int)strlen(ctx->app->mounts[i].prefix);
                if (len > max_len) max_len = len;
            }
            
            /* Check if we have groups */
            if (ctx->app->groups && ctx->app->groups_count > 0) {
                /* Print commands by group */
                for (size_t g = 0; g < ctx->app->groups_count; g++) {
                    const cli_command_group *group = &ctx->app->groups[g];
                    
                    fprintf(ctx->out, "%s%s:%s\n",
                           CLI__COL(ctx, CLI_COL_YELLOW),
                           group->name,
                           CLI__COL(ctx, CLI_COL_RESET));
                    
                    if (group->description) {
                        fprintf(ctx->out, "%s\n", group->description);
                    }
                    
                    /* Print commands in this group */
                    for (size_t i = group->start_idx; 
                         i < group->start_idx + group->count && i < ctx->app->commands_count; 
                         i++) {
                        const cli_command *cmd = &ctx->app->commands[i];
                        if (cmd->hidden) continue;
                        
                        fprintf(ctx->out, "    %s%s%s",
                               CLI__COL(ctx, CLI_COL_CYAN),
                               cmd->route,
                               CLI__COL(ctx, CLI_COL_RESET));
                        
                        int len = (int)strlen(cmd->route);
                        for (int j = len; j < max_len + 2; j++) fputc(' ', ctx->out);
                        
                        if (cmd->summary) {
                            fprintf(ctx->out, "  %s", cmd->summary);
                        }
                        fprintf(ctx->out, "\n");
                    }
                    fprintf(ctx->out, "\n");
                }
                
                /* Print mounted sub-apps separately */
                if (ctx->app->mounts_count > 0) {
                    fprintf(ctx->out, "%sMOUNTED COMMANDS:%s\n",
                           CLI__COL(ctx, CLI_COL_YELLOW),
                           CLI__COL(ctx, CLI_COL_RESET));
                    
                    for (size_t i = 0; i < ctx->app->mounts_count; i++) {
                        const cli_mount *mount = &ctx->app->mounts[i];
                        
                        fprintf(ctx->out, "    %s%s%s",
                               CLI__COL(ctx, CLI_COL_CYAN),
                               mount->prefix,
                               CLI__COL(ctx, CLI_COL_RESET));
                        
                        int len = (int)strlen(mount->prefix);
                        for (int j = len; j < max_len + 2; j++) fputc(' ', ctx->out);
                        
                        if (mount->app->description) {
                            fprintf(ctx->out, "  %s", mount->app->description);
                        } else {
                            fprintf(ctx->out, "  %s commands", mount->prefix);
                        }
                        fprintf(ctx->out, "\n");
                    }
                    fprintf(ctx->out, "\n");
                }
            } else {
                /* No groups - print all commands together */
                fprintf(ctx->out, "%sCOMMANDS:%s\n",
                       CLI__COL(ctx, CLI_COL_YELLOW),
                       CLI__COL(ctx, CLI_COL_RESET));
                
                /* Print local commands */
                for (size_t i = 0; i < ctx->app->commands_count; i++) {
                    const cli_command *cmd = &ctx->app->commands[i];
                    if (cmd->hidden) continue;
                    
                    fprintf(ctx->out, "    %s%s%s",
                           CLI__COL(ctx, CLI_COL_CYAN),
                           cmd->route,
                           CLI__COL(ctx, CLI_COL_RESET));
                    
                    int len = (int)strlen(cmd->route);
                    for (int j = len; j < max_len + 2; j++) fputc(' ', ctx->out);
                    
                    if (cmd->summary) {
                        fprintf(ctx->out, "  %s", cmd->summary);
                    }
                    fprintf(ctx->out, "\n");
                }
                
                /* Print mounted sub-apps */
                for (size_t i = 0; i < ctx->app->mounts_count; i++) {
                    const cli_mount *mount = &ctx->app->mounts[i];
                    
                    fprintf(ctx->out, "    %s%s%s",
                           CLI__COL(ctx, CLI_COL_CYAN),
                           mount->prefix,
                           CLI__COL(ctx, CLI_COL_RESET));
                    
                    int len = (int)strlen(mount->prefix);
                    for (int j = len; j < max_len + 2; j++) fputc(' ', ctx->out);
                    
                    if (mount->app->description) {
                        fprintf(ctx->out, "  %s", mount->app->description);
                    } else {
                        fprintf(ctx->out, "  %s commands", mount->prefix);
                    }
                    fprintf(ctx->out, "\n");
                }
                fprintf(ctx->out, "\n");
            }
        }
    }
    
    /* Global options */
    if (ctx->app->global_options_count > 0) {
        fprintf(ctx->out, "%sGLOBAL OPTIONS:%s\n",
                CLI__COL(ctx, CLI_COL_YELLOW),
                CLI__COL(ctx, CLI_COL_RESET));
        for (size_t i = 0; i < ctx->app->global_options_count; i++) {
            if (!ctx->app->global_options[i].hidden) {
                cli__print_option_help(ctx, &ctx->app->global_options[i], 24);
            }
        }
        fprintf(ctx->out, "\n");
    }
    
    /* Built-in options */
    fprintf(ctx->out, "    %s-h%s, %s--help%s      Print help\n",
            CLI__COL(ctx, CLI_COL_CYAN), CLI__COL(ctx, CLI_COL_RESET),
            CLI__COL(ctx, CLI_COL_CYAN), CLI__COL(ctx, CLI_COL_RESET));
    fprintf(ctx->out, "    %s-V%s, %s--version%s   Print version\n",
            CLI__COL(ctx, CLI_COL_CYAN), CLI__COL(ctx, CLI_COL_RESET),
            CLI__COL(ctx, CLI_COL_CYAN), CLI__COL(ctx, CLI_COL_RESET));
    
    if (!ctx->cmd) {
        fprintf(ctx->out, "\nRun '%s%s <COMMAND> --help%s' for more information.\n",
                CLI__COL(ctx, CLI_COL_BOLD),
                ctx->app->name,
                CLI__COL(ctx, CLI_COL_RESET));
    }
}

void cli_print_version(cli_ctx *ctx) {
    fprintf(ctx->out, "%s %s\n", ctx->app->name, 
            ctx->app->version ? ctx->app->version : "0.0.0");
}

/*----------------------------------------------------------------------------
 * Built-in Middleware
 *----------------------------------------------------------------------------*/

/**
 * Logging middleware - prints command execution info
 * Usage: .middleware = (cli_middleware_fn[]){ cli_mw_logging, NULL }
 */
int cli_mw_logging(cli_ctx *ctx, cli_handler_fn next) {
    /* Print command being executed */
    fprintf(ctx->out, "%s[cli]%s Executing: %s",
            CLI__COL(ctx, CLI_COL_CYAN),
            CLI__COL(ctx, CLI_COL_RESET),
            ctx->app->name);
    
    for (int i = 0; i < ctx->argc; i++) {
        fprintf(ctx->out, " %s", ctx->argv[i]);
    }
    fprintf(ctx->out, "\n");
    
    /* Execute next middleware/handler */
    int result = next(ctx);
    
    /* Print result */
    if (result == 0) {
        fprintf(ctx->out, "%s[cli]%s Command completed successfully\n",
                CLI__COL(ctx, CLI_COL_GREEN),
                CLI__COL(ctx, CLI_COL_RESET));
    } else {
        fprintf(ctx->err, "%s[cli]%s Command failed with code %d\n",
                CLI__COL(ctx, CLI_COL_RED),
                CLI__COL(ctx, CLI_COL_RESET),
                result);
    }
    
    return result;
}

/**
 * Timing middleware - measures and prints execution time
 * Usage: .middleware = (cli_middleware_fn[]){ cli_mw_timing, NULL }
 */
int cli_mw_timing(cli_ctx *ctx, cli_handler_fn next) {
    #include <time.h>
    
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    /* Execute next middleware/handler */
    int result = next(ctx);
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    /* Calculate elapsed time in milliseconds */
    long ms = (end.tv_sec - start.tv_sec) * 1000L + 
              (end.tv_nsec - start.tv_nsec) / 1000000L;
    
    fprintf(ctx->out, "%s[cli]%s Execution time: %ld ms\n",
            CLI__COL(ctx, CLI_COL_YELLOW),
            CLI__COL(ctx, CLI_COL_RESET),
            ms);
    
    return result;
}

/**
 * Validation middleware - ensures required params are present
 * Usage: .middleware = (cli_middleware_fn[]){ cli_mw_validate, NULL }
 */
int cli_mw_validate(cli_ctx *ctx, cli_handler_fn next) {
    /* Check if command has required options that aren't set */
    if (ctx->cmd && ctx->cmd->options) {
        for (size_t i = 0; i < ctx->cmd->options_count; i++) {
            const cli_option *opt = &ctx->cmd->options[i];
            
            if (opt->required) {
                bool found = false;
                for (size_t j = 0; j < ctx->options_count; j++) {
                    if (ctx->options[j].def == opt && ctx->options[j].present) {
                        found = true;
                        break;
                    }
                }
                
                if (!found && !opt->default_val) {
                    cli_set_error(ctx, "required option '%s' not provided", opt->long_name);
                    return 1;
                }
            }
        }
    }
    
    return next(ctx);
}

/*----------------------------------------------------------------------------
 * Shell Completion Generation
 *----------------------------------------------------------------------------*/

/**
 * Generate bash completion script
 */
void cli_print_completion_bash(cli_ctx *ctx) {
    const char *name = ctx->app->name;
    
    fprintf(ctx->out, "# bash completion for %s\n", name);
    fprintf(ctx->out, "_%s_completion() {\n", name);
    fprintf(ctx->out, "    local cur prev opts\n");
    fprintf(ctx->out, "    COMPREPLY=()\n");
    fprintf(ctx->out, "    cur=\"${COMP_WORDS[COMP_CWORD]}\"\n");
    fprintf(ctx->out, "    prev=\"${COMP_WORDS[COMP_CWORD-1]}\"\n\n");
    
    /* Commands - track seen to avoid duplicates */
    fprintf(ctx->out, "    # Commands\n");
    fprintf(ctx->out, "    local commands=\"");
    
    /* Simple duplicate tracking using a small array */
    const char *seen[128] = {0};
    size_t seen_count = 0;
    
    for (size_t i = 0; i < ctx->app->commands_count; i++) {
        if (!ctx->app->commands[i].hidden) {
            /* Extract first word of route */
            const char *route = ctx->app->commands[i].route;
            const char *space = strchr(route, ' ');
            size_t len = space ? (size_t)(space - route) : strlen(route);
            
            /* Check if already seen */
            bool duplicate = false;
            for (size_t j = 0; j < seen_count; j++) {
                if (strncmp(seen[j], route, len) == 0 && 
                    (seen[j][len] == '\0' || seen[j][len] == ' ')) {
                    duplicate = true;
                    break;
                }
            }
            
            if (!duplicate && seen_count < 128) {
                seen[seen_count++] = route;
                fprintf(ctx->out, "%.*s ", (int)len, route);
            }
        }
    }
    
    /* Mounted sub-apps */
    for (size_t i = 0; i < ctx->app->mounts_count; i++) {
        fprintf(ctx->out, "%s ", ctx->app->mounts[i].prefix);
    }
    fprintf(ctx->out, "\"\n\n");
    
    /* Global options */
    if (ctx->app->global_options_count > 0) {
        fprintf(ctx->out, "    # Global options\n");
        fprintf(ctx->out, "    local opts=\"");
        for (size_t i = 0; i < ctx->app->global_options_count; i++) {
            const cli_option *opt = &ctx->app->global_options[i];
            if (opt->long_name) fprintf(ctx->out, "%s ", opt->long_name);
            if (opt->short_name) fprintf(ctx->out, "%s ", opt->short_name);
        }
        fprintf(ctx->out, "--help -h --version -V\"\n\n");
    }
    
    fprintf(ctx->out, "    if [[ ${cur} == -* ]] ; then\n");
    fprintf(ctx->out, "        COMPREPLY=( $(compgen -W \"${opts}\" -- ${cur}) )\n");
    fprintf(ctx->out, "        return 0\n");
    fprintf(ctx->out, "    fi\n\n");
    
    fprintf(ctx->out, "    COMPREPLY=( $(compgen -W \"${commands}\" -- ${cur}) )\n");
    fprintf(ctx->out, "    return 0\n");
    fprintf(ctx->out, "}\n\n");
    fprintf(ctx->out, "complete -F _%s_completion %s\n", name, name);
}

/**
 * Generate zsh completion script
 */
void cli_print_completion_zsh(cli_ctx *ctx) {
    const char *name = ctx->app->name;
    
    fprintf(ctx->out, "#compdef %s\n\n", name);
    fprintf(ctx->out, "_%s() {\n", name);
    fprintf(ctx->out, "    local -a commands\n");
    fprintf(ctx->out, "    commands=(\n");
    
    /* Commands */
    for (size_t i = 0; i < ctx->app->commands_count; i++) {
        if (!ctx->app->commands[i].hidden) {
            const cli_command *cmd = &ctx->app->commands[i];
            /* Extract first word */
            const char *route = cmd->route;
            const char *space = strchr(route, ' ');
            if (space) {
                fprintf(ctx->out, "        '%.*s:%s'\n", 
                       (int)(space - route), route,
                       cmd->summary ? cmd->summary : "");
            } else {
                fprintf(ctx->out, "        '%s:%s'\n", 
                       route, cmd->summary ? cmd->summary : "");
            }
        }
    }
    
    /* Mounted sub-apps */
    for (size_t i = 0; i < ctx->app->mounts_count; i++) {
        const cli_mount *mount = &ctx->app->mounts[i];
        fprintf(ctx->out, "        '%s:%s'\n",
               mount->prefix,
               mount->app->description ? mount->app->description : "");
    }
    
    fprintf(ctx->out, "    )\n\n");
    fprintf(ctx->out, "    _describe 'command' commands\n");
    fprintf(ctx->out, "}\n\n");
    fprintf(ctx->out, "_%s \"$@\"\n", name);
}

/**
 * Generate fish completion script
 */
void cli_print_completion_fish(cli_ctx *ctx) {
    const char *name = ctx->app->name;
    
    fprintf(ctx->out, "# fish completion for %s\n\n", name);
    
    /* Commands */
    for (size_t i = 0; i < ctx->app->commands_count; i++) {
        if (!ctx->app->commands[i].hidden) {
            const cli_command *cmd = &ctx->app->commands[i];
            /* Extract first word */
            const char *route = cmd->route;
            const char *space = strchr(route, ' ');
            if (space) {
                fprintf(ctx->out, "complete -c %s -n \"__fish_use_subcommand\" -a '%.*s' -d '%s'\n",
                       name, (int)(space - route), route,
                       cmd->summary ? cmd->summary : "");
            } else {
                fprintf(ctx->out, "complete -c %s -n \"__fish_use_subcommand\" -a '%s' -d '%s'\n",
                       name, route, cmd->summary ? cmd->summary : "");
            }
        }
    }
    
    /* Mounted sub-apps */
    for (size_t i = 0; i < ctx->app->mounts_count; i++) {
        const cli_mount *mount = &ctx->app->mounts[i];
        fprintf(ctx->out, "complete -c %s -n \"__fish_use_subcommand\" -a '%s' -d '%s'\n",
               name, mount->prefix,
               mount->app->description ? mount->app->description : "");
    }
    
    /* Global options */
    if (ctx->app->global_options_count > 0) {
        fprintf(ctx->out, "\n# Global options\n");
        for (size_t i = 0; i < ctx->app->global_options_count; i++) {
            const cli_option *opt = &ctx->app->global_options[i];
            if (opt->long_name) {
                fprintf(ctx->out, "complete -c %s -l %s -d '%s'\n",
                       name, opt->long_name + 2,  /* Skip -- */
                       opt->description ? opt->description : "");
            }
            if (opt->short_name) {
                fprintf(ctx->out, "complete -c %s -s %c -d '%s'\n",
                       name, opt->short_name[1],  /* Skip - */
                       opt->description ? opt->description : "");
            }
        }
    }
}

/*----------------------------------------------------------------------------
 * Error Display
 *----------------------------------------------------------------------------*/

/* Calculate similarity between two strings (simple common prefix length) */
static int cli__string_similarity(const char *a, const char *b) {
    int score = 0;
    while (*a && *b && *a == *b) {
        score++;
        a++;
        b++;
    }
    return score;
}

/* Find and print suggested commands similar to the given name */
static void cli__suggest_commands(cli_ctx *ctx, const char *unknown_cmd) {
    if (!unknown_cmd) return;
    
    /* Find up to 3 similar commands */
    typedef struct {
        const char *name;
        int score;
    } suggestion;
    
    suggestion suggestions[3] = {0};
    int min_score = 2; /* Minimum similarity to suggest */
    
    /* Check all commands */
    for (size_t i = 0; i < ctx->app->commands_count; i++) {
        const cli_command *cmd = &ctx->app->commands[i];
        if (cmd->hidden) continue;
        
        /* Get first word of route */
        const char *route = cmd->route;
        const char *space = strchr(route, ' ');
        size_t len = space ? (size_t)(space - route) : strlen(route);
        
        /* Calculate similarity */
        int score = cli__string_similarity(unknown_cmd, route);
        
        /* Also check aliases */
        if (cmd->aliases && score < (int)len) {
            const char *p = cmd->aliases;
            while (*p) {
                while (*p && (*p == ' ' || *p == ',')) p++;
                if (!*p) break;
                const char *alias_start = p;
                while (*p && *p != ',' && *p != ' ') p++;
                int alias_score = cli__string_similarity(unknown_cmd, alias_start);
                if (alias_score > score) score = alias_score;
            }
        }
        
        /* Keep top 3 suggestions */
        if (score >= min_score) {
            for (int j = 0; j < 3; j++) {
                if (score > suggestions[j].score) {
                    /* Shift down */
                    for (int k = 2; k > j; k--) {
                        suggestions[k] = suggestions[k-1];
                    }
                    suggestions[j].name = route;
                    suggestions[j].score = score;
                    break;
                }
            }
        }
    }
    
    /* Check mounted sub-apps */
    for (size_t i = 0; i < ctx->app->mounts_count; i++) {
        const char *prefix = ctx->app->mounts[i].prefix;
        int score = cli__string_similarity(unknown_cmd, prefix);
        
        if (score >= min_score) {
            for (int j = 0; j < 3; j++) {
                if (score > suggestions[j].score) {
                    for (int k = 2; k > j; k--) {
                        suggestions[k] = suggestions[k-1];
                    }
                    suggestions[j].name = prefix;
                    suggestions[j].score = score;
                    break;
                }
            }
        }
    }
    
    /* Print suggestions */
    if (suggestions[0].name) {
        fprintf(ctx->err, "\n%sDid you mean:%s\n",
               CLI__COL(ctx, CLI_COL_YELLOW),
               CLI__COL(ctx, CLI_COL_RESET));
        for (int i = 0; i < 3 && suggestions[i].name; i++) {
            /* Extract first word if it's a route */
            const char *name = suggestions[i].name;
            const char *space = strchr(name, ' ');
            if (space) {
                fprintf(ctx->err, "    %s%.*s%s\n",
                       CLI__COL(ctx, CLI_COL_CYAN),
                       (int)(space - name), name,
                       CLI__COL(ctx, CLI_COL_RESET));
            } else {
                fprintf(ctx->err, "    %s%s%s\n",
                       CLI__COL(ctx, CLI_COL_CYAN),
                       name,
                       CLI__COL(ctx, CLI_COL_RESET));
            }
        }
    }
}

static void cli__print_error(cli_ctx *ctx) {
    fprintf(ctx->err, "%serror:%s %s\n",
            CLI__COL(ctx, CLI_COL_RED CLI_COL_BOLD),
            CLI__COL(ctx, CLI_COL_RESET),
            ctx->error);
    
    fprintf(ctx->err, "\nFor more information, try '%s--help%s'.\n",
            CLI__COL(ctx, CLI_COL_CYAN),
            CLI__COL(ctx, CLI_COL_RESET));
}

/*----------------------------------------------------------------------------
 * Middleware Execution
 *----------------------------------------------------------------------------*/

typedef struct {
    cli_middleware_fn *mw;
    size_t mw_count;
    size_t mw_index;
    cli_handler_fn handler;
} cli__mw_chain;

/* Global chain for current execution (stack-based, no heap) */
static __thread cli__mw_chain cli__current_chain;

static int cli__mw_next(cli_ctx *ctx) {
    cli__mw_chain *chain = &cli__current_chain;
    
    if (chain->mw_index < chain->mw_count) {
        cli_middleware_fn mw = chain->mw[chain->mw_index++];
        return mw(ctx, cli__mw_next);
    }
    
    if (chain->handler) {
        return chain->handler(ctx);
    }
    
    return 0;
}

static int cli__run_with_middleware(cli_ctx *ctx, cli_middleware_fn *mw, 
                                    size_t mw_count, cli_handler_fn handler) {
    cli__current_chain = (cli__mw_chain){
        .mw = mw,
        .mw_count = mw_count,
        .mw_index = 0,
        .handler = handler,
    };
    
    return cli__mw_next(ctx);
}

/*----------------------------------------------------------------------------
 * Main Entry Points
 *----------------------------------------------------------------------------*/

int cli_run(cli_app *app, int argc, char **argv) {
    return cli_run_ex(app, argc, argv, NULL);
}

int cli_run_ex(cli_app *app, int argc, char **argv, cli_run_opts *opts) {
    /* Initialize context */
    cli_ctx ctx = {
        .app = app,
        .argc = argc,
        .argv = (const char **)argv,
        .out = opts && opts->out ? opts->out : stdout,
        .err = opts && opts->err ? opts->err : stderr,
        .alloc = opts ? opts->alloc : NULL,
        .user_data = opts ? opts->user_data : NULL,
    };
    
    /* Determine color mode */
    cli_color_mode color = opts ? opts->color : app->color;
    ctx.use_color = cli__should_use_color(ctx.out, color);
    
    /* Skip program name */
    argc--;
    argv++;
    
    /* Pre-parse global options before routing */
    /* This allows: myapp --global-opt command args */
    const char *new_argv[CLI_MAX_ARGS];
    int new_argc = 0;
    int i = 0;
    
    while (i < argc) {
        const char *arg = argv[i];
        
        /* Stop at first non-option (command) */
        if (arg[0] != '-') {
            /* Copy remaining args */
            while (i < argc) {
                new_argv[new_argc++] = argv[i++];
            }
            break;
        }
        
        /* Check if this is a global option */
        bool is_global = false;
        const cli_option *global_opt = NULL;
        
        if (cli__str_starts_with(arg, "--")) {
            /* Long option */
            char opt_name[64];
            const char *eq = strchr(arg, '=');
            if (eq) {
                size_t len = (size_t)(eq - arg);
                if (len >= sizeof(opt_name)) len = sizeof(opt_name) - 1;
                strncpy(opt_name, arg, len);
                opt_name[len] = '\0';
            } else {
                strncpy(opt_name, arg, sizeof(opt_name) - 1);
                opt_name[sizeof(opt_name) - 1] = '\0';
            }
            
            /* Check if it's a global option */
            for (size_t j = 0; j < app->global_options_count; j++) {
                if (cli__str_eq(app->global_options[j].long_name, opt_name)) {
                    is_global = true;
                    global_opt = &app->global_options[j];
                    break;
                }
            }
        } else if (arg[0] == '-' && arg[1] != '-') {
            /* Short option */
            char short_name[3] = { '-', arg[1], '\0' };
            for (size_t j = 0; j < app->global_options_count; j++) {
                if (cli__str_eq(app->global_options[j].short_name, short_name)) {
                    is_global = true;
                    global_opt = &app->global_options[j];
                    break;
                }
            }
        }
        
        /* If not a global option, keep it for later parsing */
        if (!is_global) {
            new_argv[new_argc++] = arg;
            i++;
        } else {
            /* Parse global option now */
            cli_opt_value *ov = cli__get_or_create_opt_value(&ctx, global_opt);
            if (!ov) {
                cli_set_error(&ctx, "too many options");
                cli__print_error(&ctx);
                return 1;
            }
            
            const char *opt_value = NULL;
            const char *eq = strchr(arg, '=');
            
            if (eq) {
                opt_value = eq + 1;
                i++;
            } else if (global_opt->type != CLI_TYPE_BOOL && 
                      global_opt->type != CLI_TYPE_COUNT) {
                if (i + 1 >= argc) {
                    cli_set_error(&ctx, "option '%s' requires a value", arg);
                    cli__print_error(&ctx);
                    return 1;
                }
                opt_value = argv[++i];
                i++;
            } else {
                i++;
            }
            
            if (!cli__parse_value(ov, opt_value)) {
                cli_set_error(&ctx, "invalid value '%s' for option '%s'", 
                            opt_value, arg);
                cli__print_error(&ctx);
                return 1;
            }
        }
    }
    
    /* Use filtered argv/argc */
    argc = new_argc;
    argv = (char **)new_argv;
    
    /* Handle no args */
    if (argc == 0) {
        cli_print_help(&ctx);
        return 0;
    }
    
    /* Check for --help, -h, help */
    if (cli__str_eq(argv[0], "--help") || cli__str_eq(argv[0], "-h") ||
        cli__str_eq(argv[0], "help")) {
        /* Check if help for specific command */
        if (argc > 1 && !cli__str_starts_with(argv[1], "-")) {
            cli__match_result m = cli__find_command(app, argc - 1, 
                                                     (const char **)argv + 1);
            if (m.matched) {
                ctx.cmd = m.cmd;
            }
        }
        cli_print_help(&ctx);
        return 0;
    }
    
    /* Check for --version, -V */
    if (cli__str_eq(argv[0], "--version") || cli__str_eq(argv[0], "-V")) {
        cli_print_version(&ctx);
        return 0;
    }
    
    /* Check for completion generation flags */
    if (cli__str_eq(argv[0], "--completion-bash")) {
        cli_print_completion_bash(&ctx);
        return 0;
    }
    if (cli__str_eq(argv[0], "--completion-zsh")) {
        cli_print_completion_zsh(&ctx);
        return 0;
    }
    if (cli__str_eq(argv[0], "--completion-fish")) {
        cli_print_completion_fish(&ctx);
        return 0;
    }
    
    /* Find matching command */
    cli__match_result m = cli__find_command(app, argc, (const char **)argv);
    
    if (!m.matched) {
        /* Check if there's a --help flag in the args */
        bool has_help = false;
        for (int i = 0; i < argc; i++) {
            if (cli__str_eq(argv[i], "--help") || cli__str_eq(argv[i], "-h")) {
                has_help = true;
                break;
            }
        }
        
        /* If help flag present, show general help instead of error */
        if (has_help) {
            cli_print_help(&ctx);
            return 0;
        }
        
        /* Check if it looks like an option */
        if (argv[0][0] == '-') {
            cli_set_error(&ctx, "unexpected option '%s' before command", argv[0]);
            cli__print_error(&ctx);
        } else {
            cli_set_error(&ctx, "unknown command '%s'", argv[0]);
            cli__print_error(&ctx);
            cli__suggest_commands(&ctx, argv[0]);
        }
        return 1;
    }
    
    ctx.cmd = m.cmd;
    ctx._arg_offset = m.consumed;
    
    /* Copy params */
    for (size_t i = 0; i < m.params_count; i++) {
        ctx.params[i] = m.params[i];
    }
    ctx.params_count = m.params_count;
    
    /* Check for help flag after command */
    for (int i = m.consumed; i < argc; i++) {
        if (cli__str_eq(argv[i], "--help") || cli__str_eq(argv[i], "-h")) {
            cli_print_help(&ctx);
            return 0;
        }
    }
    
    /* Parse options */
    if (!cli__parse_options(&ctx, argc, (const char **)argv, m.consumed)) {
        cli__print_error(&ctx);
        return 1;
    }
    
    /* Run with middleware */
    int result;
    if (app->middleware && app->middleware_count > 0) {
        result = cli__run_with_middleware(&ctx, app->middleware, 
                                          app->middleware_count, m.cmd->handler);
    } else {
        result = m.cmd->handler(&ctx);
    }
    
    return result;
}

/*----------------------------------------------------------------------------
 * Mounting Sub-Apps
 *----------------------------------------------------------------------------*/

/**
 * Mount a sub-app dynamically (note: currently mounting should be done
 * statically using the CLI_MOUNTS macro or .mounts field in cli_app)
 * 
 * This function is a stub for future dynamic mounting support.
 */
void cli_mount_app(cli_app *parent, const char *prefix, const cli_app *child) {
    /* TODO: Implement dynamic mounting if needed */
    /* For now, mounts should be declared statically in the cli_app struct */
    (void)parent;
    (void)prefix;
    (void)child;
}

#endif /* CLI_IMPLEMENTATION */

#endif /* CLI_H */
