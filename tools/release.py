"""Read the optional reference icon and verify a separate release copy."""
from hashlib import sha256
from struct import pack, pack_into, unpack_from
from uuid import UUID

PUBLIC = '69d8bb19851216964d6edd7813f24eaf2b3cf3dd9fca707f2318610b30000ca0'
ORIGINAL = 'e6c4371e214c95dd4dbcaaf6818c79c5e89881270f65b62b8c3c965b65851e2d'
TIMESTAMP = 1753839620
GUID = UUID('56a9f350-4047-4207-bb83-cbde0df5c5c8')
AGE = 8


def directory(data, index, section_name):
    """Locate a PE32 data directory inside the expected file-backed section."""
    nt, = unpack_from('<I', data, 0x3c)
    sig, machine, sections, _, _, _, optional_size = unpack_from('<4sHHIIIH', data, nt)
    opt = nt + 24
    if (data[:2] != b'MZ' or sig != b'PE\0\0' or machine != 0x14c
            or unpack_from('<H', data, opt)[0] != 0x10b or optional_size < 96 + (index + 1) * 8):
        raise ValueError('Expected an x86 PE32 executable')

    address, size = unpack_from('<II', data, opt + 96 + index * 8)
    for i in range(sections):
        section = opt + optional_size + i * 40
        if data[section:section + 8].rstrip(b'\0') != section_name:
            continue
        rva, length, raw = unpack_from('<III', data, section + 12)
        if rva <= address < address + size <= rva + length and raw + length <= len(data):
            return raw + address - rva, size, raw - rva, range(raw, raw + length)
    raise ValueError(f'Missing PE data directory {index}')


def original_icon(data):
    """Read only the single icon group and image from the verified 1.00c file."""
    if sha256(data).hexdigest() != ORIGINAL:
        raise ValueError(f'Wrong reference EXE. Expected SHA-256 {ORIGINAL}')
    root, size, delta, _ = directory(data, 2, b'.rsrc')  # IMAGE_DIRECTORY_ENTRY_RESOURCE

    def entries(node):
        if not node & 0x80000000:
            raise ValueError('Expected a resource directory')
        pos = root + (node & 0x7fffffff)
        named, numbered = unpack_from('<HH', data, pos + 12)
        return [unpack_from('<II', data, pos + 16 + i * 8) for i in range(named + numbered)]

    types = dict(entries(0x80000000))

    def resource(kind):
        (name, languages), = entries(types[kind])
        (lang, record), = entries(languages)
        address, length = unpack_from('<II', data, root + record)
        start = address + delta
        if not root <= start < start + length <= root + size:
            raise ValueError('Invalid icon data range')
        return name, lang, data[start:start + length]

    _, lang, group = resource(14)  # RT_GROUP_ICON
    ident, image_lang, image = resource(3)  # RT_ICON
    if (len(group) != 20 or unpack_from('<HHH', group) != (0, 1, 1) or lang != image_lang
            or unpack_from('<IH', group, 14) != (len(image), ident)):
        raise ValueError('Unexpected reference icon group')
    # An ICO directory uses a 32-bit file offset in place of the 16-bit resource ID.
    return group[:18] + pack('<I', 22) + image


def metadata(data):
    """Locate COFF, IMAGE_DEBUG_DIRECTORY and RSDS fields in this x86 release."""
    nt, = unpack_from('<I', data, 0x3c)
    start, size, delta, section = directory(data, 6, b'.rdata')  # IMAGE_DIRECTORY_ENTRY_DEBUG
    if size != 4 * 28:
        raise ValueError('Unexpected debug directory')
    entries = range(start, start + size, 28)
    if [unpack_from('<I', data, p + 12)[0] for p in entries] != [2, 12, 13, 14]:
        raise ValueError('Unexpected debug record types')
    count, address, pos = unpack_from('<III', data, start + 16)
    if (count < 24 or not section.start <= pos < pos + count <= section.stop or pos != address + delta
            or data[pos:pos + 4] != b'RSDS'):
        raise ValueError('Expected a CodeView RSDS record')
    return [nt + 8, *(p + 4 for p in entries)], pos + 4


def make_copy(native, output, reference=None):
    original = native.read_bytes()
    timestamps, identity = metadata(original)
    release = bytearray(original)
    for offset in timestamps:
        pack_into('<I', release, offset, TIMESTAMP)
    pack_into('<16sI', release, identity, GUID.bytes_le, AGE)
    target = PUBLIC if reference is None else ORIGINAL
    if sha256(release).hexdigest() != target:
        raise ValueError(f'Unexpected release SHA-256. Expected {target}. No copy written.')
    if reference is not None and release != reference:
        raise ValueError('Release differs from the supplied EXE. No copy written.')

    output.parent.mkdir(parents=True, exist_ok=True)
    if not output.exists():
        with output.open('xb') as f:
            f.write(release)
    if output.samefile(native) or output.read_bytes() != release:
        raise ValueError(f'Unexpected existing file at {output}. It was not replaced.')
    if native.read_bytes() != original:
        raise ValueError('The native executable changed during verification')
    print('Changed metadata bytes:', sum(a != b for a, b in zip(original, release)))
    print('Verified SHA-256', target, output)
    if reference is not None:
        print('Byte-for-byte match with the supplied original:', len(release), 'bytes')
