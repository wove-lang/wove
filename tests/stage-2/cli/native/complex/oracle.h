// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <complex.h>
#include <math.h>

// Supply an exact native long double without narrowing through a Wove literal.
static inline long double negative_zero(void) { return -0.0L; }

// Check component order and independent signed zero preservation.
static inline int components(float complex a, double complex b, long double complex c) {
 return a == 2 - 3*I && b == -4 + 5*I && signbit(creall(c)) && signbit(cimagl(c)) ? 42 : 1;
}

// Use asymmetric components away from singularities and branch cuts.
static inline float complex samplef(void) { return 0.25 + 0.5*I; }

// Compare the composed native result and all four real-valued projections.
static inline _Bool verifyf(float complex z, float magnitude, float phase, float real, float imag) {
 float complex x = samplef();
 float complex y = x;
 y = cprojf(y);
 y = conjf(y);
 y = csqrtf(y);
 y = cpowf(y, x);
 y = clogf(y);
 y = cexpf(y);
 y = casinf(y);
 y = csinf(y);
 y = cacosf(y);
 y = ccosf(y);
 y = catanf(y);
 y = ctanf(y);
 y = casinhf(y);
 y = csinhf(y);
 y = cacoshf(y);
 y = ccoshf(y);
 y = catanhf(y);
 y = ctanhf(y);
 return z == y && magnitude == cabsf(x) && phase == cargf(x)
  && real == crealf(x) && imag == cimagf(x);
}

// Use asymmetric components away from singularities and branch cuts.
static inline double complex sample(void) { return 0.25 + 0.5*I; }

// Compare the composed native result and all four real-valued projections.
static inline _Bool verify(double complex z, double magnitude, double phase, double real, double imag) {
 double complex x = sample();
 double complex y = x;
 y = cproj(y);
 y = conj(y);
 y = csqrt(y);
 y = cpow(y, x);
 y = clog(y);
 y = cexp(y);
 y = casin(y);
 y = csin(y);
 y = cacos(y);
 y = ccos(y);
 y = catan(y);
 y = ctan(y);
 y = casinh(y);
 y = csinh(y);
 y = cacosh(y);
 y = ccosh(y);
 y = catanh(y);
 y = ctanh(y);
 return z == y && magnitude == cabs(x) && phase == carg(x)
  && real == creal(x) && imag == cimag(x);
}

// Use asymmetric components away from singularities and branch cuts.
static inline long double complex samplel(void) { return 0.25 + 0.5*I; }

// Compare the composed native result and all four real-valued projections.
static inline _Bool verifyl(long double complex z, long double magnitude, long double phase, long double real, long double imag) {
 long double complex x = samplel();
 long double complex y = x;
 y = cprojl(y);
 y = conjl(y);
 y = csqrtl(y);
 y = cpowl(y, x);
 y = clogl(y);
 y = cexpl(y);
 y = casinl(y);
 y = csinl(y);
 y = cacosl(y);
 y = ccosl(y);
 y = catanl(y);
 y = ctanl(y);
 y = casinhl(y);
 y = csinhl(y);
 y = cacoshl(y);
 y = ccoshl(y);
 y = catanhl(y);
 y = ctanhl(y);
 return z == y && magnitude == cabsl(x) && phase == cargl(x)
  && real == creall(x) && imag == cimagl(x);
}
