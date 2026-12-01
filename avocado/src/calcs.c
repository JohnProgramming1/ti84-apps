/* All calculators live in one translation unit so the category table can size itself. */
#include "out.h"
#include "calcs_ch.h"

static void f_calc(const In *in, Out *o)
{
    real v = in->v[0];
    nl(o); S(o, "=\t"); N(o, v);
    if (is_bad(v)) return;
    nl(o); S(o, "Sig figs\t"); SFV(o, v);
}

const Calc calculator_calc = {
    "Calculator", "Type any expression", "log, ln, 2nd , = E (6.022E23)", 1, 0,
    {"Expr"}, {0}, {T_CALC}, f_calc};

#define N2 {T_NUM, T_NUM}
#define N3 {T_NUM, T_NUM, T_NUM}
#define N4 {T_NUM, T_NUM, T_NUM, T_NUM}
#define N5 {T_NUM, T_NUM, T_NUM, T_NUM, T_NUM}
#define N6 {T_NUM, T_NUM, T_NUM, T_NUM, T_NUM, T_NUM}
#define B F_BLANKOK

static const Calc unit1[] = {
    {"1.1 Molar mass", "Add up the atomic masses", "Formula: alpha = A, alpha alpha = a", 1, 0,
     {"Formula"}, {0}, {T_FORM}, f_molar},
    {"1.1 Grams, moles, particles", "mol = g / M,  particles = mol x NA", "Fill in one; leave two blank", 4, B,
     {"Formula", "Grams", "Moles", "Particles"}, {0}, {T_FORM, T_NUM, T_NUM, T_NUM}, f_gmp},
    {"1.2 Average atomic mass", "sum of mass x abundance", "Lists: use commas", 2, 0,
     {"Masses", "Abundance"}, {0}, {T_LIST, T_LIST}, f_avgmass},
    {"1.3 Empirical formula", "grams " G_ARROW " moles " G_ARROW " smallest ratio", "Percents or grams; molar mass optional", 3, B,
     {"Elements", "Amounts", "Molar mass (optional)"}, {0}, {T_FORM, T_LIST, T_NUM}, f_empirical},
    {"1.3 Element in a sample", "mass % = count x mass / M", "Grams optional", 3, B,
     {"Formula", "Grams of sample", "Element"}, {0}, {T_FORM, T_NUM, T_FORM}, f_elmass},
    {"1.5 Electron configuration", "Aufbau, Hund, and the exceptions", "Element: Fe or 26; charge optional", 2, B,
     {"Element", "Charge (like 2 or -1)"}, {0}, {T_FORM, T_NUM}, f_econfig},
    {"1.7 Compare two elements", "radius, ionization energy, EN", "Type two elements", 2, 0,
     {"Element 1", "Element 2"}, {0}, {T_FORM, T_FORM}, f_trends},
};

static const Calc unit2[] = {
    {"2.1 Bond type", "electronegativity difference", "Type two elements", 2, 0,
     {"Element 1", "Element 2"}, {0}, {T_FORM, T_FORM}, f_bondtype},
    {"2.5 Valence electrons", "for drawing Lewis structures", "Charge optional (SO4: -2)", 2, B,
     {"Formula", "Charge"}, {0}, {T_FORM, T_NUM}, f_valence},
    {"2.7 VSEPR shape", "domains " G_ARROW " geometry, angle, sp", "One central atom: SF4, NH3, CO2", 2, B,
     {"Formula", "Charge"}, {0}, {T_FORM, T_NUM}, f_vsepr},
    {"2.6 Formal charge", "FC = V - lone e- - bonds", "Count for one atom", 3, 0,
     {"Valence electrons", "Lone pair electrons", "Bonds to the atom"}, {0}, N3, f_formal},
};

static const Calc unit3[] = {
    {"3.4 Ideal gas: PV = nRT", "R = 0.08206 L atm/(mol K)", "Leave the one to find blank", 4, B,
     {"P (atm)", "V (L)", "n (mol)", "T (K)"}, {0}, N4, f_ideal},
    {"3.4 Combined gas law", "P1 V1 / T1 = P2 V2 / T2", "Leave the one to find blank", 6, B,
     {"P1", "V1", "T1 (K)", "P2", "V2", "T2 (K)"}, {0}, N6, f_combined},
    {"3.4 Gas density, molar mass", "M = DRT / P", "Leave the one to find blank", 4, B,
     {"Density (g/L)", "P (atm)", "T (K)", "Molar mass (g/mol)"}, {0}, N4, f_gasdens},
    {"3.4 Partial pressures", "P(A) = X(A) x P(total)", "Total pressure optional", 2, B,
     {"Moles", "Total pressure"}, {0}, {T_LIST, T_NUM}, f_partial},
    {"3.4 Gas at STP", "22.4 L per mol at STP", "Fill in one; leave two blank", 4, B,
     {"Formula", "Grams", "Moles", "Liters at STP"}, {0}, {T_FORM, T_NUM, T_NUM, T_NUM}, f_stp},
    {"3.7 Molarity", "M = mol solute / L solution", "Formula only needed for grams", 5, B,
     {"Formula", "Grams", "Moles", "Volume (L)", "Molarity (M)"}, {0}, {T_FORM, T_NUM, T_NUM, T_NUM, T_NUM}, f_molarity},
    {"3.7 Dilution", "M1 V1 = M2 V2", "Leave the one to find blank", 4, B,
     {"M1 (start)", "V1 (start)", "M2 (after)", "V2 (after)"}, {0}, N4, f_dilution},
    {"3.12 Photon energy", "E = h" G_NU ",  c = " G_LAMBDA G_NU, "Fill in one", 3, B,
     {"Wavelength (nm)", "Frequency (Hz)", "Energy (J/photon)"}, {0}, N3, f_photon},
    {"3.13 Beer-Lambert law", "A = " G_EPS "bc", "Leave the one to find blank", 4, B,
     {"Absorbance A", G_EPS " (1/(M cm))", "Path b (cm)", "Concentration (M)"}, {0}, N4, f_beer},
};

static const Calc unit4[] = {
    {"4.5 Balance an equation", "[sto" G_ARROW "] types the arrow", "Like C3H8+O2" G_ARROW "CO2+H2O", 1, 0,
     {"Equation"}, {0}, {T_FORM}, f_balance},
    {"4.5 Grams to grams", "g " G_ARROW " mol " G_ARROW " mole ratio " G_ARROW " g", "Unbalanced is fine", 4, 0,
     {"Equation", "Given", "Grams given", "Find"}, {0}, {T_FORM, T_FORM, T_NUM, T_FORM}, f_g2g},
    {"4.5 Limiting reactant", "smallest mol / coefficient", "Grams in reactant order", 3, B,
     {"Equation", "Grams", "Actual yield (optional)"}, {0}, {T_FORM, T_LIST, T_NUM}, f_limiting},
    {"4.5 Percent yield", "actual / theoretical x 100", "Leave the one to find blank", 3, B,
     {"Actual (g)", "Theoretical (g)", "Percent yield"}, {0}, N3, f_yield},
    {"4.6 Titration: find M or V", "mol titrant = ratio x mol", "Ratio blank = 1", 5, B,
     {"Titrated M", "Titrated V", "Titrant M", "Titrant V", "Mole ratio (optional)"}, {0}, N5, f_titr},
    {"4.9 Oxidation numbers", "sum of oxidation numbers = charge", "Charge optional (MnO4: -1)", 2, B,
     {"Formula", "Charge"}, {0}, {T_FORM, T_NUM}, f_oxnum},
};

static const Calc unit5[] = {
    {"5.2 Rate law from data", "rate = k[A]^m[B]^n", "Lists from the trials; [B] optional", 3, B,
     {"[A] list", "[B] list", "Rates"}, {0}, {T_LIST, T_LIST, T_LIST}, f_ratelaw},
    {"5.3 Integrated rate law", "0, 1st or 2nd order", "Order, then leave one blank", 5, B,
     {"Order (0, 1, 2)", "k", "[A]0 (start)", "Time", "[A]t (later)"}, {0}, N5, f_integrated},
    {"5.3 Find order from data", "straightest graph wins", "Times and concentrations", 2, 0,
     {"Times", "[A] list"}, {0}, {T_LIST, T_LIST}, f_findorder},
    {"5.3 Half-lives", "left = start x (1/2)^(t/half-life)", "Start amount optional", 3, B,
     {"Half-life", "Time", "Start amount"}, {0}, N3, f_halflife},
};

static const Calc unit6[] = {
    {"6.4 Heat: q = mc" G_DELTA "T", "water c = 4.18 J/(g " G_DEG "C)", "Leave the one to find blank", 4, B,
     {"q (J)", "Mass (g)", "c (J/g " G_DEG "C)", G_DELTA "T (" G_DEG "C)"}, {0, 0, "4.18", 0}, N4, f_qmct},
    {"6.4 Calorimetry: " G_DELTA "H", G_DELTA "H = -q soln / mol", "Coffee-cup calorimeter", 4, 0,
     {"Mass of solution (g)", "c (J/g " G_DEG "C)", G_DELTA "T (" G_DEG "C)", "Moles reacted"}, {0, "4.18", 0, 0}, N4, f_calor},
    {"6.3 Mixing: final temp", "heat lost = heat gained", "Hot and cold samples", 6, 0,
     {"Mass 1 (g)", "c1", "T1 (" G_DEG "C)", "Mass 2 (g)", "c2", "T2 (" G_DEG "C)"}, {0, "4.18", 0, 0, "4.18", 0}, N6, f_mix},
    {"6.5 Phase change heat", "q = n" G_DELTA "H", G_DELTA "H fusion or vaporization", 3, B,
     {"Formula", "Grams", G_DELTA "H (kJ/mol)"}, {0}, {T_FORM, T_NUM, T_NUM}, f_phase},
    {"6.7 Bond enthalpies", G_DELTA "H = broken - formed", "Lists of bond energies (kJ/mol)", 2, 0,
     {"Broken", "Formed"}, {0}, {T_LIST, T_LIST}, f_bonds},
    {"6.8 Products - reactants", "sum n" G_DELTA "Hf" G_DEG "(p) - sum n" G_DELTA "Hf" G_DEG "(r)", "Also S" G_DEG " and " G_DELTA "Gf" G_DEG, 4, 0,
     {"Prod coef", "Prod vals", "React coef", "React vals"}, {0}, {T_LIST, T_LIST, T_LIST, T_LIST}, f_sumpr},
    {"6.9 Hess's law", "add the steps", "Multiplier -1 = reversed", 2, B,
     {G_DELTA "H list", "Multiplier"}, {0}, {T_LIST, T_LIST}, f_hess},
};

static const Calc unit7[] = {
    {"7.4 K or Q from amounts", "[products] / [reactants]", "Coefficients optional (1)", 4, B,
     {"Products", "Prod coef", "Reactants", "React coef"}, {0}, {T_LIST, T_LIST, T_LIST, T_LIST}, f_kcalc},
    {"7.3 Q vs K", "which way it shifts", "Type both", 2, 0,
     {"Q", "K"}, {0}, N2, f_qk},
    {"7.6 Change K", "x n: K^n,  reversed: 1/K", "n = -1 reverses it", 2, B,
     {"K", "Multiply coefs by"}, {0}, N2, f_kchange},
    {"7.6 Kp and Kc", "Kp = Kc(RT)^" G_DELTA "n", "Leave Kc or Kp blank", 4, B,
     {"Kc", "Kp", "T (K)", G_DELTA "n (gas moles)"}, {0}, N4, f_kpkc},
    {"7.7 ICE table", "solves for x exactly", "Lists in order (coef, start); then K", 5, 0,
     {"React coef", "React init", "Prod coef", "Prod init", "K"}, {0}, {T_LIST, T_LIST, T_LIST, T_LIST, T_NUM}, f_ice},
    {"7.11 Ksp and solubility", "Ksp = (as)^a (bs)^b", "AgCl: 1,1  Ag2CrO4: 2,1", 6, B,
     {"Cations per formula", "Anions per formula", "Ksp", "Molar solubility s", "Common ion M", "Common is: 1 cat 2 an"}, {0}, N6, f_ksp},
    {"7.11 Will it precipitate?", "Q vs Ksp", "Concentrations after mixing", 5, 0,
     {"Cations per formula", "Anions per formula", "[cation]", "[anion]", "Ksp"}, {0}, N5, f_precip},
};

static const Calc unit8[] = {
    {"8.2 pH, pOH, [H3O+], [OH-]", "pH = -log[H3O+],  pH + pOH = 14", "Fill in any one", 4, B,
     {"pH", "pOH", "[H3O+]", "[OH-]"}, {0}, N4, f_phconv},
    {"8.2 Strong acid or base", "100% ionized", "Fill acid OR base", 3, B,
     {"Strong acid (M)", "Strong base (M)", "H+ or OH- per formula"}, {0}, N3, f_strong},
    {"8.3 Weak acid or base pH", "K = x" G_SQ " / (C - x)", "Type 2 in the last box for a base", 3, B,
     {"Ka (or Kb)", "Concentration (M)", "1 acid, 2 base"}, {0}, N3, f_weak},
    {"8.3 Ka from pH", "Ka = x" G_SQ " / (C - x)", "Type 2 in the last box for a base", 3, B,
     {"Concentration (M)", "pH", "1 acid, 2 base"}, {0}, N3, f_kafromph},
    {"8.3 Ka, Kb, pKa, pKb", "Ka x Kb = 1.0E-14", "Fill in any one", 4, B,
     {"Ka", "Kb", "pKa", "pKb"}, {0}, N4, f_kakb},
    {"8.5 Titration pH", "acid in flask, strong base added", "Ka blank = strong acid", 5, B,
     {"Acid M", "Acid mL", "Ka", "Base M", "Base mL added"}, {0}, N5, f_titration},
    {"8.9 Buffer pH", "pH = pKa + log([A-]/[HA])", "Leave one of the last three blank", 4, B,
     {"pKa", "[A-] (or mol)", "[HA] (or mol)", "pH"}, {0}, N4, f_buffer},
    {"8.10 Buffer + strong acid/base", "react first, then H-H", "Acid added: negative mol", 4, 0,
     {"pKa", "mol HA", "mol A-", "mol OH- added"}, {0}, N4, f_bufadd},
};

static const Calc unit9[] = {
    {"9.3 " G_DELTA "G = " G_DELTA "H - T" G_DELTA "S", G_DELTA "S in J; answer in kJ", "Leave the one to find blank", 4, B,
     {G_DELTA "H (kJ/mol)", "T (K)", G_DELTA "S (J/mol K)", G_DELTA "G (kJ/mol)"}, {0, "298", 0, 0}, N4, f_gibbs},
    {"9.3 Favored at what T?", "signs of " G_DELTA "H and " G_DELTA "S", "Type both", 2, 0,
     {G_DELTA "H (kJ/mol)", G_DELTA "S (J/mol K)"}, {0}, N2, f_favor},
    {"9.5 " G_DELTA "G" G_DEG " and K", G_DELTA "G" G_DEG " = -RT ln K", "Fill " G_DELTA "G" G_DEG " or K", 3, B,
     {G_DELTA "G" G_DEG " (kJ/mol)", "T (K)", "K"}, {0, "298", 0}, N3, f_gk},
    {"9.2 Products - reactants", "S" G_DEG ", " G_DELTA "Hf" G_DEG ", " G_DELTA "Gf" G_DEG " from tables", "Coefficients then values", 4, 0,
     {"Prod coef", "Prod vals", "React coef", "React vals"}, {0}, {T_LIST, T_LIST, T_LIST, T_LIST}, f_sumpr},
    {"9.9 Cell potential", "E" G_DEG "cell = E" G_DEG "cat - E" G_DEG "an", "Reduction potentials (V)", 3, 0,
     {"E" G_DEG " cathode (V)", "E" G_DEG " anode (V)", "n (mol e-)"}, {0}, N3, f_cell},
    {"9.10 Nernst equation", "E = E" G_DEG " - (RT/nF) ln Q", "T optional (298 K)", 4, B,
     {"E" G_DEG " (V)", "n (mol e-)", "Q", "T (K)"}, {0}, N4, f_nernst},
    {"9.11 Electrolysis", "q = It, F = 96485 C/mol", "Leave current, time OR grams blank", 5, B,
     {"Metal", "e- per atom", "Current (A)", "Time (s)", "Grams"}, {0}, {T_FORM, T_NUM, T_NUM, T_NUM, T_NUM}, f_faraday},
};

static const Calc toolbox[] = {
    {"Sig figs: count, round", "Type the number as written", "0.00450 has 3", 2, B,
     {"Number", "Round to (sig figs)"}, {0}, {T_FORM, T_NUM}, f_sigfigs},
    {"Pressure units", "1 atm = 760 torr = 101.325 kPa", "Fill in any one", 3, B,
     {"atm", "torr or mm Hg", "kPa"}, {0}, N3, f_pressure},
    {"Temperature units", "K = " G_DEG "C + 273.15", "Fill in any one", 3, B,
     {G_DEG "C", "K", G_DEG "F"}, {0}, N3, f_temp},
};

#define CNT(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const Category categories[NCAT] = {
    {"Unit 1: Atoms & Moles", unit1, CNT(unit1)},
    {"Unit 2: Bonding & Shapes", unit2, CNT(unit2)},
    {"Unit 3: Gases, Solutions, Light", unit3, CNT(unit3)},
    {"Unit 4: Reactions", unit4, CNT(unit4)},
    {"Unit 5: Kinetics", unit5, CNT(unit5)},
    {"Unit 6: Thermochemistry", unit6, CNT(unit6)},
    {"Unit 7: Equilibrium", unit7, CNT(unit7)},
    {"Unit 8: Acids & Bases", unit8, CNT(unit8)},
    {"Unit 9: Thermo & Electrochem", unit9, CNT(unit9)},
    {"Toolbox: sig figs, units", toolbox, CNT(toolbox)},
};
