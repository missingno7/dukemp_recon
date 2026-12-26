"""Signs an APK with the key of the releases.  python -I port/tools/sign_apk.py IN OUT [--key DIR]

An APK for Android older than 10 (-Plegacy=true) is signed by the new key alone, in the ways that those know, too.
DIR (default: dukemp-signing in the home folder of the user, never in the repository): dukemp-release.p12, password.txt, lineage.bin. The last one proves that the key follows the debug key which signed
version 0.1, so Android installs the update over it and keeps the data."""
import argparse, os, re, subprocess, sys
from pathlib import Path


def tool(*args):
    sdk = Path(os.environ.get('ANDROID_HOME') or Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk'); jar = max((sdk / 'build-tools').glob('*/lib/apksigner.jar'), key=lambda p: [int(x) for x in p.parents[1].name.split('.')])
    java = Path(os.environ.get('JAVA_HOME') or 'C:/Program Files/Java/jdk-17') / 'bin/java'
    r = subprocess.run([str(java), '-jar', str(jar), *map(str, args)], capture_output=True, text=True)
    if r.returncode: raise SystemExit(f'apksigner {args[0]}: {r.stderr or r.stdout}')
    return r.stdout


def sign(apk, out, key=None):
    """Gives what apksigner says about the signed file"""
    key = Path(key or Path.home() / 'dukemp-signing')
    for n in ('dukemp-release.p12', 'password.txt', 'lineage.bin'):
        if not (key / n).is_file(): raise SystemExit(f'no {key / n}: only the owner of the key makes releases')
    analyzer = max((Path(os.environ.get('ANDROID_HOME') or Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk') / 'build-tools').glob('*/aapt2*'), key=lambda p: [int(x) for x in p.parent.name.split('.')])
    oldest = int(re.search(r"(?:minSdkVersion|sdkVersion):'(\d+)'", subprocess.run([str(analyzer), 'dump', 'badging', str(apk)], capture_output=True, text=True).stdout)[1])
    # 28: the new key alone counts on every Android that the app runs on, instead of only from 13
    how = ['--v1-signing-enabled', 'true', '--v2-signing-enabled', 'true'] if oldest < 28 else ['--lineage', key / 'lineage.bin', '--rotation-min-sdk-version', 28, '--v1-signing-enabled', 'false', '--v2-signing-enabled', 'false']
    tool('sign', '--ks', key / 'dukemp-release.p12', '--ks-key-alias', 'dukemp', '--ks-pass', f'file:{key / "password.txt"}', *how, '--v4-signing-enabled', 'false', '--min-sdk-version', oldest, '--out', out, apk)
    text = tool('verify', '--verbose', '--print-certs', '--min-sdk-version', oldest, out)
    if 'CN=DukeMP port' not in text or 'CN=Android Debug' in text: raise SystemExit(f'{out} has another signer:\n{text}')
    return text


if __name__ == '__main__':
    p = argparse.ArgumentParser(); p.add_argument('apk', type=Path); p.add_argument('out', type=Path); p.add_argument('--key', type=Path); a = p.parse_args(); print(sign(a.apk, a.out, a.key))
