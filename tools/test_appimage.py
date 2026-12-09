#!/usr/bin/env python3
"""Asset-free AppDir regressions and verification of the actual produced AppImage."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import sysconfig
import tempfile
# tools/dis.py is a developer utility, not Python's standard dis module.
# Standalone execution must load unittest's stdlib dependencies first.
sys.path.insert(0, sysconfig.get_path('stdlib'))
import unittest
from package_appimage import stage, validate_payload
from package_linux import sha


class AppDir(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='genma AppDir ')
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.package = self.root / 'source'
        self.resources = Path(__file__).resolve().parents[1] / 'packaging/linux'
        self.lock = self.resources.parents[1] / 'config/appimage-tools.lock.json'
        names = ['GenmaOnimusha', 'sdk/config/game.toml', 'sdk/bin/xbe_recomp', 'sdk/lib/libGenmaOnimusha_runtime.a',
                 'sdk/lib/libSDL3.a', 'sdk/lib/libvulkan.so.1', 'sdk/include/image_symbols.h', 'sdk/compile.args',
                 'sdk/link.args', 'sdk/build-id.txt', 'toolchain/bin/clang++', 'shader-tools/bin/dxc']
        for name in names:
            path = self.package / name; path.parent.mkdir(parents=True, exist_ok=True); path.write_text('fixture\n')
        launcher = self.package / 'GenmaOnimusha'
        launcher.write_text('#!/bin/sh\nprintf "%s\\n" "$@"\n')
        launcher.chmod(0o755)
        self.metadata = dict(schema=1, platform='linux-x86_64', version='v1.2.3', commit='a'*40,
                             files={name: sha(self.package / name) for name in names})
        self.save()

    def save(self):
        (self.package / 'manifest.json').write_text(json.dumps(self.metadata))

    def test_complete_payload_and_gui_default_independent_of_cwd(self):
        appdir = self.root / 'moved with spaces é.AppDir'
        stage(self.package, appdir, self.resources, self.lock)
        payload = appdir / 'usr/lib/genma-onimusha'
        self.assertEqual(validate_payload(payload), self.metadata)
        result = subprocess.check_output([str(appdir / 'AppRun')], cwd='/', text=True)
        self.assertEqual(result, '--gui\n')
        args = ['--no-gui', '--game', '/media/My Games/日本語.iso']
        result = subprocess.check_output([str(appdir / 'AppRun'), *args], cwd='/', text=True)
        self.assertEqual(result.splitlines(), args)

    def test_missing_sdk_cannot_be_packaged(self):
        del self.metadata['files']['sdk/config/game.toml']; self.save()
        with self.assertRaisesRegex(ValueError, 'Incomplete'):
            validate_payload(self.package)

    def test_corrupted_payload_cannot_be_packaged(self):
        (self.package / 'toolchain/bin/clang++').write_text('corrupt')
        with self.assertRaisesRegex(ValueError, 'mismatch'):
            validate_payload(self.package)

    def test_extra_game_files_cannot_be_packaged(self):
        (self.package / 'default.xbe').write_bytes(b'not game data')
        with self.assertRaisesRegex(ValueError, 'Untracked'):
            validate_payload(self.package)

    def test_symlinks_cannot_escape_image(self):
        (self.package / 'outside').symlink_to('/etc/passwd')
        with self.assertRaisesRegex(ValueError, 'symlink escapes'):
            stage(self.package, self.root / 'bad.AppDir', self.resources, self.lock)


def verify_image(image):
    from test_linux_package import verify
    with tempfile.TemporaryDirectory(prefix='genma image test ') as temp:
        root = Path(temp)
        subprocess.run([str(image), '--appimage-extract'], cwd=root, check=True, stdout=subprocess.DEVNULL)
        appdir = root / 'squashfs-root'
        payload = appdir / 'usr/lib/genma-onimusha'
        validate_payload(payload)
        verify(payload)
        env = os.environ.copy()
        env['APPIMAGE_EXTRACT_AND_RUN'] = '1'
        for kind in ('CONFIG', 'DATA', 'CACHE'):
            env['XDG_' + kind + '_HOME'] = str(root / ('user ' + kind.lower()))
        subprocess.run([str(image), '--check-install'], cwd='/', env=env, check=True)
        # A headless launch must retain the CLI recovery path, never require a desktop/file chooser.
        result = subprocess.run([str(appdir / 'AppRun'), '--no-gui'], cwd='/', env=env, text=True, capture_output=True)
        assert result.returncode != 0 and 'Supply your copy' in result.stderr, result.stderr
        assert not (appdir / 'work').exists() and not (appdir / 'game').exists()
        print('PASS: complete AppImage payload, read-only relocation, extract-and-run without FUSE, and CLI recovery')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--image', type=Path)
    args, remaining = parser.parse_known_args()
    if args.image:
        verify_image(args.image.resolve())
    else:
        unittest.main(argv=[__file__, *remaining])
