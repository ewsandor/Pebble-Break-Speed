### 7.9 Mockups

Rendered at 2× on the SDK 4.44 emulators by a non-functional prototype with static data. They
define layout and color roles; the prototype is not in the repository. The implemented screens
retain that visual baseline, with the v1.2 Discard and direction hints described above. The
stripe height and the hint rows of §7.2 supersede the mockups' geometry.
`test/emulator/run.py` captures the real screens on every platform, and
`test/emulator/layout_review.py` places every ball screen in the watch bezel.
- Ready and Calibrating show the real OS Listening indicator.
- The emery emulator applies display-color correction, so yellow looks pale and orange
  salmon-colored (E-8).
- The ½ and ¾ characters render in the system Gothic fonts on all three platforms.

**Emery**

![Emery status screens](mockups/emery-status.png)
![Emery break result screens](mockups/emery-break.png)
![Emery table setup screens](mockups/emery-table.png)

**Gabbro**

![Gabbro status screens](mockups/gabbro-status.png)
![Gabbro break result screens](mockups/gabbro-break.png)
![Gabbro table setup screens](mockups/gabbro-table.png)

**Flint**

![Flint status screens](mockups/flint-status.png)
![Flint break result screens](mockups/flint-break.png)
![Flint table setup screens](mockups/flint-table.png)

The settings page is in §9.1.
