#!/usr/bin/env python3
"""Wrap the validated complete Linux package in a hash-pinned type-2 AppImage."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import urllib.request
from package_linux import sha


def obtain(item, cache):
    path = cache / item['sha256']
    if not path.is_file() or sha(path) != item['sha256']:
        temporary = path.with_suffix('.download')
        with urllib.request.urlopen(item['url'], timeout=120) as source, temporary.open('wb') as target:
            shutil.copyfileobj(source, target)
        if sha(temporary) != item['sha256']:
            raise ValueError('AppImage tool SHA-256 mismatch: ' + item['url'])
        temporary.replace(path)
    path.chmod(0o755)
    return path


def validate_payload(package):
    metadata = json.loads((package / 'manifest.json').read_text())
    if metadata.get('platform') != 'linux-x86_64':
        raise ValueError('Expected a native Linux package')
    required = {'GenmaOnimusha', 'sdk/config/game.toml', 'sdk/bin/xbe_recomp', 'sdk/lib/libGenmaOnimusha_runtime.a',
                'sdk/lib/libSDL3.a', 'sdk/lib/libvulkan.so.1', 'sdk/include/image_symbols.h',
                'sdk/compile.args', 'sdk/link.args', 'sdk/build-id.txt', 'toolchain/bin/clang++', 'shader-tools/bin/dxc'}
    if not required <= metadata['files'].keys():
        raise ValueError('Incomplete Linux payload: missing launcher/SDK/toolchain files')
    actual = {str(p.relative_to(package)) for p in package.rglob('*') if p.is_file() and not p.is_symlink()}
    if actual != set(metadata['files']) | {'manifest.json'}:
        raise ValueError('Untracked files in Linux payload')
    for relative, digest in metadata['files'].items():
        path = package / relative
        if Path(relative).is_absolute() or not path.resolve().is_relative_to(package.resolve()):
            raise ValueError('Payload file escapes package: ' + relative)
        if not path.is_file() or sha(path) != digest:
            raise ValueError('Payload file mismatch: ' + relative)
    return metadata


def stage(package, appdir, resources, lock):
    metadata = validate_payload(package)
    if appdir.exists():
        raise ValueError('AppDir must be a new directory')
    payload = appdir / 'usr/lib/genma-onimusha'
    shutil.copytree(package, payload, symlinks=True)
    for name in ('AppRun', 'GenmaOnimusha.desktop', 'GenmaOnimusha.svg', 'AppImage-LICENSE.txt'):
        shutil.copy2(resources / name, appdir / name)
    (appdir / 'AppRun').chmod(0o755)
    shutil.copy2(lock, appdir / 'AppImage-tools.lock.json')
    for path in appdir.rglob('*'):
        if path.is_symlink():
            if not path.resolve().is_relative_to(appdir.resolve()):
                raise ValueError('AppDir symlink escapes image: ' + str(path))
        else:
            path.chmod(path.stat().st_mode & ~0o022)
    return metadata


def build(package, output, cache, lock_path, resources):
    lock = json.loads(lock_path.read_text())
    if lock.get('schema') != 1:
        raise ValueError('Unsupported AppImage tool lock')
    cache.mkdir(parents=True, exist_ok=True)
    output.mkdir(parents=True, exist_ok=True)
    print('Verifying pinned AppImage tooling...', flush=True)
    tool, runtime = (obtain(lock[name], cache) for name in ('appimagetool', 'runtime'))
    with tempfile.TemporaryDirectory(prefix='genma AppImage ') as temporary:
        appdir = Path(temporary) / 'GenmaOnimusha.AppDir'
        print('Verifying and staging the complete Linux payload...', flush=True)
        metadata = stage(package, appdir, resources, lock_path)
        version = metadata['version']
        if not version or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_' for c in version):
            raise ValueError('Unsafe package version')
        target = output / ('GenmaOnimusha-' + version + '-linux-x86_64.AppImage')
        env = os.environ.copy()
        env.update(ARCH='x86_64', VERSION=version, SOURCE_DATE_EPOCH='0', APPIMAGE_EXTRACT_AND_RUN='1')
        # Explicit runtime prevents appimagetool from downloading a mutable continuous build.
        print('Creating AppImage:', target, flush=True)
        subprocess.run([str(tool), '--runtime-file', str(runtime), '--no-appstream', str(appdir), str(target)], env=env, check=True)
        target.chmod(0o755)
        result = dict(schema=1, platform='linux-appimage-x86_64', maturity='experimental', version=version,
                      commit=metadata['commit'], file=target.name, size=target.stat().st_size, sha256=sha(target))
        (output / 'linux-appimage-manifest.json').write_text(json.dumps(result, indent=2) + '\n')
        print(target, result['sha256'], flush=True)
        return target


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--cache', type=Path, default=Path('out/downloads/appimage'))
    parser.add_argument('--lock', type=Path, default=Path('config/appimage-tools.lock.json'))
    parser.add_argument('--resources', type=Path, default=Path('packaging/linux'))
    args = parser.parse_args()
    build(args.package.resolve(), args.output.resolve(), args.cache.resolve(), args.lock.resolve(), args.resources.resolve())
