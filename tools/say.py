"""Send keys to the game through keys.py and print what the mod said (and logged) after them.

  python say.py [-w seconds] [-l] key [key ...]

-w: how long to wait after the last key (default 1.2 s). -l: print every new log line, not only
the spoken ones. Keys as keys.py takes them; "wait:0.5" pauses between keys.
"""
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
LOG = r"S:\steam\steamapps\common\The Sims 2 Legacy Collection\EP9\TSBin\Sims2Access\Sims2Access.log"


def size():
    return os.path.getsize(LOG)


def main(argv):
    sys.stdout.reconfigure(encoding="utf-8")
    wait, all_lines = 1.2, False
    while argv and argv[0].startswith("-"):
        if argv[0] == "-w":
            wait = float(argv[1])
            argv = argv[2:]
        elif argv[0] == "-l":
            all_lines = True
            argv = argv[1:]
        else:
            break
    start = size()
    batch = []
    for k in argv:
        if k.startswith("wait:"):
            if batch:
                subprocess.run([sys.executable, os.path.join(HERE, "keys.py"), *batch])
                batch = []
            time.sleep(float(k[5:]))
        else:
            batch.append(k)
    if batch:
        subprocess.run([sys.executable, os.path.join(HERE, "keys.py"), *batch])
    time.sleep(wait)
    with open(LOG, "rb") as f:
        f.seek(start)
        text = f.read().decode("utf-8", "replace")
    for line in text.splitlines():
        if all_lines:
            if " focus " in line or "key down" in line:
                continue
            print(line)
        elif "Spoke: " in line:
            print(line.split("Spoke: ", 1)[1])
        elif any(w in line for w in ("CRASH", "slow", "not placed", "placing", "pick up", "after placing")):
            print("  [log]", line[13:])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
