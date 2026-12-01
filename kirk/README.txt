KIRK - calculus toolkit app for the TI-84 Plus CE
==================================================

FILES TO SEND (all five, with TI Connect CE)
  KIRKINS.8xp                              the installer program
  KIRK0.8xv KIRK1.8xv KIRK2.8xv KIRK3.8xv  app data

INSTALL
  1. Clean up anything from an earlier KIRK try:
     [2nd] [+] (mem) > Mem Management > Apps: delete KIRK if it's there.
     Also delete KIRKINS (Prgm) and KIRK0-KIRK4 (AppVars) if they're there.
  2. [2nd] [0] (catalog) > GarbageCollect > [enter] [enter] > Yes.
  3. Send the five files. Let the .8xv files go to Archive.
  4. Run KIRKINS from arTIfiCE and wait for "Successfully installed".
  KIRK is now under [apps]. It needs about 480 KB of free archive during
  the install and about 230 KB after. After installing you can delete
  KIRKINS and KIRK0-KIRK3 to get the space back.
  If the installer says "Install stopped safely", run GarbageCollect
  and try again.

WHAT IT DOES
  KIRK works with formulas, not just numbers. Type f(x) and it gives the
  derivative or antiderivative as a formula, simplified, plus the exact
  value when there is one (0.866025 = sqrt3/2, 0.942478 = 3pi/10).

  Derivatives
    Derivative (plug in a value if you want), Higher derivatives f'' f''',
    Tangent and normal line, Implicit differentiation (dy/dx and the
    slope at a point), Derivative of an inverse, Estimate f'(c) from a
    table
  Using Derivatives
    Increasing/decreasing and extrema (critical points, first-derivative
    test, absolute max/min on an interval), Concavity and inflection,
    Mean Value Theorem (finds every c, and says when Rolle applies),
    Linear approximation (over/underestimate), Newton's method, Motion
    from position (velocity, acceleration, speeding up or slowing down)
  Limits & Continuity
    Limit as x -> a (left, right, hole / jump / asymptote), Limit at
    infinity, L'Hopital's rule (shows each round), Intermediate Value Thm
  Integrals
    Antiderivative (u-substitution and by parts are tried, and every
    answer is checked by differentiating it back), Definite integral
    (exact when it can, plus total area), Riemann sums (left, right,
    midpoint, trapezoid), Derivative of an integral (FTC part 2 with a
    chain rule), Riemann sums from a table
  Using Integrals
    Area between curves (finds where they cross), Volume disk/washer
    (around y = k), Volume by cross sections (squares, semicircles,
    equilateral triangles, isosceles right triangles), Average value,
    Motion from velocity (displacement and total distance), Arc length
  Differential Equations
    Euler's method, Slope field values, Exponential growth/decay model
  Graph & Trace
    Graphs f(x) with a moving tangent line. Left/right trace, + and -
    zoom, enter also draws f'(x).
  Calculator, Algebra Toolbox (solve an equation, table of values, factor
  a polynomial, quadratic solver), Notes by Topic (14 pages of rules and
  AP test tips, locked with a password), Themes & Settings, Credits.

KEYS
  arrows / enter  move and open        clear  empty the box, then back
  1-9             jump to a menu item  mode   quit from anywhere
  [X,T,theta,n]   types x (types t in the motion tools)
  [alpha] [1]     types y (implicit differentiation, slope fields)
  [x^2] squared   [^] power   [math] or [2nd][x^2] square root
  [sin] [cos] [tan] [ln] [log]   all in RADIANS
  [2nd][sin] arcsin  [2nd][cos] arccos  [2nd][tan] arctan
  [2nd][ln] e^(   [2nd][log] 10^(   [2nd][^] pi   [2nd][/] e
  [x^-1] reciprocal   [,] separates a list (table tools)
  [graph]  when a tool has more lines than fit, shows all of them
  Type naturally: 3x^2, 2sin(x), xe^(x^2), (x+1)/(x-1) all work. Boxes
  that start filled in (like g(x) = 0) are replaced as soon as you type.
  Note: [2nd] and [alpha] are now shift keys, like in the TI's own math.

THINGS TO KNOW
  - Angles are always radians (that is what AP Calculus uses).
  - Some antiderivatives have no formula KIRK can find, for example
    e^x cos(x) or sin(x^2). It says so, and Definite integral still gives
    the number.
  - Limits and extrema use numbers very close to the point, so a
    function that wiggles wildly (like sin(1/x)) can fool them.
  - Very long, deeply nested formulas can hit the calculator's small
    memory for calculations. KIRK then shows an error instead of
    crashing; split the formula into smaller pieces.

UNINSTALL
  [2nd] [+] (mem) > Mem Management > Apps > highlight KIRK > [del]
  Settings are in a small AppVar named KIRKCFG.

TESTING
  195 answer checks (derivatives, antiderivatives, limits, areas,
  volumes, MVT, Newton, Euler and more) and about 1,500 random-key runs,
  including runs that type random formulas into every tool, passed on a
  PC build of the same code. This calculator build has not been run on
  hardware yet.

CREDITS
  Design: Wyatt Lux. Made exclusively for Calculus.
  First Beta Tester: Lily Wollum.
  Installer: app_tools by commandblockguy. Built with the CE C/C++
  Toolchain v15.0. Font: DejaVu Sans Mono Bold.

TEXTBOOK-STYLE MATH (new)
  Answers, notes and formula lines now look like a textbook:
  exponents are raised (x^2 shows as x squared), whole-number fractions
  are stacked (3/8), and subscripts like x0 are lowered. The boxes you type in still show plain text, and
  any "type this on your calculator" line stays exactly as you type it.
  Reinstall: delete the old app first (mem > Mem Management > Apps).
