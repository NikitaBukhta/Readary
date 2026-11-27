"""`package -d android`: release APKs per ABI plus a universal one, signed."""
from __future__ import annotations

import dataclasses
import os
import re
from collections.abc import Callable
from pathlib import Path

from buildtools.config import ANDROID_BUILD_TOOLS_VERSION, ProjectConfig
from buildtools.errors import BuildError
from buildtools.shell import Shell

APP_NAME = "Readary"

DEBUG_KEY_ALIAS = "androiddebugkey"
DEBUG_KEY_PASSWORD = "android"  # nosec B105 — Android's well-known debug key password

KEYSTORE_ENV = "READARY_KEYSTORE"
KEY_ALIAS_ENV = "READARY_KEY_ALIAS"
KEYSTORE_PASSWORD_ENV = "READARY_KEYSTORE_PASSWORD"  # nosec B105 — env var name
KEY_PASSWORD_ENV = "READARY_KEY_PASSWORD"  # nosec B105 — env var name

AndroidBuilder = Callable[[ProjectConfig], None]


@dataclasses.dataclass(frozen=True)
class SigningKey:
    keystore: Path
    alias: str
    keystore_pass: str
    key_pass: str
    is_debug: bool


class AndroidPackager:
    def __init__(self, config: ProjectConfig, shell: Shell,
                 build: AndroidBuilder, home: Path | None = None):
        self.config = config
        self.shell = shell
        self.build = build
        self.home = home or Path.home()
        self.dist_dir = config.project_dir / "dist" / "android"

    def execute(self) -> None:
        key = self._signing_key()
        version = self._version()
        variants = self._variants()

        print(f"\n=== Packaging Android {version}: "
              f"{', '.join(label for label, _ in variants)} ===")
        self.dist_dir.mkdir(parents=True, exist_ok=True)

        produced: list[Path] = []
        for label, cfg in variants:
            print(f"\n########## APK: {label} ({', '.join(cfg.android_abis)}) ##########")
            self.build(cfg)
            unsigned = self._find_unsigned_apk(cfg)
            out = self.dist_dir / f"{APP_NAME}-{version}-{label}.apk"
            self._align_and_sign(unsigned, out, cfg.cmake_build_dir, key)
            produced.append(out)

        print(f"\n=== Android packages in {self.dist_dir} ===")
        for apk in produced:
            print(f"  {apk.name}")
        if key.is_debug:
            print("\nSigned with the Android debug key: fine for sideloading, not for "
                  f"Google Play. Set {KEYSTORE_ENV}, {KEY_ALIAS_ENV}, "
                  f"{KEYSTORE_PASSWORD_ENV} and {KEY_PASSWORD_ENV} to sign with a release key.")

    def _variants(self) -> list[tuple[str, ProjectConfig]]:
        abis = self.config.android_abis
        variants = [(abi, self._release_config((abi,))) for abi in abis]
        if len(abis) > 1:
            variants.append(("universal", self._release_config(abis)))
        return variants

    def _release_config(self, abis: tuple[str, ...]) -> ProjectConfig:
        cfg = dataclasses.replace(self.config, android_abis=abis, release=True,
                                  build_type_override=None)
        object.__setattr__(cfg, "deps_dir", self.config.deps_dir)
        return cfg

    def _version(self) -> str:
        cmake_lists = (self.config.project_dir / "CMakeLists.txt").read_text(encoding="utf-8")
        match = re.search(r"project\(\s*\w+\s+VERSION\s+([0-9][0-9.]*)", cmake_lists)
        return match.group(1) if match else "0"

    @staticmethod
    def _find_unsigned_apk(cfg: ProjectConfig) -> Path:
        out_dir = cfg.cmake_build_dir / "android-build" / "build" / "outputs" / "apk" / "release"
        apks = sorted(out_dir.glob("*.apk")) if out_dir.is_dir() else []
        if not apks:
            raise BuildError(f"No release APK found in {out_dir} after the build.")
        unsigned = [apk for apk in apks if apk.stem.endswith("-unsigned")]
        return (unsigned or apks)[0]

    def _align_and_sign(self, unsigned: Path, out: Path, work_dir: Path,
                        key: SigningKey) -> None:
        aligned = work_dir / f"{out.stem}-aligned.apk"
        env = self._java_env()
        try:
            self.shell.run([self._build_tool("zipalign"), "-f", "-p", "4", unsigned, aligned])
            out.unlink(missing_ok=True)
            self.shell.run([
                self._build_tool("apksigner"), "sign",
                "--v4-signing-enabled", "false",
                "--ks", key.keystore,
                "--ks-key-alias", key.alias,
                "--ks-pass", key.keystore_pass,
                "--key-pass", key.key_pass,
                "--out", out, aligned,
            ], env=env)
            self.shell.run([self._build_tool("apksigner"), "verify", out], env=env)
        finally:
            aligned.unlink(missing_ok=True)

    def _signing_key(self) -> SigningKey:
        keystore = os.environ.get(KEYSTORE_ENV)
        if keystore:
            missing = [name for name in (KEY_ALIAS_ENV, KEYSTORE_PASSWORD_ENV, KEY_PASSWORD_ENV)
                       if not os.environ.get(name)]
            if missing:
                raise BuildError(f"{KEYSTORE_ENV} is set but {', '.join(missing)} "
                                 "is not. Set all four to sign with a release key.")
            if not Path(keystore).is_file():
                raise BuildError(f"{KEYSTORE_ENV} points to a missing file: {keystore}")
            return SigningKey(Path(keystore), os.environ[KEY_ALIAS_ENV],
                              f"env:{KEYSTORE_PASSWORD_ENV}", f"env:{KEY_PASSWORD_ENV}",
                              is_debug=False)

        debug_keystore = self.home / ".android" / "debug.keystore"
        if not debug_keystore.is_file():
            self._create_debug_keystore(debug_keystore)
        password = f"pass:{DEBUG_KEY_PASSWORD}"
        return SigningKey(debug_keystore, DEBUG_KEY_ALIAS, password, password, is_debug=True)

    def _create_debug_keystore(self, path: Path) -> None:
        print(f"\n=== Creating the Android debug keystore at {path} ===")
        path.parent.mkdir(parents=True, exist_ok=True)
        self.shell.run([
            self._jdk_tool("keytool"), "-genkeypair",
            "-keystore", path,
            "-alias", DEBUG_KEY_ALIAS,
            "-storepass", DEBUG_KEY_PASSWORD,
            "-keypass", DEBUG_KEY_PASSWORD,
            "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000",
            "-dname", "CN=Android Debug,O=Android,C=US",
        ], env=self._java_env())

    def _build_tool(self, name: str) -> Path:
        suffix = {"zipalign": ".exe", "apksigner": ".bat"}[name] if self.config.is_windows else ""
        return (self.config.android_sdk_dir / "build-tools"
                / ANDROID_BUILD_TOOLS_VERSION / f"{name}{suffix}")

    def _jdk_tool(self, name: str) -> Path:
        suffix = ".exe" if self.config.is_windows else ""
        return self.config.jdk_dir / "bin" / f"{name}{suffix}"

    def _java_env(self) -> dict[str, str]:
        env = os.environ.copy()
        env["JAVA_HOME"] = str(self.config.jdk_dir)
        env["PATH"] = f"{self.config.jdk_dir / 'bin'}{os.pathsep}{env.get('PATH', '')}"
        return env
