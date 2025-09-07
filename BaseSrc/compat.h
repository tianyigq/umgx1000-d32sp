#ifndef COMPAT_H
#define COMPAT_H
#define OS_UNIX
#ifdef OS_UNIX
#include "compat.unix.h"
#endif


#ifdef OS_MSWIN
#include "compat.win32.h"
#endif

#endif
