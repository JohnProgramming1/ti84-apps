# TI-84 Plus CE study apps

Four flash applications for the TI-84 Plus CE (OS 5.5+, installed with arTIfiCE),
all sharing one look: themes, list menus, fill-in-the-blank tools, notes, and
textbook-style math on screen (raised exponents, stacked fractions, subscripts,
charges).

| App | For | Folder | Download |
|---|---|---|---|
| **AVOCADO** | AP Chemistry: tools for Units 1-9, periodic table, equation balancer, notes, practice | [`avocado/`](avocado) | [`AVOCADO-app.zip`](downloads/AVOCADO-app.zip) |
| **KIRK** | Calculus: symbolic derivatives and antiderivatives, limits, graphing, notes | [`kirk/`](kirk) | [`KIRK-app.zip`](downloads/KIRK-app.zip) |
| **MATHKIT** | General math: algebra, lines, sequences, rational expressions, trig, stats | [`mathkit/`](mathkit) | [`MATHKIT-app.zip`](downloads/MATHKIT-app.zip) |
| **ASTRO** | Astronomy (Science Olympiad): stars, magnitudes, orbits, deep-sky notes, quiz | [`astro/`](astro) | [`ASTRO-app.zip`](downloads/ASTRO-app.zip) |

![Textbook-style math in the apps](downloads/textbook-math-preview.png)

## Installing on a calculator

Each zip has an installer program and a few AppVars, plus a README.

1. Delete any older copy of the app (`2nd` `+` > Mem Management > Apps).
2. Send every `.8xp` and `.8xv` file in the zip with TI Connect CE.
3. Run the installer program (for example `AVOINS`) from arTIfiCE.

## Building from source

Needs the [CE C/C++ Toolchain](https://github.com/CE-Programming/toolchain) (v15 used here).

```sh
cd avocado
make                                   # bin/AVOCADO.8ek
convbin -j 8ek -k 8xv-split -m 65200 -r -n AVO -i bin/AVOCADO.8ek -o bin/AVO.8xv
cd installer && make                   # bin/AVOINS.8xp
```

The input format must be `-j 8ek`. Splitting with `-j bin` copies the 8ek file
header into the app, and the installer then loops forever writing to flash.

| App | AppVar prefix (`-n`) | Installer |
|---|---|---|
| AVOCADO | `AVO` | `AVOINS` |
| KIRK | `KIRK` | `KIRKINS` |
| MATHKIT | `MKIT` | `MATHINST` |
| ASTRO | `ASTRO` | `ASTROINS` |

`content/content.txt` holds the notes; `tools/gen.py` turns it into `src/content.c`
and builds the font (`python3 tools/gen.py`).

## Testing on a PC

Every app has a PC build that draws to a framebuffer, with answer checks and a
key-script mode for screenshots:

```sh
cd avocado
gcc -std=gnu11 -O1 -DKIT_HOST -o native/host native/host.c $(ls src/*.c | grep -v main.c) -lm
./native/host check                      # answer checks
./native/host 'EE`C`a(`N`O3)2S' /tmp     # type Ca(NO3)2 into Molar mass, screenshot
```

(ASTRO also needs `-DASTRO_HOST`.)

## Credits

Design: Wyatt Lux.
Made exclusively for: Addy "Unc" Easter (AVOCADO, ASTRO, MATHKIT), Calculus (KIRK). First Beta Tester (KIRK): Lily Wollum.
Installer based on app_tools by commandblockguy. Font: DejaVu Sans Mono.
AVOCADO's constants and atomic masses are from the AP Chemistry Course and Exam
Description (College Board).
