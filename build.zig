const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    // Tests
    const test_exe = b.addExecutable(.{
        .name = "test_runner",
        .target = target,
        .optimize = optimize,
    });
    test_exe.addCSourceFile(.{
        .file = b.path("tests/test_main.c"),
        .flags = &.{
            "-std=gnu11",
            "-Wall",
            "-Wextra",
        },
    });
    test_exe.addIncludePath(b.path("."));
    test_exe.linkLibC();

    const test_install = b.addInstallArtifact(test_exe, .{});
    b.getInstallStep().dependOn(&test_install.step);

    // Run tests
    const run_tests = b.addRunArtifact(test_exe);
    const test_step = b.step("test", "Run tests");
    test_step.dependOn(&run_tests.step);

    // Examples
    const examples = [_][]const u8{ "minimal", "git_like", "geo", "middleware", "mount", "aliases", "env_vars", "variadic", "groups" };
    const examples_step = b.step("examples", "Build all examples");

    for (examples) |example_name| {
        const example = b.addExecutable(.{
            .name = example_name,
            .target = target,
            .optimize = optimize,
        });

        const source_path = b.fmt("examples/{s}.c", .{example_name});
        example.addCSourceFile(.{
            .file = b.path(source_path),
            .flags = &.{
                "-std=gnu11",
                "-Wall",
                "-Wextra",
            },
        });
        example.addIncludePath(b.path("."));
        example.linkLibC();

        const install_example = b.addInstallArtifact(example, .{});
        examples_step.dependOn(&install_example.step);

        // Add run step for each example
        const run_example = b.addRunArtifact(example);
        if (b.args) |args| {
            run_example.addArgs(args);
        }

        const run_step_name = b.fmt("run-{s}", .{example_name});
        const run_step_desc = b.fmt("Run the {s} example", .{example_name});
        const run_step = b.step(run_step_name, run_step_desc);
        run_step.dependOn(&run_example.step);
    }

    // Default build includes tests and examples
    b.default_step.dependOn(test_step);
    b.default_step.dependOn(examples_step);
}
