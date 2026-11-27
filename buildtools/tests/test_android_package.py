"""Unit tests for `package -d android`.

Run from the project root:

    python -m unittest discover buildtools/tests

`Shell` is faked and the per-config build is a stub that drops an unsigned APK
where Gradle would, so the tests assert on which configs get built and on the
zipalign / apksigner argv each case produces.
"""
from __future__ import annotations

import os
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock

from buildtools.cli import CLI
from buildtools.commands.android_package import AndroidPackager
from buildtools.config import DEFAULT_ANDROID_ABIS, SUPPORTED_ANDROID_ABIS, ProjectConfig
from buildtools.errors import BuildError


class FakeShell:
    def __init__(self):
        self.commands: list[list[str]] = []

    def run(self, cmd, env=None):
        self.commands.append([str(c) for c in cmd])
        if Path(str(cmd[0])).stem == "zipalign":
            Path(str(cmd[-1])).write_bytes(b"aligned")
        return None


class FakeBuilder:
    def __init__(self, produce_apk: bool = True):
        self.built: list[ProjectConfig] = []
        self._produce_apk = produce_apk

    def __call__(self, cfg: ProjectConfig) -> None:
        self.built.append(cfg)
        if self._produce_apk:
            out = (cfg.cmake_build_dir / "android-build" / "build" / "outputs"
                   / "apk" / "release")
            out.mkdir(parents=True, exist_ok=True)
            (out / "android-build-release-unsigned.apk").write_bytes(b"apk")


def _config(root: Path, abis: tuple[str, ...]) -> ProjectConfig:
    (root / "CMakeLists.txt").write_text(
        "project(Library VERSION 1.2 LANGUAGES CXX)\n", encoding="utf-8")
    cfg = ProjectConfig(project_dir=root, target="android", android_abis=abis)
    object.__setattr__(cfg, "deps_dir", root / "deps")
    return cfg


def _packager(cfg: ProjectConfig, shell: FakeShell, builder: FakeBuilder,
              home: Path) -> AndroidPackager:
    return AndroidPackager(cfg, shell, builder, home=home)


_NO_KEYSTORE_ENV = {k: v for k, v in os.environ.items()
                    if not k.startswith("READARY_KEY")}


@mock.patch.dict(os.environ, _NO_KEYSTORE_ENV, clear=True)
class AndroidPackagerTest(unittest.TestCase):
    def setUp(self):
        self._tmp = TemporaryDirectory()
        self.root = Path(self._tmp.name)
        self.home = self.root / "home"
        (self.home / ".android").mkdir(parents=True)
        (self.home / ".android" / "debug.keystore").write_bytes(b"ks")
        self.shell = FakeShell()

    def tearDown(self):
        self._tmp.cleanup()

    def _signed_outputs(self) -> list[str]:
        return [Path(c[c.index("--out") + 1]).name
                for c in self.shell.commands if "sign" in c]

    def test_buildsEachAbiAloneAndTogetherInRelease(self):
        builder = FakeBuilder()
        cfg = _config(self.root, SUPPORTED_ANDROID_ABIS)

        _packager(cfg, self.shell, builder, self.home).execute()

        self.assertEqual([b.android_abis for b in builder.built],
                         [(abi,) for abi in SUPPORTED_ANDROID_ABIS]
                         + [SUPPORTED_ANDROID_ABIS])
        self.assertTrue(all(b.release for b in builder.built))

    def test_namesEachApkAfterVersionAndAbi(self):
        cfg = _config(self.root, ("arm64-v8a", "x86_64"))

        _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

        self.assertEqual(self._signed_outputs(), [
            "Readary-1.2-arm64-v8a.apk",
            "Readary-1.2-x86_64.apk",
            "Readary-1.2-universal.apk",
        ])

    def test_singleAbiBuildsNoUniversalApk(self):
        builder = FakeBuilder()
        cfg = _config(self.root, ("arm64-v8a",))

        _packager(cfg, self.shell, builder, self.home).execute()

        self.assertEqual(len(builder.built), 1)
        self.assertEqual(self._signed_outputs(), ["Readary-1.2-arm64-v8a.apk"])

    def test_alignsBeforeSigningAndVerifiesAfter(self):
        cfg = _config(self.root, ("arm64-v8a",))

        _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

        tools = [Path(c[0]).stem for c in self.shell.commands]
        self.assertEqual(tools, ["zipalign", "apksigner", "apksigner"])
        self.assertIn("sign", self.shell.commands[1])
        self.assertIn("verify", self.shell.commands[2])

    def test_fallsBackToTheDebugKeystore(self):
        cfg = _config(self.root, ("arm64-v8a",))

        _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

        sign = self.shell.commands[1]
        self.assertEqual(sign[sign.index("--ks") + 1],
                         str(self.home / ".android" / "debug.keystore"))
        self.assertEqual(sign[sign.index("--ks-key-alias") + 1], "androiddebugkey")

    def test_createsTheDebugKeystoreWhenMissing(self):
        (self.home / ".android" / "debug.keystore").unlink()
        cfg = _config(self.root, ("arm64-v8a",))

        _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

        self.assertEqual(Path(self.shell.commands[0][0]).stem, "keytool")

    def test_usesTheReleaseKeystoreFromTheEnvironment(self):
        keystore = self.root / "release.jks"
        keystore.write_bytes(b"ks")
        env = {"READARY_KEYSTORE": str(keystore), "READARY_KEY_ALIAS": "readary",
               "READARY_KEYSTORE_PASSWORD": "secret", "READARY_KEY_PASSWORD": "secret2"}
        cfg = _config(self.root, ("arm64-v8a",))

        with mock.patch.dict(os.environ, env):
            _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

        sign = self.shell.commands[1]
        self.assertEqual(sign[sign.index("--ks") + 1], str(keystore))
        self.assertEqual(sign[sign.index("--ks-key-alias") + 1], "readary")
        self.assertEqual(sign[sign.index("--ks-pass") + 1], "env:READARY_KEYSTORE_PASSWORD")
        self.assertEqual(sign[sign.index("--key-pass") + 1], "env:READARY_KEY_PASSWORD")
        self.assertNotIn("secret", " ".join(sign))

    def test_rejectsAReleaseKeystoreWithoutItsSettings(self):
        keystore = self.root / "release.jks"
        keystore.write_bytes(b"ks")
        cfg = _config(self.root, ("arm64-v8a",))

        with mock.patch.dict(os.environ, {"READARY_KEYSTORE": str(keystore)}):
            with self.assertRaises(BuildError):
                _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

    def test_failsWhenTheBuildProducesNoApk(self):
        cfg = _config(self.root, ("arm64-v8a",))

        with self.assertRaises(BuildError):
            _packager(cfg, self.shell, FakeBuilder(produce_apk=False), self.home).execute()

    def test_leavesNoAlignedLeftoversInDist(self):
        cfg = _config(self.root, ("arm64-v8a",))

        _packager(cfg, self.shell, FakeBuilder(), self.home).execute()

        dist = self.root / "dist" / "android"
        self.assertEqual([p.name for p in dist.iterdir() if p.suffix != ".apk"], [])


class PackageCliTest(unittest.TestCase):
    def _config_for(self, *argv: str) -> ProjectConfig:
        captured: list[ProjectConfig] = []
        with TemporaryDirectory() as tmp, \
                mock.patch("sys.argv", ["bootstrap.py", *argv]), \
                mock.patch.object(CLI, "_run_one",
                                  side_effect=lambda name, cfg, **_: captured.append(cfg)):
            CLI().run(Path(tmp))
        return captured[0]

    def test_androidPackageDefaultsToEveryAbi(self):
        cfg = self._config_for("package", "-d", "android")

        self.assertEqual(cfg.android_abis, SUPPORTED_ANDROID_ABIS)

    def test_androidPackageHonoursAnExplicitAbi(self):
        cfg = self._config_for("package", "-d", "android", "--abi", "x86_64")

        self.assertEqual(cfg.android_abis, ("x86_64",))

    def test_otherAndroidCommandsKeepTheirDefaultAbi(self):
        cfg = self._config_for("compile", "-d", "android")

        self.assertEqual(cfg.android_abis, DEFAULT_ANDROID_ABIS)


if __name__ == "__main__":
    unittest.main()
