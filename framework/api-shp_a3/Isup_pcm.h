#ifdef _ISUP_PCM_CPP
#define ISUP_PCM_CPP
#else
#define ISUP_PCM_CPP extern
#endif

ISUP_PCM_CPP WORD GetIsupCicPcm(PUCHAR pucBuf);
ISUP_PCM_CPP void ChangeIsupCicPcm(PUCHAR pucBuf, WORD wNewCicPcm);
ISUP_PCM_CPP void ChangeIsupCicTs(PUCHAR pucBuf, UCHAR ucCicTs);
ISUP_PCM_CPP UCHAR GetIsupCicTs(UCHAR ucLocalPcmNo, WORD wCic);

ISUP_PCM_CPP void ISUP_HGBR(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_HGBS(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_HRB(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_HLB(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_MGBR(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_MGBS(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_BLR(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_BLS(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_CGRS(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_CRR(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule);
ISUP_PCM_CPP void ISUP_CRS(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule, UCHAR ucT5);
ISUP_PCM_CPP void ISUP_CGRR(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule);
