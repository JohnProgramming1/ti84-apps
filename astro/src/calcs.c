#include "astro.h"
#include <math.h>

#define PI    3.14159265358979L
#define G     6.674e-11L
#define MSUN  1.989e30L
#define CKMS  2.998e5L
#define PC_M  3.086e16L
#define AU_M  1.496e11L
#define YR_S  3.156e7L
#define TSUN  5772.0L

static real p10(real x) { return powl(10.0L, x); }
static real sq(real x) { return x * x; }

/* ---------------- stars and light ---------------- */
static void f_wien(const real *i, real *o) { o[0] = 2.898e6L / i[0]; }
static void f_lum(const real *i, real *o) { o[0] = sq(i[0]) * powl(i[1] / TSUN, 4); }
static void f_radius(const real *i, real *o) { o[0] = sqrtl(i[0]) * sq(TSUN / i[1]); o[1] = o[0] * 6.957e8L / AU_M; }
static void f_temp(const real *i, real *o) { o[0] = TSUN * powl(i[0] / sq(i[1]), 0.25L); }
static void f_redshift(const real *i, real *o)
{
    real z = (i[1] - i[0]) / i[0], k = sq(1 + z);
    o[0] = z; o[1] = CKMS * z; o[2] = CKMS * (k - 1) / (k + 1);
}
static void f_photon(const real *i, real *o) { o[0] = 1240.0L / i[0]; o[1] = 2.998e17L / i[0]; }
static void f_bv(const real *i, real *o) { real x = 0.92L * i[0]; o[0] = 4600 * (1 / (x + 1.7L) + 1 / (x + 0.62L)); }
static void f_mbol(const real *i, real *o) { o[0] = 4.74L - 2.5L * log10l(i[0]); }
static void f_mbol_l(const real *i, real *o) { o[0] = p10((4.74L - i[0]) / 2.5L); }
static void f_life(const real *i, real *o) { o[0] = 1e10L * powl(i[0], -2.5L); o[1] = powl(i[0], 3.5L); }

static const Calc stars[] = {
    {"Wien: peak to temperature", "T = 2.898E6 / peak(nm)", 0, 1, 1,
     {"Peak wavelength (nm)"}, {0}, {"Temperature (K)"}, f_wien},
    {"Wien: temperature to peak", "peak(nm) = 2.898E6 / T", 0, 1, 1,
     {"Temperature (K)"}, {0}, {"Peak wavelength (nm)"}, f_wien},
    {"Luminosity from R and T", "L = R^2 (T/5772)^4", 0, 2, 1,
     {"Radius (Rsun)", "Temperature (K)"}, {0}, {"Luminosity (Lsun)"}, f_lum},
    {"Radius from L and T", "R = sqrt(L) (5772/T)^2", 0, 2, 2,
     {"Luminosity (Lsun)", "Temperature (K)"}, {0}, {"Radius (Rsun)", "Radius (AU)"}, f_radius},
    {"Temperature from L and R", "T = 5772 (L/R^2)^(1/4)", 0, 2, 1,
     {"Luminosity (Lsun)", "Radius (Rsun)"}, {0}, {"Temperature (K)"}, f_temp},
    {"Redshift", "z = (obs - rest) / rest", "Negative z = blueshift (approaching)", 2, 3,
     {"Rest wavelength", "Observed wavelength"}, {0},
     {"z", "v = cz (km/s)", "v relativistic (km/s)"}, f_redshift},
    {"Photon energy", "E = hc/lambda = 1240/nm", 0, 1, 2,
     {"Wavelength (nm)"}, {0}, {"Energy (eV)", "Frequency (Hz)"}, f_photon},
    {"Color index to temperature", "Ballesteros formula", "Sun: B-V = 0.65", 1, 1,
     {"B-V"}, {0}, {"Temperature (K)"}, f_bv},
    {"Bolometric mag from L", "Mbol = 4.74 - 2.5 log L", 0, 1, 1,
     {"Luminosity (Lsun)"}, {0}, {"Mbol"}, f_mbol},
    {"Luminosity from Mbol", "L = 10^((4.74 - Mbol)/2.5)", 0, 1, 1,
     {"Mbol"}, {0}, {"Luminosity (Lsun)"}, f_mbol_l},
    {"Main-sequence lifetime", "t = 1E10 yr x M^-2.5", "Also L = M^3.5", 1, 2,
     {"Mass (Msun)"}, {0}, {"Lifetime (yr)", "Luminosity (Lsun)"}, f_life},
};

/* ---------------- magnitudes and distance ---------------- */
static real dmod(real m, real M, real A) { return p10((m - M + 5 - A) / 5); }
static void f_dist(const real *i, real *o) { o[0] = dmod(i[0], i[1], i[2]); o[1] = 3.26L * o[0]; o[2] = i[0] - i[1]; }
static void f_absmag(const real *i, real *o) { o[0] = i[0] - 5 * log10l(i[1]) + 5 - i[2]; }
static void f_appmag(const real *i, real *o) { o[0] = i[0] + 5 * log10l(i[1]) - 5 + i[2]; }
static void f_fluxr(const real *i, real *o) { o[0] = p10(0.4L * fabsl(i[0])); }
static void f_magd(const real *i, real *o) { o[0] = 2.5L * log10l(i[0]); }
static void f_plx(const real *i, real *o) { o[0] = 1 / i[0]; o[1] = 3.26L / i[0]; }
static void f_ceph(const real *i, real *o)
{
    o[0] = -2.43L * (log10l(i[0]) - 1) - 4.05L;
    o[1] = dmod(i[1], o[0], i[2]); o[2] = o[1] / 1e6L; o[3] = 3.26L * o[2];
}
static void f_rr(const real *i, real *o) { o[0] = dmod(i[0], 0.6L, i[1]); o[1] = o[0] / 1000; o[2] = 3.26L * o[0]; }
static void f_ia(const real *i, real *o) { o[0] = dmod(i[0], -19.3L, i[1]) / 1e6L; o[1] = 3.26L * o[0]; }
static void f_ext(const real *i, real *o) { o[0] = i[0] * i[1]; }
static void f_angle(const real *i, real *o) { o[0] = i[0] * i[1]; o[1] = o[0] / 206265; o[2] = o[1] * 3.26L; }

static const Calc mags[] = {
    {"Distance modulus", "d = 10^((m-M+5-A)/5) pc", "A = 0 if no dust", 3, 3,
     {"Apparent mag m", "Absolute mag M", "Extinction A"}, {0, 0, "0"},
     {"Distance (pc)", "Distance (ly)", "Modulus m-M"}, f_dist},
    {"Absolute magnitude", "M = m - 5 log d + 5 - A", "A = 0 if no dust", 3, 1,
     {"Apparent mag m", "Distance (pc)", "Extinction A"}, {0, 0, "0"},
     {"Absolute mag M"}, f_absmag},
    {"Apparent magnitude", "m = M + 5 log d - 5 + A", "A = 0 if no dust", 3, 1,
     {"Absolute mag M", "Distance (pc)", "Extinction A"}, {0, 0, "0"},
     {"Apparent mag m"}, f_appmag},
    {"Flux ratio from mags", "F1/F2 = 10^(0.4 x diff)", "5 mag = exactly 100x", 1, 1,
     {"Magnitude difference"}, {0}, {"Bright / faint"}, f_fluxr},
    {"Mag difference from flux", "diff = 2.5 log(F1/F2)", 0, 1, 1,
     {"Flux ratio"}, {0}, {"Magnitude difference"}, f_magd},
    {"Parallax", "d(pc) = 1 / p(arcsec)", 0, 1, 2,
     {"Parallax (arcsec)"}, {0}, {"Distance (pc)", "Distance (ly)"}, f_plx},
    {"Cepheid distance", "Mv = -2.43(logP - 1) - 4.05", "If the test gives a P-L law, use it", 3, 4,
     {"Period (days)", "Mean apparent mag", "Extinction A"}, {0, 0, "0"},
     {"Mv", "Distance (pc)", "Distance (Mpc)", "Distance (Mly)"}, f_ceph},
    {"RR Lyrae distance", "Mv = +0.6", 0, 2, 3,
     {"Mean apparent mag", "Extinction A"}, {0, "0"},
     {"Distance (pc)", "Distance (kpc)", "Distance (ly)"}, f_rr},
    {"Type Ia supernova distance", "Peak M = -19.3", 0, 2, 2,
     {"Peak apparent mag", "Extinction A"}, {0, "0"},
     {"Distance (Mpc)", "Distance (Mly)"}, f_ia},
    {"Extinction from reddening", "Av = Rv x E(B-V)", "Rv = 3.1 in the Milky Way", 2, 1,
     {"E(B-V)", "Rv"}, {0, "3.1"}, {"Av (mag)"}, f_ext},
    {"Small angle (size)", "size(AU) = arcsec x d(pc)", 0, 2, 3,
     {"Angle (arcsec)", "Distance (pc)"}, {0},
     {"Size (AU)", "Size (pc)", "Size (ly)"}, f_angle},
};

/* ---------------- orbits and mass ---------------- */
static void f_kmass(const real *i, real *o) { o[0] = i[0] * i[0] * i[0] / sq(i[1]); }
static void f_kper(const real *i, real *o) { o[0] = sqrtl(i[0] * i[0] * i[0] / i[1]); o[1] = o[0] * 365.25L; }
static void f_kaxis(const real *i, real *o) { o[0] = powl(i[1] * sq(i[0]), 1.0L / 3); }
static void f_sb2(const real *i, real *o)
{
    real v = (i[0] + i[1]) * 1000, p = i[2] * 86400;
    real m = v * v * v * p / (2 * PI * G) / MSUN;
    o[0] = m; o[1] = m * i[1] / (i[0] + i[1]); o[2] = m * i[0] / (i[0] + i[1]);
    o[3] = v * p / (2 * PI) / AU_M;
}
static void f_massfn(const real *i, real *o) { real k = i[1] * 1000; o[0] = i[0] * 86400 * k * k * k / (2 * PI * G) / MSUN; }
static void f_encl(const real *i, real *o) { o[0] = sq(i[0] * 1000) * (i[1] * 1000 * PC_M) / G / MSUN; }
static void f_vcirc(const real *i, real *o) { o[0] = sqrtl(G * i[0] * MSUN / (i[1] * AU_M)) / 1000; o[1] = o[0] * sqrtl(2.0L); }
static void f_orbper(const real *i, real *o) { o[0] = 2 * PI * (i[0] * 1000 * PC_M) / (i[1] * 1000) / YR_S / 1e6L; }
static void f_pm(const real *i, real *o) { o[0] = 4.74L * i[0] * i[1]; o[1] = sqrtl(sq(o[0]) + sq(i[2])); }
static void f_ellipse(const real *i, real *o) { o[0] = i[0] * (1 - i[1]); o[1] = i[0] * (1 + i[1]); }

static const Calc orbits[] = {
    {"Kepler 3: total mass", "M1+M2 = a^3 / P^2", 0, 2, 1,
     {"Semi-major axis (AU)", "Period (yr)"}, {0}, {"M1+M2 (Msun)"}, f_kmass},
    {"Kepler 3: period", "P = sqrt(a^3 / M)", 0, 2, 2,
     {"Semi-major axis (AU)", "M1+M2 (Msun)"}, {0}, {"Period (yr)", "Period (days)"}, f_kper},
    {"Kepler 3: semi-major axis", "a = (M P^2)^(1/3)", 0, 2, 1,
     {"Period (yr)", "M1+M2 (Msun)"}, {0}, {"Semi-major axis (AU)"}, f_kaxis},
    {"Binary masses (edge-on SB2)", "M = (v1+v2)^3 P / (2 pi G)", "M1/M2 = v2/v1", 3, 4,
     {"v1 (km/s)", "v2 (km/s)", "Period (days)"}, {0},
     {"M1+M2 (Msun)", "M1 (Msun)", "M2 (Msun)", "Separation (AU)"}, f_sb2},
    {"Mass function (SB1)", "f = P K^3 / (2 pi G)", "Lower limit on the unseen mass", 2, 1,
     {"Period (days)", "K (km/s)"}, {0}, {"f(M) (Msun)"}, f_massfn},
    {"Enclosed mass (rotation)", "M = v^2 r / G", 0, 2, 1,
     {"Speed (km/s)", "Radius (kpc)"}, {0}, {"Mass inside (Msun)"}, f_encl},
    {"Circular + escape speed", "v = sqrt(GM/r), x sqrt(2)", 0, 2, 2,
     {"Mass (Msun)", "Radius (AU)"}, {0}, {"Circular (km/s)", "Escape (km/s)"}, f_vcirc},
    {"Orbit period in a galaxy", "P = 2 pi r / v", 0, 2, 1,
     {"Radius (kpc)", "Speed (km/s)"}, {0}, {"Period (Myr)"}, f_orbper},
    {"Proper motion", "vt = 4.74 x pm x d", 0, 3, 2,
     {"Proper motion (\"/yr)", "Distance (pc)", "Radial vel (km/s)"}, {0, 0, "0"},
     {"Tangential (km/s)", "Space vel (km/s)"}, f_pm},
    {"Ellipse: closest + farthest", "rp = a(1-e), ra = a(1+e)", 0, 2, 2,
     {"Semi-major axis a", "Eccentricity e"}, {0}, {"Closest (rp)", "Farthest (ra)"}, f_ellipse},
};

/* ---------------- compact objects and cosmology ---------------- */
static void f_eddm(const real *i, real *o) { o[0] = i[0] / 1.26e38L; }
static void f_eddl(const real *i, real *o) { o[0] = 1.26e38L * i[0]; o[1] = o[0] / 3.828e33L; }
static void f_rs(const real *i, real *o) { o[0] = 2.95L * i[0]; }
static void f_chirp(const real *i, real *o) { o[0] = powl(i[0] * i[1], 0.6L) / powl(i[0] + i[1], 0.2L); }
static void f_hubd(const real *i, real *o) { o[0] = CKMS * i[0]; o[1] = o[0] / i[1]; o[2] = 3.26L * o[1]; }
static void f_hubc(const real *i, real *o) { o[0] = i[0] / i[1]; o[1] = 978 / o[0]; }
static void f_hubt(const real *i, real *o) { o[0] = 978 / i[0]; }
static void f_tf(const real *i, real *o) { o[0] = powl(i[0] / i[1], 4); o[1] = 10 * log10l(i[0] / i[1]); }
static void f_tidal(const real *i, real *o) { o[0] = i[0] * powl(i[1] / i[2], 1.0L / 3); o[1] = o[0] * 6.957e8L / AU_M; }
static void f_sfr(const real *i, real *o) { o[0] = 7.9e-42L * i[0]; }
static void f_dep(const real *i, real *o) { o[0] = i[0] / i[1]; }
static void f_gwdelay(const real *i, real *o) { o[0] = i[0] / (i[1] * 1e6L * YR_S); }

static const Calc compact[] = {
    {"Eddington: minimum mass", "M = L / 1.26E38 erg/s", "ULX: L above 1E39 erg/s", 1, 1,
     {"Luminosity (erg/s)"}, {0}, {"Minimum mass (Msun)"}, f_eddm},
    {"Eddington luminosity", "L = 1.26E38 x M erg/s", 0, 1, 2,
     {"Mass (Msun)"}, {0}, {"L Edd (erg/s)", "L Edd (Lsun)"}, f_eddl},
    {"Schwarzschild radius", "Rs = 2GM/c^2 = 2.95 km x M", 0, 1, 1,
     {"Mass (Msun)"}, {0}, {"Rs (km)"}, f_rs},
    {"Chirp mass", "(m1 m2)^0.6 / (m1+m2)^0.2", 0, 2, 1,
     {"m1 (Msun)", "m2 (Msun)"}, {0}, {"Chirp mass (Msun)"}, f_chirp},
    {"Hubble distance", "d = cz / H0", "Only good for z below about 0.1", 2, 3,
     {"Redshift z", "H0 (km/s/Mpc)"}, {0, "70"},
     {"v = cz (km/s)", "Distance (Mpc)", "Distance (Mly)"}, f_hubd},
    {"Hubble constant", "H0 = v / d", 0, 2, 2,
     {"Velocity (km/s)", "Distance (Mpc)"}, {0}, {"H0 (km/s/Mpc)", "Hubble time (Gyr)"}, f_hubc},
    {"Hubble time", "t = 978 / H0 Gyr", 0, 1, 1,
     {"H0 (km/s/Mpc)"}, {"70"}, {"Hubble time (Gyr)"}, f_hubt},
    {"Tully-Fisher", "L ~ v^4", 0, 2, 2,
     {"v max of A (km/s)", "v max of B (km/s)"}, {0},
     {"Luminosity A/B", "A brighter by (mag)"}, f_tf},
    {"Tidal disruption radius", "rt = R (Mbh/M)^(1/3)", 0, 3, 2,
     {"Star radius (Rsun)", "Black hole (Msun)", "Star mass (Msun)"}, {"1", 0, "1"},
     {"rt (Rsun)", "rt (AU)"}, f_tidal},
    {"Star formation from H-alpha", "SFR = 7.9E-42 x L", "Kennicutt relation", 1, 1,
     {"L H-alpha (erg/s)"}, {0}, {"SFR (Msun/yr)"}, f_sfr},
    {"Gas depletion time", "t = M gas / SFR", "Starburst: far below 1E10 yr", 2, 1,
     {"Gas mass (Msun)", "SFR (Msun/yr)"}, {0}, {"Depletion time (yr)"}, f_dep},
    {"Speed difference from delay", "dv/c = delay / travel time", "GW170817: 1.7 s over 130 Mly", 2, 1,
     {"Delay (s)", "Distance (Mly)"}, {0}, {"dv / c"}, f_gwdelay},
};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const Category categories[NCAT] = {
    {"Stars & Light", stars, N(stars)},
    {"Magnitudes & Distance", mags, N(mags)},
    {"Orbits & Mass", orbits, N(orbits)},
    {"Compact Objects & Cosmology", compact, N(compact)},
};
