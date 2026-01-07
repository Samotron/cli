/*
 * Test Runner for cli.h
 */

#include <stdio.h>
#include <assert.h>
#include <string.h>

#define CLI_IMPLEMENTATION
#include "cli.h"

/* Test framework macros */
static int test_failures = 0;
static int test_passes = 0;

#define TEST(name) \
    static void test_##name(void); \
    static void run_test_##name(void) { \
        printf("  %-50s ", #name); \
        fflush(stdout); \
        test_##name(); \
        printf("[\033[32mOK\033[0m]\n"); \
        test_passes++; \
    } \
    static void test_##name(void)

#define ASSERT(cond) do { \
    if (!(cond)) { \
        printf("[\033[31mFAIL\033[0m]\n"); \
        fprintf(stderr, "    Assertion failed: %s\n", #cond); \
        fprintf(stderr, "    at %s:%d\n", __FILE__, __LINE__); \
        test_failures++; \
        return; \
    } \
} while(0)

#define ASSERT_EQ(a, b) do { \
    if ((a) != (b)) { \
        printf("[\033[31mFAIL\033[0m]\n"); \
        fprintf(stderr, "    Expected %s == %s\n", #a, #b); \
        fprintf(stderr, "    at %s:%d\n", __FILE__, __LINE__); \
        test_failures++; \
        return; \
    } \
} while(0)

#define ASSERT_STR_EQ(a, b) do { \
    if (strcmp((a), (b)) != 0) { \
        printf("[\033[31mFAIL\033[0m]\n"); \
        fprintf(stderr, "    Expected \"%s\" == \"%s\"\n", (a), (b)); \
        fprintf(stderr, "    at %s:%d\n", __FILE__, __LINE__); \
        test_failures++; \
        return; \
    } \
} while(0)

#define RUN_TEST(name) run_test_##name()

/*============================================================================
 * Phase 1: Data Model Tests
 *============================================================================*/

TEST(data_model_option_struct) {
    cli_option opt = { 
        .long_name = "--name",
        .short_name = "-n",
        .type = CLI_TYPE_STRING,
        .description = "Your name"
    };
    ASSERT(opt.long_name != NULL);
    ASSERT_STR_EQ(opt.long_name, "--name");
    ASSERT_STR_EQ(opt.short_name, "-n");
    ASSERT_EQ(opt.type, CLI_TYPE_STRING);
}

TEST(data_model_flag_macro) {
    cli_option flag = { 
        .long_name = "--verbose",
        .short_name = "-v",
        .type = CLI_TYPE_BOOL,
        .description = "Enable verbose output"
    };
    ASSERT_EQ(flag.type, CLI_TYPE_BOOL);
    ASSERT_STR_EQ(flag.long_name, "--verbose");
}

TEST(data_model_command_struct) {
    cli_command cmd = {
        .route = "test command",
        .summary = "A test command",
        .handler = NULL,
    };
    ASSERT_STR_EQ(cmd.route, "test command");
    ASSERT_STR_EQ(cmd.summary, "A test command");
}

/*============================================================================
 * Phase 2: Routing Tests
 *============================================================================*/

static int test_handler_called = 0;
static int simple_handler(cli_ctx *ctx) {
    (void)ctx;
    test_handler_called = 1;
    return 0;
}

TEST(routing_simple_command) {
    cli_app app = {
        .name = "test",
        .version = "1.0.0",
        CLI_COMMANDS(
            { .route = "hello", .summary = "Say hello", .handler = simple_handler },
        ),
    };
    
    char *argv[] = { "test", "hello" };
    test_handler_called = 0;
    
    int result = cli_run(&app, 2, argv);
    ASSERT_EQ(result, 0);
    ASSERT_EQ(test_handler_called, 1);
}

static char *captured_param_id = NULL;
static int param_handler(cli_ctx *ctx) {
    captured_param_id = (char *)cli_param_str(ctx, "id");
    return 0;
}

TEST(routing_param_extraction) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            { .route = "user :id", .handler = param_handler },
        ),
    };
    
    char *argv[] = { "test", "user", "123" };
    captured_param_id = NULL;
    
    int result = cli_run(&app, 3, argv);
    ASSERT_EQ(result, 0);
    ASSERT(captured_param_id != NULL);
    ASSERT_STR_EQ(captured_param_id, "123");
}

TEST(routing_multi_segment) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            { .route = "borehole add :id", .handler = param_handler },
        ),
    };
    
    char *argv[] = { "test", "borehole", "add", "BH001" };
    captured_param_id = NULL;
    
    int result = cli_run(&app, 4, argv);
    ASSERT_EQ(result, 0);
    ASSERT(captured_param_id != NULL);
    ASSERT_STR_EQ(captured_param_id, "BH001");
}

/*============================================================================
 * Phase 3: Context Tests
 *============================================================================*/

static cli_ctx *captured_ctx = NULL;
static int context_handler(cli_ctx *ctx) {
    captured_ctx = ctx;
    return 0;
}

TEST(context_param_access) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            { .route = "cmd :id :name", .handler = context_handler },
        ),
    };
    
    char *argv[] = { "test", "cmd", "123", "foo" };
    captured_ctx = NULL;
    
    cli_run(&app, 4, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_STR_EQ(cli_param_str(captured_ctx, "id"), "123");
    ASSERT_STR_EQ(cli_param_str(captured_ctx, "name"), "foo");
}

/*============================================================================
 * Phase 4: Memory Tests
 *============================================================================*/

TEST(memory_arena_basic) {
    uint8_t buf[1024];
    cli_arena arena = cli_arena_init(buf, sizeof(buf));
    
    ASSERT_EQ(cli_arena_used(&arena), 0);
    
    void *p1 = cli_arena_alloc(&arena, 100);
    ASSERT(p1 != NULL);
    ASSERT(cli_arena_used(&arena) >= 100);
    
    void *p2 = cli_arena_alloc(&arena, 50);
    ASSERT(p2 != NULL);
    ASSERT(p2 != p1);
}

TEST(memory_arena_reset) {
    uint8_t buf[1024];
    cli_arena arena = cli_arena_init(buf, sizeof(buf));
    
    cli_arena_alloc(&arena, 100);
    size_t used = cli_arena_used(&arena);
    ASSERT(used > 0);
    
    cli_arena_reset(&arena);
    ASSERT_EQ(cli_arena_used(&arena), 0);
}

TEST(memory_arena_oom) {
    uint8_t buf[64];
    cli_arena arena = cli_arena_init(buf, sizeof(buf));
    
    void *p = cli_arena_alloc(&arena, 100);
    ASSERT(p == NULL);  /* Should fail - not enough space */
}

/*============================================================================
 * Phase 5: Option Parsing Tests
 *============================================================================*/

TEST(options_bool_flag) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--verbose", .short_name = "-v", .type = CLI_TYPE_BOOL, .description = "Verbose output" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd", "--verbose" };
    captured_ctx = NULL;
    
    cli_run(&app, 3, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_EQ(cli_opt_bool(captured_ctx, "--verbose"), true);
}

TEST(options_short_flag) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--verbose", .short_name = "-v", .type = CLI_TYPE_BOOL, .description = "Verbose" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd", "-v" };
    captured_ctx = NULL;
    
    cli_run(&app, 3, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_EQ(cli_opt_bool(captured_ctx, "--verbose"), true);
}

TEST(options_string_value) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--name", .short_name = "-n", .type = CLI_TYPE_STRING, .description = "Name" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd", "--name", "John" };
    captured_ctx = NULL;
    
    cli_run(&app, 4, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_STR_EQ(cli_opt_str(captured_ctx, "--name"), "John");
}

TEST(options_string_equals) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--name", .type = CLI_TYPE_STRING, .description = "Name" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd", "--name=Alice" };
    captured_ctx = NULL;
    
    cli_run(&app, 3, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_STR_EQ(cli_opt_str(captured_ctx, "--name"), "Alice");
}

TEST(options_int_value) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--count", .short_name = "-c", .type = CLI_TYPE_INT, .description = "Count" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd", "--count", "42" };
    captured_ctx = NULL;
    
    cli_run(&app, 4, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_EQ(cli_opt_int(captured_ctx, "--count"), 42);
}

TEST(options_float_value) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--depth", .short_name = "-d", .type = CLI_TYPE_FLOAT, .description = "Depth" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd", "--depth", "123.45" };
    captured_ctx = NULL;
    
    cli_run(&app, 4, argv);
    ASSERT(captured_ctx != NULL);
    
    double depth = cli_opt_float(captured_ctx, "--depth");
    ASSERT(depth > 123.4 && depth < 123.5);
}

TEST(options_default_value) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "cmd",
                .handler = context_handler,
                .options = (cli_option[]){
                    { .long_name = "--count", .type = CLI_TYPE_INT, .description = "Count", .default_val = "10" },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "cmd" };
    captured_ctx = NULL;
    
    cli_run(&app, 2, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_EQ(cli_opt_int(captured_ctx, "--count"), 10);
}

/*============================================================================
 * Phase 6: Help Tests (basic)
 *============================================================================*/

TEST(help_basic_output) {
    cli_app app = {
        .name = "testapp",
        .version = "1.0.0",
        .description = "A test application",
        CLI_COMMANDS(
            { .route = "hello", .summary = "Say hello", .handler = simple_handler },
        ),
    };
    
    char *argv[] = { "testapp", "--help" };
    
    /* Just test that help doesn't crash */
    int result = cli_run(&app, 2, argv);
    ASSERT_EQ(result, 0);
}

/*============================================================================
 * Phase 7: Middleware Tests
 *============================================================================*/

static int middleware_call_count = 0;
static int middleware_order[10];
static int middleware_order_idx = 0;

static int mw1(cli_ctx *ctx, cli_handler_fn next) {
    middleware_order[middleware_order_idx++] = 1;
    middleware_call_count++;
    int result = next(ctx);
    middleware_order[middleware_order_idx++] = -1;
    return result;
}

static int mw2(cli_ctx *ctx, cli_handler_fn next) {
    middleware_order[middleware_order_idx++] = 2;
    middleware_call_count++;
    int result = next(ctx);
    middleware_order[middleware_order_idx++] = -2;
    return result;
}

static int mw_handler(cli_ctx *ctx) {
    (void)ctx;
    middleware_order[middleware_order_idx++] = 99;
    return 0;
}

TEST(middleware_execution_order) {
    middleware_call_count = 0;
    middleware_order_idx = 0;
    
    cli_app app = {
        .name = "test",
        .middleware = (cli_middleware_fn[]){ mw1, mw2, NULL },
        .middleware_count = 2,
        CLI_COMMANDS(
            { .route = "test", .handler = mw_handler },
        ),
    };
    
    char *argv[] = { "test", "test" };
    int result = cli_run(&app, 2, argv);
    
    ASSERT_EQ(result, 0);
    ASSERT_EQ(middleware_call_count, 2);
    ASSERT_EQ(middleware_order[0], 1);  // mw1 enter
    ASSERT_EQ(middleware_order[1], 2);  // mw2 enter
    ASSERT_EQ(middleware_order[2], 99); // handler
    ASSERT_EQ(middleware_order[3], -2); // mw2 exit
    ASSERT_EQ(middleware_order[4], -1); // mw1 exit
}

static int early_return_mw(cli_ctx *ctx, cli_handler_fn next) {
    (void)next;
    cli_set_error(ctx, "blocked by middleware");
    return 1;
}

static int should_not_run(cli_ctx *ctx) {
    (void)ctx;
    middleware_order[middleware_order_idx++] = 999; // Should never happen
    return 0;
}

TEST(middleware_early_return) {
    middleware_order_idx = 0;
    
    cli_app app = {
        .name = "test",
        .middleware = (cli_middleware_fn[]){ early_return_mw, NULL },
        .middleware_count = 1,
        CLI_COMMANDS(
            { .route = "test", .handler = should_not_run },
        ),
    };
    
    char *argv[] = { "test", "test" };
    int result = cli_run(&app, 2, argv);
    
    ASSERT_EQ(result, 1);
    ASSERT_EQ(middleware_order_idx, 0); // Handler never called
}

/*============================================================================
 * Phase 8: Sub-App Mounting Tests
 *============================================================================*/

static int sub_handler_called = 0;
static int sub_handler(cli_ctx *ctx) {
    (void)ctx;
    sub_handler_called = 1;
    return 0;
}

static int main_handler(cli_ctx *ctx) {
    (void)ctx;
    test_handler_called = 1;
    return 0;
}

TEST(mount_basic_routing) {
    /* Create a sub-app */
    cli_app sub_app = {
        .name = "subapp",
        CLI_COMMANDS(
            { .route = "list", .summary = "List items", .handler = sub_handler },
        ),
    };
    
    /* Create main app with mount */
    cli_app app = {
        .name = "main",
        .commands = (cli_command[]){
            { .route = "status", .summary = "Show status", .handler = main_handler },
        },
        .commands_count = 1,
        CLI_MOUNTS(
            { .prefix = "items", .app = &sub_app },
        ),
    };
    
    char *argv[] = { "main", "items", "list" };
    sub_handler_called = 0;
    
    int result = cli_run(&app, 3, argv);
    ASSERT_EQ(result, 0);
    ASSERT_EQ(sub_handler_called, 1);
}

TEST(mount_vs_local_command) {
    /* Create a sub-app */
    cli_app sub_app = {
        .name = "subapp",
        CLI_COMMANDS(
            { .route = "info", .summary = "Sub info", .handler = sub_handler },
        ),
    };
    
    /* Create main app with both local command and mount */
    cli_app app = {
        .name = "main",
        CLI_COMMANDS(
            { .route = "status", .summary = "Show status", .handler = main_handler },
        ),
        CLI_MOUNTS(
            { .prefix = "items", .app = &sub_app },
        ),
    };
    
    /* Test local command */
    char *argv1[] = { "main", "status" };
    test_handler_called = 0;
    int result1 = cli_run(&app, 2, argv1);
    ASSERT_EQ(result1, 0);
    ASSERT_EQ(test_handler_called, 1);
    
    /* Test mounted command */
    char *argv2[] = { "main", "items", "info" };
    sub_handler_called = 0;
    int result2 = cli_run(&app, 3, argv2);
    ASSERT_EQ(result2, 0);
    ASSERT_EQ(sub_handler_called, 1);
}

/*============================================================================
 * Phase 9: Command Aliases Tests
 *============================================================================*/

TEST(aliases_basic_match) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            { .route = "status", .aliases = "st,stat", .handler = simple_handler },
        ),
    };
    
    /* Test primary command */
    char *argv1[] = { "test", "status" };
    test_handler_called = 0;
    int result1 = cli_run(&app, 2, argv1);
    ASSERT_EQ(result1, 0);
    ASSERT_EQ(test_handler_called, 1);
    
    /* Test first alias */
    char *argv2[] = { "test", "st" };
    test_handler_called = 0;
    int result2 = cli_run(&app, 2, argv2);
    ASSERT_EQ(result2, 0);
    ASSERT_EQ(test_handler_called, 1);
    
    /* Test second alias */
    char *argv3[] = { "test", "stat" };
    test_handler_called = 0;
    int result3 = cli_run(&app, 2, argv3);
    ASSERT_EQ(result3, 0);
    ASSERT_EQ(test_handler_called, 1);
}

TEST(aliases_with_params) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            { .route = "borehole add :id", .aliases = "bh", .handler = param_handler },
        ),
    };
    
    /* Test alias with route parameters */
    char *argv[] = { "test", "bh", "add", "BH123" };
    captured_param_id = NULL;
    
    int result = cli_run(&app, 4, argv);
    ASSERT_EQ(result, 0);
    ASSERT(captured_param_id != NULL);
    ASSERT_STR_EQ(captured_param_id, "BH123");
}

/*============================================================================
 * Phase 10: Variadic Arguments Tests
 *============================================================================*/

static size_t captured_arg_count = 0;
static const char *captured_args[10];

static int variadic_handler(cli_ctx *ctx) {
    captured_arg_count = cli_nargs(ctx);
    for (size_t i = 0; i < captured_arg_count && i < 10; i++) {
        captured_args[i] = cli_arg(ctx, i);
    }
    return 0;
}

TEST(variadic_multiple_args) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "remove",
                .handler = variadic_handler,
                .args = (cli_arg_def[]){
                    { .name = "files", .variadic = true, .required = true },
                },
                .args_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "remove", "file1.txt", "file2.txt", "file3.txt" };
    captured_arg_count = 0;
    
    int result = cli_run(&app, 5, argv);
    ASSERT_EQ(result, 0);
    ASSERT_EQ(captured_arg_count, 3);
    ASSERT_STR_EQ(captured_args[0], "file1.txt");
    ASSERT_STR_EQ(captured_args[1], "file2.txt");
    ASSERT_STR_EQ(captured_args[2], "file3.txt");
}

TEST(variadic_single_arg) {
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "remove",
                .handler = variadic_handler,
                .args = (cli_arg_def[]){
                    { .name = "files", .variadic = true, .required = true },
                },
                .args_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "remove", "single.txt" };
    captured_arg_count = 0;
    
    int result = cli_run(&app, 3, argv);
    ASSERT_EQ(result, 0);
    ASSERT_EQ(captured_arg_count, 1);
    ASSERT_STR_EQ(captured_args[0], "single.txt");
}

/*============================================================================
 * Phase 11: Environment Variables Tests
 *============================================================================*/

TEST(env_var_fallback) {
    /* Set environment variable */
    setenv("TEST_EDITOR", "emacs", 1);
    
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "edit",
                .handler = context_handler,
                .options = (cli_option[]){
                    { 
                        .long_name = "--editor",
                        .type = CLI_TYPE_STRING,
                        .env_var = "TEST_EDITOR",
                        .default_val = "vim",
                        .description = "Editor to use",
                    },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "edit" };
    captured_ctx = NULL;
    
    cli_run(&app, 2, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_STR_EQ(cli_opt_str(captured_ctx, "--editor"), "emacs");
    
    unsetenv("TEST_EDITOR");
}

TEST(env_var_override) {
    /* Set environment variable */
    setenv("TEST_EDITOR", "emacs", 1);
    
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "edit",
                .handler = context_handler,
                .options = (cli_option[]){
                    { 
                        .long_name = "--editor",
                        .type = CLI_TYPE_STRING,
                        .env_var = "TEST_EDITOR",
                        .default_val = "vim",
                        .description = "Editor to use",
                    },
                },
                .options_count = 1,
            },
        ),
    };
    
    /* CLI arg should override env var */
    char *argv[] = { "test", "edit", "--editor", "nano" };
    captured_ctx = NULL;
    
    cli_run(&app, 4, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_STR_EQ(cli_opt_str(captured_ctx, "--editor"), "nano");
    
    unsetenv("TEST_EDITOR");
}

TEST(env_var_default_fallback) {
    /* Ensure env var is not set */
    unsetenv("TEST_EDITOR");
    
    cli_app app = {
        .name = "test",
        CLI_COMMANDS(
            {
                .route = "edit",
                .handler = context_handler,
                .options = (cli_option[]){
                    { 
                        .long_name = "--editor",
                        .type = CLI_TYPE_STRING,
                        .env_var = "TEST_EDITOR",
                        .default_val = "vim",
                        .description = "Editor to use",
                    },
                },
                .options_count = 1,
            },
        ),
    };
    
    char *argv[] = { "test", "edit" };
    captured_ctx = NULL;
    
    cli_run(&app, 2, argv);
    ASSERT(captured_ctx != NULL);
    ASSERT_STR_EQ(cli_opt_str(captured_ctx, "--editor"), "vim");
}

/*============================================================================
 * Main
 *============================================================================*/

int main(void) {
    printf("\n");
    printf("========================================\n");
    printf("  cli.h Test Suite\n");
    printf("========================================\n\n");
    
    printf("Phase 1: Data Model\n");
    RUN_TEST(data_model_option_struct);
    RUN_TEST(data_model_flag_macro);
    RUN_TEST(data_model_command_struct);
    
    printf("\nPhase 2: Routing\n");
    RUN_TEST(routing_simple_command);
    RUN_TEST(routing_param_extraction);
    RUN_TEST(routing_multi_segment);
    
    printf("\nPhase 3: Context\n");
    RUN_TEST(context_param_access);
    
    printf("\nPhase 4: Memory\n");
    RUN_TEST(memory_arena_basic);
    RUN_TEST(memory_arena_reset);
    RUN_TEST(memory_arena_oom);
    
    printf("\nPhase 5: Option Parsing\n");
    RUN_TEST(options_bool_flag);
    RUN_TEST(options_short_flag);
    RUN_TEST(options_string_value);
    RUN_TEST(options_string_equals);
    RUN_TEST(options_int_value);
    RUN_TEST(options_float_value);
    RUN_TEST(options_default_value);
    
    printf("\nPhase 6: Help Generation\n");
    RUN_TEST(help_basic_output);
    
    printf("\nPhase 7: Middleware\n");
    RUN_TEST(middleware_execution_order);
    RUN_TEST(middleware_early_return);
    
    printf("\nPhase 8: Sub-App Mounting\n");
    RUN_TEST(mount_basic_routing);
    RUN_TEST(mount_vs_local_command);
    
    printf("\nPhase 9: Command Aliases\n");
    RUN_TEST(aliases_basic_match);
    RUN_TEST(aliases_with_params);
    
    printf("\nPhase 10: Variadic Arguments\n");
    RUN_TEST(variadic_multiple_args);
    RUN_TEST(variadic_single_arg);
    
    printf("\nPhase 11: Environment Variables\n");
    RUN_TEST(env_var_fallback);
    RUN_TEST(env_var_override);
    RUN_TEST(env_var_default_fallback);
    
    printf("\n========================================\n");
    if (test_failures == 0) {
        printf("  \033[32m✓ All tests passed!\033[0m (%d/%d)\n", 
               test_passes, test_passes);
    } else {
        printf("  \033[31m✗ %d test(s) failed\033[0m\n", test_failures);
    }
    printf("========================================\n\n");
    
    return test_failures > 0 ? 1 : 0;
}
