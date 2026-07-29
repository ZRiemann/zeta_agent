from __future__ import annotations

import argparse
import signal
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

from zeta_forge.cmake_builder import CMakeProjectBuilder, CommonBuildArgs, cmake_bool, common_build_argument_parser
from zeta_forge.config import load_repo_config
from zeta_forge.process import shell_join
from zeta_forge.run_targets import (
    RunTarget,
    build_type_parser,
    discover_run_targets,
    find_run_target,
    print_run_targets,
    require_existing_build_tree,
    require_existing_executable,
)


@dataclass(frozen=True)
class ZetaAgentBuildArgs(CommonBuildArgs):
    """Build arguments specific to zeta_agent."""

    build_tests: bool


class ZetaAgentBuilder(CMakeProjectBuilder):
    """Configure and build the zeta_agent CMake project."""

    source_watch_patterns = ("CMakeLists.txt", "*.cmake", "*.cmake.in", "VERSION")
    source_prune_dirs = ("build", "build_debug", "build_err")
    uses_conan = False

    @property
    def project_name(self) -> str:
        return "zeta_agent"

    @property
    def typed_args(self) -> ZetaAgentBuildArgs:
        return self.args  # type: ignore[return-value]

    @property
    def source_dir(self) -> Path:
        return self.repo_config.source_dir("ZETA_AGENT_SRC_DIR")

    @property
    def cmake_util_dir(self) -> Path:
        return self.repo_config.forge_root / "cmake_util"

    @property
    def zeta_deps_cmake_dir(self) -> Path:
        return self.repo_config.install_prefix / "lib" / "cmake" / "zeta_deps" / self.args.build_type

    @property
    def missing_source_hint(self) -> str:
        return "Set ZETA_AGENT_SRC_DIR to a local checkout or run ./zbuild.py from the zeta_agent checkout"

    def validate(self) -> None:
        super().validate()
        if not (self.cmake_util_dir / "common.cmake").is_file():
            raise RuntimeError(
                f"zeta_forge cmake_util not found: {self.cmake_util_dir}\n"
                "Ensure $ZETAX_ROOT/zeta_forge/cmake_util exists before building zeta_agent."
            )
        if not self.zeta_deps_cmake_dir.is_dir():
            raise RuntimeError(
                f"ZetaX dependency package configs not found: {self.zeta_deps_cmake_dir}\n"
                "Install shared dependencies first with: "
                "$ZETAX_ROOT/zeta_forge/zbuild.py deps --BUILD_TYPE="
                f"{self.args.build_type} --install"
            )

    def configure_dependencies(self) -> list[Path]:
        return [self.script_path, Path(__file__), self.source_dir / "VERSION"]

    def conan_install_command(self) -> list[object]:
        raise RuntimeError("zeta_agent does not use a local Conan dependency graph")

    def configure_command(self) -> list[object]:
        cmake_prefix_paths = [str(self.zeta_deps_cmake_dir), str(self.repo_config.install_prefix)]
        return [
            "cmake",
            "-S",
            self.source_dir,
            "-B",
            self.build_dir,
            "-G",
            "Ninja",
            "-Wno-dev",
            f"-DCMAKE_BUILD_TYPE={self.args.build_type}",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
            f"-DCMAKE_PREFIX_PATH={';'.join(cmake_prefix_paths)}",
            f"-DCMAKE_INSTALL_PREFIX={self.repo_config.install_prefix}",
            f"-DCMAKE_CXX_STANDARD={self.repo_config.cxx_standard}",
            f"-DZETA_CMAKE_UTIL_DIR={self.cmake_util_dir}",
            f"-DZETA_AGENT_BUILD_TESTS={cmake_bool(self.typed_args.build_tests)}",
        ]


def build_parser() -> argparse.ArgumentParser:
    parser = common_build_argument_parser("Build zeta_agent")
    parser.add_argument("--no-tests", action="store_true")
    parser.epilog = (
        "Run entry commands:\n"
        "  ./zbuild.py runs\n"
        "  ./zbuild.py run zeta_agent_cli\n"
        "  ./zbuild.py run --BUILD_TYPE=Debug zeta_agent_cli"
    )
    parser.formatter_class = argparse.RawDescriptionHelpFormatter
    return parser


def parse_args(argv: list[str] | None = None) -> ZetaAgentBuildArgs:
    namespace = build_parser().parse_args(argv)
    return ZetaAgentBuildArgs(
        build_type=namespace.build_type,
        install=namespace.install,
        rebuild=namespace.rebuild,
        build_tests=not namespace.no_tests,
    )


def _project_source_defaults(source_dir_default: Path | None) -> dict[str, Path]:
    project_source_defaults: dict[str, Path] = {}
    if source_dir_default is not None:
        project_source_defaults["ZETA_AGENT_SRC_DIR"] = source_dir_default
    return project_source_defaults


def _build_dir(script_path: Path, build_type: str) -> Path:
    return script_path.resolve().parent / "build" / build_type


def run_entries(script_path: Path, argv: list[str], *, source_dir_default: Path | None = None) -> int:
    parser = build_type_parser("./zbuild.py runs", "List zeta_agent add_run_target entries")
    namespace = parser.parse_args(argv)
    repo_config = load_repo_config(script_path, project_source_defaults=_project_source_defaults(source_dir_default))
    source_dir = repo_config.source_dir("ZETA_AGENT_SRC_DIR")
    build_dir = _build_dir(script_path, namespace.build_type)
    print_run_targets(discover_run_targets(source_dir, build_dir))
    return 0


def run_entry(script_path: Path, argv: list[str], *, source_dir_default: Path | None = None) -> int:
    parser = build_type_parser("./zbuild.py run", "Run a zeta_agent add_run_target entry from an existing build tree")
    parser.add_argument("name", help="Run entry name, for example zeta_agent_cli")
    namespace = parser.parse_args(argv)
    repo_config = load_repo_config(script_path, project_source_defaults=_project_source_defaults(source_dir_default))
    source_dir = repo_config.source_dir("ZETA_AGENT_SRC_DIR")
    build_dir = _build_dir(script_path, namespace.build_type)
    target = find_run_target(discover_run_targets(source_dir, build_dir), namespace.name)
    return run_target_process(target)


def run_target_process(target: RunTarget) -> int:
    require_existing_build_tree(target.build_dir)
    require_existing_executable(target)

    command = (str(target.executable_path), *target.resolved_args)
    print(f"==> {shell_join(command)}", flush=True)
    process = subprocess.Popen([str(arg) for arg in command], cwd=str(target.working_dir))
    try:
        return process.wait()
    except KeyboardInterrupt:
        return wait_for_interrupted_child(process)


def wait_for_interrupted_child(process: subprocess.Popen[str]) -> int:
    if process.poll() is None:
        process.send_signal(signal.SIGINT)
    try:
        return process.wait(timeout=10)
    except KeyboardInterrupt:
        print("Interrupted again while waiting for child shutdown; sending SIGTERM", file=sys.stderr)
        if process.poll() is None:
            process.terminate()
    except subprocess.TimeoutExpired:
        print("Child process did not exit after SIGINT; sending SIGTERM", file=sys.stderr)
        process.terminate()

    try:
        return process.wait(timeout=3)
    except KeyboardInterrupt:
        print("Interrupted again while waiting after SIGTERM; sending SIGKILL", file=sys.stderr)
        if process.poll() is None:
            process.kill()
    except subprocess.TimeoutExpired:
        print("Child process did not exit after SIGTERM; sending SIGKILL", file=sys.stderr)
        process.kill()

    try:
        return process.wait()
    except KeyboardInterrupt:
        return 130


def main(script_path: Path, *, argv: list[str] | None = None, source_dir_default: Path | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv and argv[0] == "runs":
        return run_entries(script_path, argv[1:], source_dir_default=source_dir_default)
    if argv and argv[0] == "run":
        return run_entry(script_path, argv[1:], source_dir_default=source_dir_default)

    args = parse_args(argv)
    repo_config = load_repo_config(script_path, project_source_defaults=_project_source_defaults(source_dir_default))
    ZetaAgentBuilder(script_path=script_path, repo_config=repo_config, args=args).run()
    return 0


def cli(script_path: Path, *, source_dir_default: Path | None = None) -> int:
    try:
        return main(script_path, source_dir_default=source_dir_default)
    except Exception as exc:
        print(exc, file=sys.stderr)
        return 1
