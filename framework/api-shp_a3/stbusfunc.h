
#ifdef _STBUS_CPP
#define STBUS_CPP
#else
#define STBUS_CPP extern
#endif

STBUS_CPP BOOL InitBusChRes(void);
STBUS_CPP void CloseBusChRes(void);

STBUS_CPP BOOL QueryOpBus(PCH_INFO pCh);
STBUS_CPP BOOL SetSpeakerVolume(PCH_INFO pCh, int nMixerVolume);
STBUS_CPP BOOL ValidateLinkToVlm(int nVolume);

STBUS_CPP BOOL InterLockedLinkFrom(PCH_INFO pChS, PCH_INFO pChL);
STBUS_CPP BOOL InterLockedHwUnLinkFrom(PCH_INFO pChS, PCH_INFO pChL);

STBUS_CPP BOOL LinkTwoCh(PCH_INFO pCh1, int nVolume1, PCH_INFO pCh2);
STBUS_CPP BOOL UnLinkTwoCh(PCH_INFO pCh1, PCH_INFO pCh2);
