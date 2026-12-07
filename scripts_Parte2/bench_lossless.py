#!/usr/bin/env python3
"""Benchmark lossless codecs on PGM/PPM files. Output one CSV row per run.

Usage: python3 scripts/bench_lossless.py image.pgm [image.ppm image-u16be-1xROWSxCOLS.raw ...] > results.csv
RAW is wrapped as 16-bit PGM outside the timing for image codecs.
PNG and JPEG-LS use FFmpeg; JPEG-XL needs cjxl and djxl. Missing codecs and
failed or non-identical reconstructions are recorded, not silently excluded.
"""
import csv
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
TIME = '/usr/bin/time'


def pnm(path):
    data = pathlib.Path(path).read_bytes()
    pos = 0
    def token():
        nonlocal pos
        while pos < len(data):
            if data[pos:pos+1] == b'#':
                pos = data.index(b'\n', pos) + 1
            elif data[pos] in b' \t\r\n':
                pos += 1
            else:
                break
        start = pos
        while pos < len(data) and data[pos] not in b' \t\r\n#':
            pos += 1
        return data[start:pos]
    magic = token()
    width, height, maximum = (int(token()) for _ in range(3))
    if magic not in (b'P5', b'P6') or not (1 <= maximum <= 65535):
        raise ValueError('unsupported PGM/PPM')
    if pos >= len(data) or data[pos] not in b' \t\r\n':
        raise ValueError('invalid PNM header')
    pos += 1
    count = width * height * (3 if magic == b'P6' else 1) * (2 if maximum > 255 else 1)
    pixels = data[pos:pos + count]
    if len(pixels) != count:
        raise ValueError('truncated PNM')
    return (magic, width, height, maximum, pixels)


def run(cmd, timing):
    proc = subprocess.run([TIME, '-f', '%e,%M', '-o', str(timing), '--'] + list(map(str, cmd)),
                          stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if proc.returncode:
        raise RuntimeError(proc.stderr.strip().replace('\n', ' ')[:300] or 'command failed')
    elapsed, memory = timing.read_text().strip().split(',')
    return elapsed, memory


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    writer = csv.writer(sys.stdout)
    writer.writerow(['image', 'codec', 'status', 'bytes', 'bpp', 'encode_s', 'decode_s',
                     'encode_peak_kib', 'decode_peak_kib', 'detail'])
    enc = ROOT / 'bin/img_lossless_enc'
    dec = ROOT / 'bin/img_lossless_dec'
    for arg in sys.argv[1:]:
        source = pathlib.Path(arg).resolve()
        is_raw = source.suffix.lower() == '.raw'
        if is_raw:
            match = re.search(r'[-_]u16be-1x(\d+)x(\d+)\.raw$', source.name, re.I)
            if not match:
                raise ValueError(f'RAW name must end in -u16be-1xROWSxCOLS.raw: {source}')
            height, width = map(int, match.groups())
            pixels = source.read_bytes()
            if len(pixels) != width * height * 2:
                raise ValueError(f'RAW size does not match dimensions: {source}')
            original = (b'P5', width, height, 65535, pixels)
        else:
            original = pnm(source)
        for codec in os.environ.get('IC_BENCH_CODECS', 'ours,png,jpeg-ls,jpeg-xl,zstd,xz').split(','):
            with tempfile.TemporaryDirectory(prefix='ic-bench-') as tmp:
                tmp = pathlib.Path(tmp)
                packed, restored, timing = tmp/'packed', tmp/('restored' + source.suffix), tmp/'time'
                image_source = source
                image_restored = restored
                if is_raw:
                    image_source = tmp / 'source.pgm'
                    image_source.write_bytes(f'P5\n{original[1]} {original[2]}\n65535\n'.encode() + original[4])
                    image_restored = tmp / 'restored.pgm'
                raw_flags = ['-rows', str(original[2]), '-cols', str(original[1]), '-bpp', '16', '-be'] if is_raw else []
                commands = {
                    'ours': ([enc, *raw_flags, source, packed], [dec, packed, restored]),
                    'png': (['ffmpeg', '-v', 'error', '-y', '-i', image_source, '-frames:v', '1', '-f', 'image2', '-c:v', 'png', str(packed)+'.png'], ['ffmpeg', '-v', 'error', '-y', '-i', str(packed)+'.png', '-frames:v', '1', image_restored]),
                    'jpeg-ls': (['ffmpeg', '-v', 'error', '-y', '-i', image_source, '-frames:v', '1', '-c:v', 'jpegls', '-f', 'image2', str(packed)+'.jls'], ['ffmpeg', '-v', 'error', '-y', '-i', str(packed)+'.jls', '-frames:v', '1', image_restored]),
                    'jpeg-xl': (['cjxl', image_source, str(packed)+'.jxl', '-d', '0'], ['djxl', str(packed)+'.jxl', image_restored]),
                    'zstd': (['zstd', '-q', '-f', source, '-o', packed], ['zstd', '-q', '-d', '-f', packed, '-o', restored]),
                    'xz': (['xz', '-k', '-c', source], []),
                }
                # xz writes to stdout; use its file mode instead.
                if codec == 'xz':
                    local = tmp / ('input' + source.suffix)
                    shutil.copyfile(source, local)
                    packed = pathlib.Path(str(local) + '.xz')
                    restored = local
                    local.unlink()
                    shutil.copyfile(source, local)
                    commands[codec] = (['xz', '-k', '-f', local], ['xz', '-d', '-k', '-f', packed])
                if codec in ('png', 'jpeg-ls', 'jpeg-xl'):
                    packed = pathlib.Path(str(packed) + {'png': '.png', 'jpeg-ls': '.jls', 'jpeg-xl': '.jxl'}[codec])
                try:
                    a, b = commands[codec]
                    for exe in (a[0], b[0]):
                        if not shutil.which(str(exe)):
                            raise RuntimeError(f'missing executable: {exe}')
                    es, em = run(a, timing)
                    ds, dm = run(b, timing)
                    if codec in ('ours', 'zstd', 'xz'):
                        identical = source.read_bytes() == restored.read_bytes()
                    else:
                        identical = original == pnm(image_restored)
                    if not identical:
                        raise RuntimeError('decoded image differs from original')
                    size = packed.stat().st_size
                    writer.writerow([arg, codec, 'ok', size, f'{8*size/(original[1]*original[2]):.6f}', es, ds, em, dm, ''])
                except (RuntimeError, ValueError, OSError) as exc:
                    writer.writerow([arg, codec, 'error', '', '', '', '', '', '', str(exc)])


if __name__ == '__main__':
    main()
