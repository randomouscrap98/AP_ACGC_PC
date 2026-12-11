# Pad input for the sandbox Dolphin through its Pipe input device (Linux FIFO), for GC harness runs.
# Setup (pad_setup): dolphin_user/Pipes/pad1 FIFO + Config/GCPadNew.ini mapping GCPad1 to Pipe/0/pad1 + Dolphin.ini
# (port 1 = standard controller, background input). Commands are Dolphin's pipe syntax: "PRESS A", "RELEASE A",
# "SET MAIN 0.5 1.0" (x y in 0..1, 0.5 = centre), buttons (no analog triggers: mapped, they rest half pressed
# and the game reads L + R as held), A B X Y Z START L R D_UP D_DOWN D_LEFT D_RIGHT.
import os
import time

HERE = os.path.dirname(os.path.abspath(__file__))
USER = os.path.abspath(HERE + "/../../ignore/out/gc/dolphin_user")

PAD_INI = """[GCPad1]
Device = Pipe/0/pad1
Buttons/A = `Button A`
Buttons/B = `Button B`
Buttons/X = `Button X`
Buttons/Y = `Button Y`
Buttons/Z = `Button Z`
Buttons/Start = `Button START`
Main Stick/Up = `Axis MAIN Y +`
Main Stick/Down = `Axis MAIN Y -`
Main Stick/Left = `Axis MAIN X -`
Main Stick/Right = `Axis MAIN X +`
C-Stick/Up = `Axis C Y +`
C-Stick/Down = `Axis C Y -`
C-Stick/Left = `Axis C X -`
C-Stick/Right = `Axis C X +`
Triggers/L = `Button L`
Triggers/R = `Button R`
D-Pad/Up = `Button D_UP`
D-Pad/Down = `Button D_DOWN`
D-Pad/Left = `Button D_LEFT`
D-Pad/Right = `Button D_RIGHT`
"""

DOLPHIN_INI = """[Core]
SIDevice0 = 6
[Input]
BackgroundInput = True
"""


def pad_setup():
    os.makedirs(USER + "/Config", exist_ok=True)
    os.makedirs(USER + "/Pipes", exist_ok=True)
    fifo = USER + "/Pipes/pad1"
    if not os.path.exists(fifo):
        os.mkfifo(fifo)
    open(USER + "/Config/GCPadNew.ini", "w").write(PAD_INI)
    open(USER + "/Config/Dolphin.ini", "w").write(DOLPHIN_INI)


class Pad:
    # O_RDWR: opening a FIFO this way never blocks, whether or not Dolphin has opened it yet
    def __init__(self):
        self.fd = os.open(USER + "/Pipes/pad1", os.O_RDWR | os.O_NONBLOCK)

    def send(self, line):
        os.write(self.fd, (line + "\n").encode())

    def tap(self, button, hold=0.15, after=0.35):
        self.send("PRESS " + button)
        time.sleep(hold)
        self.send("RELEASE " + button)
        time.sleep(after)

    def stick(self, x, y, secs):
        self.send("SET MAIN %.2f %.2f" % (x, y))
        time.sleep(secs)
        self.send("SET MAIN 0.5 0.5")
