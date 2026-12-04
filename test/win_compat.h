#pragma once
// Solo para compilar los tests en Windows (MSYS2 ucrt64) cuando no hay WSL: gmtime_r / localtime_r de POSIX
#include <time.h>
#define gmtime_r(t, r) (gmtime_s((r), (t)) ? (struct tm*)0 : (r))
#define localtime_r(t, r) (localtime_s((r), (t)) ? (struct tm*)0 : (r))
