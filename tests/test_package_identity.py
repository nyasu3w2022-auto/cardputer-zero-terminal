#!/usr/bin/env python3
"""ZRTerm Debian identity checks; no host installation, purge, or ARM execution.

Usage:
    python3 tests/test_package_identity.py --package dist/ZRTerm_0.1.3_rev1_arm64.deb
    python3 tests/test_package_identity.py --package NEW_DEB --previous-package OLD_DEB
    python3 tests/test_package_identity.py --package NEW_DEB --previous-package OLD_DEB --run-migration

Requires only Python's standard library plus existing dpkg-deb and readelf.
All archive extraction happens in a TemporaryDirectory. --previous-package adds
an archive transition check. --run-migration additionally requires existing
fakeroot, dpkg and dpkg-query and installs both archives ONLY in that temporary
root after rejecting maintainer scripts and triggers. No sudo, host installation,
purge or ARM execution is performed; the old conffile is deliberately preserved.
The expected upstream version comes from app-builder.json; the Debian revision
comes from the APP_DEBIAN_REVISION default in cmake/cm0-package.cmake.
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
LEGACY_NAME = "cardputer-zero-terminal"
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


def legacy_relationship(value):
    # Also catch architecture qualifiers, version constraints and alternatives.
    return re.search(r"(?<![a-z0-9+.-])" + re.escape(LEGACY_NAME)
                     + r"(?![a-z0-9+.-])", value) is not None


def extract(package, destination):
    destination.mkdir(parents=True, exist_ok=True)
    payload = destination / "payload"
    control = destination / "control"
    command("dpkg-deb", "-x", package, payload)
    command("dpkg-deb", "-e", package, control)
    return payload, control


class PackageIdentity(unittest.TestCase):
    package = None
    previous_package = None
    run_migration = False

    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="zrterm-package-identity-")
        cls.addClassCleanup(cls.temporary.cleanup)
        cls.sandbox = Path(cls.temporary.name)
        cls.manifest = json.loads((REPOSITORY / "app-builder.json").read_text())
        cls.upstream_version = cls.manifest["version"]
        packaging = (REPOSITORY / "cmake/cm0-package.cmake").read_text()
        revision = re.search(r'set\(APP_DEBIAN_REVISION\s+"([^"\n]+)"', packaging)
        if revision is None:
            raise RuntimeError("Cannot read APP_DEBIAN_REVISION default")
        cls.expected_version = cls.upstream_version + "-" + revision.group(1)
        cls.fields = control_fields(cls.package)
        cls.payload, cls.control = extract(cls.package, cls.sandbox / "new")
        cls.binary = cls.payload / "usr/bin/zrterm"
        cls.data = cls.payload / "usr/share/zrterm"
        cls.documents = cls.payload / "usr/share/doc/zrterm"
        cls.desktop = cls.payload / "usr/share/APPLaunch/applications/zrterm.desktop"
        if cls.previous_package:
            cls.previous_fields = control_fields(cls.previous_package)
            cls.previous_payload, cls.previous_control = extract(
                cls.previous_package, cls.sandbox / "previous")

    def require_regular_file(self, path):
        self.assertFalse(path.is_symlink(), f"Unexpected alias/symlink: {path}")
        self.assertTrue(path.is_file(), f"Missing regular file: {path}")
        self.assertGreater(path.stat().st_size, 0, f"Empty file: {path}")

    def test_01_control_identity(self):
        self.assertEqual(self.manifest["package_name"], PACKAGE_NAME)
        self.assertEqual(self.manifest["bin_name"], PACKAGE_NAME)
        self.assertEqual(self.manifest["app_name"], "ZRTerm")
        self.assertEqual(self.fields.get("Package"), PACKAGE_NAME)
        self.assertEqual(self.fields.get("Version"), self.expected_version)
        self.assertEqual(self.fields.get("Architecture"), "arm64")

    def test_02_legacy_replacement_not_alias(self):
        # Unversioned relationships cover ALL released legacy versions.
        for field in ("Conflicts", "Replaces"):
            self.assertIn(LEGACY_NAME, relationships(self.fields.get(field, "")), field)
        self.assertFalse(legacy_relationship(self.fields.get("Provides", "")),
                         "The legacy package identity must not be provided")

    def test_03_dependencies_preserved(self):
        self.assertTrue(REQUIRED_DEPENDS <= relationships(self.fields.get("Depends", "")),
                        self.fields.get("Depends"))
        self.assertEqual(self.fields.get("Section"), "utils")
        self.assertEqual(self.fields.get("Priority"), "optional")

    def test_04_only_new_executable(self):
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
        self.assertIn(f"ZRTerm {self.upstream_version}\n".encode(), contents)
        self.assertIn(b"Usage: zrterm [options]", contents)
        self.assertNotIn(f"Usage: {LEGACY_NAME}".encode(), contents)
        for legacy_path in (f"/usr/bin/{LEGACY_NAME}", f"/etc/{LEGACY_NAME}.conf",
                            f"/usr/share/{LEGACY_NAME}"):
            self.assertNotIn(legacy_path.encode(), contents)

    def test_07_config_and_conffiles(self):
        installed = self.payload / "etc/zrterm.conf"
        self.require_regular_file(installed)
        self.assertEqual(installed.read_bytes(), (REPOSITORY / "config/zrterm.conf").read_bytes())
        entries = (self.control / "conffiles").read_text().splitlines()
        self.assertEqual([entry.strip() for entry in entries if entry.strip()], ["/etc/zrterm.conf"])
        self.assertEqual({path.name for path in installed.parent.iterdir()}, {"zrterm.conf"})

    def test_08_runtime_assets_and_fonts(self):
        for category in ("audio", "fonts", "images"):
            installed = self.data / category
            self.assertTrue(installed.is_dir(), f"Missing data directory: {category}")
            for source in sorted((REPOSITORY / "assets" / category).rglob("*")):
                if source.is_file() and source.name != ".DS_Store":
                    target = installed / source.relative_to(REPOSITORY / "assets" / category)
                    with self.subTest(asset=str(target.relative_to(self.payload))):
                        self.require_regular_file(target)
                        self.assertEqual(target.read_bytes(), source.read_bytes())
        for font in ("6x10.bdf", "8x13.bdf", "LICENSE.txt"):
            self.require_regular_file(self.data / "fonts" / font)

    def test_09_documentation_layout(self):
        for filename in ("README.md", "copyright", "libvterm-license.txt",
                         "third-party-assets-license.txt", "third_party/README.md",
                         "docs/release-notes-ja.md", "docs/identity-ja.md",
                         "docs/test-logs/identity-v0.1.3.log"):
            with self.subTest(document=filename):
                self.require_regular_file(self.documents / filename)
        for filename in ("README.md", "docs/release-notes-ja.md", "docs/identity-ja.md",
                         "docs/test-logs/identity-v0.1.3.log"):
            with self.subTest(document_content=filename):
                self.assertEqual((self.documents / filename).read_bytes(),
                                 (REPOSITORY / filename).read_bytes())
        self.assertTrue((self.documents / "screenshot").is_dir())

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
        self.assertNotIn(LEGACY_NAME, self.desktop.read_text())

    def test_11_icon_matches_repository(self):
        source = REPOSITORY / "assets/images/zrterm.png"
        self.require_regular_file(source)
        self.assertEqual(source.read_bytes()[:8], b"\x89PNG\r\n\x1a\n")
        for target in (self.data / "images/zrterm.png",
                       self.payload / "usr/share/APPLaunch/share/images/zrterm.png"):
            with self.subTest(icon=str(target.relative_to(self.payload))):
                self.require_regular_file(target)
                self.assertEqual(target.read_bytes(), source.read_bytes())

    def test_12_no_legacy_active_paths(self):
        # Repository URLs and historical release notes may legitimately retain
        # the old name; reject installed path names, not arbitrary document text.
        for path in self.payload.rglob("*"):
            relative = path.relative_to(self.payload)
            with self.subTest(path=str(relative)):
                self.assertFalse(any(LEGACY_NAME in part for part in relative.parts))
                if path.is_symlink():
                    self.assertNotIn(LEGACY_NAME, os.readlink(path))

    def test_13_no_service_or_maintainer_scripts(self):
        self.assertFalse(self.manifest["store"]["permissions"]["background_service"])
        self.assertEqual(list(self.payload.rglob("*.service")), [])
        for script in MAINTAINER_SCRIPTS:
            self.assertFalse((self.control / script).exists(), f"Unexpected maintainer script: {script}")
        self.assertFalse((self.control / "triggers").exists(), "Unexpected package triggers")

    def test_14_previous_archive_transition(self):
        if self.previous_package is None:
            self.skipTest("--previous-package not supplied; no migration/install is ever performed")
        self.assertEqual(self.previous_fields.get("Package"), LEGACY_NAME)
        self.assertEqual(self.previous_fields.get("Architecture"), "arm64")
        previous_conffiles = (self.previous_control / "conffiles").read_text().splitlines()
        self.assertIn(f"/etc/{LEGACY_NAME}.conf", previous_conffiles)
        for relative in (f"usr/bin/{LEGACY_NAME}",
                         f"usr/share/APPLaunch/applications/{LEGACY_NAME}.desktop",
                         f"etc/{LEGACY_NAME}.conf"):
            self.require_regular_file(self.previous_payload / relative)
            self.assertFalse((self.payload / relative).exists(), f"Legacy path shipped: {relative}")
        for path in self.previous_payload.rglob("*"):
            relative = path.relative_to(self.previous_payload)
            if LEGACY_NAME in str(relative):
                self.assertFalse((self.payload / relative).exists(), f"Legacy payload overlap: {relative}")
        # Both versions own this shared icon; Replaces explicitly covers it.
        shared_icon = Path("usr/share/APPLaunch/share/images/zrterm.png")
        self.require_regular_file(self.previous_payload / shared_icon)
        self.require_regular_file(self.payload / shared_icon)
        self.assertIn(LEGACY_NAME, relationships(self.fields.get("Replaces", "")))

    def test_15_isolated_dpkg_migration(self):
        if not self.run_migration:
            self.skipTest("--run-migration not supplied; archive inspection only")
        self.assertIsNotNone(self.previous_package)
        self.assertEqual(self.fields.get("Package"), PACKAGE_NAME)
        self.assertEqual(self.previous_fields.get("Package"), LEGACY_NAME)
        for field in ("Conflicts", "Replaces"):
            self.assertIn(LEGACY_NAME, relationships(self.fields.get(field, "")))
        # Never execute package-provided code, even inside an isolated root.
        for directory in (self.control, self.previous_control):
            for script in (*MAINTAINER_SCRIPTS, "triggers"):
                self.assertFalse((directory / script).exists(),
                                 f"Migration refused: package contains {directory / script}")
        root = self.sandbox / "migration-root"
        root.mkdir()
        self.assertEqual(root.resolve().parent, self.sandbox.resolve())
        database = root / "var/lib/dpkg"
        database.mkdir(parents=True)
        (database / "status").write_text("")
        state = self.sandbox / "fakeroot.state"
        # --root isolates the install/database, but dpkg still reads host config.
        # Override container path-exclude rules (notably /usr/share/doc/*) only
        # for this invocation so the complete archive is tested in our temp root.
        options = (
            "dpkg", f"--root={root}", f"--admindir={database}",
            f"--log={root / 'dpkg.log'}", "--force-depends", "--force-architecture",
            "--path-include=/*", "--no-triggers", "--install",
        )
        command("fakeroot", "-s", state, "--", *options, self.previous_package)
        legacy_config = root / f"etc/{LEGACY_NAME}.conf"
        self.require_regular_file(root / f"usr/bin/{LEGACY_NAME}")
        self.require_regular_file(root / f"usr/share/APPLaunch/applications/{LEGACY_NAME}.desktop")
        self.require_regular_file(legacy_config)
        # Prove that customized historical state survives without becoming the
        # active zrterm configuration; do not remove or purge it.
        preserved = legacy_config.read_bytes() + b"\n# Historical config: preserve, do not import.\n"
        legacy_config.write_bytes(preserved)
        command("fakeroot", "-i", state, "-s", state, "--", *options, self.package)
        for relative in (f"usr/bin/{LEGACY_NAME}",
                         f"usr/share/APPLaunch/applications/{LEGACY_NAME}.desktop",
                         f"usr/share/{LEGACY_NAME}", f"usr/share/doc/{LEGACY_NAME}"):
            self.assertFalse((root / relative).exists(), f"Legacy active path remains: {relative}")
        self.assertEqual(legacy_config.read_bytes(), preserved)
        for relative in ("usr/bin/zrterm", "etc/zrterm.conf",
                         "usr/share/APPLaunch/applications/zrterm.desktop",
                         "usr/share/APPLaunch/share/images/zrterm.png",
                         "usr/share/zrterm/fonts/6x10.bdf", "usr/share/doc/zrterm/README.md"):
            self.assertEqual((root / relative).read_bytes(), (self.payload / relative).read_bytes())
        self.assertEqual(command("dpkg-query", f"--admindir={database}", "-W",
                                 "-f=${Status}", PACKAGE_NAME).strip(), "install ok installed")
        # dpkg's automatic conflict removal need not change the desired selection
        # from install to deinstall. Verify actual lifecycle state, not apt intent.
        self.assertEqual(command("dpkg-query", f"--admindir={database}", "-W",
                                 "-f=${db:Status-Status}", LEGACY_NAME).strip(), "config-files")
        self.assertEqual({path.name for path in (root / "usr/bin").iterdir()}, {PACKAGE_NAME})
        self.assertEqual({path.name for path in (root / "usr/share/APPLaunch/applications").iterdir()},
                         {"zrterm.desktop"})


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--package", type=Path, required=True, help="New ARM64 Debian package to inspect")
    parser.add_argument("--previous-package", type=Path, help="Legacy Debian archive to compare (read-only unless --run-migration)")
    parser.add_argument("--run-migration", action="store_true",
                        help="Opt in to fakeroot dpkg migration in a temporary root; requires --previous-package")
    args = parser.parse_args()
    if args.run_migration and args.previous_package is None:
        parser.error("--run-migration requires --previous-package")
    tools = ("dpkg-deb", "readelf")
    if args.run_migration:
        tools += ("fakeroot", "dpkg", "dpkg-query")
    for tool in tools:
        if shutil.which(tool) is None:
            parser.error(f"Required existing tool not found: {tool}; no dependencies will be installed")
    for name, path in (("package", args.package), ("previous-package", args.previous_package)):
        if path is not None and not path.is_file():
            parser.error(f"--{name} is not an existing file: {path}")
    PackageIdentity.package = args.package.resolve()
    PackageIdentity.previous_package = args.previous_package.resolve() if args.previous_package else None
    PackageIdentity.run_migration = args.run_migration
    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.loadTestsFromTestCase(PackageIdentity))
    if args.run_migration:
        print("Migration test opted in: fakeroot and temporary dpkg root only; see test result above.")
    else:
        print("Read-only archive inspection only; dpkg/apt migration was NOT performed.")
    print("Host dpkg database was not modified; no ARM execution or purge was performed.")
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
