
#!/usr/bin/env python3
"""End-to-end tests for the generated LLVM IR.

Each valid ParaCL program is:
  1. run through paracl_app (which also runs the interpreter),
  2. compiled from output.ll with LLVM clang,
  3. executed as a native program,
  4. checked against the exact expected output.
"""

import argparse
from pathlib import Path
import subprocess
import sys
import tempfile


START_MARKER = "=== Program Execution Start ===\n"
END_MARKER = "=== Program Execution End ==="


def run_process(command, *, cwd, stdin="", timeout=10):
    return subprocess.run(
        [str(part) for part in command],
        cwd=cwd,
        input=stdin,
        text=True,
        capture_output=True,
        timeout=timeout,
        check=False,
    )


def extract_interpreter_output(stdout):
    if START_MARKER not in stdout:
        raise AssertionError(
            "Interpreter start marker not found in application output:\n"
            + stdout
        )

    after_start = stdout.split(START_MARKER, 1)[1]

    if END_MARKER not in after_start:
        raise AssertionError(
            "Interpreter end marker not found in application output:\n"
            + stdout
        )

    output = after_start.split(END_MARKER, 1)[0]

    # The marker is followed by a newline; preserve the program's own lines.
    return output.lstrip("\r\n")


def run_valid_case(app_path, clang_path, name, source, user_input, expected):
    with tempfile.TemporaryDirectory(prefix=f"paracl_{name}_") as temp_dir:
        work_dir = Path(temp_dir)

        source_path = work_dir / "program.pcl"
        ir_path = work_dir / "output.ll"
        executable_path = work_dir / "program"

        source_path.write_text(source, encoding="utf-8")

        # Run the application and check interpreter output.
        app_result = run_process(
            [app_path, source_path],
            cwd=work_dir,
            stdin=user_input,
        )

        if app_result.returncode != 0:
            raise AssertionError(
                f"{name}: paracl_app failed with code "
                f"{app_result.returncode}\nstdout:\n{app_result.stdout}"
                f"\nstderr:\n{app_result.stderr}"
            )

        interpreter_output = extract_interpreter_output(app_result.stdout)

        if interpreter_output != expected:
            raise AssertionError(
                f"{name}: interpreter output mismatch\n"
                f"expected: {expected!r}\n"
                f"actual:   {interpreter_output!r}"
            )

        if not ir_path.is_file():
            raise AssertionError(
                f"{name}: application did not create output.ll"
            )

        # Compile generated LLVM IR into a native executable.
        compile_result = run_process(
            [clang_path, ir_path, "-o", executable_path],
            cwd=work_dir,
            timeout=30,
        )

        if compile_result.returncode != 0:
            raise AssertionError(
                f"{name}: LLVM clang failed to compile output.ll\n"
                f"stdout:\n{compile_result.stdout}\n"
                f"stderr:\n{compile_result.stderr}\n"
                f"IR:\n{ir_path.read_text(encoding='utf-8')}"
            )

        # Run the generated native executable.
        native_result = run_process(
            [executable_path],
            cwd=work_dir,
            stdin=user_input,
        )

        if native_result.returncode != 0:
            raise AssertionError(
                f"{name}: generated executable failed with code "
                f"{native_result.returncode}\n"
                f"stdout:\n{native_result.stdout}"
                f"stderr:\n{native_result.stderr}"
            )

        if native_result.stdout != expected:
            raise AssertionError(
                f"{name}: generated program output mismatch\n"
                f"expected: {expected!r}\n"
                f"actual:   {native_result.stdout!r}"
            )

        if native_result.stderr:
            raise AssertionError(
                f"{name}: generated program wrote to stderr:\n"
                f"{native_result.stderr}"
            )


def run_syntax_error_case(app_path):
    with tempfile.TemporaryDirectory(
        prefix="paracl_syntax_error_"
    ) as temp_dir:
        work_dir = Path(temp_dir)

        source_path = work_dir / "invalid.pcl"
        source_path.write_text("x = 5", encoding="utf-8")

        result = run_process(
            [app_path, source_path],
            cwd=work_dir,
        )

        if result.returncode == 0:
            raise AssertionError(
                "Syntax error case unexpectedly succeeded"
            )

        if "Error" not in result.stderr and "Error" not in result.stdout:
            raise AssertionError(
                "Syntax error case did not report an error\n"
                f"stdout:\n{result.stdout}\n"
                f"stderr:\n{result.stderr}"
            )


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument(
        "--app",
        required=True,
        help="Path to paracl_app",
    )

    parser.add_argument(
        "--clang",
        required=True,
        help="Path to LLVM clang",
    )

    args = parser.parse_args()

    app_path = Path(args.app).resolve()
    clang_path = Path(args.clang).resolve()

    if not app_path.is_file():
        raise SystemExit(
            f"ParaCL executable not found: {app_path}"
        )

    if not clang_path.is_file():
        raise SystemExit(
            f"LLVM clang executable not found: {clang_path}"
        )

    cases = [
        (
            "arithmetic",
            "print 2 + 3 * 4 - (10 / 2);",
            "",
            "9\n",
        ),
        (
            "input_and_while",
            """
                iters = ?;
                while (iters > 0) {
                    print iters;
                    iters = iters - 1;
                }
            """,
            "3\n",
            "3\n2\n1\n",
        ),
        (
            "if_true",
            """
                x = 10;
                if (x > 5) {
                    print 111;
                } else {
                    print 222;
                }
            """,
            "",
            "111\n",
        ),
        (
            "if_false",
            """
                x = 2;
                if (x > 5) {
                    print 111;
                } else {
                    print 222;
                }
            """,
            "",
            "222\n",
        ),
        (
            "nested_control_flow",
            """
                i = 0;
                total = 0;
                while (i < 4) {
                    if (i % 2 == 0) {
                        total = total + 10;
                    } else {
                        total = total + 1;
                    }
                    i = i + 1;
                }
                print total;
            """,
            "",
            "22\n",
        ),
    ]

    print("=== ParaCL LLVM E2E tests ===")

    for name, source, user_input, expected in cases:
        run_valid_case(
            app_path,
            clang_path,
            name,
            source,
            user_input,
            expected,
        )

        print(f"[PASS] {name}")

    run_syntax_error_case(app_path)

    print("[PASS] syntax_error")
    print("All LLVM E2E tests passed.")


if __name__ == "__main__":
    try:
        main()
    except (AssertionError, subprocess.TimeoutExpired) as error:
        print(f"[FAIL] {error}", file=sys.stderr)
        sys.exit(1)
