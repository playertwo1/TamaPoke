// Se incluye a la fuerza (-include) en todo el simulador: lo que MinGW no trae.
#pragma once
#include <time.h>
#ifdef _WIN32
// MinGW no trae las variantes _r de POSIX
static inline struct tm *gmtime_r(const time_t *t, struct tm *out) { return gmtime_s(out, t) == 0 ? out : nullptr; }
static inline struct tm *localtime_r(const time_t *t, struct tm *out) { return localtime_s(out, t) == 0 ? out : nullptr; }
#endif
