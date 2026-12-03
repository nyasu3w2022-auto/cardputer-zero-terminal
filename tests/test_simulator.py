#!/usr/bin/env python3
"""Linux SDL/PTY integration checks. Run under xvfb-run; requires xdotool."""
import argparse
import ctypes
import ctypes.util
import json
import os
from pathlib import Path
import shlex
import shutil
import signal
import subprocess
import time

from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument('--binary', default='build/linux-x86-64/Debug/zrterm')
parser.add_argument('--output', default='build/simulator-tests')
parser.add_argument('--only', default='', help='Run checks whose name contains this text')
args = parser.parse_args()
binary = str(Path(args.binary).resolve())
output = Path(args.output).resolve()
output.mkdir(parents=True, exist_ok=True)

# xdotool's named Alt_R injection can add a LeftAlt companion on Xvfb.
# Inject a single physical keycode instead of testing that synthetic artifact.
x11 = ctypes.CDLL(ctypes.util.find_library('X11'))
xtst = ctypes.CDLL(ctypes.util.find_library('Xtst'))
x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
x11.XOpenDisplay.restype = ctypes.c_void_p
x11.XStringToKeysym.argtypes = [ctypes.c_char_p]
x11.XStringToKeysym.restype = ctypes.c_ulong
x11.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
x11.XKeysymToKeycode.restype = ctypes.c_ubyte
x11.XFlush.argtypes = [ctypes.c_void_p]
xtst.XTestFakeKeyEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_int, ctypes.c_ulong]
display = x11.XOpenDisplay(None)
if not display:
    raise RuntimeError('No X display; run this script under xvfb-run')


def edge(key, pressed):
    code = x11.XKeysymToKeycode(display, x11.XStringToKeysym(key.encode()))
    if not code or not xtst.XTestFakeKeyEvent(display, code, bool(pressed), 0):
        raise RuntimeError('Cannot inject physical key: ' + key)
    x11.XFlush(display)
    time.sleep(0.025)


def xd(*values):
    return subprocess.check_output(['xdotool', *map(str, values)], stderr=subprocess.DEVNULL).decode().strip()


class Run:
    def __init__(self, name, command=None, options=()):
        self.name = name
        self.state = output / (name + '.json')
        self.capture = output / (name + '.png')
        self.capture.unlink(missing_ok=True)  # never accept a PNG from an earlier run
        self.log = open(output / (name + '.log'), 'w')
        argv = [binary, '--capture', str(self.capture),
                '--state-file', str(self.state), '--quit-after', '8000']
        argv += list(options)
        argv += ['--demo'] if command is None else ['--', *command]
        self.process = subprocess.Popen(argv, stdout=self.log, stderr=subprocess.STDOUT)
        deadline = time.monotonic() + 6
        self.window = None
        while time.monotonic() < deadline:
            if self.process.poll() is not None:
                raise RuntimeError(f'{name}: exited before window opened')
            try:
                windows = xd('search', '--onlyvisible', '--pid', self.process.pid, '--name', 'ZRTerm').splitlines()
                if windows:
                    self.window = windows[0]
                    break
            except subprocess.CalledProcessError:
                pass
            time.sleep(0.025)
        if self.window is None:
            self.process.terminate()
            raise RuntimeError(f'{name}: no window')
        xd('windowfocus', '--sync', self.window)
        time.sleep(0.5)  # allow font loading, callback installation and first PTY output

    def key(self, key):
        xd('key', '--delay', '30', key)
        time.sleep(0.06)

    def fn(self, key):
        edge('Alt_R', True)
        self.key(key)
        edge('Alt_R', False)
        time.sleep(0.06)

    def shift_fn(self, key, shift='Shift_L'):
        edge(shift, True)
        try:
            self.fn(key)
        finally:
            edge(shift, False)

    def click(self, x, y, hold=0):
        xd('mousemove', '--window', self.window, x, y)
        xd('mousedown', '1')
        time.sleep(hold or 0.05)
        xd('mouseup', '1')
        time.sleep(0.06)

    def end(self, quit=True):
        if quit and self.process.poll() is None:
            self.fn('Escape')
        try:
            code = self.process.wait(timeout=9)
        except subprocess.TimeoutExpired:
            self.process.kill()
            raise RuntimeError(f'{self.name}: app did not stop')
        self.log.close()
        if code != 0:
            raise RuntimeError(f'{self.name}: app status {code}; see log')
        state = json.loads(self.state.read_text())
        assert (state['terminal_columns'], state['terminal_rows']) == (80, 25), state
        return state


def check(name, function):
    function()
    print(f'PASS {name}', flush=True)


def check_status_colors(run, state, viewport, follow):
    assert (state['columns'], state['rows']) == viewport, state
    assert state['follow'] is follow, state
    # Native display coordinates only: exclude terminal text and side margins.
    # PIL crop uses an exclusive right/bottom edge; cell heights are 10 and 13.
    bounds = {(53, 16): (1, 160, 319, 170),
              (40, 12): (0, 157, 320, 170)}[viewport]
    foreground, background = (((135, 210, 255), (20, 25, 32)) if follow else
                              ((255, 188, 112), (42, 29, 12)))
    with Image.open(run.capture) as image:
        assert image.format == 'PNG', (run.capture, image.format)
        assert image.size == (320, 170), (run.capture, image.size)
        pixels = image.convert('RGB')
        band = pixels.crop(bounds)
        colors = {color for _count, color in band.getcolors(maxcolors=band.width * band.height)}
        cw = 6 if viewport == (53, 16) else 8
        assert set(pixels.crop((bounds[2]-cw, bounds[1], bounds[2], 170)).getdata()) == {background}, run.name
        if viewport == (53, 16):
            for x in (0, 319):
                assert set(pixels.crop((x, 0, x+1, 170)).getdata()) == {(0, 0, 0)}, (run.name, '1px border', x)
        else:
            assert set(pixels.crop((0, 156, 320, 157)).getdata()) == {(0, 0, 0)}, (run.name, 'large gap')
    mode = 'AUTO' if follow else 'MAN'
    assert foreground in colors, (run.name, mode, 'status foreground', foreground, bounds)
    assert background in colors, (run.name, mode, 'status background', background, bounds)
    assert colors == {foreground, background}, (run.name, mode, 'exact status palette', colors)


def default():
    state = Run('default').end()
    assert (state['columns'], state['rows'], state['x'], state['y'], state['follow']) == (53, 16, 0, 9, True), state


def compact_geometry():
    frame = ('\x1b[?25l\x1b[48;2;17;29;43m\x1b[2J\x1b[H'
             '\x1b[1;1HX\x1b[1;53HX\x1b[16;1HX\x1b[16;53HX'
             '\x1b[48;2;200;30;60m\x1b[1;54HQ\x1b[17;1H' + ' '*80 + '\x1b[H')
    script = f'import os,tty,time; tty.setraw(0); os.write(1,{frame.encode()!r}); time.sleep(3)'
    captures = []
    for follow in (True, False):
        run = Run('compact-geometry-' + ('auto' if follow else 'manual'), ['python3', '-c', script])
        if not follow:
            run.fn('q')
        state = run.end()
        assert (state['x'], state['y'], state['cursor_col'], state['cursor_row']) == (0, 0, 0, 0), state
        check_status_colors(run, state, (53, 16), follow)
        with Image.open(run.capture) as image:
            pixels = image.convert('RGB')
        reference = pixels.crop((1, 0, 7, 10))
        assert set(reference.getdata()) == {(17, 29, 43), (224, 224, 224)}, run.name
        for bounds in ((313, 0, 319, 10), (1, 150, 7, 160), (313, 150, 319, 160)):
            assert pixels.crop(bounds).tobytes() == reference.tobytes(), (run.name, 'visible boundary cell', bounds)
        for bounds in ((7, 0, 313, 10), (1, 10, 319, 150), (7, 150, 313, 160)):
            assert set(pixels.crop(bounds).getdata()) == {(17, 29, 43)}, (run.name, 'terminal background', bounds)
        captures.append(pixels.crop((1, 0, 319, 160)).tobytes())
    assert captures[0] == captures[1], 'AUTO/MAN status must not change any terminal pixel'


def toggle_hold():
    run = Run('toggle-hold')
    edge('Alt_R', True)
    edge('q', True)
    time.sleep(1.15)  # includes X server autorepeat; only first Q may toggle
    edge('q', False)
    edge('Alt_R', False)
    run.key('a')
    time.sleep(0.2)
    state = run.end()
    assert state['follow'] is False, state


def pan_hold():
    run = Run('pan-hold')
    edge('Alt_R', True)
    edge('d', True)
    time.sleep(0.15)
    edge('Alt_R', False)  # Fn released before pan key; held route must be retained
    time.sleep(1.0)
    edge('d', False)
    run.key('a')
    state = run.end()
    assert state['follow'] is False and state['x'] >= 2, state
    assert (state['cursor_col'], state['cursor_row']) == (21, 22), state


def zoom_preserves_manual():
    run = Run('zoom-manual')
    run.fn('q')
    run.fn('d')
    run.fn('d')
    run.fn('w')
    run.fn('i')
    run.fn('i')
    run.fn('u')
    run.fn('u')
    run.fn('i')  # overview -> compact restores the saved MAN origin
    state = run.end()
    assert (state['columns'], state['rows'], state['x'], state['y'], state['follow']) == (53, 16, 2, 8, False), state
    check_status_colors(run, state, (53, 16), False)


def large_manual():
    run = Run('large-manual')
    run.fn('q')
    run.fn('i')
    run.fn('i')
    state = run.end()
    assert (state['columns'], state['rows'], state['y'], state['follow']) == (40, 12, 9, False), state


def virtual_keys():
    run = Run('virtual-keys')
    run.click(33, 365)  # Fn latch
    run.click(90, 267)  # Q
    run.click(33, 365)
    run.click(489, 267)  # I
    run.click(33, 365)
    run.click(147, 267, hold=0.75)  # W + local timer repeat
    state = run.end()
    assert (state['columns'], state['rows'], state['follow']) == (40, 12, False), state
    assert state['y'] <= 7, state


def pty_keys():
    result = output / 'pty-input.bin'
    expected = b'ab\x1b[A\x1b[D\x1b[B\x1b[C\x1b\x03'
    script = ('import os,tty; tty.setraw(0); data=b""\n'
              f'while len(data)<{len(expected)}: data+=os.read(0,64)\n'
              f'open({str(result)!r},"wb").write(data)\n')
    run = Run('pty-keys', ['python3', '-c', script])
    # Local controls must not leak characters or media events into the PTY.
    run.fn('q')
    run.fn('d')
    run.fn('i')
    run.fn('u')
    xd('type', '--delay', '60', 'ab')
    time.sleep(0.15)
    for key in ['f', 'z', 'x', 'c']:
        run.fn(key)
    run.key('Escape')
    run.key('ctrl+c')
    run.end(quit=False)
    actual = result.read_bytes()
    assert actual == expected, (actual, expected)


def shift_space():
    result = output / 'pty-shift-space.bin'
    expected = b' a b '
    script = ('import os,tty; tty.setraw(0); data=b""\n'
              f'while len(data)<{len(expected)}: data+=os.read(0,64)\n'
              f'open({str(result)!r},"wb").write(data)\n')
    run = Run('pty-shift-space', ['python3', '-c', script])
    for key in ['shift+space', 'a', 'Shift_R+space', 'b', 'space']:
        run.key(key)
    run.end(quit=False)
    actual = result.read_bytes()
    assert actual == expected, (actual, expected)


def pty_size():
    first, second = output / 'size-before.txt', output / 'size-after.txt'
    script = (f'stty size > {shlex.quote(str(first))}; '
              f'read -r line; stty size > {shlex.quote(str(second))}')
    run = Run('pty-size', ['/bin/sh', '-c', script])
    run.fn('i')
    run.fn('d')
    run.fn('s')
    run.fn('u')
    run.key('Return')
    run.end(quit=False)
    assert first.read_text().strip() == second.read_text().strip() == '25 80'


def interrupt():
    result = output / 'interrupt.txt'
    script = f'trap "echo CTRL_C_OK > {shlex.quote(str(result))}; exit 0" INT; sleep 30'
    run = Run('interrupt', ['/bin/sh', '-c', script])
    run.key('ctrl+c')
    run.end(quit=False)
    assert result.read_text().strip() == 'CTRL_C_OK'


def pty_modifiers():
    result = output / 'pty-modifiers.bin'
    expected = b'\x1ba\x1b[1;3A\x1b[1;5C\x1b[1;2D'
    script = ('import os,tty; tty.setraw(0); data=b""\n'
              f'while len(data)<{len(expected)}: data+=os.read(0,64)\n'
              f'open({str(result)!r},"wb").write(data)\n')
    run = Run('pty-modifiers', ['python3', '-c', script])
    run.key('alt+a')
    for modifier, key in [('Alt_L', 'f'), ('Control_L', 'c'), ('Shift_L', 'z')]:
        edge(modifier, True)
        run.fn(key)
        edge(modifier, False)
    run.end(quit=False)
    assert result.read_bytes() == expected, (result.read_bytes(), expected)


def editor():
    if shutil.which('vim') is None:
        raise RuntimeError('vim required for the editor integration check')
    result = output / 'vim-edited.txt'
    if result.exists():
        result.unlink()
    run = Run('vim-editor', ['vim', '-u', 'NONE', '-n', str(result)])
    run.fn('i')
    run.fn('d')
    run.fn('u')
    xd('type', '--delay', '70', 'ihello terminal')
    run.key('Escape')
    xd('type', '--delay', '70', ':wq')
    run.key('Return')
    run.end(quit=False)
    assert result.read_text() == 'hello terminal\n'


def manual_output():
    script = ('import os,tty,time; tty.setraw(0); '
              'os.write(1,b"\\x1b[2J\\x1b[HREADY"); os.read(0,1); '
              'os.write(1,b"\\x1b[25;80HZ"); time.sleep(3)')
    run = Run('manual-output', ['python3', '-c', script])
    run.fn('q')
    run.key('a')
    time.sleep(0.3)
    state = run.end()
    assert (state['follow'], state['x'], state['y']) == (False, 0, 0), state
    assert (state['cursor_col'], state['cursor_row']) == (79, 24), state


def status_compact_auto():
    run = Run('status-compact-auto')
    check_status_colors(run, run.end(), (53, 16), True)


def status_compact_manual():
    run = Run('status-compact-manual')
    run.fn('q')
    check_status_colors(run, run.end(), (53, 16), False)


def status_compact_auto_restored():
    run = Run('status-compact-auto-restored')
    run.fn('q')
    run.fn('q')
    check_status_colors(run, run.end(), (53, 16), True)


def status_pan_manual():
    run = Run('status-pan-manual')
    run.fn('d')
    state = run.end()
    assert state['x'] >= 1, state
    check_status_colors(run, state, (53, 16), False)


def status_zoom_manual():
    run = Run('status-zoom-manual')
    run.fn('q')
    run.fn('i')
    run.fn('i')  # repeated large selection must retain manual mode and colors
    check_status_colors(run, run.end(), (40, 12), False)


def status_large_auto():
    run = Run('status-large-auto')
    run.fn('i')
    check_status_colors(run, run.end(), (40, 12), True)


def escape_short_immediate():
    result = output / 'escape-short.bin'
    result.unlink(missing_ok=True)
    script = ('import os,tty,time,select; tty.setraw(0); '
              f'f=open({str(result)!r},"wb",buffering=0)\n'
              'while True:\n'
              ' if select.select([0],[],[],0.05)[0]: f.write(os.read(0,64))\n')
    run = Run('escape-short-immediate', ['python3', '-c', script])
    edge('Escape', True)
    time.sleep(0.35)
    assert result.read_bytes() == b'\x1b', 'Esc must reach PTY before release'
    edge('Escape', False)
    time.sleep(3.05)
    assert run.process.poll() is None, 'Released Esc must not quit later'
    state = run.end()
    assert state['quit_hold_elapsed_ms'] == 0, state
    assert result.read_bytes() == b'\x1b', 'No countdown bytes or repeat flood'


def escape_overlay_snapshots():
    images = []
    for tag, duration in [('hidden', 0.6), ('start', 1.3), ('middle', 2.1)]:
        run = Run('escape-overlay-' + tag)
        edge('Escape', True)
        time.sleep(duration)
        assert run.process.poll() is None, tag
        run.process.send_signal(signal.SIGTERM)  # save current native frame, not a synthesized overlay
        try:
            state = run.end(quit=False)
        finally:
            edge('Escape', False)
        if tag == 'hidden':
            assert state['quit_hold_elapsed_ms'] == 0, state
        else:
            assert 1000 <= state['quit_hold_elapsed_ms'] < 3000, state
        with Image.open(run.capture) as im:
            images.append(im.convert('RGB').copy())
    assert images[0].tobytes() != images[1].tobytes(), 'Overlay must appear after 1s'
    assert images[1].tobytes() != images[2].tobytes(), 'Remaining time/bar must progress'
    # The countdown is a display overlay, never a replacement for the status band.
    assert images[0].crop((0,157,320,170)).tobytes() == images[1].crop((0,157,320,170)).tobytes()
    assert images[0].crop((0,157,320,170)).tobytes() == images[2].crop((0,157,320,170)).tobytes()


def escape_overlay_cancel():
    reference = Run('escape-cancel-reference')
    reference.end()
    run = Run('escape-overlay-cancel')
    edge('Escape', True)
    time.sleep(1.35)
    edge('Escape', False)
    time.sleep(2.0)  # beyond the original 3s deadline
    assert run.process.poll() is None, 'Release after overlay must cancel shutdown'
    state = run.end()
    assert state['quit_hold_elapsed_ms'] == 0, state
    with Image.open(run.capture) as actual, Image.open(reference.capture) as expected:
        assert actual.tobytes() == expected.tobytes(), 'Cancellation must restore exact terminal/status pixels'


def escape_long_quit():
    run = Run('escape-three-second-quit')
    start = time.monotonic()
    edge('Escape', True)
    try:
        run.process.wait(timeout=4.5)
        duration = time.monotonic() - start
        state = run.end(quit=False)
    finally:
        edge('Escape', False)
    assert 2.8 <= duration < 4.5, duration
    assert state['quit_hold_elapsed_ms'] == 3000, state
    assert (state['columns'],state['rows'],state['terminal_columns'],state['terminal_rows']) == (53,16,80,25), state


def escape_focus_cancel():
    run = Run('escape-focus-cancel')
    edge('Escape', True)
    time.sleep(1.25)
    x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
    x11.XDefaultRootWindow.restype = ctypes.c_ulong
    xd('windowfocus', str(x11.XDefaultRootWindow(display)))
    edge('Escape', False)
    time.sleep(2.0)
    assert run.process.poll() is None, 'Focus loss must cancel held Esc'
    xd('windowfocus', '--sync', run.window)
    state = run.end()
    assert state['quit_hold_elapsed_ms'] == 0, state


def escape_rearm():
    run = Run('escape-release-rearm')
    edge('Escape', True)
    time.sleep(1.2)
    edge('Escape', False)
    time.sleep(0.15)
    start = time.monotonic()
    edge('Escape', True)
    try:
        run.process.wait(timeout=4.5)
        duration = time.monotonic() - start
        state = run.end(quit=False)
    finally:
        edge('Escape', False)
    assert 2.8 <= duration < 4.5, duration
    assert state['quit_hold_elapsed_ms'] == 3000, state


def escape_modifier_cancel():
    for modifier in ('Control_L', 'Alt_L', 'Shift_L'):
        run = Run('escape-modifier-cancel-' + modifier)
        edge('Escape', True)
        time.sleep(1.1)
        edge(modifier, True)
        time.sleep(2.1)
        assert run.process.poll() is None, modifier
        edge('Escape', False)
        edge(modifier, False)
        state = run.end()
        assert state['quit_hold_elapsed_ms'] == 0, (modifier, state)


def escape_fn_immediate():
    run = Run('escape-fn-immediate')
    start = time.monotonic()
    run.fn('Escape')
    run.process.wait(timeout=1.0)
    state = run.end(quit=False)
    assert time.monotonic() - start < 1.0
    assert state['quit_hold_elapsed_ms'] == 0, state


def overview_saturation():
    run = Run('overview-saturation')
    for key in ['u', 'u', 'u', 'w', 'a', 's', 'd']:
        run.fn(key)
    state = run.end()
    assert (state['columns'], state['rows'], state['x'], state['y'], state['follow']) == (80, 25, 0, 0, True), state


def zoom_hold_one_step():
    run = Run('zoom-hold-one-step', options=['--large'])
    edge('Alt_R', True)
    edge('u', True)
    time.sleep(1.15)
    edge('u', False)
    edge('Alt_R', False)
    state = run.end()
    assert (state['columns'], state['rows']) == (53, 16), state


def help_all_sizes():
    images = []
    for name, options in [('compact', []), ('large', ['--large']), ('overview', ['--overview'])]:
        run = Run('help-' + name, options=options)
        run.fn('h')
        state = run.end()
        assert state['help_visible'] is True, state
        with Image.open(run.capture) as im:
            images.append(im.tobytes())
    assert images[0] == images[1] == images[2], 'Help must use the same readable font in all modes'


def help_hold_one_toggle():
    run = Run('help-hold-one-toggle')
    edge('Alt_R', True)
    edge('h', True)
    time.sleep(1.15)
    edge('h', False)
    edge('Alt_R', False)
    assert run.end()['help_visible'] is True


def help_modal_pty():
    result = output / 'help-modal-pty.bin'
    result.unlink(missing_ok=True)
    script = ('import os,tty,select; tty.setraw(0); '
              f'f=open({str(result)!r},"wb",buffering=0)\n'
              'while True:\n'
              ' if select.select([0],[],[],0.02)[0]: f.write(os.read(0,64))\n')
    run = Run('help-modal-pty', ['python3', '-c', script])
    run.key('a')
    run.fn('h')
    for key in ['b', 'Return', 'ctrl+c']:
        run.key(key)
    for key in ['i', 'u', 'q', 'd', 'f']:
        run.fn(key)
    run.key('Escape')
    run.key('c')
    run.fn('h')
    edge('b', True)
    time.sleep(0.65)
    run.fn('h')
    time.sleep(0.65)
    edge('b', False)
    run.key('b')
    state = run.end()
    assert result.read_bytes() == b'acb', result.read_bytes()
    assert (state['columns'], state['rows'], state['follow'], state['help_visible']) == (53, 16, True, False), state


def help_output_continues():
    script = ('import os,time; os.write(1,b"\\x1b[2J\\x1b[HBEFORE"); time.sleep(1.2); '
              'os.write(1,b"\\x1b[2J\\x1b[HAFTER"); time.sleep(5)')
    run = Run('help-live-output', ['python3', '-c', script])
    run.fn('h')
    time.sleep(1.4)
    run.fn('h')
    state = run.end()
    assert state['help_visible'] is False and state['cursor_col'] == 5, state


def help_esc_hold_quit():
    run = Run('help-esc-three-second', options=['--overview'])
    run.fn('h')
    start = time.monotonic()
    edge('Escape', True)
    try:
        run.process.wait(timeout=4.5)
        state = run.end(quit=False)
    finally:
        edge('Escape', False)
    assert 2.8 <= time.monotonic() - start < 4.5
    assert state['help_visible'] is False and state['quit_hold_elapsed_ms'] == 3000, state
    assert (state['columns'], state['rows']) == (80, 25), state


def help_esc_release_cancel():
    run = Run('help-esc-release-cancel')
    run.fn('h')
    edge('Escape', True)
    time.sleep(1.25)
    edge('Escape', False)
    time.sleep(2.0)
    assert run.process.poll() is None
    state = run.end()
    assert state['help_visible'] is False and state['quit_hold_elapsed_ms'] == 0, state


def help_virtual_keyboard():
    run = Run('help-virtual-keyboard')
    run.click(33, 365)
    run.click(375, 316, hold=0.75)
    state = run.end()
    assert state['help_visible'] is True, state


def escape_virtual_hold():
    run = Run('escape-virtual-hold')
    xd('mousemove', '--window', run.window, 40, 165)
    start = time.monotonic()
    xd('mousedown', '1')
    try:
        run.process.wait(timeout=4.5)
        duration = time.monotonic() - start
        state = run.end(quit=False)
    finally:
        xd('mouseup', '1')
    assert 2.8 <= duration < 4.5, duration
    assert state['quit_hold_elapsed_ms'] == 3000, state


def edge_jump_axes():
    # Fixed hidden cursor avoids AUTO repositioning during fixture setup.
    script = ('import os,tty,time; tty.setraw(0); '
              'os.write(1,b"\x1b[?25l\x1b[2J\x1b[7;8H"); time.sleep(7)')
    for mode, options, columns, rows in [('compact', [], 53, 16), ('large', ['--large'], 40, 12)]:
        expected = {'w': (5, 0), 'a': (0, 4), 's': (5, 25-rows), 'd': (80-columns, 4)}
        for key, position in expected.items():
            run = Run('edge-axis-' + mode + '-' + key, ['python3', '-c', script], options)
            for _ in range(5):
                run.fn('d')
            for _ in range(4):
                run.fn('s')
            run.shift_fn(key, 'Shift_R' if key in ('s', 'd') else 'Shift_L')
            state = run.end()
            assert (state['x'], state['y']) == position, (mode, key, state)
            assert (state['follow'], state['cursor_col'], state['cursor_row']) == (False, 7, 6), state
            check_status_colors(run, state, (columns, rows), False)


def edge_jump_auto_manual():
    for mode, options, y in [('compact', [], 9), ('large', ['--large'], 13)]:
        run = Run('edge-auto-manual-' + mode, options=options)
        run.shift_fn('a')  # already at the left edge: still changes AUTO to MAN
        state = run.end()
        assert (state['x'], state['y'], state['follow']) == (0, y, False), state
        assert (state['cursor_col'], state['cursor_row']) == (21, 22), state


def edge_jump_press_ownership():
    for mode, options, maximum in [('compact', [], 27), ('large', ['--large'], 40)]:
        run = Run('edge-press-only-' + mode, options=options)
        edge('Shift_L', True)
        edge('Alt_R', True)
        edge('d', True)
        time.sleep(0.15)
        edge('Shift_L', False)  # retained D action must not become repeatable PanRight
        run.key('a')           # plain Fn+A moves one cell away from the right edge
        time.sleep(0.75)       # neither an SDL repeat nor a timer may jump back
        edge('Alt_R', False)
        time.sleep(0.4)
        edge('d', False)
        state = run.end()
        assert (state['x'], state['follow']) == (maximum-1, False), state
        assert (state['cursor_col'], state['cursor_row']) == (21, 22), state


def edge_jump_overview():
    run = Run('edge-overview-auto', options=['--overview'])
    for key in 'wasd':
        run.shift_fn(key)
    state = run.end()
    assert (state['x'], state['y'], state['follow']) == (0, 0, True), state
    run = Run('edge-overview-restore')
    for _ in range(5):
        run.fn('d')
    for _ in range(4):
        run.fn('w')
    run.fn('u')
    for key in 'wasd':
        run.shift_fn(key)
    run.fn('i')
    state = run.end()
    assert (state['columns'], state['rows'], state['x'], state['y'], state['follow']) == (53, 16, 5, 5, False), state


def edge_jump_modal_pty():
    result = output / 'edge-modal-pty.bin'
    result.unlink(missing_ok=True)
    script = ('import os,tty,select; tty.setraw(0); '
              f'f=open({str(result)!r},"wb",buffering=0)\n'
              'while True:\n'
              ' if select.select([0],[],[],0.02)[0]: f.write(os.read(0,64))\n')
    run = Run('edge-modal-pty', ['python3', '-c', script])
    run.key('a')
    run.fn('h')
    for key in 'wasd':
        run.shift_fn(key)
    edge('Shift_L', True)
    edge('Alt_R', True)
    edge('d', True)
    run.key('h')  # close help while its blocked D is still held
    time.sleep(0.65)
    edge('Shift_L', False)
    edge('Alt_R', False)
    edge('d', False)
    run.key('b')
    state = run.end()
    assert result.read_bytes() == b'ab', result.read_bytes()
    assert (state['x'], state['y'], state['follow'], state['help_visible']) == (0, 0, True, False), state


def edge_jump_virtual_keyboard():
    run = Run('edge-virtual-keyboard')
    run.click(33, 316)   # virtual Shift latch
    run.click(33, 365)   # virtual Fn latch
    run.click(204, 316, hold=0.75)  # D
    state = run.end()
    assert (state['x'], state['y'], state['follow']) == (27, 9, False), state
    assert (state['cursor_col'], state['cursor_row']) == (21, 22), state


def rep_right_corner():
    # Public synthetic fixture only: never copy a user's Rogue save or map.
    prefix = b'\x1b[?25l\x1b[2J\x1b[12;65H'
    for mode, options, x in [('compact', [], 27), ('large', ['--large'], 40),
                             ('overview', ['--overview'], 0)]:
        frames = []
        for label, payload in [('rep', b'-\x1b[14b-'), ('literal', b'-' * 16)]:
            script = f'import os,tty,time; tty.setraw(0); os.write(1,{(prefix + payload)!r}); time.sleep(3)'
            run = Run('rep-right-corner-' + mode + '-' + label, ['python3', '-c', script], options)
            if mode != 'overview':
                run.shift_fn('d')
            state = run.end()
            assert (state['x'], state['y']) == (x, 0), state
            assert (state['cursor_col'], state['cursor_row']) == (79, 11), state
            with Image.open(run.capture) as image:
                assert image.size == (320, 170), image.size
                frames.append(image.convert('RGB').tobytes())
        assert frames[0] == frames[1], (mode, 'REP corner must match literal output pixel for pixel')


passed = 0
for name, function in [('default', default), ('compact exact 53x16 geometry', compact_geometry),
                       ('toggle ignores repeat', toggle_hold),
                       ('pan repeat and Fn release order', pan_hold),
                       ('zoom preserves manual top-left', zoom_preserves_manual),
                       ('large selection is idempotent', large_manual),
                       ('clickable virtual keyboard', virtual_keys),
                       ('real PTY key bytes / local isolation', pty_keys),
                       ('Shift Space is plain space in real PTY', shift_space),
                       ('PTY size remains 25 80', pty_size),
                       ('Ctrl+C interrupts foreground process', interrupt),
                       ('real Alt Ctrl Shift are preserved', pty_modifiers),
                       ('Vim full-screen edit and save', editor),
                       ('manual mode survives typing and new output', manual_output),
                       ('status compact AUTO colors', status_compact_auto),
                       ('status compact MAN colors after Fn+Q', status_compact_manual),
                       ('status compact AUTO colors after second Fn+Q', status_compact_auto_restored),
                       ('status MAN colors after Fn pan', status_pan_manual),
                       ('status MAN colors survive large zoom', status_zoom_manual),
                       ('status large AUTO colors', status_large_auto),
                       ('Esc short immediate PTY byte and no delayed quit', escape_short_immediate),
                       ('Esc overlay timing and progress snapshots', escape_overlay_snapshots),
                       ('Esc overlay release restores exact frame', escape_overlay_cancel),
                       ('Esc three-second hold quits once', escape_long_quit),
                       ('Esc focus loss cancels countdown', escape_focus_cancel),
                       ('Esc release and rearm requires fresh three seconds', escape_rearm),
                       ('Esc modifier during hold cancels countdown', escape_modifier_cancel),
                       ('Fn+Esc remains immediate', escape_fn_immediate),
                       ('overview size saturates and pan is inert', overview_saturation),
                       ('zoom hold changes only one step', zoom_hold_one_step),
                       ('help readable in all three sizes and FnEsc works', help_all_sizes),
                       ('help ignores physical key repeat', help_hold_one_toggle),
                       ('help modal PTY isolation and held key ownership', help_modal_pty),
                       ('help keeps receiving live PTY output', help_output_continues),
                       ('help Esc close continues into three-second quit in overview', help_esc_hold_quit),
                       ('help Esc close release cancels countdown', help_esc_release_cancel),
                       ('help virtual keypad ignores repeat', help_virtual_keyboard),
                       ('virtual Esc three-second hold quits', escape_virtual_hold),
                       ('edge jump preserves other axis in compact and large', edge_jump_axes),
                       ('edge jump enters MAN even at edge', edge_jump_auto_manual),
                       ('edge jump is press-only and retains keydown ownership', edge_jump_press_ownership),
                       ('edge jump is inert in overview and preserves saved MAN origin', edge_jump_overview),
                       ('edge jump help suppression and real PTY isolation', edge_jump_modal_pty),
                       ('edge jump virtual Shift and Fn keyboard', edge_jump_virtual_keyboard),
                       ('REP right corner matches literal pixels in all sizes', rep_right_corner)]:
    if not args.only or args.only in name:
        check(name, function)
        passed += 1
print(f'{passed} simulator integration checks passed', flush=True)
