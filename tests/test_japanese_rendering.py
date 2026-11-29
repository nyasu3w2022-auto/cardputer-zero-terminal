#!/usr/bin/env python3
"""Missing-only system-font integration checks; requires Pillow, Xvfb and Noto CJK.

Run: xvfb-run -a python3 tests/test_japanese_rendering.py
Captures are native pixels, not scaled SDL windows. No key injection is needed.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from PIL import Image


Noto = Path('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc')
FG, BG = (231, 87, 149), (17, 29, 43)
PASSED = 0


def check(name, condition):
    global PASSED
    assert condition, name
    PASSED += 1
    print('PASS ' + name, flush=True)


def frame(columns):
    """Explicit CUP avoids LF/PTY transformations; final cursor remains hidden."""
    parts = ['\x1b[?25l\x1b[0m\x1b[2J\x1b[H']

    def put(row, col, text):
        parts.append(f'\x1b[{row + 1};{col + 1}H{text}\x1b[0m')

    put(0, 0, 'ASCII AZaz09 ┌─┬┐│└┴┘')
    # A BDF-rendered oracle for the missing-font warning (same colors as status).
    put(0, 24, '\x1b[38;2;255;188;112m\x1b[48;2;20;25;32mNO FONT')
    put(1, 0, '日本語X')
    put(2, 0, '? ? ? X')
    put(2, 10, 'W')
    put(3, 0, 'がぱX')
    put(4, 0, 'か\u3099は\u309aX')
    put(5, 0, 'ｶﾀｶﾅX')
    colors = '\x1b[38;2;231;87;149m\x1b[48;2;17;29;43m'
    for row, style in [(6, ''), (7, '\x1b[7m'), (8, '\x1b[8m'),
                       (9, '\x1b[1;4m')]:
        put(row, 0, colors + style + '日\x1b[0mX')
    put(10, 0, '\U0010ffffQ')
    put(10, 4, '?Q')
    # Wide lead at the viewport's final cell: only its left half is visible.
    put(10, columns - 1, '日')
    if columns == 53:
        # Exact new boundary cells, plus an off-viewport row with a contrasting background.
        put(12, 0, colors + 'X')
        put(12, 52, colors + 'X')
        put(15, 0, colors + ' '*53)
        put(15, 0, colors + 'X')
        put(15, 52, colors + 'X')
        put(16, 0, '\x1b[48;2;200;30;60m' + ' '*80)
    # The PTY is still 80 columns: a wide glyph cannot begin in its final cell.
    put(10, 79, '日W')  # wraps to row 11, with W in terminal column 2
    return ''.join(parts)


def run(binary, output, mode, tag, options):
    name = f'{mode}-{tag}'
    capture, state, size = [output / (name + ext) for ext in ('.png', '.json', '-pty.json')]
    for path in (capture, state, size):
        path.unlink(missing_ok=True)
    child = ('import fcntl,json,os,struct,termios,time; '
             's=struct.unpack("HHHH",fcntl.ioctl(0,termios.TIOCGWINSZ,b"\\0"*8)); '
             f'open({str(size)!r},"w").write(json.dumps(list(s[:2]))); '
             'time.sleep(0.08); '
             f'os.write(1,{frame(53 if mode == "compact" else 40).encode("utf-8")!r}); '
             'time.sleep(3)')
    argv = [str(binary), '--capture', str(capture), '--state-file', str(state),
            '--quit-after', '1000'] + (['--large'] if mode == 'large' else [])
    argv += options + ['--', sys.executable, '-c', child]
    with (output / (name + '.log')).open('w') as log:
        result = subprocess.run(argv, stdout=log, stderr=subprocess.STDOUT, timeout=20)
    assert result.returncode == 0, f'{name}: exit {result.returncode}; see {name}.log'
    assert capture.is_file() and state.is_file(), f'{name}: missing capture/state'
    actual = json.loads(state.read_text())
    assert json.loads(size.read_text()) == [25, 80], f'{name}: real PTY dimensions changed'
    expected = (53, 16) if mode == 'compact' else (40, 12)
    assert (actual['terminal_columns'], actual['terminal_rows']) == (80, 25), actual
    assert (actual['columns'], actual['rows']) == expected, actual
    assert (actual['x'], actual['y'], actual['cursor_col'], actual['cursor_row']) == (0, 0, 3, 11), actual
    with Image.open(capture) as image:
        assert image.format == 'PNG' and image.size == (320, 170), (capture, image.size)
        pixels = image.convert('RGB')
    return pixels, actual


def same(a, b):
    return a.size == b.size and a.tobytes() == b.tobytes()


def mask(image, background=(0, 0, 0)):
    return tuple(pixel != background for pixel in image.getdata())


def blended(image, foreground, background):
    pixels = set(image.getdata())
    if len(pixels) < 3 or not any(p != background for p in pixels):
        return False  # visible, antialiased glyph rather than a blank/background rectangle
    for pixel in pixels:
        alpha = (pixel[0] - background[0]) / (foreground[0] - background[0])
        if not -0.01 <= alpha <= 1.01:
            return False
        if any(abs(pixel[c] - (background[c] + alpha * (foreground[c] - background[c]))) > 2
               for c in (1, 2)):
            return False
    return True


def matrix(binary, output, mode):
    cw, ch, left, columns, rows = ((6, 10, 1, 53, 16) if mode == 'compact'
                                  else (8, 13, 0, 40, 12))
    missing = output / 'deliberately-missing-font.ttf'
    assert not missing.exists(), f'Remove unexpected file before running: {missing}'
    auto, state = run(binary, output, mode, 'auto', [])
    old, _ = run(binary, output, mode, 'disabled', ['--no-system-font'])
    absent, _ = run(binary, output, mode, 'missing', ['--system-font', str(missing)])
    explicit, _ = run(binary, output, mode, 'explicit', ['--system-font', str(Noto)])
    repeat, repeat_state = run(binary, output, mode, 'repeat', [])

    def cell(image, row, col=0, width=1):
        return image.crop((left + col*cw, row*ch, left + (col+width)*cw, (row+1)*ch))

    def passed(label, condition):
        check(mode + ': ' + label, condition)

    right, terminal_bottom, status_top = left + columns*cw, rows*ch, 170-ch
    passed('terminal and status have exact nonoverlapping vertical bounds',
           (terminal_bottom, status_top) == ((160, 160) if mode == 'compact' else (156, 157)))
    for tag, image in [('auto', auto), ('disabled', old), ('missing', absent),
                       ('explicit', explicit), ('repeat', repeat)]:
        status_fg = (255, 188, 112) if tag == 'missing' else (135, 210, 255)
        passed(tag + ': status AUTO background fills exact viewport width',
               set(image.crop((left, status_top, right, 170)).getdata()) == {status_fg, (20, 25, 32)} and
               set(image.crop((right-cw, status_top, right, 170)).getdata()) == {(20, 25, 32)})
        if mode == 'compact':
            passed(tag + ': left and right one-pixel borders remain black for all 170 rows',
                   (left, right) == (1, 319) and
                   all(set(image.crop((x, 0, x+1, 170)).getdata()) == {(0, 0, 0)} for x in (0, 319)))
            passed(tag + ': 53rd column and 16th row glyphs are byte-identical to visible oracle',
                   any(mask(cell(image, 12, 0), BG)) and
                   all(same(cell(image, 12, 0), cell(image, row, col))
                       for row, col in ((12, 52), (15, 0), (15, 52))))
            passed(tag + ': final terminal row reaches y159 without gap or status overlap',
                   set(image.crop((7, 150, 313, 160)).getdata()) == {BG})
        else:
            passed(tag + ': large one-pixel vertical gap remains black',
                   set(image.crop((0, 156, 320, 157)).getdata()) == {(0, 0, 0)})

    passed('missing Japanese replaces question marks',
           all(not same(cell(auto, 1, col, 2), cell(old, 1, col, 2)) and
               same(cell(old, 1, col, 2), cell(old, 2, col, 2)) for col in (0, 2, 4)))
    passed('ASCII and box drawing are byte-identical', same(cell(auto, 0, 0, 24), cell(old, 0, 0, 24)))
    passed('Japanese consumes two cells; next ASCII stays at column 6',
           same(cell(auto, 1, 6), cell(auto, 2, 6)) and same(cell(auto, 1, 6), cell(old, 1, 6)))
    passed('precomposed/decomposed dakuten and handakuten glyph cells match',
           same(cell(auto, 3, 0, 4), cell(auto, 4, 0, 4)) and
           all(same(cell(auto, row, 4), cell(auto, 1, 6)) for row in (3, 4)) and
           any(mask(cell(auto, 3, 0, 4))))
    if mode == 'large':
        passed('existing halfwidth kana are byte-identical', same(cell(auto, 5, 0, 5), cell(old, 5, 0, 5)))
    passed('ANSI styles preserve two-cell allocation and following ASCII',
           all(same(cell(auto, row, 2), cell(old, row, 2)) and
               same(cell(auto, row, 2), cell(auto, 6, 2)) for row in range(6, 10)))
    passed('foreground/background and reverse retain glyph alpha',
           blended(cell(auto, 6, 0, 2), FG, BG) and blended(cell(auto, 7, 0, 2), BG, FG) and
           all(abs(a[c] + b[c] - FG[c] - BG[c]) <= 1 for c in range(3)
               for a, b in zip(cell(auto, 6, 0, 2).getdata(), cell(auto, 7, 0, 2).getdata())))
    passed('conceal suppresses Japanese and underline covers allocated width',
           set(cell(auto, 8, 0, 2).getdata()) == {BG} and
           all(cell(auto, 9, 0, 2).getpixel((x, ch-1)) == FG for x in range(2*cw)))
    terminal = (left, 0, left + columns*cw, rows*ch)
    passed('missing explicit font is nonfatal and preserves old terminal pixels',
           same(absent.crop(terminal), old.crop(terminal)))
    prefix = f'AUTO {columns}x{rows} X01-{columns:02d} Y01-{rows:02d} '
    start = left + len(prefix)*cw
    warning = absent.crop((start, 170-ch, start + 7*cw, 170))
    passed('missing explicit font displays NO FONT', same(warning, cell(absent, 0, 24, 7)))
    passed('unsupported U+10FFFF retains question-mark fallback',
           same(cell(auto, 10, 0, 2), cell(auto, 10, 4, 2)) and
           same(cell(auto, 10, 0, 2), cell(old, 10, 0, 2)))
    passed('wide glyph clips at viewport right edge without wrapping there',
           same(cell(auto, 10, columns-1), cell(auto, 1, 0)) and
           same(cell(auto, 11, columns-1), cell(old, 11, columns-1)))
    passed('wide glyph wraps at real PTY column 80, not viewport width',
           same(cell(auto, 11, 0, 2), cell(auto, 1, 0, 2)) and
           same(cell(auto, 11, 2), cell(auto, 2, 10)))
    passed('explicit Noto and automatic discovery agree', same(auto, explicit))
    passed('repeat capture and state are deterministic', same(auto, repeat) and state == repeat_state)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', default='build/linux-x86-64/Debug/zrterm')
    parser.add_argument('--output', default='build/japanese-rendering-tests')
    args = parser.parse_args()
    binary, output = Path(args.binary).resolve(), Path(args.output).resolve()
    if not Noto.is_file():
        parser.error(f'Actual Noto CJK font missing: {Noto}. Install fonts-noto-cjk; no fonts are downloaded by this test.')
    if not binary.is_file():
        parser.error(f'Build the updated Linux simulator first: {binary}')
    if not os.environ.get('DISPLAY'):
        parser.error('No X display. Run: xvfb-run -a python3 tests/test_japanese_rendering.py')
    output.mkdir(parents=True, exist_ok=True)
    print(f'Using actual system font: {Noto}', flush=True)
    for mode in ('compact', 'large'):
        matrix(binary, output, mode)
    print(f'{PASSED} Japanese rendering integration checks passed; captures: {output}', flush=True)


if __name__ == '__main__':
    main()
