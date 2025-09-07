#ifndef __MEDIACH_H__
#define __MEDIACH_H__

#include "shpa3api.h"


int LockMediaCh(PCH_INFO pCh);
int SHNMLockMediaChA(int boardID, int boardCh, MediaParam *mParam);
int SHNMLockMediaChB(int boardID, int boardCh, MediaParam *mParam);
int SHNMOpenMediaChA(int boardID, int boardCh, MediaParam *mParam);
int SHNMReleaseMediaChA(int boardID, int boardCh);
int SHNMReleaseMediaChB(int boardID, int boardCh);
int  GetMediaChParam(int ch, MediaParam *mParam);
int OpenMediaCh(PCH_INFO pCh, MediaParam *mParam);
int ReleaseMediaCh(PCH_INFO pCh);
int CloseMediaCh(PCH_INFO pCh);
int SHNMOpenMediaChB(int boardID, int boardCh, MediaParam *mParam);
int UpdateMediaCh(PCH_INFO pCh, MediaParam *mParam);
int MediaChSendDtmf(int ch,IN const char dtmfChar);
#endif