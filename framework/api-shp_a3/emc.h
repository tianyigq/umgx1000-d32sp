#ifndef EMC_H
#define EMC_H
#ifdef _EMC_CPP
#define EMC_CPP
#else
#define EMC_CPP extern
#endif

#include "platform/compat.h"
EMC_CPP BOOL EMCPickup(PCH_INFO pCh);
EMC_CPP BOOL EMCHangup(PCH_INFO pCh);
EMC_CPP BOOL EMCCallProc(PCH_INFO pCh, int nEvent);
EMC_CPP void EMCInitCallProc(PCH_INFO pCh);

#endif


