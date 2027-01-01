// Darwin C99 complex ABI for C++ callers. No decoder arithmetic is replaced.
// GPL-3.0-or-later. The functions below are supplied by macOS libSystem/libm.
#pragma once
#if defined(__APPLE__) && defined(__cplusplus)
extern "C" {
 double creal(double _Complex);
 double cimag(double _Complex);
 double cabs(double _Complex);
 double _Complex conj(double _Complex);
 double _Complex cexp(double _Complex);
}
#ifndef _Complex_I
#define _Complex_I (__extension__ 1.0iF)
#endif
#ifndef I
#define I _Complex_I
#endif
#endif
