from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from zeta_forge.build_cli import Product, Project, Request
from zeta_forge.cmake_builder import CMakeProjectBuilder, CommonBuildArgs, cmake_bool
from zeta_forge.cmake_engine import CMAKE_ACTIONS, CMakeEngine
from zeta_forge.cmake_run import CMakeRunTarget
from zeta_forge.config import load_repo_config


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
        return (
            self.repo_config.install_prefix / "lib" / "cmake" / "zeta_deps" / self.args.build_type
        )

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
                "$ZETAX_ROOT/zeta_forge/zbuild.py install deps --profile "
                f"{self.args.build_type.lower()}"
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


def project(script_path: Path) -> Project:
    root = script_path.resolve().parent
    config = load_repo_config(script_path, project_source_defaults={"ZETA_AGENT_SRC_DIR": root})
    names = ("zeta_agent_cli",)

    def factory(request: Request, selected: tuple[str, ...]) -> ZetaAgentBuilder:
        args = ZetaAgentBuildArgs(request.cmake_profile, build_tests=request.action == "test")
        return ZetaAgentBuilder(script_path=script_path, repo_config=config, args=args)

    engine = CMakeEngine(
        root, factory, names,
        test_targets=lambda _: ("agent_runtime_tests",),
        run_targets={name: CMakeRunTarget(name) for name in names},
    )
    return Project(
        "zeta_agent",
        (Product(names[0], "cmake", "Agent CLI", (*CMAKE_ACTIONS, "run", "dev")),),
        {"cmake": engine},
        names,
        run_default=names[0],
    )
