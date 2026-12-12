#!/usr/bin/env python3
"""ZRTerm Debian identity checks; read-only archive inspection only.

Usage:
    python3 tests/test_package_identity.py --package dist/ZRTerm_VERSION_rev1_arm64.deb

Requires only Python's standard library plus existing dpkg-deb and readelf.
All archive extraction happens in a TemporaryDirectory. No package installation
or ARM execution is performed. The expected upstream version comes from
app-builder.json, or --expected-version for an explicitly built preview; an
optional Debian revision comes from cmake/cm0-package.cmake. Historical document
paths continue to use the manifest version, even for a preview build.
"""

import argparse
import configparser
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest


REPOSITORY = Path(__file__).resolve().parents[1]
PACKAGE_NAME = "zrterm"
MAINTAINER_SCRIPTS = ("preinst", "postinst", "prerm", "postrm", "config")
REQUIRED_DEPENDS = {
    "ncurses-term", "libc6 (>= 2.38)", "libstdc++6 (>= 13.2)",
    "libgcc-s1", "libfreetype6", "libpng16-16", "libjpeg62-turbo", "zlib1g",
}


def command(*arguments):
    """Use inspection-only subprocesses, independent of locale and host dpkg DB."""
    return subprocess.check_output(
        [str(argument) for argument in arguments],
        stderr=subprocess.STDOUT,
        text=True,
        env={**os.environ, "LC_ALL": "C"},
        timeout=60,
    )


def control_fields(package):
    fields = {}
    current = None
    for line in command("dpkg-deb", "-f", package).splitlines():
        if line.startswith((" ", "\t")) and current:
            fields[current] += "\n" + line.strip()
        elif ":" in line:
            current, value = line.split(":", 1)
            fields[current] = value.strip()
    return fields


def relationships(value):
    return {item.strip() for item in value.split(",") if item.strip()}


def extract(package, destination):
    destination.mkdir(parents=True, exist_ok=True)
    payload = destination / "payload"
    control = destination / "control"
    command("dpkg-deb", "-x", package, payload)
    command("dpkg-deb", "-e", package, control)
    return payload, control


class PackageIdentity(unittest.TestCase):
    package = None
    version_override = None

    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="zrterm-package-identity-")
        cls.addClassCleanup(cls.temporary.cleanup)
        cls.sandbox = Path(cls.temporary.name)
        cls.manifest = json.loads((REPOSITORY / "app-builder.json").read_text())
        cls.upstream_version = cls.manifest["version"]
        cls.release_version = cls.version_override or cls.upstream_version
        packaging = (REPOSITORY / "cmake/cm0-package.cmake").read_text()
        revision = re.search(r'set\(APP_DEBIAN_REVISION\s+"([^"\n]*)"', packaging)
        if revision is None:
            raise RuntimeError("Cannot read APP_DEBIAN_REVISION default")
        cls.expected_version = cls.release_version
        if revision.group(1):
            cls.expected_version += "-" + revision.group(1)
        cls.fields = control_fields(cls.package)
        cls.payload, cls.control = extract(cls.package, cls.sandbox / "archive")
        cls.binary = cls.payload / "usr/bin/zrterm"
        cls.data = cls.payload / "usr/share/zrterm"
        cls.documents = cls.payload / "usr/share/doc/zrterm"
        cls.desktop = cls.payload / "usr/share/APPLaunch/applications/zrterm.desktop"

    def require_regular_file(self, path):
        self.assertFalse(path.is_symlink(), f"Unexpected symlink: {path}")
        self.assertTrue(path.is_file(), f"Missing regular file: {path}")
        self.assertGreater(path.stat().st_size, 0, f"Empty file: {path}")

    def test_01_control_identity(self):
        self.assertEqual(self.manifest["package_name"], PACKAGE_NAME)
        self.assertEqual(self.manifest["bin_name"], PACKAGE_NAME)
        self.assertEqual(self.manifest["app_name"], "ZRTerm")
        self.assertEqual(self.fields.get("Package"), PACKAGE_NAME)
        self.assertEqual(self.fields.get("Version"), self.expected_version)
        self.assertEqual(self.fields.get("Architecture"), "arm64")

    def test_02_no_conflicts_replaces_or_provides(self):
        for field in ("Conflicts", "Replaces", "Provides"):
            with self.subTest(field=field):
                self.assertFalse(self.fields.get(field, "").strip(),
                                 f"Unexpected nonempty {field} field")

    def test_03_dependencies_preserved(self):
        self.assertTrue(REQUIRED_DEPENDS <= relationships(self.fields.get("Depends", "")),
                        self.fields.get("Depends"))
        self.assertEqual(self.fields.get("Section"), "utils")
        self.assertEqual(self.fields.get("Priority"), "optional")
        self.assertNotIn("bsdgames-nonfree", self.fields.get("Depends", ""),
                         "Rogue must remain an optional external command")

    def test_04_canonical_executable(self):
        self.require_regular_file(self.binary)
        self.assertTrue(self.binary.stat().st_mode & 0o111, "Binary is not executable")
        self.assertEqual({path.name for path in self.binary.parent.iterdir()}, {PACKAGE_NAME})

    def test_05_real_aarch64_elf(self):
        self.require_regular_file(self.binary)
        self.assertEqual(self.binary.read_bytes()[:4], b"\x7fELF")
        header = command("readelf", "-h", self.binary)
        self.assertRegex(header, r"Class:\s+ELF64\b")
        self.assertRegex(header, r"Machine:\s+AArch64\b")
        self.assertRegex(header, r"Type:\s+(?:EXEC|DYN)\b")

    def test_06_embedded_help_identity(self):
        # Inspect literals rather than executing a foreign-architecture binary.
        contents = self.binary.read_bytes()
        self.assertIn(f"ZRTerm {self.release_version}\n".encode(), contents)
        self.assertIn(b"Usage: zrterm [options]", contents)
        self.assertIn(b"hold unmodified ESC for 3 seconds to exit.", contents)
        self.assertIn(b"After 1 second: exit countdown overlay.", contents)
        self.assertNotIn(b"80x25 / 53x16 / 40x12", contents,
                         "On-screen help must not contain the removed specification row")
        self.assertNotIn(b"Bar at 1s; release cancels exit", contents,
                         "On-screen help must not contain the removed countdown explanation")
        self.assertIn(b"Fn+I        Larger text", contents)
        self.assertIn(b"Fn+U        Smaller text", contents)
        self.assertIn(b"Esc         Hold 3s to exit", contents)
        self.assertIn(b"Shift+Fn+WASD  Jump to edge", contents)

    def test_07_no_unused_config_or_audio(self):
        self.assertFalse((self.payload / "etc").exists(), "Unused system config was packaged")
        self.assertFalse((self.control / "conffiles").exists(), "Unused conffile metadata remains")
        self.assertFalse((self.data / "audio").exists(), "Unused demo audio was packaged")

    def test_08_runtime_assets_and_fonts(self):
        for category in ("fonts", "images"):
            installed = self.data / category
            self.assertTrue(installed.is_dir(), f"Missing data directory: {category}")
            source_directory = REPOSITORY / "assets" / category
            expected_files = {str(path.relative_to(source_directory))
                              for path in source_directory.rglob("*")
                              if path.is_file() and path.name != ".DS_Store"}
            actual_files = {str(path.relative_to(installed))
                            for path in installed.rglob("*") if path.is_file()}
            self.assertEqual(actual_files, expected_files,
                             f"Unexpected or missing packaged {category} assets")
            for source in sorted((REPOSITORY / "assets" / category).rglob("*")):
                if source.is_file() and source.name != ".DS_Store":
                    target = installed / source.relative_to(REPOSITORY / "assets" / category)
                    with self.subTest(asset=str(target.relative_to(self.payload))):
                        self.require_regular_file(target)
                        self.assertEqual(target.read_bytes(), source.read_bytes())
        for font in ("4x6.bdf", "6x10.bdf", "8x13.bdf", "LICENSE.txt"):
            self.require_regular_file(self.data / "fonts" / font)

    def test_09_documentation_layout(self):
        identity_log = f"docs/test-logs/identity-v{self.upstream_version}.log"
        for filename in ("README.md", "copyright", "libvterm-license.txt",
                         "lvgl-license.txt", "phosphor-historical-license.txt",
                         "third-party-assets-license.txt", "third_party/README.md",
                         "docs/release-notes-ja.md", "docs/identity-ja.md",
                         "docs/help-overview-preview1-ja.md",
                         "docs/help-overview-preview2-ja.md",
                         "docs/edge-jump-preview3-ja.md",
                         "docs/device-confirmation-v1.1~preview2-ja.md",
                         "docs/rogue-wrap-preview4-ja.md",
                         "docs/device-confirmation-v1.1~preview3-ja.md",
                         "docs/key-repeat-preview5-ja.md",
                         "docs/device-confirmation-v1.1~preview4-ja.md",
                         "docs/device-confirmation-v1.1~preview5-ja.md",
                         "docs/release-1.1-ja.md",
                         "screenshot/terminal-help.png", "screenshot/terminal-80x25.png",
                         "docs/historical-font-notice-ja.md", identity_log):
            with self.subTest(document=filename):
                self.require_regular_file(self.documents / filename)
        for filename in ("README.md", "docs/release-notes-ja.md", "docs/identity-ja.md",
                         "docs/help-overview-preview1-ja.md",
                         "docs/help-overview-preview2-ja.md",
                         "docs/edge-jump-preview3-ja.md",
                         "docs/device-confirmation-v1.1~preview2-ja.md",
                         "docs/rogue-wrap-preview4-ja.md",
                         "docs/device-confirmation-v1.1~preview3-ja.md",
                         "docs/key-repeat-preview5-ja.md",
                         "docs/device-confirmation-v1.1~preview4-ja.md",
                         "docs/device-confirmation-v1.1~preview5-ja.md",
                         "docs/release-1.1-ja.md",
                         "screenshot/terminal-help.png", "screenshot/terminal-80x25.png",
                         identity_log):
            with self.subTest(document_content=filename):
                self.assertEqual((self.documents / filename).read_bytes(),
                                 (REPOSITORY / filename).read_bytes())
        self.assertTrue((self.documents / "screenshot").is_dir())
        self.assertEqual((self.documents / "lvgl-license.txt").read_bytes(),
                         (REPOSITORY / "third_party/lvgl-license.txt").read_bytes())
        self.assertEqual((self.documents / "phosphor-historical-license.txt").read_bytes(),
                         (REPOSITORY / "third_party/phosphor-historical-license.txt").read_bytes())
        for relative in self.manifest["store"]["screenshots"]:
            with self.subTest(store_screenshot=relative):
                self.require_regular_file(self.documents / relative)
                self.assertEqual((self.documents / relative).read_bytes(),
                                 (REPOSITORY / relative).read_bytes())

    def test_10_applaunch_desktop(self):
        self.require_regular_file(self.desktop)
        self.assertEqual({path.name for path in self.desktop.parent.iterdir()}, {"zrterm.desktop"})
        launcher = configparser.ConfigParser(interpolation=None)
        launcher.optionxform = str
        launcher.read_string(self.desktop.read_text())
        entry = launcher["Desktop Entry"]
        self.assertEqual(entry["Type"], "Application")
        self.assertEqual(entry["Name"], "ZRTerm")
        self.assertEqual(entry["Exec"], "/usr/bin/zrterm")
        self.assertEqual(entry["Icon"], "share/images/zrterm.png")
        self.assertEqual(entry["Terminal"], "false")

    def test_11_icon_matches_repository(self):
        source = REPOSITORY / "assets/images/zrterm.png"
        self.require_regular_file(source)
        self.assertEqual(source.read_bytes()[:8], b"\x89PNG\r\n\x1a\n")
        for target in (self.data / "images/zrterm.png",
                       self.payload / "usr/share/APPLaunch/share/images/zrterm.png"):
            with self.subTest(icon=str(target.relative_to(self.payload))):
                self.require_regular_file(target)
                self.assertEqual(target.read_bytes(), source.read_bytes())

    def test_12_canonical_namespace_layout(self):
        expected_directories = {
            ".": {"usr"},
            "usr": {"bin", "share"},
            "usr/share": {"APPLaunch", "doc", PACKAGE_NAME},
            "usr/share/doc": {PACKAGE_NAME},
            "usr/share/zrterm": {"fonts", "images"},
            "usr/share/APPLaunch": {"applications", "share"},
            "usr/share/APPLaunch/share": {"images"},
        }
        for relative, children in expected_directories.items():
            directory = self.payload / relative
            with self.subTest(directory=relative):
                self.assertTrue(directory.is_dir(), f"Missing directory: {relative}")
                self.assertFalse(directory.is_symlink(), f"Unexpected symlink: {relative}")
                self.assertEqual({path.name for path in directory.iterdir()}, children)
                for child in directory.iterdir():
                    self.assertTrue(child.is_dir(), f"Expected directory: {child}")
                    self.assertFalse(child.is_symlink(), f"Unexpected symlink: {child}")

    def test_13_no_service_or_maintainer_scripts(self):
        self.assertFalse(self.manifest["store"]["permissions"]["background_service"])
        self.assertEqual(list(self.payload.rglob("*.service")), [])
        for script in MAINTAINER_SCRIPTS:
            self.assertFalse((self.control / script).exists(), f"Unexpected maintainer script: {script}")
        self.assertFalse((self.control / "triggers").exists(), "Unexpected package triggers")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--package", type=Path, required=True, help="ARM64 Debian package to inspect")
    parser.add_argument("--expected-version", help="Explicit upstream version for a preview build")
    args = parser.parse_args()
    for tool in ("dpkg-deb", "readelf"):
        if shutil.which(tool) is None:
            parser.error(f"Required existing tool not found: {tool}; no dependencies will be installed")
    if not args.package.is_file():
        parser.error(f"--package is not an existing file: {args.package}")
    PackageIdentity.package = args.package.resolve()
    PackageIdentity.version_override = args.expected_version
    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.loadTestsFromTestCase(PackageIdentity))
    print("Read-only archive inspection only; no package installation or ARM execution was performed.")
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
