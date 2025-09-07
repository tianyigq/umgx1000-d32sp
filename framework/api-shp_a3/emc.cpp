#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#endif

#define _EMC_CPP
#include "shssm.h"
#include "hwdll.h"
#include "emc.h"

void EMCToStep(PCH_INFO pCh, int nNewStep)
{
    PCALL_OP p = &pCh->CallOp;
    DWORD dw = p->wCallStep;

    if (p->wCallStep != nNewStep)
    {
        dw <<= 16;
        p->dwTimeCnt = 0L;
        p->wCallStep = nNewStep;

        dw |= p->wCallStep;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }
    }
}


BOOL EMCPickup(PCH_INFO pCh)
{
	BOOL bResult;

	PCALL_OP p = pCh->pCallOp;
	if (p->bPickup)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel already pickuped!");
        return FALSE;
    }

    EnterCriticalSection(&csThreadLock);
    bResult = EMCCallProc(pCh, E_APP_PICKUP);
    LeaveCriticalSection(&csThreadLock);
    return bResult;
}

BOOL EMCHangup(PCH_INFO pCh)
{
	BOOL bResult;

	PCALL_OP p = pCh->pCallOp;

    if (!p->bPickup) //already hanguped
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel already hanguped!");
        return FALSE;
    }

    EnterCriticalSection(&csThreadLock);
    bResult = EMCCallProc(pCh, E_APP_HANGUP);
    LeaveCriticalSection(&csThreadLock);
    return bResult;
}

extern BOOL HwGetHookFlag(int nBId, int nBCh);
BOOL EMCCallProc(PCH_INFO pCh, int nEvent)
{
	PCALL_OP p = &pCh->CallOp;
	BOOL  bHookState;

    bHookState = HwGetHookFlag(pCh->nBId, pCh->nBCh);
	switch(nEvent)
	{
	case E_TIMER_8MS:
		if(pCh->bEMCState != bHookState)
		{
			if (NO_EVENT != nEventWorkMode)  //added by xxb,for ÊÂ¼þÇý¶¯,2004.05.14
			{
				 EventFilter(E_CHG_HookState, pCh->nAppCh,bHookState);
			}
			pCh->bEMCState = bHookState;
		}
		break;
	case E_APP_PICKUP:
		switch (p->wCallStep)
		{
			case S_CALL_STANDBY:
				EMCToStep(pCh, S_CALL_PICKUPED);
				HwPickup(pCh->nBId,pCh->nBCh);
				pCh->pCallOp->bPickup = TRUE;
				break;
		}
		break;

	case E_APP_HANGUP:
		EMCToStep(pCh, S_CALL_STANDBY);
		HwHangup(pCh->nBId,pCh->nBCh);
		pCh->pCallOp->bPickup = FALSE;
		break;
	}

	return TRUE;
}

void EMCInitCallProc(PCH_INFO pCh)
{
	PCALL_OP p = &pCh->CallOp;
	p->wCallStep = S_CALL_STANDBY;
	pCh->bEMCState = FALSE;
}
