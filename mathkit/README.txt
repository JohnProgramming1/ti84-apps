MATHKIT - math toolkit app for the TI-84 Plus CE
=================================================

FILES TO SEND (all five, with TI Connect CE)
  MATHINST.8xp                 the installer program
  MKIT0.8xv MKIT1.8xv MKIT2.8xv MKIT3.8xv   app data

INSTALL (same as ASTRO)
  1. If an older MATHKIT is installed, delete it first (see UNINSTALL).
     Send the five files. Let the .8xv files go to Archive.
  2. Run MATHINST from arTIfiCE.
  3. Wait for "Successfully installed". MATHKIT is now under [apps].
  Needs about 400 KB of free archive during install, 200 KB after.

KEYS
  arrows / enter   move and open          clear   empty the box, then back
  1-9              jump to a menu item    mode    quit from anywhere
  del              erase one character

TYPING MATH
  [X,T,theta,n]  types x          [,]     separates a list
  [(-)]          negative sign    [x^2]   squared
  [^]            any power        [math]  square root
  Number boxes accept math: 3/4, 2^10, sqrt(2) all work.

POLYNOMIALS ARE TYPED AS LISTS
  Coefficients only, highest power first, commas between.
    x^2 - 5x + 6   ->  1,-5,6
    2x^3 + x - 4   ->  2,0,1,-4     (a missing power needs a 0)

WHAT'S INSIDE
  Calculator            fractions and simplified radicals in the answer
  Algebra               equation solver, quadratic, factor, multiply and divide
                        polynomials, 2x2 systems, radicals, evaluate, table
  Lines & Points        two points, point-slope, intersection, parallel/perp.
  Sequences & Series    arithmetic, geometric, from two terms, recursive,
                        identify a pattern, sigma sums
  Rational Expressions  simplify, asymptotes and holes, add, subtract,
                        multiply, divide, work problems, d = rt
  Triangles & Trig      interactive unit circle, Pythagorean, triangle from
                        3 sides, trig values, degrees/radians, arc and sector
  Statistics            one-variable stats, five-number summary, best-fit line
  Numbers & Money       fractions, GCF/LCM, primes, percents, interest
  Formula Sheets        8 reference pages
  Credits

UNINSTALL
  [2nd] [+] (mem) > Mem Management > Apps > highlight MATHKIT > [del]

TESTING
  252 answer checks and 400 random-key runs passed on a PC build of the same
  code (source/native). This calculator build has not been run on hardware yet.

CREDITS
  Design: Wyatt Lux. Made exclusively for Addy "Unc" Easter.
  Installer: app_tools by commandblockguy. Built with the CE C/C++ Toolchain
  v15.0. Font: DejaVu Sans Mono Bold. Feature list inspired by Mathtools
  Algebra 1 Edition by TI84CalcWiz; all code here is new.

TEXTBOOK-STYLE MATH (new)
  Answers, notes and formula lines now look like a textbook:
  exponents are raised (x^2 shows as x squared), whole-number fractions
  are stacked (3/8), and subscripts like x1, y2 and Q1 are lowered. The boxes you type in still show plain text, and
  any "type this on your calculator" line stays exactly as you type it.
  Reinstall: delete the old app first (mem > Mem Management > Apps).
