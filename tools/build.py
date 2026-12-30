"""Build the Win32 Release project with native MSBuild, CL, RC and LINK."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent))
from release import make_copy, original_icon

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / 'src/th20.vcxproj'
KIT = Path(os.environ.get('TH20_KIT', ROOT / '.local/msvc')).resolve()
NATIVE = ROOT / 'bin/Release/th20.exe'
PUBLIC = ROOT / 'bin/Public/th20.exe'
MATCHED = ROOT / 'bin/Matched/th20.exe'
REFERENCE = ROOT / 'original/th20.exe'


def msbuild():
    locate = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/Installer/vswhere.exe'
    if not locate.is_file():
        raise SystemExit('Install Visual Studio 2022 with the Desktop development with C++ workload.')
    result = subprocess.check_output([
        str(locate), '-latest', '-products', '*', '-version', '[17.0,18.0)',
        '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64',
        '-find', r'MSBuild\Current\Bin\MSBuild.exe', '-utf8'
    ], encoding='utf-8-sig').splitlines()
    if not result:
        raise SystemExit('MSBuild with Visual Studio 2022 C++ project support was not found.')
    return result[0]


def build(icon_dir=None):
    compiler = KIT / 'tools/14.44.35207/bin/Hostx64/x86'
    sdk = KIT / 'sdk/bin'
    for path in [compiler / 'cl.exe', compiler / 'link.exe', sdk / 'rc.exe', sdk / 'mt.exe',
                 KIT / 'd3dx/lib/x86/d3dx9.lib', KIT / 'cppwinrt/2.0.250303.1/include/winrt/base.h']:
        if not path.is_file():
            raise SystemExit(f'Missing {path}. Run python -I tools/prepare.py first.')
    env = dict(os.environ, TH20_KIT=str(KIT), VSLANG='1033')
    for key in ('CL', '_CL_', 'LINK', '_LINK_', 'INCLUDE', 'LIB', 'LIBPATH'):
        env.pop(key, None)
    env['PATH'] = os.pathsep.join([str(compiler), str(sdk), env['PATH']])
    command = [msbuild(), str(PROJECT), '/nologo', '/t:Rebuild', '/v:minimal',
               '/p:Configuration=Release', '/p:Platform=Win32',
               '/p:TH20IconDir=' + (str(icon_dir) if icon_dir else '')]
    print('Building', PROJECT, 'Release|Win32', flush=True)
    subprocess.run(command, cwd=ROOT, env=env, check=True)
    print('Native SHA-256', sha256(NATIVE.read_bytes()).hexdigest(), NATIVE, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--original', type=Path, metavar='EXE',
                      help='extract the icon from this original EXE and verify a complete match')
    mode.add_argument('--public', action='store_true',
                      help='always use the black icon, even if original/th20.exe exists')
    parser.add_argument('--native-only', action='store_true', help='stop after LINK, without the release copy')
    args = parser.parse_args()
    path = args.original
    if path is None and not args.public and REFERENCE.exists():
        path = REFERENCE

    reference = None
    if path is None:
        print('Public build with the black icon', flush=True)
        build()
    else:
        path = path.resolve()
        if not path.is_file():
            parser.error(f'Reference EXE not found: {path}')
        if any(path.is_relative_to((ROOT / d).resolve()) for d in ('bin', 'out')):
            parser.error('Keep the original EXE outside the build output directories bin and out.')
        try:
            reference = path.read_bytes()
            icon = original_icon(reference)
        except (OSError, ValueError) as exc:
            parser.error(str(exc))
        print('Original verified. Using its icon for this build only.', flush=True)
        (ROOT / 'out').mkdir(exist_ok=True)
        with TemporaryDirectory(prefix='icon-', dir=ROOT / 'out') as temp:
            (Path(temp) / 'th20-original.ico').write_bytes(icon)
            build(temp)
    if not args.native_only:
        make_copy(NATIVE, MATCHED if reference is not None else PUBLIC, reference)


if __name__ == '__main__':
    main()
