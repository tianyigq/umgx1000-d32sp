

/************************************
  REVISION LOG ENTRY
  Revision By: ...
  Revised on 02-7-1 16:55:52
  Comments: ...
 ************************************/

#ifndef  WINAPI
#define  WINAPI
#endif

#ifdef __cplusplus
extern  "C"
{
#endif

    int  WINAPI GetTotalPciBoard(int * pTotalBoards);
    int  WINAPI GetPciBoardModel(int nBId, LPSTR lpBoardModel);
    //int  WINAPI GetPciBoardSerailNo(int nBId, DWORD *pSeraiNo);
    int  WINAPI GetPciBoardSerialNo(int nBId, DWORD *pSeraiNo);
    int  WINAPI ReloadPciBoardInfo();

#ifdef __cplusplus
}
#endif
