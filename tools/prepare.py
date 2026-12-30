"""Prepare the pinned x86 Microsoft toolchain without installing it globally."""
import argparse
from hashlib import sha256
from pathlib import Path
import subprocess
from urllib.parse import unquote
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
KIT = ROOT / '.local/msvc'
CACHE = ROOT / '.local/packages'
VS = 'https://download.visualstudio.microsoft.com/download/pr/45d3b8dd-bced-4b37-9974-142f748d710c'
NUGET = 'https://api.nuget.org/v3-flatcontainer'
WINRT = '2.0.250303.1'
SDK = '10.0.26100.3916'

# VS 2022 17.14.7, HostX64 -> x86. The CRT and tools come from the same manifest.
VC_PACKAGES = {
    'Tools.HostX64.TargetX86.base': 'e06adb295e3a7e02e299c56f8f567a6ee2ba96f28eb99a0bf389e93769405d2a',
    'Tools.HostX64.TargetX86.Res.base.enu': 'f5255db450b08476c7ea7e1fba60e7ff6839b6558e6e8b68dac85398853f7db5',
    'CRT.Headers.base': 'bf77970fe0291576546b5089c5be421d82f43f418cfd389459c663661fa519ce',
    'CRT.x86.Desktop.base': 'fe6ecfbc59a0df04010818574e08b77b2e0344086e83a47aa2802cc92ac5798f',
    'CRT.x86.Store.base': '206070ce317dd469af998980f5bdb16ce571c5f3e68720d0639a9e0dadce1edd',
}
NUGET_PACKAGES = {
    'microsoft.dxsdk.d3dx': ('9.29.952.8', 'ead0906ae8a26c18a7525da7490127a2110f7c58f18293738283e30e97c6ea4b'),
    'microsoft.windows.sdk.cpp.x86': (SDK, '510e7dc39985b30f219e433864768f34d66517a684e24171f25df83d2fb696c6'),
    'microsoft.windows.sdk.cpp': (SDK, '21dfb5db3397425ee428e0fd54cedc51af52ddd10c82433a7cdb483ecbb284ad'),
    'microsoft.windows.cppwinrt': (WINRT, '955e3051b35db1c00177ed14ab6b7b995c3b32a53fdb6c184ea53b1dba66e439'),
}


def package(url, digest, offline):
    name = url.rsplit('/', 1)[1]
    path = (offline or CACHE) / name
    if not path.exists() and offline is None:
        CACHE.mkdir(parents=True, exist_ok=True)
        part = path.with_suffix(path.suffix + '.part')
        print('Downloading', name, flush=True)
        subprocess.run(['curl.exe', '--proto', '=https', '--proto-redir', '=https',
                        '-fsSL', '--retry', '2', '--max-time', '600', '-o', str(part), url], check=True)
        if sha256(part.read_bytes()).hexdigest() != digest:
            raise ValueError(f'SHA-256 mismatch for {name}')
        part.replace(path)
    if sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f'SHA-256 mismatch for {path}')
    print('Verified', name, flush=True)
    return path


def extract(package_path, prefix, directory):
    with ZipFile(package_path) as archive:
        for entry in archive.infolist():
            name = unquote(entry.filename).replace('\\', '/')
            if entry.is_dir() or not name.lower().startswith(prefix.lower()):
                continue
            dest = (directory / name[len(prefix):]).resolve()
            if not dest.is_relative_to(directory.resolve()):
                raise ValueError(name)
            dest.parent.mkdir(parents=True, exist_ok=True)
            data = archive.read(entry)
            if not dest.is_file() or dest.read_bytes() != data:
                dest.write_bytes(data)


def prepare(offline):
    for component, digest in VC_PACKAGES.items():
        url = f'{VS}/{digest}/Microsoft.VC.14.44.17.14.{component}.vsix'
        extract(package(url, digest, offline), 'Contents/VC/Tools/MSVC/', KIT / 'tools')

    packages = {}
    for name, (version, digest) in NUGET_PACKAGES.items():
        url = f'{NUGET}/{name}/{version}/{name}.{version}.nupkg'
        packages[name] = package(url, digest, offline)

    dx = packages['microsoft.dxsdk.d3dx']
    extract(dx, 'build/native/include/', KIT / 'd3dx/include')
    extract(dx, 'build/native/release/lib/x86/', KIT / 'd3dx/lib/x86')
    sdk = packages['microsoft.windows.sdk.cpp']
    extract(packages['microsoft.windows.sdk.cpp.x86'], 'c/', KIT / 'sdk/lib')
    extract(sdk, 'c/Include/10.0.26100.0/', KIT / 'sdk/include')
    extract(sdk, 'c/bin/10.0.26100.0/x64/', KIT / 'sdk/bin')

    winrt = KIT / 'cppwinrt' / WINRT
    winrt.mkdir(parents=True, exist_ok=True)
    for path, entry in [(packages['microsoft.windows.cppwinrt'], 'bin/cppwinrt.exe'),
                        (sdk, 'c/UnionMetadata/10.0.26100.0/Windows.winmd')]:
        with ZipFile(path) as archive:
            (winrt / Path(entry).name).write_bytes(archive.read(entry))
    subprocess.run([str(winrt / 'cppwinrt.exe'), '-input', 'Windows.winmd', '-output', 'include', '-base'],
                   cwd=winrt, check=True)
    if f'#define CPPWINRT_VERSION "{WINRT}"' not in (winrt / 'include/winrt/base.h').read_text('utf8'):
        raise ValueError('Unexpected C++/WinRT header version')
    print('Toolchain ready:', KIT)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--offline', type=Path, metavar='DIRECTORY',
                        help='use previously downloaded VSIX and NuGet files without downloading')
    prepare(parser.parse_args().offline)
