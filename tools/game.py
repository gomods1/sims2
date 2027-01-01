"""Launch, inspect and stop The Sims 2 Legacy Collection during RE sessions.

  python game.py launch [args...]   start the exe (Steam must be running) and print the PID
  python game.py pid                print the running Sims2EP9.exe PID
  python game.py behind | front     keep the game behind the user's windows while testing (on from the next
                                    core load; launch turns it on), or stop doing so: run front when done
  python game.py windows            list the game's top-level windows (hwnd, class, title, rect, style)
  python game.py shot [name]        screenshot the game's main window to shots/<name>.png
  python game.py cheat <line>       run a cheat console line through the mod (dev build)
  python game.py restore            un-minimize the game behind the user's windows (it stops when minimized)
  python game.py kill               terminate Sims2EP9.exe (by PID)
"""

import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time
import paths

APP_ID = 3314070
EXE_NAME = "Sims2EP9.exe"
SHOT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "shots")

user32 = ctypes.WinDLL("user32", use_last_error=True)
user32.SetProcessDPIAware()


def find_pid() -> int | None:
    out = subprocess.run(
        ["tasklist", "/FI", f"IMAGENAME eq {EXE_NAME}", "/FO", "CSV", "/NH"],
        capture_output=True, text=True,
    ).stdout
    for line in out.splitlines():
        parts = [p.strip('"') for p in line.split('","')]
        if parts and parts[0].lower() == EXE_NAME.lower():
            return int(parts[1])
    return None


def windows_of(pid: int) -> list[dict]:
    found = []
    proto = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)

    def cb(hwnd, _):
        wpid = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(wpid))
        if wpid.value == pid:
            title = ctypes.create_unicode_buffer(256)
            cls = ctypes.create_unicode_buffer(256)
            user32.GetWindowTextW(hwnd, title, 256)
            user32.GetClassNameW(hwnd, cls, 256)
            rect = wt.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(rect))
            client = wt.RECT()
            user32.GetClientRect(hwnd, ctypes.byref(client))
            origin = wt.POINT(0, 0)
            user32.ClientToScreen(hwnd, ctypes.byref(origin))
            found.append({
                "hwnd": hwnd, "class": cls.value, "title": title.value,
                "visible": bool(user32.IsWindowVisible(hwnd)),
                "rect": (rect.left, rect.top, rect.right, rect.bottom),
                "client": (origin.x, origin.y, client.right, client.bottom),
                "style": user32.GetWindowLongW(hwnd, -16) & 0xFFFFFFFF,
            })
        return True

    user32.EnumWindows(proto(cb), 0)
    return found


def main_window(pid: int) -> dict | None:
    wins = [w for w in windows_of(pid) if w["visible"] and w["client"][2] > 0]
    return max(wins, key=lambda w: w["client"][2] * w["client"][3], default=None)


def remember_foreground() -> None:
    """The mod (dev builds) hands the foreground back to this window once the game takes it."""
    hwnd = user32.GetForegroundWindow()
    if hwnd and os.path.exists(os.path.join(paths.MOD_DIR, "dev.txt")):
        with open(os.path.join(paths.MOD_DIR, "return_focus.txt"), "w") as f:
            f.write(str(hwnd))


def launch(args: list[str]) -> int:
    """Starts the exe itself. Told its app id, the game does not restart itself through Steam, which
    would ask the user to confirm the arguments; Steam (which must be running) still counts it."""
    if find_pid():
        print("already running, pid", find_pid())
        return find_pid()
    remember_foreground()
    open(os.path.join(paths.MOD_DIR, "stay_behind.txt"), "w").close()
    env = dict(os.environ, SteamAppId=str(APP_ID), SteamGameId=str(APP_ID))
    game = subprocess.Popen([paths.EXE, *args], cwd=paths.EXE_DIR, env=env,
                            creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP)
    deadline = time.time() + 45
    while time.time() < deadline:
        if game.poll() is not None:
            raise SystemExit(f"{EXE_NAME} closed by itself ({game.returncode:#x}): is Steam running and logged in?")
        if main_window(game.pid):
            print("pid", game.pid)
            return game.pid
        time.sleep(0.5)
    raise SystemExit(f"{EXE_NAME} (pid {game.pid}) showed no window within 45 s")


def capture_window(hwnd: int, cw: int, ch: int) -> bytes:
    """PrintWindow(PW_RENDERFULLCONTENT) into a DIB: works while the game is behind other windows.

    Never grab the screen instead: the user works on this PC during sessions, and the screen shows
    their windows, not the game.
    """
    gdi32 = ctypes.windll.gdi32
    hdc_win = user32.GetDC(hwnd)
    hdc = gdi32.CreateCompatibleDC(hdc_win)
    bmp = gdi32.CreateCompatibleBitmap(hdc_win, cw, ch)
    gdi32.SelectObject(hdc, bmp)
    ok = user32.PrintWindow(hwnd, hdc, 3)  # PW_CLIENTONLY | PW_RENDERFULLCONTENT
    bmi = (ctypes.c_byte * 40)()
    ctypes.memmove(bmi, (ctypes.c_int32 * 4)(40, cw, -ch, 0x200001), 16)  # top-down, 1 plane, 32 bpp
    buf = ctypes.create_string_buffer(cw * ch * 4)
    gdi32.GetDIBits(hdc, bmp, 0, ch, buf, bmi, 0)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(hdc)
    user32.ReleaseDC(hwnd, hdc_win)
    if not ok:
        raise SystemExit("PrintWindow failed")
    return buf.raw


MOD_DIR = paths.MOD_DIR


def shot(name: str) -> str:
    """Asks the mod (dev build) to save the next frame's back buffer, then converts it to PNG.

    PrintWindow cannot see the game's D3D9 output, and the screen shows the user's windows.
    """
    if not find_pid():
        raise SystemExit("not running")
    os.makedirs(SHOT_DIR, exist_ok=True)
    bmp = os.path.join(SHOT_DIR, f"{name}.bmp")
    if os.path.exists(bmp):
        os.remove(bmp)
    with open(os.path.join(MOD_DIR, "shot_request.txt"), "w", encoding="utf-8") as f:
        f.write(bmp)
    deadline = time.time() + 10
    while time.time() < deadline and not os.path.exists(bmp):
        time.sleep(0.2)
    time.sleep(0.3)
    if not os.path.exists(bmp):
        raise SystemExit("no capture (is the game drawing? is dev.txt present?)")
    from PIL import Image
    path = os.path.join(SHOT_DIR, f"{name}.png")
    im = Image.open(bmp).convert("RGB")
    im.save(path)
    os.remove(bmp)
    small = os.path.join(SHOT_DIR, f"{name}_small.png")
    im.resize((im.width // 2, im.height // 2)).save(small)
    print(path, f"{im.width}x{im.height}", "(half size:", small + ")")
    return path


def main(argv: list[str]) -> int:
    cmd = argv[0] if argv else ""
    if cmd == "launch":
        launch(argv[1:])
    elif cmd == "pid":
        print(find_pid())
    elif cmd in ("behind", "front"):
        flag = os.path.join(paths.MOD_DIR, "stay_behind.txt")
        if cmd == "behind":
            open(flag, "w").close()
        elif os.path.exists(flag):
            os.remove(flag)
        print(f"the game {'stays behind the other windows' if cmd == 'behind' else 'may come to the front'}")
    elif cmd == "windows":
        pid = find_pid()
        for w in windows_of(pid) if pid else []:
            print(f"{w['hwnd']:#x} vis={w['visible']} style={w['style']:#010x} rect={w['rect']} "
                  f"client={w['client']} class={w['class']!r} title={w['title']!r}")
    elif cmd == "shot":
        shot(argv[1] if len(argv) > 1 else time.strftime("%H%M%S"))
    elif cmd == "cheat":
        # The mod (dev build) runs the line through the game's cheat system on its next tick.
        with open(os.path.join(MOD_DIR, "cheat_request.txt"), "w", encoding="utf-8") as f:
            f.write(" ".join(argv[1:]))
    elif cmd == "restore":
        # A minimized game neither draws nor simulates: restore it behind the user's windows,
        # without activating it or taking the foreground.
        pid = find_pid()
        w = main_window(pid) if pid else None
        hwnd = user32.FindWindowW("{0xdb637c87}", None)
        fg = user32.GetForegroundWindow()
        user32.ShowWindow(hwnd, 4)  # SW_SHOWNOACTIVATE
        user32.SetWindowPos(hwnd, 1, 0, 0, 0, 0, 0x1 | 0x2 | 0x10)  # HWND_BOTTOM, no size/move/activate
        if fg and user32.GetForegroundWindow() != fg:
            user32.SetForegroundWindow(fg)
        print("restored behind other windows")
    elif cmd == "kill":
        pid = find_pid()
        if pid:
            subprocess.run(["taskkill", "/PID", str(pid), "/F"], capture_output=True)
            print("killed", pid)
    else:
        print(__doc__)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
