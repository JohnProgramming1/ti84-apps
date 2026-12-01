ASTRO - Astronomy C 2027 toolkit, as a real TI-84 Plus CE app
==============================================================

FILES TO SEND (all three, with TI Connect CE)
  ASTROINS.8xp   the installer program
  ASTRO0.8xv     app data, part 1
  ASTRO1.8xv     app data, part 2

INSTALL
  1. Back up your calculator first (TI Connect CE > Actions > Backup).
  2. If an older ASTRO app is installed, delete it first (see UNINSTALL).
     Send the three files. Let the two .8xv files go to Archive.
  3. Run ASTROINS the same way you ran the Cesium installer
     (from Cesium, or from the prgm menu on older OS versions).
  4. Wait for "Successfully installed", then choose whether to delete
     the installer files. ASTRO is now under the [apps] button.

KEYS
  arrows / enter   move and open         clear   back (quits from home)
  1-9              jump to a menu item   mode    quit from anywhere
  In a calculator: type numbers, [(-)] for negative, [,] for EE,
  [del] to erase, enter to go to the next box. Answers update as you type.

UNINSTALL
  [2nd] [+] (mem) > Mem Management > Apps > highlight ASTRO > [del]

TESTING
  The first version was confirmed working on a TI-84 Plus CE. This build
  adds the Credits screen and passed the same PC checks (source/native).

CREDITS
  Design: Wyatt Lux. Made exclusively for Addy "Unc" Easter.
  Installer: app_tools by commandblockguy (github.com/commandblockguy/app_tools),
  the same install-as-an-app method Cesium uses.
  Built with the CE C/C++ Toolchain v15.0. Font: DejaVu Sans Mono Bold.

REBUILD (source folder)
  python3 tools/gen.py && make        builds bin/ASTRO.8ek
  convbin --iformat 8ek --input bin/ASTRO.8ek --oformat 8xv-split \
          --maxvarsize 65200 --archive --output bin/ASTRO.8xv --name ASTRO
  cd installer && make                builds ASTROINS.8xp

TEXTBOOK-STYLE MATH (new)
  Answers, notes and formula lines now look like a textbook:
  exponents are raised (x^2 shows as x squared), whole-number fractions
  are stacked (3/8). The boxes you type in still show plain text, and
  any "type this on your calculator" line stays exactly as you type it.
  Reinstall: delete the old app first (mem > Mem Management > Apps).
