# One "stereo" render-test run (house stereo song grid opened in the field) with chosen owned / AP songs:
#   python3 tests/render/stereo_shot.py [owned] [ap]   (from the repo root; defaults 0-30,40-54 and 0-10,20,45)
# PNG: ignore/out/tests/render/out/stereo_try.png. Uses ignore/out/ac_build32/bin and the fixture save.
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import render_check as rc
owned = sys.argv[1] if len(sys.argv) > 1 else "0-30,40-54"
ap = sys.argv[2] if len(sys.argv) > 2 else "0-10,20,45"
rc.DISPLAYS = rc.Displays(1)
print(rc.run("stereo_try", rc.BUILD, ["--render-test", "stereo", "--render-save", rc.FIXTURE,
      "--radio-owned", owned, "--radio-ap", ap], scene="stereo"))
rc.DISPLAYS.close()
