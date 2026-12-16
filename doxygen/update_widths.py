#!/usr/bin/env python3
r"""Constrain Doxygen \image latex PNG widths without enlarging authored images.

Directory layout relative to this script:
    images/**/*.png
    user_src_doc/*.txt

By default, preserve authored widths unless they exceed the 150-DPI width or
configured maximum width/height. --normalize restores DPI-derived sizing,
including enlargement. Only existing width=...in directives are modified.
"""

import argparse
import math
from pathlib import Path
import re
import struct
import sys

DIRECTIVE = re.compile(r'\\image\s+latex\s+(?P<filename>\S+)[^\r\n]*')
WIDTH = re.compile(r'(?<!\S)width\s*=\s*\d+(?:\.\d+)?\s*in\b')


def png_dimensions(path):
    with path.open('rb') as stream:
        header = stream.read(24)
    if (len(header) < 24 or header[:8] != b'\x89PNG\r\n\x1a\n'
            or header[12:16] != b'IHDR'):
        raise ValueError('not a valid PNG header')
    width, height = struct.unpack('>II', header[16:24])
    if not width or not height:
        raise ValueError('invalid PNG dimensions')
    return width, height


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dry-run', action='store_true', help='report without modifying files')
    parser.add_argument('--backup', action='store_true', help='save .bak copies of changed files')
    parser.add_argument('--dpi', type=float, default=150.0,
                        help='nominal pixels per inch (default: 150)')
    parser.add_argument('--max-width', type=float, default=6.0,
                        help='maximum displayed width in inches (default: 6.0)')
    parser.add_argument('--max-height', type=float, default=6.0,
                        help='maximum displayed height in inches (default: 6.0)')
    parser.add_argument('--normalize', action='store_true',
                        help='set DPI-derived widths even when larger than authored widths')
    args = parser.parse_args()
    for option in ('dpi', 'max_width', 'max_height'):
        value = getattr(args, option)
        if not math.isfinite(value) or value <= 0:
            parser.error(f'--{option.replace("_", "-")} must be finite and positive')

    root = Path(__file__).resolve().parent
    images = root / 'images'
    sources = root / 'user_src_doc'
    if not images.is_dir() or not sources.is_dir():
        parser.error(f'expected directories {images} and {sources}')

    image_index = {}
    for path in sorted(images.rglob('*')):
        if path.is_file() and path.suffix.lower() == '.png':
            image_index.setdefault(path.name, []).append(path)

    changed_files = changed_widths = warnings = 0
    for source in sorted(sources.glob('*.txt')):
        original = source.read_bytes()
        content = original.decode('latin-1')

        def replace_directive(match):
            nonlocal changed_widths, warnings
            line = match.group(0)
            filename = match.group('filename')
            if Path(filename).suffix.lower() != '.png':
                return line
            width_match = WIDTH.search(line)
            if width_match is None:
                print(f'WARNING {source.name}: no width=...in for {filename}', file=sys.stderr)
                warnings += 1
                return line
            relative = Path(filename)
            if relative.is_absolute() or '..' in relative.parts:
                print(f'WARNING {source.name}: invalid image path {filename}', file=sys.stderr)
                warnings += 1
                return line
            direct = images / relative
            if direct.is_file():
                image = direct
            else:
                matches = image_index.get(relative.name, [])
                if not matches:
                    print(f'WARNING {source.name}: missing image {filename}', file=sys.stderr)
                    warnings += 1
                    return line
                if len(matches) > 1:
                    choices = ', '.join(str(p.relative_to(images)) for p in matches)
                    print(f'WARNING {source.name}: ambiguous image {filename}: {choices}', file=sys.stderr)
                    warnings += 1
                    return line
                image = matches[0]
            try:
                px_width, px_height = png_dimensions(image)
            except (OSError, ValueError) as error:
                print(f'WARNING {source.name}: {image.name}: {error}', file=sys.stderr)
                warnings += 1
                return line

            nominal_width = px_width / args.dpi
            nominal_height = px_height / args.dpi
            scale = min(1.0, args.max_width / nominal_width,
                        args.max_height / nominal_height)
            limited_width = nominal_width * scale
            old_width = width_match.group(0)
            authored_width = float(re.search(r'\d+(?:\.\d+)?', old_width).group(0))
            if not args.normalize:
                limited_width = min(limited_width, authored_width)
            # Round to nearest tenth, but never round above either maximum.
            tenths = int(math.floor(limited_width * 10 + 0.5))
            max_safe_width = min(args.max_width, args.max_height * px_width / px_height)
            tenths = min(tenths, int(math.floor(max_safe_width * 10 + 1e-9)))
            if tenths < 1:
                print(f'WARNING {source.name}: {filename}: constrained width below 0.1in',
                      file=sys.stderr)
                warnings += 1
                return line
            new_width = f'width={tenths / 10:.1f}in'
            # Preserve the original directive verbatim when the numeric width
            # already meets the constraint (including noncanonical spacing).
            if not args.normalize and authored_width <= tenths / 10 + 1e-9:
                return line
            if old_width == new_width:
                return line
            changed_widths += 1
            suffix = ' (limited)' if scale < 1.0 else ''
            print(f'{source.name}: {filename}: {px_width}x{px_height}px: '
                  f'{old_width} -> {new_width}{suffix}')
            return line[:width_match.start()] + new_width + line[width_match.end():]

        revised = DIRECTIVE.sub(replace_directive, content).encode('latin-1')
        if revised != original:
            changed_files += 1
            if not args.dry_run:
                if args.backup:
                    source.with_name(source.name + '.bak').write_bytes(original)
                source.write_bytes(revised)

    print(f'{"Would modify" if args.dry_run else "Modified"} '
          f'{changed_widths} widths in {changed_files} files; {warnings} warnings.')
    return 0 if warnings == 0 else 1


if __name__ == '__main__':
    raise SystemExit(main())
