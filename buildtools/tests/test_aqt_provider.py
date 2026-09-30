"""Unit tests for `AqtProvider`'s "is this Qt prefix complete" probe.

Run from the project root:

    python -m unittest discover buildtools/tests
"""
from __future__ import annotations

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from buildtools.providers.aqt import AqtProvider


def make_prefix(root: Path, *packages: str) -> Path:
    for package in ("Qt6", *packages):
        config = root / "lib" / "cmake" / package / f"{package}Config.cmake"
        config.parent.mkdir(parents=True, exist_ok=True)
        config.write_text("")
    return root


class LooksInstalledTest(unittest.TestCase):
    def setUp(self):
        self.provider = AqtProvider.__new__(AqtProvider)
        self._tmp = TemporaryDirectory()
        self.root = Path(self._tmp.name)

    def tearDown(self):
        self._tmp.cleanup()

    def test_empty_prefix_is_not_installed(self):
        self.assertFalse(self.provider._looks_installed(self.root, "desktop"))

    def test_base_without_a_required_module_is_not_installed(self):
        # A prefix installed before qtpdf joined the module list.
        make_prefix(self.root)
        self.assertFalse(self.provider._looks_installed(self.root, "desktop"))

    def test_base_with_every_module_is_installed(self):
        make_prefix(self.root, "Qt6Pdf")
        self.assertTrue(self.provider._looks_installed(self.root, "desktop"))

    def test_android_asks_for_no_pdf(self):
        # aqt has no qtpdf for Android; requesting it fails the install.
        make_prefix(self.root)
        self.assertTrue(self.provider._looks_installed(self.root, "android"))

    def test_target_without_extra_modules_needs_only_the_base(self):
        make_prefix(self.root)
        self.assertTrue(self.provider._looks_installed(self.root, "unknown-target"))


if __name__ == "__main__":
    unittest.main()
