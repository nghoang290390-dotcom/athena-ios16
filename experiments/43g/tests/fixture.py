# SPDX-License-Identifier: MIT
"""Write the test translation unit to stdout. No build inputs are modified."""
import hashlib
from pathlib import Path

here = Path(__file__).resolve().parent
src = here.parents[1] / "43f/tests/ab.c"
if hashlib.sha256(src.read_bytes()).hexdigest() != "487ac19e2d39f7061f39ee455fbca955666023cbc349b6f1dc26e90fdb711fb5":
    raise ValueError("43F GLI test fixture changed")
ab = src.read_text()
prefix = ab[:ab.index("    GLuint red=program_of")]
prefix = prefix.replace("W=1080, H=1700", "W=64, H=96")
delta = (here.parent / "mesa/receipts.patch").read_text()
fragment = delta.split("+++ b/src/gallium/targets/oneios-gl/log.c\n")[1]
body = "\n".join(row[1:] for row in fragment.splitlines() if row.startswith((" ", "+")))
policy = body[body.index("static bool\nwants_row("):body.index("\n#endif")]
print(prefix[:prefix.index("static void region(")])
print(policy)
print((here / "capture.h").read_text())
print(prefix[prefix.index("int main(void)"):])
print((here / "receipts.inc").read_text())
