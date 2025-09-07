#define OCTVC1_ID2STRING_DECLARE
#include "octvoc.h"
#include <unistd.h>
#include <errno.h>
#include <sys/mman.h>
#include <syslog.h>
#include "pthread.h"
#include <signal.h>
#include <stdarg.h>

#include <sys/socket.h>   //added by ym for MN-1113 改进OCT看门狗 2014/12/30
#include <sys/syscall.h>
#include <netinet/in.h>    
#include <netinet/ip_icmp.h>   
#include <netdb.h>  
/*
* Application context data.
*/
#define MAX_BUF_NUM 1024
#define OPEN_ECHO_CANCEL 1
//#define DEBUG
const int OCT_SUCCESS = 1;
const int OCT_FAIL    = 0;
int g_nAuthPCM = 0xff;
u64 g_au64RtpLostFraction[4];

tOCTVOC_APP_CTX g_AppCtx[MAX_OCT_NUM];	//最大支持两块oct,smg2120用一块，smg3016用一块或者两块。
tOCT_UINT32	nBusyToneMinDurationMs;
tOCT_UINT32	nBusyToneMaxDurationMs;
tOCT_UINT32	nBusyToneMinDurationMs1;
tOCT_UINT32	nBusyToneMaxDurationMs1;
tOCT_UINT32	nBusyToneMinDurationMs2;
tOCT_UINT32	nBusyToneMaxDurationMs2;
tOCT_UINT32	nBusyToneMinDurationMs3;
tOCT_UINT32	nBusyToneMaxDurationMs3;
tOCT_UINT32	nDialToneDurationMs;
tOCT_UINT32	nEchoRingToneMinDurationMs;
tOCT_UINT32	nEchoRingToneMaxDurationMs;
tOCT_UINT32	nWaitAfterDialMs;
tOCT_UINT32 nMaxWaitVocAfterEcho;
tOCT_UINT32 SGW_TDM_CH_NUM = 0;
tOCT_UINT32 nRecModeEnable = 0;
int  oct_num = 0;

//全局Term，专门用于监听
tOCTVC1_HANDLE g_hVocTermRecorder;
tOCTVC1_HANDLE g_hRtpSessionRecorder;
tOCT_UINT32    g_ulRtpMemberIdRecorder = cOCTVC1_HANDLE_INVALID;
tOCTVC1_SUB_OBJECT_ID g_hRecorder = cOCTVC1_HANDLE_INVALID;
int g_RecorderOctid = 0;


BOOL OCTSendMsgToSys(UCHAR ucCmd, int nBId, WORD wPara, WORD wLen, PUCHAR pucData, CRITICAL_SECTION* pCS);
static int OCTReadBuffer(tOCTVC1_HANDLE_OBJECT    f_hBuffer,int octid);
static int OCTStartTrace(int octid);
extern tOCT_UINT32	OctVc1PktApiGetLocalMacAddr(tPOCTVC1_PKT_API_SYSTEM_GET_MAC_ADDR_PARMS f_pParms );
unsigned long TransferPcmPayload(int nRtpPayload);
void CheckReadTapBuffer();
//+++ satrt add by ym for OS-7304 增加静音检测 for ss1 2015/11/03
int OCTGetVoiceEnergy(PBCH_INFO pCh, int octid);
void DetectedVoiceEnergy(int nRange, POCT_BRDINFO pB);
//+++ end add by ym for OS-7304 增加静音检测 for ss1 2015/11/03
extern MMAP_ADDR mmap_addr[];
POCT_BRDINFO pBoardInfo[OCT_BOARD_NUM];	

BOOL g_bOctExist = TRUE;
BOOL g_bTdmCreated = FALSE;
static int g_nInitBoard = 0;

T38_ATTR t38_attribute[SGW_IP_CH_NUM];
PLAY_BUF *play_buffer[MAX_OCT_NUM][MAX_BUF_NUM];
tOCTVC1_HANDLE_OBJECT Playlist[MAX_OCT_NUM];
pthread_mutex_t cri_mutex;

//+++START+++added by ym for MN-1113 改进OCT看门狗 2014/12/30
#define PACKET_SIZE     4096   
#define PING_ERROR           0   
#define PING_SUCCESS         1   
#define PING_BUSY			2  
#define OCT_ALIVE       0
#define OCT_1_DEAD      1
#define OCT_2_DEAD      2
#define OCT_ALL_DEAD    3


//计算icmp包的校验和
unsigned short cal_chksum(unsigned short *addr, int len);
//ping函数
int ping(char *ips, int timeout);
int g_nPingOctResult = 0;
int ping_oct();
//+++END+++added by ym for MN-1113 改进OCT看门狗 2014/12/30

//for ss1 r2
#define OCT_DETECT_NONE -1
#define OCT_DETECT_DTMF 0
#define OCT_DETECT_R2   1
/***************************  FUNCTION PROTOTYPES  ***************************/

//static int CloseNetworkResources(void);
//static int CloseVoicePath(void);

/***************************  PRIVATE FUNCTIONS  *****************************/

#define FAST_OCT

int gettid()
{
	return syscall(SYS_gettid);
}


void debug_print(int level, char* fmt, ...)
{
	char szlog[2048]="";

	if (g_nInitBoard < OCT_BOARD_NUM)
	{
		va_list args;

		va_start(args, fmt);
		vsprintf(szlog, fmt, args);
		va_end(args);

		printf(szlog);
	}


	if (level <= g_AppCfg.lDebugLevel)
	{
		va_list args;

		va_start(args, fmt);
		vsprintf(szlog, fmt, args);
		va_end(args);

		syslog(level, szlog);
	}
	return;
}

tOCT_UINT32 GetNumLocalNetworkAdapters(void)
{
    tOCTVC1_PKT_API_SYSTEM_GET_MAC_ADDR_PARMS SystemGetLocalMacAddrParms;
	
    for (SystemGetLocalMacAddrParms.ulAdaptorIndex = 0; cOCT_TRUE; SystemGetLocalMacAddrParms.ulAdaptorIndex++)
    {
        if (cOCTVC1_RC_OK !=  OctVc1PktApiGetLocalMacAddr(&SystemGetLocalMacAddrParms))
        {
            break;
        }
    }
    
    return (SystemGetLocalMacAddrParms.ulAdaptorIndex);
}

tOCT_UINT32 MySelectLocalMacAddr(tOCT_UINT8 f_abyLocalMacAddr[6])
{
    tOCTVC1_PKT_API_SYSTEM_GET_MAC_ADDR_PARMS SystemGetLocalMacAddrParms;
    tOCT_UINT32                               ulSelectedAdapterIndex;
    tOCT_UINT32                               ulNumAdapters;
    tOCT_UINT32                               ulResult;

    /*
     * Get the number of local network adapters present.
     */
    ulNumAdapters = GetNumLocalNetworkAdapters();
    if (0 == ulNumAdapters)
    {
		debug_print(LOG_INFO, "No network adapters found\n\n");
        return cOCTVC1_PKT_API_RC_LOCAL_MAC_INDEX_NOT_FOUND;
    }

    if (1 < ulNumAdapters)
    {
        /*
         * List all local network adapters.
         */
        printf("Local network adapters:\n");
        for (SystemGetLocalMacAddrParms.ulAdaptorIndex = 0; cOCT_TRUE; SystemGetLocalMacAddrParms.ulAdaptorIndex++)
        {
            char szMacAddr[18];

            ulResult = OctVc1PktApiGetLocalMacAddr(&SystemGetLocalMacAddrParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                break;
            }

            OctVocSamplesMacAddr2Str(szMacAddr, SystemGetLocalMacAddrParms.abyLocalMac);
            printf(" [%u]: %s\n", SystemGetLocalMacAddrParms.ulAdaptorIndex, szMacAddr);
        }

        /*
         * Prompt the user to select an adapter.
         */

		//8309:2 1010:3 8309:2
#ifndef MARVELL_LINUX
#ifdef P8309_LINUX
		ulSelectedAdapterIndex = 3; //bond开启之后变成3
#else
            ulSelectedAdapterIndex = 3+2;
#endif
#else
#ifdef MARVELL_A9_LINUX  || defined(SR120)
			ulSelectedAdapterIndex = 3;
#else
			ulSelectedAdapterIndex = 2;
#endif
#endif
//            if (ulSelectedAdapterIndex < SystemGetLocalMacAddrParms.ulAdaptorIndex)
//            {
//                printf("SelectLocalMacAddr error at line %d  %d\n",SystemGetLocalMacAddrParms.ulAdaptorIndex);
//            }
    }
    else
    {
        /*
         * Only one adapter is present.
         */
        ulSelectedAdapterIndex = 0;
    }

    /*
     * Return the selected network adapter's MAC address.
     */
    SystemGetLocalMacAddrParms.ulAdaptorIndex = ulSelectedAdapterIndex;
    ulResult = OctVc1PktApiGetLocalMacAddr(&SystemGetLocalMacAddrParms);
    memcpy(f_abyLocalMacAddr, SystemGetLocalMacAddrParms.abyLocalMac, 6);

    return ulResult;
}


tOCT_UINT32 OctVocSelectLocalMacAddr( tOCT_UINT8 f_abyLocalMacAddr[6] )
{
    return MySelectLocalMacAddr(f_abyLocalMacAddr);
}

void OCTEcInfo(PBCH_INFO pCh,int octid)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD  TermInfoEcCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_RSP  TermInfoEcRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	tOCT_UINT32                                        ulResult;
	
	tOCTVC1_CURSOR_HANDLE_GET CursorHandleGet;
	CursorHandleGet.hObject  = pCh->hVocTerm;	
	CursorHandleGet.ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;	
	
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD_DEF(&TermInfoEcCmd);
    TermInfoEcCmd.ObjectGet = CursorHandleGet;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD_SWAP(&TermInfoEcCmd);

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoEcCmd;
    CmdExecuteParms.pRsp           = &TermInfoEcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoEcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
        debug_print(LOG_ERR, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_Ec_CID failed, rc = 0x%08x\n", ulResult);
        debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_RSP_SWAP(&TermInfoEcRsp);
    printf("********Ec Info*********\n");
    printf("ulNlpOperationMode = %d\n",TermInfoEcRsp.EcProfile.ulNlpOperationMode);
    printf("ulAfOperationMode = %d\n",TermInfoEcRsp.EcProfile.ulAfOperationMode);
    printf("ulEchoType = %d\n",TermInfoEcRsp.EcProfile.ulEchoType);
    printf("ulTailDisplacement = %d\n",TermInfoEcRsp.EcProfile.ulTailDisplacement);
    printf("ulTailLength = %d\n",TermInfoEcRsp.EcProfile.ulTailLength);
    printf("***********End *********\n");
	return 0;
ErrorHandling:	
	return -1;
}

void OCTEcStats(PBCH_INFO pCh,int octid)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD  TermStatsEcCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_RSP  TermStatsEcRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	tOCT_UINT32                                        ulResult;
	
	tOCTVC1_CURSOR_HANDLE_GET CursorHandleGet;
	CursorHandleGet.hObject  = pCh->hVocTerm;	
	CursorHandleGet.ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;	
	
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD_DEF(&TermStatsEcCmd);
    TermStatsEcCmd.ObjectGet = CursorHandleGet;
    TermStatsEcCmd.ulResetStatsFlag = cOCT_TRUE;	
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD_SWAP(&TermStatsEcCmd);

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStatsEcCmd;
    CmdExecuteParms.pRsp           = &TermStatsEcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsEcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        debug_print(LOG_ERR, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_Ec_CID failed, rc = 0x%08x\n", ulResult);
        debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    //must swap
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_RSP_SWAP(&TermStatsEcRsp);

	printf("********Ec Stat*********\n");
	printf("lCurrentERL = %d\n",TermStatsEcRsp.lCurrentERL);
	printf("lCurrentERLE = %d\n",TermStatsEcRsp.lCurrentERLE);
	printf("lMinERL = %d\n",TermStatsEcRsp.lMinERL);
	printf("lMinERLE = %d\n",TermStatsEcRsp.lMinERLE);
	printf("lEchoPathChangesCnt = %d\n",TermStatsEcRsp.lEchoPathChangesCnt);
	printf("lCurrentEchoDelay = %d\n",TermStatsEcRsp.lCurrentEchoDelay);
	printf("lMaxEchoDelay = %d\n",TermStatsEcRsp.lMaxEchoDelay);
	printf("***********End *********\n");
	return 0;
ErrorHandling:	
	return -1;
}

void OctEventStats(int octid)
{
	tOCTVC1_PKT_API_INST_STATS_PARMS PktApiInstStatsParms;
        mOCTVC1_PKT_API_INST_STATS_PARMS_DEF(&PktApiInstStatsParms);
	PktApiInstStatsParms.fClear = cOCT_TRUE;
	if(g_AppCtx[octid].PktApiInfo.pPktApiInst != NULL)
        OctVc1PktApiInstStats(g_AppCtx[octid].PktApiInfo.pPktApiInst, &PktApiInstStatsParms);
	debug_print(LOG_INFO, "%s PktRecvEventCnt = %d    PktDropEventCnt = %d\n", __FUNCTION__, PktApiInstStatsParms.ulTotalPktRecvEventCnt, PktApiInstStatsParms.ulTotalPktDropEventCnt);
	return;
}

int OctTermInfo(PBCH_INFO pCh)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD  TermInfoCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP  TermInfoRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	tOCT_UINT32                                        ulResult;
	
	tOCTVC1_CURSOR_HANDLE_GET CursorHandleGet;
	CursorHandleGet.hObject  = pCh->hVocTerm;	
	CursorHandleGet.ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;	
	
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF(&TermInfoCmd);
    TermInfoCmd.ObjectGet = CursorHandleGet;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_SWAP(&TermInfoCmd);

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoCmd;
    CmdExecuteParms.pRsp           = &TermInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
        debug_print(LOG_ERR, "Error: tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD failed, rc = 0x%08x\n", ulResult);
        debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    //must swap
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP_SWAP(&TermInfoRsp);

	//printf("In OCT: Board %d ch %d Term.OperState = %d\n",pCh->nBId,pCh->wBCh,TermInfoRsp.ulOperState);
	return TermInfoRsp.ulOperState;
ErrorHandling:	
	return -1;
}

int OctStartPlaylist(PBCH_INFO pCh)
{
	char szlog[2048]="";
	
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD    StartPlaylistCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_RSP    StartPlaylistRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                             CmdExecuteParms;
	tOCT_UINT32                                                   ulResult;
	/*
	* Prepare command data.
	*/
	mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD_DEF(&StartPlaylistCmd);
	StartPlaylistCmd.hPlaylist    = Playlist[pCh->octid];
	StartPlaylistCmd.hTerm        = pCh->hVocTerm;
	
	//如果是IP通道
	StartPlaylistCmd.ulUserEventId          = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;

	StartPlaylistCmd.ulPlayoutDirection     = cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX;
	StartPlaylistCmd.ulRepeatForeverFlag    = cOCT_FALSE;
	mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD_SWAP(&StartPlaylistCmd);

	/*
	* Execute the command.
	*/
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &StartPlaylistCmd;
	CmdExecuteParms.pRsp           = &StartPlaylistRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(StartPlaylistRsp);

	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{
		sprintf(szlog, "In OCT: tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD failed, rc = %s\n",\
			octvc1_rc2string(ulResult));
		debug_print(LOG_ERR,szlog);
		goto ErrorHandling;
	}

	/*
	* Swap the command response.
	*/
	mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_RSP_SWAP(&StartPlaylistRsp);

	debug_print(LOG_INFO,"In OCT: play list successful");
	return 0;

ErrorHandling:
	return -1;
}

/*************************************************************************\

  	Function:       OctStopPlay
  
	Description:    Stop Sending Tone.
	
\*************************************************************************/
int OctStopPlay(PBCH_INFO pCh)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD TermStopPlayoutCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_RSP TermStopPlayoutRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
    tOCT_UINT32                                        ulResult;
	
	
	mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_DEF( &TermStopPlayoutCmd );
	TermStopPlayoutCmd.hTerm                  = /*pCh->hVocTermTDM*/pCh->hVocTerm;        
	mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_SWAP(&TermStopPlayoutCmd);
	
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &TermStopPlayoutCmd;
	CmdExecuteParms.pRsp           = &TermStopPlayoutRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(TermStopPlayoutRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{ 
		debug_print(LOG_ERR,"In OCT: Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CID failed, rc = %s\n",octvc1_rc2string(ulResult));
		return -1;
	}
	debug_print(LOG_INFO,"In OCT: Stop Send Tone/DT\n");
	return 0;
}

void FreePlayList(int octid)
{
	int index;
	for(index=0; index< MAX_BUF_NUM; index++)
	{
		if(play_buffer[octid][index] != NULL)
		{
			if (play_buffer[octid][index]->handle != cOCTVC1_HANDLE_INVALID)
			{
				OctFreeBuf(octid, index);
				play_buffer[octid][index] == NULL;
			}
			free(play_buffer[octid][index]);
		}
	}
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ReadBuffer

Description:    Read a buffer from the Vocallo's memory.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int ReadBuffer(int octid, tOCTVC1_HANDLE_OBJECT    f_hBuffer)
{
	tOCTVC1_MAIN_MSG_BUFFER_READ_CMD    BufferReadCmd;
	tOCTVC1_MAIN_MSG_BUFFER_READ_RSP    BufferReadRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
	tOCT_UINT32                         ulResult;

	tOCT_UINT32        ulNumByteRead = 0;
	tOCT_UINT32        ulNumByteToRead = 1024 * 1024;
	tOCT_UINT8         *pbyBuffer = (tOCT_UINT8 *)malloc(ulNumByteToRead);

	do
	{
		/*
		* Prepare command data.
		*/
		mOCTVC1_MAIN_MSG_BUFFER_READ_CMD_DEF(&BufferReadCmd);
		BufferReadCmd.hBuffer = f_hBuffer;
		BufferReadCmd.ulReadByteOffset = ulNumByteRead;
		BufferReadCmd.ulMaxReadByteLength = ulNumByteToRead;

		if (BufferReadCmd.ulMaxReadByteLength > cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE)
		{
			BufferReadCmd.ulMaxReadByteLength = cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE;
		}
		printf("len = %d %d", ulNumByteRead, ulNumByteToRead);
		mOCTVC1_MAIN_MSG_BUFFER_READ_CMD_SWAP(&BufferReadCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &BufferReadCmd;
		CmdExecuteParms.pRsp = &BufferReadRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(BufferReadRsp);
		if (NULL != g_AppCtx[octid].PktApiInfo.pPktApiSess)
		{
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				printf("octid=%d,Error: cOCTVC1_MAIN_MSG_BUFFER_READ_CID failed, rc = %s", octid, octvc1_rc2string(ulResult));

				goto ErrorHandling;
			}
		}

		/*
		* Swap the command response.
		*/
		mOCTVC1_MAIN_MSG_BUFFER_READ_RSP_SWAP(&BufferReadRsp);

		memcpy(&pbyBuffer[ulNumByteRead], BufferReadRsp.abyData, BufferReadRsp.ulNumByteRead);
		ulNumByteRead += BufferReadRsp.ulNumByteRead;
		ulNumByteToRead -= BufferReadRsp.ulNumByteRead;
	} while (ulNumByteToRead > 0 && BufferReadRsp.ulDoneFlag == cOCT_FALSE);

	fwrite(pbyBuffer, 1, ulNumByteRead, g_AppCtx[octid].hPcapFile);
	fflush(g_AppCtx[octid].hPcapFile);
	free(pbyBuffer);
	pbyBuffer = NULL;

	return 0;

ErrorHandling:
	if (NULL != pbyBuffer)
	{
		free(pbyBuffer);
	}
	return -1;
}

static int count = 0;
static int FindSysSsi_Bin(int octid)
{
	tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_CMD InfoByNameCmd;
	tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_RSP InfoByNameRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
	tOCT_UINT32                            ulResult;
	char name[240];
	char cpcmd[256];
	/*
	* Prepare command data.
	*/
	mOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_CMD_DEF(&InfoByNameCmd);
	strcpy(InfoByNameCmd.szBufferName, "sys/ssi.bin");
	mOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_CMD_SWAP(&InfoByNameCmd);

	/*
	* Execute the command.
	*/
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd = &InfoByNameCmd;
	CmdExecuteParms.pRsp = &InfoByNameRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(InfoByNameRsp);
	if (NULL != g_AppCtx[octid].PktApiInfo.pPktApiSess)
	{
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			printf("octid=%d,Error: tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME__CID failed, rc = %s", octid, octvc1_rc2string(ulResult));
			goto ErrorHandling;
		}
	}

	mOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_RSP_SWAP(&InfoByNameRsp);

	if (InfoByNameRsp.ulUsedByteLength)
	{
		printf("octid=%d,there has sys/ssi.bin = %d,len=%d", octid, count, InfoByNameRsp.ulUsedByteLength);
		sprintf(name, "oct%d-ssi%d.bin", octid, count);
		g_AppCtx[octid].hPcapFile = fopen(name, "a+");

		ReadBuffer(octid, InfoByNameRsp.hBuffer);
		count++;

		if (NULL != g_AppCtx[octid].hPcapFile)
		{
			fclose(g_AppCtx[octid].hPcapFile);
			g_AppCtx[octid].hPcapFile = NULL;
			sprintf(cpcmd, "cp %s /mnt/flash/%s", name, name);
			system(cpcmd);
		}

	}
	return 0;

ErrorHandling:
	return -1;
}



static int OctWaitEvent(tOCT_UINT32 f_ulTimeoutMs,int octid)
{
    tOCTVC1_PKT_API_INST_RECV_PARMS                          PktApiInstRecvParms;
    tOCT_UINT8                                               abyPayload[1500]; /* 1500 is the MTU for Ethernet. */
    tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT *pToneEvent = NULL;
    tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT tToneEvent;
    tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT *pFskEvent = NULL;
    tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT tFskEvent;
    tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT *pTracingEvent = NULL;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATE_CHANGE_EVT 	     *pStateChange = NULL;
    tOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATE_CHANGE_EVT          *pFaxStateChange = NULL;
    tOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EVT	             *pPhyEvent = NULL;
	tOCTVC1_NET_MSG_RTP_SESSION_MEMBER_RTCP_PKT_EVT		*pRtcpEvent = NULL;
    tOCT_UINT32                                              ulResult = cOCTVC1_PKT_API_RC_OS_ERROR;
    tOCT_UINT32						     ulUserEvtId;		
    tOCT_UINT32						     lRC;		
    int nBId, i, nCh;
    POCT_BRDINFO  pB = NULL;
    PBCH_INFO pCh = NULL;
    /*
	* Wait until an event occurs or time out.
	*/
    mOCTVC1_PKT_API_INST_RECV_PARMS_DEF(&PktApiInstRecvParms);
    PktApiInstRecvParms.PktRcvMask         = cOCTVC1_PKT_API_RCV_MASK_EVENT;
    PktApiInstRecvParms.ulTimeoutMs        = f_ulTimeoutMs;
    PktApiInstRecvParms.pPayload           = abyPayload;
    PktApiInstRecvParms.ulMaxPayloadLength = sizeof(abyPayload);
	if (g_AppCtx[octid].PktApiInfo.pPktApiInst != NULL)
	{
		ulResult = OctVc1PktApiInstRecv(g_AppCtx[octid].PktApiInfo.pPktApiInst, &PktApiInstRecvParms);
		if (cOCTVC1_PKT_API_RC_TIMEOUT == ulResult)
		{
			/* The timeout interval has elapsed. */
		//OctDetectNoEvent();
			return 1;
		}
	}	
    
    if (cOCTVC1_RC_OK != ulResult)
    {
		debug_print(LOG_ERR, "Error: OctVc1PktApiInstRecv() failed, rc = 0x%08x\n", ulResult);
		debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    switch(PktApiInstRecvParms.Info.Evt.ulEvtId)
    {
	case cOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EID:
		//printf("--->byzw Received Fsk Event!\n");
		
		pFskEvent = (tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT *)abyPayload;
	        
		mOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT_SWAP(pFskEvent);
	       
		OctRcvFsk(pFskEvent,octid);
	
		break;

	case cOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EID:
		//printf("--->byzw Received DT/Tone Event!\n");
		
	        pToneEvent = (tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT *)abyPayload;
	       
		mOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT_SWAP(pToneEvent);
	        
		OctDetectDtmfTone(pToneEvent,octid);

		break;
	case cOCTVC1_VSPMP_VOC_MSG_TERM_PLAYOUT_STOP_EID:
		//printf("--->byzw Send DT finished!\n");
		//printf("ulUserEvtId = %d\n",PktApiInstRecvParms.Info.Evt.ulUserEvtId);
		ulUserEvtId = PktApiInstRecvParms.Info.Evt.ulUserEvtId;
		if(ulUserEvtId == 0xffff)
			break;	

		if(ulUserEvtId/SGW_IP_CH_NUM >=5)
		{	
			UCHAR ucMsg=2;
			OCTSendMsgToSys(OCTCMD_FINISH_PLAY,
				(ulUserEvtId/SGW_IP_CH_NUM)-5,
				ulUserEvtId%SGW_IP_CH_NUM,
				1,
				&ucMsg,
				NULL);
		}
		else
		{
			OCTSendMsgToSys(OCTCMD_FINISH_PLAY,
				ulUserEvtId/SGW_IP_CH_NUM,
				ulUserEvtId%SGW_IP_CH_NUM,
				0,
				NULL,
				NULL);
		}
		break;

	case cOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EID:
	        pTracingEvent = (tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT *)abyPayload;
	        mOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT_SWAP(pTracingEvent);
		lRC = OCTReadBuffer( pTracingEvent->BufferId,octid );
		if( 0 != lRC )
		{
		    goto ErrorHandling;
		}
		break;
        case cOCTVC1_VSPMP_VOC_MSG_TERM_STATE_CHANGE_EID:
	        pStateChange = (tOCTVC1_VSPMP_VOC_MSG_TERM_STATE_CHANGE_EVT *)abyPayload;
		mOCTVC1_VSPMP_VOC_MSG_TERM_STATE_CHANGE_EVT_SWAP(pStateChange);
		for(nBId=0; nBId<OCT_BOARD_NUM; nBId++)
		{
		        pB = pBoardInfo[nBId];

			if(nBId==IP_BOARD_ID)
				nCh = SGW_IP_CH_NUM;
			else
				nCh = SGW_TDM_CH_NUM;

			for(i=0; i<nCh; i++)
			{
				if (!(memcmp((void *)pStateChange->hTerm.aulHandle, (void *)pB->pChInfo[i].hVocTerm.aulHandle, sizeof(tOCTVC1_HANDLE))) && (pB->pChInfo[i].octid == octid))
				{
					debug_print(LOG_INFO, "In OCT: Board %d ch %d < Term > state change:( %d %s --> %d %s )\n", nBId, i, \
						pStateChange->ulPreviousOperState, term_stat[pStateChange->ulPreviousOperState], \
						pStateChange->ulNewOperState, term_stat[pStateChange->ulNewOperState]);
					break;
				}
			}
		    if(i != nCh)
			break;
		}
		break;
        case cOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATE_CHANGE_EID:
	        pFaxStateChange = (tOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATE_CHANGE_EVT *)abyPayload;
		mOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATE_CHANGE_EVT_SWAP(pFaxStateChange);
		for(nBId=0; nBId<OCT_BOARD_NUM; nBId++)
		{
		        pB = pBoardInfo[nBId];

			if(nBId==IP_BOARD_ID)
				nCh = SGW_IP_CH_NUM;
			else
				nCh = SGW_TDM_CH_NUM;

			for(i=0; i<nCh; i++)
			{
				if (!(memcmp((void *)pFaxStateChange->hTerm.aulHandle, (void *)pB->pChInfo[i].hVocTerm.aulHandle, sizeof(tOCTVC1_HANDLE))) && (pB->pChInfo[i].octid == octid))
				{
					debug_print(LOG_INFO, "In OCT: Board %d ch %d < Fax > state change:( %s --> %s )\n", nBId, i, \
						fax_stat[pFaxStateChange->ulPreviousFaxState], fax_stat[pFaxStateChange->ulNewFaxState]);
					
					pCh = &pB->pChInfo[i];					
					if((cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_DISCONNECT == pFaxStateChange->ulPreviousFaxState)
					  &&(cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_IDLE == pFaxStateChange->ulNewFaxState))
					{
						OctModifyTermState(pCh,cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE);    //VOICE
					}
					break;
				}
			}
		    if(i != nCh)
			break;
		}
            	break;
	case cOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EID:
		printf("In %s detect phy change!\n",__FUNCTION__);
		pPhyEvent = (tOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EVT *)abyPayload;
		mOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EVT_SWAP(pPhyEvent);
		judge_phy_change(pPhyEvent);
		break;
	case cOCTVC1_NET_MSG_RTP_SESSION_MEMBER_RTCP_PKT_EID:
		pRtcpEvent = (tOCTVC1_NET_MSG_RTP_SESSION_MEMBER_RTCP_PKT_EVT*)abyPayload;
		break;
	case cOCTVC1_MAIN_MSG_DEVICE_OPUS_CORE_EXEC_REPORT_EID:
		printf("oct %d is crash!try dump bin file!\n",octid);
		debug_print(LOG_INFO, "In OCT: oct %d is crash!\n",octid);
		system("echo 'oct is crash!reboot now!' >/mnt/flash/octcrash");
		FindSysSsi_Bin(octid);
		system("reboot");
		break;
	default:
		break;
	
    }

    return 0;
	
	
ErrorHandling:
    return -1;
}

static int OctWaitApiRsp(tOCT_UINT32 f_ulTimeoutMs, int octid)
{
	tOCTVC1_PKT_API_INST_RECV_PARMS                          PktApiInstRecvParms;
	tOCT_UINT8                                               abyPayload[1500]; /* 1500 is the MTU for Ethernet. */
	tOCT_UINT32                                              ulResult = cOCTVC1_PKT_API_RC_OS_ERROR;
	tOCT_UINT32						     ulUserEvtId;
	tOCT_UINT32						     lRC;
	tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP  *pTermOpenRsp;
	tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP *pTermCloseRsp;
	tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP *pRtpSessionOpenRsp;
	tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP *pRtpSessionCloseRsp;
	tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP *pRtpSessionActivateMemberRsp;
	tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP *pRtpSessionDeactivateMemberRsp;
	tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP *pTermConnectRsp;
	tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP *pTermDisconnectRsp;
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP *pTermStatsVQERsp;
	int nBId = -1;
	int nBCh = -1;
	int nOtherCmd = 0;
	POCT_BRDINFO  pB = NULL;
	PBCH_INFO pCh = NULL;
	/*
	* Wait until an event occurs or time out.
	*/
	mOCTVC1_PKT_API_INST_RECV_PARMS_DEF(&PktApiInstRecvParms);
	PktApiInstRecvParms.PktRcvMask = cOCTVC1_PKT_API_RCV_MASK_RSP;
	PktApiInstRecvParms.ulTimeoutMs = f_ulTimeoutMs;
	PktApiInstRecvParms.pPayload = abyPayload;
	PktApiInstRecvParms.ulMaxPayloadLength = sizeof(abyPayload);
	if (g_AppCtx[octid].PktApiInfo.pPktApiInst != NULL)
	{	
		ulResult = OctVc1PktApiInstRecv(g_AppCtx[octid].PktApiInfo.pPktApiInst, &PktApiInstRecvParms);
		if (cOCTVC1_PKT_API_RC_TIMEOUT == ulResult)
		{
			/* The timeout interval has elapsed. */
			return 1;
		}
	}
	if (cOCTVC1_RC_OK != ulResult)
	{
		debug_print(LOG_ERR, "Error: OctVc1PktApiInstRecv() failed, rc = 0x%08x\n", ulResult);
		debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
		goto ErrorHandling;
	}

	switch (PktApiInstRecvParms.Info.Rsp.ulCmdId)
	{
	case cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID:
		pTermOpenRsp = (tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(pTermOpenRsp);
		nBCh = pTermOpenRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pTermOpenRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			if (nBId == IP_BOARD_ID)
			{
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, nBId, nBCh, sizeof(int), &OCT_FAIL, NULL);
				debug_print(LOG_INFO, "Error: OCTCMD_ACTIVE_RTP_SESSION_CB failed,chid=%04d, return=%s,line=%d\n", nBCh, octvc1_rc2string(PktApiInstRecvParms.Info.Rsp.ulReturnCode),__LINE__);
			}
			break;
		}
		pCh->hVocTerm = pTermOpenRsp->hTerm;
		if (nBId == TDM_BOARD_ID)
		{
			pCh->ndetecteTonetype = OCT_DETECT_NONE;
			if (-1 != OctStartToneDetect(pCh))
			{
				pCh->ndetecteTonetype = OCT_DETECT_DTMF;
			}
			if (OPEN_ECHO_CANCEL == g_AppCfg.lEchoMask)
			{
				pCh->bEcOpen = TRUE;
			}
			else
			{
				pCh->bEcOpen = FALSE;
			}
			OCT_TermEchoCancel(pCh);
			OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, nBId, nBCh+SGW_IP_CH_NUM, sizeof(int), &OCT_SUCCESS, NULL);
		}
		else if (nBId == IP_BOARD_ID)	//如果是IP通道，那么也就是说下面要创建RTP Session和Active RTP Session Member
		{

			pCh->ndetecteTonetype = OCT_DETECT_NONE;
			if (-1 != OctStartToneDetect(pCh))
			{
				pCh->ndetecteTonetype = OCT_DETECT_DTMF;
			}

		
			/*************************************************************************\
			* Open RTP session.
			\*************************************************************************/
			{
				tOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD RtpSessionOpenCmd;
				tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP RtpSessionOpenRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
				tOCTVC1_PKT_API_CMD_SEND_PARMS		CmdSendParms;
				tOCT_UINT32                          ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_DEF(&RtpSessionOpenCmd);
				RtpSessionOpenCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
				RtpSessionOpenCmd.hLocalHost = g_AppCtx[octid].hVocalloHost;
				RtpSessionOpenCmd.ulRtcpEnableFlag = cOCT_TRUE;
				RtpSessionOpenCmd.hEventDestObj = g_AppCtx[octid].hForwarder;
				RtpSessionOpenCmd.ulEventDestObjPort = 0;
				RtpSessionOpenCmd.ulEventDestObjFifoId = g_AppCtx[octid].ulForwarderFifoId;
				RtpSessionOpenCmd.ulRtcpEventMask = cOCTVC1_NET_RTCP_EVT_MASK_ALL;
				mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_SWAP(&RtpSessionOpenCmd);
#ifndef FAST_OCT
				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &RtpSessionOpenCmd;
				CmdExecuteParms.pRsp = &RtpSessionOpenRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionOpenRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
					debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);

#ifdef DEBUG
					printf("%u:%u Error: ch %d cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed, termhandle[1] = 0x%08x, rc = 0x%08x at line %d\n(%s)\n",
						tv.tv_sec, tv.tv_usec, nBCh, pB->pChInfo[nBCh].hVocTerm.aulHandle[1], ulResult, __LINE__, octvc1_rc2string(ulResult));
#endif
					debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

					CloseRtpSession(nBCh);
					return;
				}

				/*
				* Swap the command response.
				*/
				mOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP_SWAP(&RtpSessionOpenRsp);

				/*
				* Save the handle of the opened RTP session.
				*/
				pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hRtpSession = RtpSessionOpenRsp.hRtpSession;
#ifdef DEBUG
				printf("%u:%u ch %d do open rtp session,success,return rtphandle[1] = 0x%08x\n", tv.tv_sec, tv.tv_usec, nBCh, pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hRtpSession.aulHandle[1]);
#endif
				//			g_AppCtx[octid].hRtpSessionB = RtpSessionOpenRsp.hRtpSession;
#else
				/*
				* Send the command.
				*/
				mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
				CmdSendParms.pCmd = &RtpSessionOpenCmd;
				ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
					debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);

#ifdef DEBUG
					printf("%u:%u Error: ch %d cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed, termhandle[1] = 0x%08x, rc = 0x%08x at line %d\n(%s)\n",
						tv.tv_sec, tv.tv_usec, nBCh, pB->pChInfo[nBCh].hVocTerm.aulHandle[1], ulResult, __LINE__, octvc1_rc2string(ulResult));
#endif
					debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

					CloseRtpSession(nBCh);
					return;
				}
#endif
			}
		}
		break;
	case cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID:
		pRtpSessionOpenRsp = (tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP_SWAP(pRtpSessionOpenRsp);
		nBCh = pRtpSessionOpenRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pRtpSessionOpenRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
			debug_print(LOG_INFO, "Error: OCTCMD_ACTIVE_RTP_SESSION_CB failed,chid=%04d, return=%s,line=%d\n", nBCh, octvc1_rc2string(PktApiInstRecvParms.Info.Rsp.ulReturnCode), __LINE__);
			CloseRtpSession(nBCh);
			break;
		}
		pBoardInfo[nBId]->pChInfo[nBCh].hRtpSession = pRtpSessionOpenRsp->hRtpSession;
		//执行active session命令
		/*************************************************************************\
		* Activate RTP member.
		\*************************************************************************/
		{
			tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD RtpSessionActivateMemberCmd;
			tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP RtpSessionActivateMemberRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS               CmdExecuteParms;
			tOCTVC1_PKT_API_CMD_SEND_PARMS						CmdSendParms;
			tOCT_UINT32                                     ulResult;
			/*
			* Prepare command data.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_DEF(&RtpSessionActivateMemberCmd);
			RtpSessionActivateMemberCmd.Header.ulUserInfo = nBCh;
			RtpSessionActivateMemberCmd.hRtpSession = pB->pChInfo[nBCh].hRtpSession;
			RtpSessionActivateMemberCmd.hTerm = pB->pChInfo[nBCh].hVocTerm;
			RtpSessionActivateMemberCmd.ulRxPktFilter = cOCTVC1_NET_RX_PKT_FILTER_ENUM_NONE;
			RtpSessionActivateMemberCmd.ulLocalUdpPortRtp = pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.ulLocalUdpPortRtcp = pB->pChInfo[nBCh].RtpMemberInfo.usRtcpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.ulLocalUdpPortT38 = pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + NUM_OF_ADDED_FAX_PORT + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.ulLocalCnameLength = strlen(szOctRtcpCname);
			strncpy((char *)RtpSessionActivateMemberCmd.achLocalCname, szOctRtcpCname, cOCTVC1_NET_MAX_CNAME_LENGTH);
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.aulIpAddress[0] = pB->pChInfo[nBCh].RtpMemberInfo.ulHostIPAddr;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort = pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.aulIpAddress[0] = pB->pChInfo[nBCh].RtpMemberInfo.ulHostIPAddr;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.ulUdpPort = pB->pChInfo[nBCh].RtpMemberInfo.usRtcpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.aulIpAddress[0] = pB->pChInfo[nBCh].RtpMemberInfo.ulHostIPAddr;
			RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort = pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + NUM_OF_ADDED_FAX_PORT + octid*SGW_IP_CH_NUM * 4;
			
#ifdef SR500 //SR500 1/4和3/4通道只收不发,本端端口不变，远端端口置0。 2/4和4/4 只发不收，本端端口不变，远端端口改成50000，送给筛号模块。
			if (
				nBCh < SGW_IP_CH_NUM / 4 ||  //前1/4
				(nBCh >= SGW_IP_CH_NUM / 2 && nBCh < SGW_IP_CH_NUM / 4 * 3) //3/4
				)
			{
				//要修改必须同时修改三个端口才行！地址也改成发给自己吧，就别想eth2发了！
				RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.aulIpAddress[0] = (octid == 0 ? 0xa9fe0003 : 0xa9fe0004);;
				RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.aulIpAddress[0] = (octid == 0 ? 0xa9fe0003 : 0xa9fe0004);;
				RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.aulIpAddress[0] = (octid == 0 ? 0xa9fe0003 : 0xa9fe0004);;
				RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort = 0;
				RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.ulUdpPort = 1;
				RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort = 0;
			}
			else
			{
				//2/4 发到50000 4/4发到50002 减轻上层压力！//
				if ((nBCh >= SGW_IP_CH_NUM / 4 && nBCh < SGW_IP_CH_NUM / 2))
				{
					//要修改必须同时修改三个端口才行！
					RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort = 50000;
					RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.ulUdpPort = 50001;
					RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort = 50000;
				}
				else
				{
					//要修改必须同时修改三个端口才行！
					RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort = 50002;
					RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.ulUdpPort = 50003;
					RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort = 50002;
				}
			}
#endif			
			
			
			RtpSessionActivateMemberCmd.ulRemoteCnameLength = strlen(szHostRtcpCname);
			strncpy((char *)RtpSessionActivateMemberCmd.achRemoteCname, szHostRtcpCname, cOCTVC1_NET_MAX_CNAME_LENGTH);
			if (VBD_MODE == g_AppCfg.lFaxMode)
				RtpSessionActivateMemberCmd.ulNumProfEntry = 3;
			else
				RtpSessionActivateMemberCmd.ulNumProfEntry = 2;
			RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulPktEncodingType = pB->pChInfo[nBCh].ulEncodingCode;
			RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulRtpPayloadType = pB->pChInfo[nBCh].nOctPayload;
			RtpSessionActivateMemberCmd.aRtpProfEntry[1].ulPktEncodingType = cOCTVOCNET_PKT_D_TYPE_ENUM_TONE;
			RtpSessionActivateMemberCmd.aRtpProfEntry[1].ulRtpPayloadType = /*101*/pB->nDtmfPayload;
			if (VBD_MODE == g_AppCfg.lFaxMode)
			{
				RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulPktEncodingType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW_VBD;
				if ((g_AppCfg.lPassThroughPayload == -1) || (g_AppCfg.lPassThroughPayload == pB->pChInfo[nBCh].nRtpPayload)
					|| (g_AppCfg.lPassThroughPayload == pB->nDtmfPayload))
				{
					RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulRtpPayloadType = 102;
					debug_print(LOG_INFO, "In OCT: VBD Payload is a involid value %d, change to 102\n", g_AppCfg.lPassThroughPayload);

				}
				else
					RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulRtpPayloadType = g_AppCfg.lPassThroughPayload;
			}
			//mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);
			debug_print(LOG_ERR, "chid=%04d Active Rtp LocalRtpPort %d, RemoteRtpPort:%d; LocalRtpT38:%d, RemoteRtpT38:%d\n", \
				nBCh, RtpSessionActivateMemberCmd.ulLocalUdpPortRtp, RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort, \
				RtpSessionActivateMemberCmd.ulLocalUdpPortT38, RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort);
			//将字节反转放到打印之后进行，防止sprintf时，由于数据太大会导致内存溢出
			mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);
			/*
			* Send the command.
			*/
			mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
			CmdSendParms.pCmd = &RtpSessionActivateMemberCmd;
			ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

				CloseRtpSession(nBCh);
				break;
			}
		}
		break;
	case cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID:
		pRtpSessionActivateMemberRsp = (tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP_SWAP(pRtpSessionActivateMemberRsp);
		nBCh = pRtpSessionActivateMemberRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pRtpSessionActivateMemberRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
			debug_print(LOG_INFO, "Error: OCTCMD_ACTIVE_RTP_SESSION_CB failed,chid=%04d, return=%s,line=%d\n", nBCh, octvc1_rc2string(PktApiInstRecvParms.Info.Rsp.ulReturnCode), __LINE__);
			CloseRtpSession(nBCh);
			break;
		}


		/*
		* Save the ID of the activated RTP member.
		*/
		pB->pChInfo[nBCh].ulRtpMemberId = pRtpSessionActivateMemberRsp->ulLocalMemberId;
		//t38_attribute[nBCh].ulFaxMaxRate = 0;
		//t38_attribute[nBCh].ulOperState = 0;
		t38_attribute[nBCh].ulFaxVersion = 0xff;
		t38_attribute[nBCh].ulFaxMaxRate = 0xff;
		t38_attribute[nBCh].ulFaxRateManagement = 0xff;
		t38_attribute[nBCh].ulFaxEccType = 0xff;
		t38_attribute[nBCh].ulPortDiffer = 0xff;
		OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_SUCCESS, NULL);
		break;
	case cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID:
		pTermCloseRsp = (tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP_SWAP(pTermCloseRsp);
		nBCh = pTermCloseRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pTermCloseRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (nBId == IP_BOARD_ID)
		{
			if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
			{
				pCh->bCloseFail = TRUE;	//IP term有次问题！
				break;
			}

			if (pCh->bCloseFail)	//上次关闭失败的，则下次关闭成功就不处理了！
			{
				pCh->bCloseFail = FALSE;
				break;
			}
		}

		pCh->hVocTerm.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		if ((nBId == TDM_BOARD_ID) &&((g_nAuthPCM == 0xff) || (g_nAuthPCM > pCh->pcm)))	//关闭之后需要再打开！
		{
			OpenTDMTerm(pCh);
		}
		break;
	case cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID:
		pTermConnectRsp = (tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP_SWAP(pTermConnectRsp);
		nBCh = pTermConnectRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pTermConnectRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			break;
		}
		break;
	case cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID:
		pTermDisconnectRsp = (tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP_SWAP(pTermDisconnectRsp);
		nBCh = pTermDisconnectRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pTermDisconnectRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			break;
		}
		break;
	case cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID:
		pRtpSessionDeactivateMemberRsp = (tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP_SWAP(pRtpSessionDeactivateMemberRsp);
		nBCh = pRtpSessionDeactivateMemberRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pRtpSessionDeactivateMemberRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			break;
		}
		pB->pChInfo[nBCh].ulRtpMemberId = cOCTVC1_HANDLE_INVALID;
		break;
	case cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID:
		pRtpSessionCloseRsp = (tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP *)PktApiInstRecvParms.pPayload;
		/*
		* Swap the command response.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP_SWAP(pRtpSessionCloseRsp);
		nBCh = pRtpSessionCloseRsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pRtpSessionCloseRsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];

		if (pCh->octid != octid)
		{
			break;	//当前通道octid已经切换，则不处理该命令。
		}

		if (PktApiInstRecvParms.Info.Rsp.ulReturnCode != cOCTVC1_RC_OK)
		{
			break;
		}
		pB->pChInfo[nBCh].hRtpSession.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		break;
	case cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CID://静音检测命令
		pTermStatsVQERsp = (tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP *)PktApiInstRecvParms.pPayload;
		mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP_SWAP(pTermStatsVQERsp);
		nBCh = pTermStatsVQERsp->Header.ulUserInfo % SGW_IP_CH_NUM;
		nBId = pTermStatsVQERsp->Header.ulUserInfo / SGW_IP_CH_NUM;
		if (nBCh == -1 || nBId == -1)
		{
			break;
		}
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];
		if (pCh->nConnectCh < 0)
			break;
		pCh->nCurrentEnergy = pTermStatsVQERsp->lRxInputEnergyDbm0;
		pCh->bSendDetectedEnergyCmd = FALSE;
		//printf("In OCT: Board %d ch %d energy %d\n", pCh->pB->nBId, pCh->wBCh, pCh->nCurrentEnergy);

		if (pCh->nCurrentEnergy > g_AppCfg.lSilenceEnergyThreshold)
		{
			pCh->nSilenceDuration = 0;
		}
		else
		{
			pCh->nSilenceDuration += 500;
			/*if (pCh->nSilenceDuration == 0)
			{
				gettimeofday(&pCh->timeSilenceStart, NULL);
				pCh->nSilenceDuration++;   
				pCh->nSilenceDuration += 500;
			}
			else
			{
				gettimeofday(&pCh->timeSilenceCurrent, NULL);
				pCh->nSilenceDuration = (pCh->timeSilenceCurrent.tv_sec * 1000 + pCh->timeSilenceCurrent.tv_usec / 1000) - \
					(pCh->timeSilenceStart.tv_sec * 1000 + pCh->timeSilenceStart.tv_usec / 1000);

			}*/
			if (pCh->nSilenceDuration > g_AppCfg.lSilenceTimeThreshold)
			{
				unsigned char ucTone;
				ucTone = CHKTONE_NOVOICE;
				OCTSendMsgToSys(OCTCMD_DETECTED_TONE,
					pCh->pB->nBId,
					pCh->wBCh,
					1,
					&ucTone,
					NULL);
				pCh->nSilenceDuration = 0;
				debug_print(LOG_INFO, "In OCT: chid=%04d detect no_voice!\n\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
			}
		}
		break;

	default:	//other cmd
		nBCh = 0;
		nBId = 0;
		pB = pBoardInfo[nBId];
		pCh = &pB->pChInfo[nBCh];	//for print
		nOtherCmd = 1;	//标记是不是其他命令
		break;
	}

	if (nBId != -1 && nBCh != -1 && pCh != NULL)	//pCh 可能为NULL！
	{
		debug_print(LOG_INFO, "api rsp othercmd=%d chid=%04d cmdoctid=%d choctid=%d closef=%d cmd=%s return=%s,%s\n", nOtherCmd, nBCh + nBId*SGW_IP_CH_NUM, octid, pCh->octid, pCh->bCloseFail, octvc1_id2string(PktApiInstRecvParms.Info.Rsp.ulCmdId), octvc1_rc2string(PktApiInstRecvParms.Info.Rsp.ulReturnCode), (PktApiInstRecvParms.Info.Rsp.ulReturnCode == cOCTVC1_RC_OK ? "OK" : "CMD_ERROR"));
	}
	return 0;
ErrorHandling:
	return -1;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStartSendTone
  
	Description:    Send a DTMF tone in the Tx direction of the termination.
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

//int OctStartSendTone(PBCH_INFO pCh, tOCTVC1_HANDLE_OBJECT hToneEntry, long dwHighLevelKeepTime,long dwLowLevelKeepTime)
int OctStartSendTone(PBCH_INFO pCh,int nDir)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD TermStartPlayoutCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_RSP TermStartPlayoutRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	tOCT_UINT32                                        ulResult;
	/*
	* Prepare command data.
	*/
	mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD_DEF( &TermStartPlayoutCmd );
	//TermStartPlayoutCmd.hTerm                  = g_AppCtx[octid].hVocTermTDM[wBCh];
	TermStartPlayoutCmd.hTerm                  = /*pCh->hVocTermTDM*/pCh->hVocTerm;
	
	if(pCh->nDT_Tone == DTMF)     
	{
		TermStartPlayoutCmd.ulUserEventId          = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;	
	}
	else if(pCh->nDT_Tone == TONE)                                           
		TermStartPlayoutCmd.ulUserEventId          = 0xffff;
	else if (pCh->nDT_Tone == FR2 || pCh->nDT_Tone == BR2)
	{
		TermStartPlayoutCmd.ulUserEventId  = 0xffff;//(pCh->nDT_Tone<<16) | (pCh->nBId * SGW_TDM_CH_NUM + pCh->wBCh)
	}
	
	TermStartPlayoutCmd.ulPlayoutDirection     = cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX;
	TermStartPlayoutCmd.ulRepeatForeverFlag    = cOCT_FALSE;
	TermStartPlayoutCmd.ulNumPlayoutEntry      = 1;
	//TermStartPlayoutCmd.aPlayoutEntry[0].hEntry = hToneEntry;
	TermStartPlayoutCmd.aPlayoutEntry[0].hEntry = pCh->ulDtmfTone;
	
	if(pCh->nDT_Tone == TONE)                                                //发送信号音才会设置以下变量
	{
		if (nDir == 1)
		{
			TermStartPlayoutCmd.ulPlayoutDirection = cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_RX;
		}
		
		TermStartPlayoutCmd.ulRepeatForeverFlag    = cOCT_TRUE;
		TermStartPlayoutCmd.aPlayoutEntry[0].ulPlayoutDurationMs = pCh->dwHighLevelKeepTime;
		TermStartPlayoutCmd.aPlayoutEntry[0].ulSilenceDurationMs = pCh->dwLowLevelKeepTime;
		//TermStartPlayoutCmd.aPlayoutEntry[0].lGainDb = -20;                      
		TermStartPlayoutCmd.aPlayoutEntry[0].lGainDb = g_AppCfg.lToneEnergy;                      
	}
	else if(pCh->nDT_Tone == DTMF)
	{
		TermStartPlayoutCmd.aPlayoutEntry[0].lGainDb = g_AppCfg.lDtmfEnergy;  
	}  
	else if (pCh->nDT_Tone == FR2 || pCh->nDT_Tone == BR2)
	{
		TermStartPlayoutCmd.ulRepeatForeverFlag    = cOCT_TRUE;
		TermStartPlayoutCmd.aPlayoutEntry[0].lGainDb = g_AppCfg.lDtmfEnergy;
	}
	mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD_SWAP(&TermStartPlayoutCmd);
	
	/*
	* Execute the command.
	*/
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &TermStartPlayoutCmd;
	CmdExecuteParms.pRsp           = &TermStartPlayoutRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(TermStartPlayoutRsp);
	if (!g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess)
	{
		debug_print(LOG_ERR, "Error:g_AppCtx[octid].PktApiInfo.pPktApiSess is %p\n", g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess);
		return -1;
	}
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{ 
		debug_print(LOG_ERR, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CID failed, rc = 0x%08x\n", ulResult);
		debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
		return -1;
	}
	if(pCh->nDT_Tone == TONE)                       
	{
		debug_print(LOG_INFO, "In OCT: chid=%04d Send Tone : %x %d-%d ok\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, pCh->ulDtmfTone, pCh->dwHighLevelKeepTime, pCh->dwLowLevelKeepTime);
	}
	else if(pCh->nDT_Tone == DTMF)   
	{
		debug_print(LOG_INFO, "In OCT: chid=%04d Send DT : %x\n",  pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, pCh->ulDtmfTone);
	}   
	else if (pCh->nDT_Tone == FR2)
	{
		debug_print(LOG_INFO,"In OCT: chid=%04d Send FR2 : %d\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh,pCh->ulDtmfTone);
	}
	else if (pCh->nDT_Tone == BR2)
	{
		debug_print(LOG_INFO,"In OCT: chid=%04d Send BR2 : %d\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh,pCh->ulDtmfTone);	
	}
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStopSendTone
  
	Description:    Stop Sending Tone.
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStopSendTone(PBCH_INFO pCh)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD TermStopPlayoutCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_RSP TermStopPlayoutRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
    tOCT_UINT32                                        ulResult;
	
	
	mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_DEF( &TermStopPlayoutCmd );
	TermStopPlayoutCmd.hTerm                  = /*pCh->hVocTermTDM*/pCh->hVocTerm;        
	mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_SWAP(&TermStopPlayoutCmd);
	
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &TermStopPlayoutCmd;
	CmdExecuteParms.pRsp           = &TermStopPlayoutRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(TermStopPlayoutRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{ 
		debug_print(LOG_ERR, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CID failed, rc = 0x%08x\n", ulResult);
		debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
		return -1;
	}
	debug_print(LOG_INFO, "In OCT: chid=%04d Stop Send Tone/DT\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctGenerateDtmf
  
	Description:    Get the Dtmf Id which will be return
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
unsigned int OctGenerateDtmf(char chKey)
{  
    tOCT_UINT32  i;
    //chKey += 48;
    for (i = 0; i < cOCTVOCSAMPLES_NUM_DTMF_TONES; i++)
    {
        if (g_aDtmfToneLut[i].byDigit == chKey)
        {
            break;
        }
    }
    return g_aDtmfToneLut[i].ulToneId;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctGenerateFR2
  
	Description:    Get the Dtmf Id which will be return
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
unsigned int OctGenerateFR2(char chKey)
{  
    tOCT_UINT32  i;
    for (i = 0; i < cOCTVOCSAMPLES_NUM_FR2_TONES; i++)
    {
        if (g_aFkR2Lut[i].byDigit == chKey)
        {
            break;
        }
    }
    return g_aFkR2Lut[i].ulToneId;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctGenerateBR2
  
	Description:    Get the Dtmf Id which will be return
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
unsigned int OctGenerateBR2(char chKey)
{  
    tOCT_UINT32  i;
    for (i = 0; i < cOCTVOCSAMPLES_NUM_BR2_TONES; i++)
    {
        if (g_aBkR2Lut[i].byDigit == chKey)
        {
            break;
        }
    }
    return g_aBkR2Lut[i].ulToneId;
}
DWORD GetTickCount()
{
	//return  times(NULL);
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctDetectDtmfTone
  
	Description:    Analyse the result of Tone Detection Event
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctDetectDtmfTone(tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT *pToneEvent, int octid)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT TermToneDetectorIndicationEvt;
	int nRC;
	int nResult;
	unsigned char ucDtmf;
	unsigned char ucTone;
	unsigned char ucEventType;
	int nDurationTime;
	int nEntryNum;
	PBCH_INFO pCh = NULL;
	int i, nBId;
	POCT_BRDINFO  pB = NULL;
	unsigned char ucMsg[2];
	int nMsg[2];
	DWORD dwCurrentTime = 0;
	memcpy(&TermToneDetectorIndicationEvt, pToneEvent, sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT));
	{
		for(nBId=0; nBId<OCT_BOARD_NUM; nBId++)
		{
		    pB = pBoardInfo[nBId];
			for (i = 0; i<(nBId == 0 ? SGW_IP_CH_NUM:SGW_TDM_CH_NUM); i++)
			{
				if (!(memcmp((void *)TermToneDetectorIndicationEvt.hTerm.aulHandle, (void *)pB->pChInfo[i].hVocTerm.aulHandle, sizeof(pCh->hVocTerm))) && (pB->pChInfo[i].octid == octid))
				{
					pCh = &pB->pChInfo[i];
					break;
				}
			}
			if (pCh != NULL)
			{
				break;
			}
		}

		if (pCh == NULL)
		{
			return 0;
		}

		    if(i == SGW_TDM_CH_NUM)
		    {
			nEntryNum = TermToneDetectorIndicationEvt.ulNumToneEntry;
			nResult = TermToneDetectorIndicationEvt.aToneEntry[nEntryNum-1].ulToneType;
			return 0;
		}

		nEntryNum = TermToneDetectorIndicationEvt.ulNumToneEntry;
		nResult = TermToneDetectorIndicationEvt.aToneEntry[nEntryNum-1].ulToneType;
		ucEventType = TermToneDetectorIndicationEvt.aToneEntry[nEntryNum-1].ulEventType;
		
		if (nBId == 0 && nResult>0xf && nResult != 0x24 && nResult != 0x32 && nResult != 0x100)
		{
			//IP通道的其他信号音结果都抛弃！
			return 0;
		}

		//printf("bid =%d ch %d get tone result=%x\n", nBId, i, nResult);

		if(nResult <= 0xf)                           //检测到DTMF 
		{
#if 0
			if(pBoardInfo[0]->nDtmfSendType != 1)
			{
				if(pCh->nConnectBCh != -1)  //if Term is connected,do not throw out the event.
					return 0;
			}
#endif
			ucDtmf = nResult;
			debug_print(LOG_INFO, "In OCT: chid=%04d detected DTMF: %d\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, ucDtmf);
			OCTSendMsgToSys(OCTCMD_DETECTED_DTMF,
			pB->nBId,
			pCh->wBCh,
			1,
			&ucDtmf,
			NULL);
			return 0;
		}
		else if((nResult == 0x24) || (nResult == 0x32) || (nResult == 0x100))
		{
			nDurationTime = TermToneDetectorIndicationEvt.aToneEntry[nEntryNum-1].ulToneDurationMs;
			switch(nResult)
			{
			case cOCTVC1_TONE_ID_ENUM_TYPE_G168_1100:
				if (nDurationTime < g_AppCfg.l1100hzMinDurationMs)
				{
					debug_print(LOG_INFO, "In OCT: chid=%04d F1 1100hz tone too short=%dms,please config CNG length!\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, nDurationTime);
					return 0;
				}

				debug_print(LOG_INFO, "In OCT: chid=%04d detected 1100_tone\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
				ucTone = CHKTONE_G168_1100;
				break;
			case cOCTVC1_TONE_ID_ENUM_TYPE_G168_2100:
				if (nDurationTime < g_AppCfg.l2100hzMinDurationMs)
				{
					debug_print(LOG_INFO, "In OCT: chid=%04d F2 2100hz tone too short=%dms,please config CED length!\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, nDurationTime);
					return 0;
				}
				debug_print(LOG_INFO, "In OCT: chid=%04d detected 2100_tone\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
				ucTone = CHKTONE_G168_2100;
				break;
			case cOCTVC1_TONE_ID_ENUM_TYPE_V21_FLAGS:
				debug_print(LOG_INFO, "In OCT: chid=%04d detected V21_FLAGS\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
				ucTone = CHKTONE_V21_FLAGS;
				break;
			}

			nMsg[0]=ucTone;
			nMsg[1]=pCh->nConnectBCh;
			OCTSendMsgToSys(OCTCMD_DETECTED_TONE,
				pB->nBId,
				pCh->wBCh,
				sizeof(nMsg),
				nMsg,
				NULL);
		}
		else if (nResult >= 0xB0 && nResult <= 0xCD) //检测到R2
		{
			ucMsg[0]=nResult;
			ucMsg[1]=ucEventType;
			if (ucEventType == cOCTVC1_VSPMP_VOC_EVT_TONE_ENUM_PRESENT)
			{
				debug_print(LOG_INFO, "In OCT: chid=%04d detected R2 PRESENT: %d\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, nResult);
			}
			else if (ucEventType == cOCTVC1_VSPMP_VOC_EVT_TONE_ENUM_STOP)
			{
				debug_print(LOG_INFO, "In OCT: chid=%04d detected R2 STOP: %d\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, nResult);
			}
			else
			{
				debug_print(LOG_INFO, "In OCT: chid=%04d detected R2 UnknownType=%d %d\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, ucEventType, nResult);
			}
			
			OCTSendMsgToSys(OCTCMD_DETECTED_R2,
			pB->nBId,
			pCh->wBCh,
			sizeof(ucMsg),
			ucMsg,
			NULL);			
			
			return 0;
		}
		else if(nResult > 0x100)                         //检测到TONE
		{
			nDurationTime = TermToneDetectorIndicationEvt.aToneEntry[nEntryNum-1].ulToneDurationMs;
			if(nResult == g_AppCtx[octid].hUserTone[BUSY_TONE])
			{
				if(nDurationTime >= nBusyToneMinDurationMs && nDurationTime <= nBusyToneMaxDurationMs)
				{
					if (pCh->nBusyToneT1[0] == 0)
					{
						pCh->nBusyToneT1[0] = pCh->pB->dwIntCount;
						pCh->dwLastBusyToneTime = GetTickCount();
					}
					else
					{
						//判断与上一个忙音周期的距离是否是700ms
						dwCurrentTime = GetTickCount();
						if ((dwCurrentTime - pCh->dwLastBusyToneTime) > nBusyToneMinDurationMs * 2
							&& (dwCurrentTime - pCh->dwLastBusyToneTime) < nBusyToneMaxDurationMs*2)
						{
							//
						}
						else
						{
							pCh->nBusyToneT1[0] = 0;
							pCh->uBusyToneCnt[0] = 0;
							pCh->uNoVocCnt = 0;
							pCh->dwIntCnt = pCh->pB->dwIntCount;
							return;
						}
					}

					pCh->uBusyToneCnt[0]++;

					if(pCh->uBusyToneCnt[0] == 1)   //第一个先不上报，防止误检测。
						return;
					ucTone = CHKTONE_BUSYTONE;
					debug_print(LOG_INFO, "In OCT: chid=%04d Detected busy_tone\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);		
				}
				else
				{
					pCh->nBusyToneT1[0] = 0;
					pCh->uBusyToneCnt[0] = 0;
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					return -1;			
				}
			}
			else if(nResult == g_AppCtx[octid].hUserTone[BUSY_TONE1])
			{
				if(nDurationTime >= nBusyToneMinDurationMs1 && nDurationTime <= nBusyToneMaxDurationMs1)
				{
					if (pCh->nBusyToneT1[1] == 0)
					{
						pCh->nBusyToneT1[1] = pCh->pB->dwIntCount;
					}
					else
					{
						//判断与上一个忙音周期的距离是否是700ms
						if ((pCh->pB->dwIntCount - pCh->nBusyToneT1[1]) * 8 > nBusyToneMinDurationMs1 * 2
							&& (pCh->pB->dwIntCount - pCh->nBusyToneT1[1]) * 8 < nBusyToneMaxDurationMs1 * 2)
						{
							//
						}
						else
						{
							pCh->nBusyToneT1[1] = 0;
							pCh->uBusyToneCnt[1] = 0;
							pCh->uNoVocCnt = 0;
							pCh->dwIntCnt = pCh->pB->dwIntCount;
							return;
						}
					}

					pCh->uBusyToneCnt[1]++;

					if(pCh->uBusyToneCnt[1] == 1)   //第一个先不上报，防止误检测。
						return;
					ucTone = CHKTONE_BUSYTONE;
					debug_print(LOG_INFO, "In OCT: chid=%04d Detected busy_tone1\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
					
				}
				else
				{
					pCh->nBusyToneT1[1] = 0;
					pCh->uBusyToneCnt[1] = 0;
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					return -1;			
				}
			}
			else if(nResult == g_AppCtx[octid].hUserTone[BUSY_TONE2])
			{
				if(nDurationTime >= nBusyToneMinDurationMs2 && nDurationTime <= nBusyToneMaxDurationMs2)
				{
					if (pCh->nBusyToneT1[2] == 0)
					{
						pCh->nBusyToneT1[2] = pCh->pB->dwIntCount;
					}
					else
					{
						//判断与上一个忙音周期的距离是否是700ms
						if ((pCh->pB->dwIntCount - pCh->nBusyToneT1[2]) * 8 > nBusyToneMinDurationMs2 * 2
							&& (pCh->pB->dwIntCount - pCh->nBusyToneT1[2]) * 8 < nBusyToneMaxDurationMs2 * 2)
						{
							//
						}
						else
						{
							pCh->nBusyToneT1[2] = 0;
							pCh->uBusyToneCnt[2] = 0;
							pCh->uNoVocCnt = 0;
							pCh->dwIntCnt = pCh->pB->dwIntCount;
							return;
						}
					}

					pCh->uBusyToneCnt[2]++;

					if(pCh->uBusyToneCnt[2] == 1)   //第一个先不上报，防止误检测。
						return;
					ucTone = CHKTONE_BUSYTONE;
					debug_print(LOG_INFO, "In OCT: chid=%04d Detected busy_tone2\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);	
				}
				else
				{
					pCh->nBusyToneT1[2] = 0;
					pCh->uBusyToneCnt[2] = 0;
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					return -1;			
				}
			}
			else if(nResult == g_AppCtx[octid].hUserTone[BUSY_TONE3])
			{
				if(nDurationTime >= nBusyToneMinDurationMs3 && nDurationTime <= nBusyToneMaxDurationMs3)
				{

					if (pCh->nBusyToneT1[3] == 0)
					{
						pCh->nBusyToneT1[3] = pCh->pB->dwIntCount;
					}
					else
					{
						//判断与上一个忙音周期的距离是否是700ms
						if ((pCh->pB->dwIntCount - pCh->nBusyToneT1[3]) * 8 > nBusyToneMinDurationMs3 * 2
							&& (pCh->pB->dwIntCount - pCh->nBusyToneT1[3]) * 8 < nBusyToneMaxDurationMs3 * 2)
						{
							//
						}
						else
						{
							pCh->nBusyToneT1[3] = 0;
							pCh->uBusyToneCnt[3] = 0;
							pCh->uNoVocCnt = 0;
							pCh->dwIntCnt = pCh->pB->dwIntCount;
							return;
						}
					}

					pCh->uBusyToneCnt[3]++;

					if(pCh->uBusyToneCnt[3] == 1)   //第一个先不上报，防止误检测。
						return;
					ucTone = CHKTONE_BUSYTONE;
					debug_print(LOG_INFO, "In OCT: chid=%04d Detected busy_tone3\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
					
				}
				else
				{
					pCh->nBusyToneT1[3] = 0;
					pCh->uBusyToneCnt[3] = 0;
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					return -1;			
				}
			}
			else if(nResult == g_AppCtx[octid].hUserTone[ECHO_RING_TONE])
			{
				if(nDurationTime >= nEchoRingToneMinDurationMs && nDurationTime <= nEchoRingToneMaxDurationMs)
				{
					pCh->uEchoRingCnt++;
					ucTone = CHKTONE_ECHOTONE;
					debug_print(LOG_INFO, "In OCT: chid=%04d Detected echo_ring_tone\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
				}
				else 
				{
					if(nDurationTime > nDialToneDurationMs)
						pCh->uDialToneCnt = 0;    //检测到信号音最终持续大于1.2s，说明拨号音结束，静音计时可以开始
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					return -1;			
				}
			}
			else if(nResult == g_AppCtx[octid].hUserTone[DIAL_TONE])
			{
				pCh->uDialToneCnt = 1;             //拨号音为连续信号音，持续1.2s以上代表检测到拨号音。
				debug_print(LOG_INFO, "In OCT: chid=%04d Detected Dial_tone\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
				ucTone = CHKTONE_DIALTONE;
			}
			else 
			{
				debug_print(LOG_INFO, "In OCT: chid=%04d unknow TONE %x\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, nResult);
				return 0;
			}
			
			pCh->uNoVocCnt = 0;
			pCh->dwIntCnt = pCh->pB->dwIntCount;
			nMsg[0] = ucTone;
			OCTSendMsgToSys(OCTCMD_DETECTED_TONE,
				pB->nBId,
				pCh->wBCh,
				sizeof(nMsg),
				nMsg,
				NULL);
			return 0;
		}
	}
	return 0;
ErrorHandling:
    return -1;
}

void judge_phy_change(tOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EVT *pPhyEvent)
{
	tOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EVT	MainMsgMdioPhyChangeEvt;
	memcpy(&MainMsgMdioPhyChangeEvt, pPhyEvent, sizeof(tOCTVC1_MAIN_MSG_MDIO_PHY_CHANGE_EVT));
	if(MainMsgMdioPhyChangeEvt.ulPhyAddress == 0x2)
	{
		debug_print(LOG_INFO, "In OCT: PHY0 Event Detected\n");
		if(MainMsgMdioPhyChangeEvt.ulEvents == cOCTVC1_MAIN_EVT_PHY_MASK_UP)
		{
			debug_print(LOG_INFO, "In OCT: Event: PHY LINK UP\n");
		}
		else
		{
			debug_print(LOG_INFO, "In OCT: Event: PHY LINK DOWN\n");
		}
	}
	else
	{
		debug_print(LOG_INFO,"In OCT: PHY1 Event Detected\n");
		
		if(MainMsgMdioPhyChangeEvt.ulEvents == cOCTVC1_MAIN_EVT_PHY_MASK_UP)
		{
			debug_print(LOG_INFO,"In OCT: Event: PHY LINK UP\n");
			
		}
		else
		{
			debug_print(LOG_INFO,"In OCT: Event: PHY LINK DOWN\n");
			
		}
	}

}

void OctDetectNoEvent()
{
	POCT_BRDINFO  pB = NULL;
	PBCH_INFO pCh = NULL;
	int nBId, i;
	unsigned char ucTone;
	int nMsg[2];
	//printf("come into %s\n",__FUNCTION__);	
	for(nBId=1; nBId<OCT_BOARD_NUM; nBId++)
	{
		pB = pBoardInfo[nBId];
		if(pB == NULL)            
			return;
		for(i=0; i<SGW_TDM_CH_NUM; i++)
		{
			pCh = &pB->pChInfo[i]; 
			if(pCh == NULL)        //TDM Term may not be created yet!
				return;
			if(pCh->ucDetectionState == 1 )
			{
				//printf("come into timeout!\n");
				if(pCh->uDialToneCnt == 0)
				{
					//pCh->uNoVocCnt ++;
					pCh->uNoVocCnt = pB->dwIntCount - pCh->dwIntCnt;
				}
				//printf("ch %d unovoccnt = %d, nWaitAfterDialMs = %d, nMaxWaitVocAfterEcho = %d",pCh->wBCh,pCh->uNoVocCnt,nWaitAfterDialMs,nMaxWaitVocAfterEcho);	
				if((pCh->uEchoRingCnt == 0) && (pCh->uNoVocCnt*8 > nWaitAfterDialMs*16))  //假定中断实际8ms执行一次
				{
					pCh->uEchoRingCnt = 0;
					pCh->uBusyToneCnt[0] = 0;
					pCh->uBusyToneCnt[1] = 0;
					pCh->uBusyToneCnt[2] = 0;
					pCh->uBusyToneCnt[3] = 0;
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					ucTone = CHKTONE_NOVOICE;
					nMsg[0] = ucTone;
					OCTSendMsgToSys(OCTCMD_DETECTED_TONE,
						pB->nBId,
						pCh->wBCh,
						sizeof(nMsg),
						nMsg,
						NULL);
					pCh->ucDetectionState = 2;
				}		
				else if((pCh->uEchoRingCnt > 0) && (pCh->uNoVocCnt*8 > nMaxWaitVocAfterEcho*16)) //假定中断实际8ms执行一次
				{
					pCh->uEchoRingCnt = 0;
					pCh->uBusyToneCnt[0] = 0;
					pCh->uBusyToneCnt[1] = 0;
					pCh->uBusyToneCnt[2] = 0;
					pCh->uBusyToneCnt[3] = 0;
					pCh->uNoVocCnt = 0;
					pCh->dwIntCnt = pCh->pB->dwIntCount;
					ucTone = CHKTONE_ECHO_NOVOICE;
					nMsg[0] = ucTone;
					OCTSendMsgToSys(OCTCMD_DETECTED_TONE,
						pB->nBId,
						pCh->wBCh,
						sizeof(nMsg),
						nMsg,
						NULL);
					pCh->ucDetectionState = 2;
				}
			}
		}
	}
    return 0;
}

int OctRcvFsk(tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT *pFskEvent,int octid)
{
	int nRC,i,nBId;

	POCT_BRDINFO  pB = NULL;
	PBCH_INFO pCh = NULL;
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT TermFskDetectorIndicationEvt;
	memcpy(&TermFskDetectorIndicationEvt, pFskEvent, sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT));
        {
	    if(TermFskDetectorIndicationEvt.ulDeactivatedFlag == cOCT_TRUE) 
	    {
		debug_print(LOG_INFO,"In OCT:  Receive FSK over time!\n");
		
		return 0;
	    }
	//	printf("hTerm.aulHandle [0]:%d  [1]:%d  [2]:%d \n",TermFskDetectorIndicationEvt.hTerm.aulHandle[0],
	//							TermFskDetectorIndicationEvt.hTerm.aulHandle[1],
	//							TermFskDetectorIndicationEvt.hTerm.aulHandle[2]);
		for(nBId=1; nBId<OCT_BOARD_NUM; nBId++)
		{
		    pB = pBoardInfo[nBId];
		    for(i=0; i<SGW_TDM_CH_NUM; i++)
		    {
	//		printf("Board %d pCh[%d] [0]:%d  [1]:%d  [2]:%d \n",pB->nBId,i,pB->pChInfo[i].hVocTermTDM.aulHandle[0],
	//							pB->pChInfo[i].hVocTermTDM.aulHandle[1],
	//							pB->pChInfo[i].hVocTermTDM.aulHandle[2]);
				if (!(memcmp((void *)TermFskDetectorIndicationEvt.hTerm.aulHandle, (void *)pB->pChInfo[i].hVocTerm.aulHandle, sizeof(pCh->hVocTerm))) && (pB->pChInfo[i].octid == octid))
			    {
				pCh = &pB->pChInfo[i];
				//printf("----->ch %d detect fsk!\n",pCh->wBCh);
				break;
			    }
		    }
		    if(i != SGW_TDM_CH_NUM)
			break;
		}

		if (pCh == NULL)
		{
			return 0;
		}
		    if(i == SGW_TDM_CH_NUM)
		    {
			debug_print(LOG_INFO,"In OCT: chid=%04d fsk wrong detection!\n",pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
			

			for(i=0; i<TermFskDetectorIndicationEvt.ulMessageLength; i++)
			{
				debug_print(LOG_INFO,"In OCT: FSK Data[%d] is %d\n",i,TermFskDetectorIndicationEvt.abyMessage[i]);
				
			}

			return 0;             //this is the wrong detection.
		    }
		if(TermFskDetectorIndicationEvt.ulMessageType == 0x04)   //主叫号码的消息类型为0x04
		{
			if(TermFskDetectorIndicationEvt.ulMessageLength < 8)
			{
				debug_print(LOG_INFO,"In OCT: CallerID Detect Error: length < 8\n");	
				
				return 0;
			}
			else
			{
				debug_print(LOG_INFO,"In OCT: chid=%04d FSK is ",pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
				for(i=0; i<TermFskDetectorIndicationEvt.ulMessageLength; i++)
				{
					if(TermFskDetectorIndicationEvt.abyMessage[i] < 0x30)
					{
						return 0;
					}
					if(i == TermFskDetectorIndicationEvt.ulMessageLength-1)
					{

					}
				}
			}		


			OCTSendMsgToSys(OCTCMD_DETECTED_FSK,
			   pB->nBId,
			   pCh->wBCh,
			   TermFskDetectorIndicationEvt.ulMessageLength,
			   &TermFskDetectorIndicationEvt.abyMessage,
			   NULL);
		}
        }
	return 0;


}

int OctCreatePlayList(int octid)
{

	char szlog[2048] = "";

	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD    CreatePlaylistCmd;
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_RSP    CreatePlaylistRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
	tOCT_UINT32                                ulResult;

	/*
	* Prepare command data.
	*/
	mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD_DEF(&CreatePlaylistCmd);
	CreatePlaylistCmd.ulMaxPlayoutEntry = cOCTVC1_VSPMP_VOC_PLAYLIST_MAX_ENTRY;   /*1024*/
	mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD_SWAP(&CreatePlaylistCmd);

	/*
	* Execute the command.
	*/
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd = &CreatePlaylistCmd;
	CmdExecuteParms.pRsp = &CreatePlaylistRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(CreatePlaylistRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{
		printf("In OCT: cOCTVC1_VSPMP_MSG_PLAYLIST_OPEN_CID failed, rc = %s\n", octvc1_rc2string(ulResult));
		goto ErrorHandling;
	}

	/*
	* Swap the command response.
	*/
	mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_RSP_SWAP(&CreatePlaylistRsp);

	Playlist[octid] = CreatePlaylistRsp.hPlaylist;

	sprintf(szlog, "In OCT: octid %d create playlist\n", octid);
	debug_print(LOG_INFO, szlog);
	return 0;

ErrorHandling:
	return -1;
}


int OctModifyPlayList(PBCH_INFO pCh, unsigned short listlen, unsigned char *playlist)
{
    
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD    ModifyPlaylistCmd;
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_RSP    ModifyPlaylistRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS            CmdExecuteParms;
	tOCT_UINT32                                  ulResult;
	int 					     i = 0, j = 0;	
	int 					     max_num;

	/*
	 * 修改PlayList一次最多填充16个引
	 * 索所以分成几次填入，直到填完
	 */
	while(i < listlen)
	{
		max_num = listlen - i;
		max_num = (max_num > cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY) ? cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY : max_num;
		{	
			mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD_DEF(&ModifyPlaylistCmd);
			ModifyPlaylistCmd.hPlaylist = Playlist[pCh->octid];
			ModifyPlaylistCmd.ulNumPlayoutEntry = max_num;
			ModifyPlaylistCmd.ulResetFlag = ( i == 0 ) ? cOCT_TRUE : cOCT_FALSE;
			for ( j = 0; j < max_num; j++, i++ )
			{
			    debug_print(LOG_INFO, "In OCT: play list index %d: %d",i, playlist[i]);
			    /*需要确定buffer可用*/
			    if(play_buffer[pCh->octid][playlist[i]]->handle == cOCTVC1_HANDLE_INVALID)
			    {
					debug_print(LOG_INFO, "In OCT: modiry playlist failed, index %d buffer is invalid\n", playlist[j]);
					goto ErrorHandling;
			    }
			    ModifyPlaylistCmd.aPlayoutEntry[j].ulEntryIndex = i;
				ModifyPlaylistCmd.aPlayoutEntry[j].hEntry = play_buffer[pCh->octid][playlist[i]]->handle;
			    ModifyPlaylistCmd.aPlayoutEntry[j].lGainDb = g_AppCfg.lPlaylistEnergy;
			    ModifyPlaylistCmd.aPlayoutEntry[j].ulPlayoutDurationMs = cOCTVC1_VSPMP_VOC_DURATION_COMPLETE_ENTRY;
			}

			mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD_SWAP(&ModifyPlaylistCmd);

			/*
			 * Execute the command.
			 */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &ModifyPlaylistCmd;
			CmdExecuteParms.pRsp           = &ModifyPlaylistRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ModifyPlaylistRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
			    debug_print(LOG_INFO, "In OCT: Error: tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD failed, rc = %s\n",octvc1_rc2string(ulResult));
			    goto ErrorHandling;
			}
			
			/*
			 * Swap the command response.
			 */
			mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_RSP_SWAP(&ModifyPlaylistRsp);
		}
	}
	debug_print(LOG_INFO, "In OCT: modify play list successful\n");
	return 0;

ErrorHandling:
    	return -1;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctSetToneDetectorPara
  
	Description:    Set the Parameter for Tone Detecting
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctSetToneDetectorPara(unsigned short *pwPara, int octid)
{
	  tOCT_UINT32	nTone0BW;
	  tOCT_UINT32	nTone1BW;
	
	  nTone0BW = pwPara[4]&0xff;
	  nTone1BW = (pwPara[4]>>8)&0xff;
	  //printf("pwPara[1]=%d nTone0BW = %d, nTone1BW = %d\n",pwPara[1],nTone0BW,nTone1BW);

	  nBusyToneMinDurationMs = pwPara[6]/2*0.8;
	  nBusyToneMaxDurationMs = pwPara[6]/2*1.2;
	  nBusyToneMinDurationMs1 = pwPara[12]/2*0.8;
	  nBusyToneMaxDurationMs1 = pwPara[12]/2*1.2;
	  nBusyToneMinDurationMs2 = pwPara[13]/2*0.8;
	  nBusyToneMaxDurationMs2 = pwPara[13]/2*1.2;
	  nBusyToneMinDurationMs3 = pwPara[14]/2*0.8;
	  nBusyToneMaxDurationMs3 = pwPara[14]/2*1.2;
	  nDialToneDurationMs = pwPara[7];
	  nEchoRingToneMinDurationMs = pwPara[8];
	  nEchoRingToneMaxDurationMs = pwPara[9];
	  nWaitAfterDialMs = pwPara[10];
	  nMaxWaitVocAfterEcho = pwPara[11];
	  debug_print(LOG_INFO,"In OCT: Tone Para[0]:%d  para[1]:%d  busy:%d %d %d %d  echo:%d dial:%d\n"\
	  ,pwPara[0],pwPara[1],nBusyToneMinDurationMs,nBusyToneMinDurationMs1,nBusyToneMinDurationMs2,nBusyToneMinDurationMs3,
	  nEchoRingToneMinDurationMs,nDialToneDurationMs);
	  /*************************************************************************\
	  * Create a USER_TONE before Tone detecte.
	  \*************************************************************************/
	  {
		  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD UserToneOpenCmd;
		  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP UserToneOpenRsp;
		  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		  tOCT_UINT32                                        ulResult;
		  
		  /************Create Busy Tone 0 Start***************/
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
		  UserToneOpenCmd.ulFrequency0 			   = pwPara[0];
		  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
		  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
		  UserToneOpenCmd.Detection.ulMinDurationMs	   = nBusyToneMinDurationMs;      //最小持续时间
		  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationIn = nTone0BW;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationOut = nTone0BW+10;   //if eque to ulDeviationIn,execute cmd will return wrong!
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinIn = -40;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinOut = -40;

		  if(pwPara[1] != 0)
		  {
			  UserToneOpenCmd.ulFrequency1 			   = pwPara[1];
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationIn = nTone1BW;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationOut = nTone1BW+10;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinIn = -40;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinOut = -40;
		  }


		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
		  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
			  
			  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			  
			  goto ErrorHandling;
		  }
		  /*
		  * Swap the command response.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
		  g_AppCtx[octid].hUserTone[BUSY_TONE] = UserToneOpenRsp.hUserTone;
		  //printf("hUserTone[BUSY_TONE] is %d\n",g_AppCtx[octid].hUserTone[BUSY_TONE]);
		  /************Create Busy Tone 0 End***************/

		  /************Create Busy Tone 1 Start***************/
		  /*
		  * Prepare command data.
		  */
		  if (nBusyToneMinDurationMs1 != 0)
		  {
			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
			  UserToneOpenCmd.ulFrequency0 			   = pwPara[0];
			  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
			  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
			  UserToneOpenCmd.Detection.ulMinDurationMs	   = nBusyToneMinDurationMs1;      //最小持续时间
			  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationIn = nTone0BW;
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationOut = nTone0BW+10;   //if eque to ulDeviationIn,execute cmd will return wrong!
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinIn = -40;
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinOut = -40;

			  if(pwPara[1] != 0)
			  {
				  UserToneOpenCmd.ulFrequency1 			   = pwPara[1];
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationIn = nTone1BW;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationOut = nTone1BW+10;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinIn = -40;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinOut = -40;
			  }


			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
			  
			  /*
			  * Execute the command.
			  */
			  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
			  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
			  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
			  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			  if (cOCTVC1_RC_OK != ulResult)
			  {            
				  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
				  
				  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				  
				  goto ErrorHandling;
			  }
			  /*
			  * Swap the command response.
			  */
			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
			  g_AppCtx[octid].hUserTone[BUSY_TONE1] = UserToneOpenRsp.hUserTone;
			  //printf("hUserTone[BUSY_TONE] is %d\n",g_AppCtx[octid].hUserTone[BUSY_TONE]);
		  }
		  /************Create Busy Tone 1 End***************/
		  
		  /************Create Busy Tone 2 Start***************/
		  /*
		  * Prepare command data.
		  */
		  if (nBusyToneMinDurationMs2 != 0)
		  {
			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
			  UserToneOpenCmd.ulFrequency0 			   = pwPara[0];
			  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
			  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
			  UserToneOpenCmd.Detection.ulMinDurationMs	   = nBusyToneMinDurationMs2;      //最小持续时间
			  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationIn = nTone0BW;
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationOut = nTone0BW+10;   //if eque to ulDeviationIn,execute cmd will return wrong!
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinIn = -40;
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinOut = -40;

			  if(pwPara[1] != 0)
			  {
				  UserToneOpenCmd.ulFrequency1 			   = pwPara[1];
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationIn = nTone1BW;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationOut = nTone1BW+10;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinIn = -40;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinOut = -40;
			  }


			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
			  
			  /*
			  * Execute the command.
			  */
			  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
			  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
			  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
			  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			  if (cOCTVC1_RC_OK != ulResult)
			  {            
				  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
				  
				  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				  
				  goto ErrorHandling;
			  }
			  /*
			  * Swap the command response.
			  */
			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
			  g_AppCtx[octid].hUserTone[BUSY_TONE2] = UserToneOpenRsp.hUserTone;
			  //printf("hUserTone[BUSY_TONE] is %d\n",g_AppCtx[octid].hUserTone[BUSY_TONE]);
		  }
			  /************Create Busy Tone 2 End***************/

			  /************Create Busy Tone 3 Start***************/
			  /*
			  * Prepare command data.
			  */
		  if (nBusyToneMinDurationMs3 != 0)
		  {
			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
			  UserToneOpenCmd.ulFrequency0 			   = pwPara[0];
			  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
			  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
			  UserToneOpenCmd.Detection.ulMinDurationMs	   = nBusyToneMinDurationMs3;      //最小持续时间
			  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationIn = nTone0BW;
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationOut = nTone0BW+10;   //if eque to ulDeviationIn,execute cmd will return wrong!
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinIn = -40;
			  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinOut = -40;

			  if(pwPara[1] != 0)
			  {
				  UserToneOpenCmd.ulFrequency1 			   = pwPara[1];
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationIn = nTone1BW;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationOut = nTone1BW+10;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinIn = -40;
				  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinOut = -40;
			  }


			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
			  
			  /*
			  * Execute the command.
			  */
			  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
			  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
			  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
			  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			  if (cOCTVC1_RC_OK != ulResult)
			  {            
				  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
				  
				  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				  
				  goto ErrorHandling;
			  }
			  /*
			  * Swap the command response.
			  */
			  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
			  g_AppCtx[octid].hUserTone[BUSY_TONE3] = UserToneOpenRsp.hUserTone;
			  //printf("hUserTone[BUSY_TONE] is %d\n",g_AppCtx[octid].hUserTone[BUSY_TONE]);
		  }
		  /************Create Busy Tone 3 End***************/


		  /************Create EchoRing Tone Start***************/
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
		  UserToneOpenCmd.ulFrequency0 			   = pwPara[0];
		  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
		  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
		  UserToneOpenCmd.Detection.ulMinDurationMs	   = nEchoRingToneMinDurationMs;      //最小持续时间
		  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationIn = nTone0BW;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationOut = nTone0BW+10;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinIn = -40;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinOut = -40;

		  if(pwPara[1] != 0)
		  {
			  UserToneOpenCmd.ulFrequency1 			   = pwPara[1];
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationIn = nTone1BW;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationOut = nTone1BW+10;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinIn = -40;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinOut = -40;
		  }



		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
		  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
			  
			  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			  
			  goto ErrorHandling;
		  }
		  /*
		  * Swap the command response.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
		  g_AppCtx[octid].hUserTone[ECHO_RING_TONE] = UserToneOpenRsp.hUserTone;
		  //printf("hUserTone[ECHO_RING_TONE] is %d\n",g_AppCtx[octid].hUserTone[ECHO_RING_TONE]);
		  /************Create EchoRing Tone End***************/
		  
		  /************Create Dail Tone Start***************/
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
		  //UserToneOpenCmd.Header				   =  g_AppCtx[octid].hVocTerm;
		  UserToneOpenCmd.ulFrequency0 			   = pwPara[0];
		  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
		  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
		  //UserToneOpenCmd.Detection.ulMinDurationMs	   = nDialToneDurationMs;      //持续时间
		  UserToneOpenCmd.Detection.ulMinDurationMs	   = 1200;      //持续时间
		  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationIn = nTone0BW;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].ulDeviationOut = nTone0BW+10;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinIn = -40;
		  UserToneOpenCmd.Detection.aFrequencyFilter[0].lLevelMinOut = -40;

		  if(pwPara[1] != 0)
		  {
			  UserToneOpenCmd.ulFrequency1 			   = pwPara[1];
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationIn = nTone1BW;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].ulDeviationOut = nTone1BW+10;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinIn = -40;
			  UserToneOpenCmd.Detection.aFrequencyFilter[1].lLevelMinOut = -40;
		  }



		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
		  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
			  
			  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			  
			  goto ErrorHandling;
		  }
		  /*
		  * Swap the command response.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
		  g_AppCtx[octid].hUserTone[DIAL_TONE] = UserToneOpenRsp.hUserTone;
		  //printf("hUserTone[DIAL_TONE] is %d\n",g_AppCtx[octid].hUserTone[DIAL_TONE]);
		  /************Create Dail Tone End***************/
	} 
	return 0;
ErrorHandling:
// OCTCloseNetworkResources();
	return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStartToneDetect
  
	Description:    Start Tone Detect
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctCreatePlayTone(int octid, WORD *wDefaultPara)
{
	  //printf("Come into %s\n",__FUNCTION__);
	  /*************************************************************************\
	  * Activate detection of DTMF tones on the voice termination.
	  \*************************************************************************/
	  {
		  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD UserToneOpenCmd;
		  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP UserToneOpenRsp;
		  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		  tOCT_UINT32                                        ulResult;
		  tOCT_UINT32 ulFrequency0;
		  tOCT_UINT32 ulFrequency1;

		  if (octid == 0)
		  {//TDM侧提供回铃音的频率设置
		  	  ulFrequency0 = wDefaultPara[15];
		  	  ulFrequency1 = wDefaultPara[16];
		  }
		  else
		  {//IP侧提供回铃音的频率设置
		  	  ulFrequency0 = wDefaultPara[17];
		  	  ulFrequency1 = wDefaultPara[18];
		  }
	
		  debug_print(LOG_INFO,"OCT[%d] send RingBack Tone, Frequency0:%d, Frequency1:%d \n", octid, ulFrequency0, ulFrequency1);
		  
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
		  UserToneOpenCmd.ulFrequency0 			   = ulFrequency0;
		  UserToneOpenCmd.ulFrequency1			   = ulFrequency1;


		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);

		  
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
		  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
		  
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
			  
			  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			  
			  goto ErrorHandling;
		  }
		  /*
		  * Swap the command response.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
		  g_AppCtx[octid].hPlayTone = UserToneOpenRsp.hUserTone;
	} 
	return 0;
ErrorHandling:
	return -1;
}

void OctCloseUserTone(tOCTVC1_HANDLE_OBJECT hUserTone, int octid)
{
	  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD UserToneCloseCmd;
	  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_RSP UserToneCloseRsp;
	  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	  tOCT_UINT32                                        ulResult;
	  
	  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD_DEF(&UserToneCloseCmd);
	  UserToneCloseCmd.hUserTone 			   = hUserTone;

	
	  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD_SWAP(&UserToneCloseCmd);
	  
	  /*
	  * Execute the command.
	  */
	  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	  CmdExecuteParms.pCmd           = &UserToneCloseCmd;
	  CmdExecuteParms.pRsp           = &UserToneCloseRsp;
	  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneCloseRsp);
	  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {            
		  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE failed, rc = 0x%08x\n", ulResult);
		  
		  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		  
	  }
	  /*
	  * Swap the command response.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_RSP_SWAP(&UserToneCloseRsp);

	  //printf("%s free user tone %d\n",__FUNCTION__,hUserTone);
}

void CloseUserTone(int octid)
{
	int i;
	tOCTVC1_HANDLE_OBJECT hUserTone;
	for(i=1; i<4; i++)
	{
		hUserTone = g_AppCtx[octid].hUserTone[i];
		OctCloseUserTone(hUserTone,octid);
	}
	OctCloseUserTone(g_AppCtx[octid].hPlayTone,octid);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStartToneDetect
  
  Description:    Start Tone Detect
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
//int OctStartToneDetect(WORD wBCh)
int OctStartToneDetect(PBCH_INFO pCh)
{
	  int i;
	  /*************************************************************************\
	  * Activate detection of DTMF tones on the voice termination.
	  \*************************************************************************/
	  {
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD TermStartToneDetectorCmd;
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP TermStartToneDetectorRsp;
		  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		  tOCTVC1_PKT_API_CMD_SEND_PARMS					CmdSendParms;
		  tOCT_UINT32                                        ulResult;
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_DEF(&TermStartToneDetectorCmd);
		  TermStartToneDetectorCmd.Header.ulUserInfo = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;
		  TermStartToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;        
		  if(pCh->nBId == TDM_BOARD_ID)
		  {
		  	TermStartToneDetectorCmd.ulNumToneEntry            = 7;
		  }
		  else
		  {
		  	TermStartToneDetectorCmd.ulNumToneEntry      = 2;
		  }
		  
		  TermStartToneDetectorCmd.aToneEntry[0].ulToneType  = cOCTVC1_TONE_ID_ENUM_GROUP_G168;
		  TermStartToneDetectorCmd.aToneEntry[0].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;

		  TermStartToneDetectorCmd.aToneEntry[1].ulToneType  = cOCTVC1_TONE_ID_ENUM_TYPE_V21_FLAGS;
		  TermStartToneDetectorCmd.aToneEntry[1].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;


		  if(pCh->nBId == TDM_BOARD_ID)
		  {
		  		TermStartToneDetectorCmd.aToneEntry[2].ulToneType  = cOCTVC1_TONE_ID_ENUM_GROUP_DTMF;
		  		TermStartToneDetectorCmd.aToneEntry[2].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT;

		  		//add busy tone detect
		  		TermStartToneDetectorCmd.aToneEntry[3].ulToneType = g_AppCtx[pCh->octid].hUserTone[BUSY_TONE];
		  		TermStartToneDetectorCmd.aToneEntry[3].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;

		  		TermStartToneDetectorCmd.aToneEntry[4].ulToneType = g_AppCtx[pCh->octid].hUserTone[BUSY_TONE1];
				TermStartToneDetectorCmd.aToneEntry[4].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;

				TermStartToneDetectorCmd.aToneEntry[5].ulToneType = g_AppCtx[pCh->octid].hUserTone[BUSY_TONE2];
				TermStartToneDetectorCmd.aToneEntry[5].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;

				TermStartToneDetectorCmd.aToneEntry[6].ulToneType = g_AppCtx[pCh->octid].hUserTone[BUSY_TONE3];
				TermStartToneDetectorCmd.aToneEntry[6].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;
		  }
		  //printf("hello %x\n", g_AppCtx[pCh->octid].hUserTone[BUSY_TONE]);

		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_SWAP(&TermStartToneDetectorCmd);
#ifndef FAST_OCT
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &TermStartToneDetectorCmd;
		  CmdExecuteParms.pRsp           = &TermStartToneDetectorRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(TermStartToneDetectorRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
		  /*
		  * Send the command.
		  */
		  mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		  CmdSendParms.pCmd = &TermStartToneDetectorCmd;
		  ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdSendParms);
#endif
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
			  
			  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			  
			  goto ErrorHandling;
		  }
		  
	  }
	  pCh->uNoVocCnt = 0;
	  pCh->dwIntCnt = pCh->pB->dwIntCount;
	  pCh->bDetectFaxTone = FALSE;
	  if (g_nInitBoard == OCT_BOARD_NUM)
	  {
		  debug_print(LOG_INFO, "In OCT: chid=%04d Start Tone Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  }
	
	  return 0;
ErrorHandling:
	  return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStartDtmfDetect
  
  Description:    Start dtmf Detect
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStartDtmfDetect(PBCH_INFO pCh)
{
	  int i;
	  /*************************************************************************\
	  * Activate detection of DTMF tones on the voice termination.
	  \*************************************************************************/
	  {
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD TermStartToneDetectorCmd;
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP TermStartToneDetectorRsp;
		  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		  tOCT_UINT32                                        ulResult;
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_DEF(&TermStartToneDetectorCmd);
		  TermStartToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;        
		  TermStartToneDetectorCmd.ulNumToneEntry            = 1;	
		  
		  TermStartToneDetectorCmd.aToneEntry[0].ulToneType  = cOCTVC1_TONE_ID_ENUM_GROUP_DTMF;
		  TermStartToneDetectorCmd.aToneEntry[0].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT;

		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_SWAP(&TermStartToneDetectorCmd);
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &TermStartToneDetectorCmd;
		  CmdExecuteParms.pRsp           = &TermStartToneDetectorRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(TermStartToneDetectorRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_ERR,"Error: OctStartDtmfDetect cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
			  debug_print(LOG_ERR,"OctStartDtmfDetect (%s)\n\n", octvc1_rc2string(ulResult));
			  goto ErrorHandling;
		  }
		  
	  }
	  pCh->uNoVocCnt = 0;
	  //pCh->dwIntCnt = pCh->pB->dwIntCount;
	  pCh->bDetectFaxTone = FALSE;
	  debug_print(LOG_INFO, "In OCT: chid=%04d Start Dtmf Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  return 0;
ErrorHandling:
	  return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStartFR2Detect
  
  Description:    Start FR2 Detect
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStartFR2Detect(PBCH_INFO pCh)
{
	  int i;
	  /*************************************************************************\
	  * Activate detection of DTMF tones on the voice termination.
	  \*************************************************************************/
	  {
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD TermStartToneDetectorCmd;
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP TermStartToneDetectorRsp;
		  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		  tOCT_UINT32                                        ulResult;
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_DEF(&TermStartToneDetectorCmd);
		  TermStartToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;        
		  TermStartToneDetectorCmd.ulNumToneEntry            = 1; 

		  TermStartToneDetectorCmd.aToneEntry[0].ulToneType  = cOCTVC1_TONE_ID_ENUM_GROUP_MF_FR2;
		  TermStartToneDetectorCmd.aToneEntry[0].ulEventMask = (cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT |
                                                              cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP);



		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_SWAP(&TermStartToneDetectorCmd);
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &TermStartToneDetectorCmd;
		  CmdExecuteParms.pRsp           = &TermStartToneDetectorRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(TermStartToneDetectorRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_ERR,"Error: OctStartFR2Detect cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID failed, rc = 0x%08x bid=%d ch=%d\n", ulResult,pCh->nBId,pCh->wBCh);
			  debug_print(LOG_ERR,"OctStartFR2Detect (%s)\n\n", octvc1_rc2string(ulResult));
			  goto ErrorHandling;
		  }
		  
	  }
	  pCh->uNoVocCnt = 0;
	  //pCh->dwIntCnt = pCh->pB->dwIntCount;
	  pCh->bDetectFaxTone = FALSE;
	  debug_print(LOG_INFO, "In OCT: chid=%04d Start FR2 Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  return 0;
ErrorHandling:
	  return -1;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

  Function:       OctStartBR2Detect
  
  Description:    Start BR2 Detect
	
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStartBR2Detect(PBCH_INFO pCh)
{
	  int i;
	  /*************************************************************************\
	  * Activate detection of DTMF tones on the voice termination.
	  \*************************************************************************/
	  {
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD TermStartToneDetectorCmd;
		  tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP TermStartToneDetectorRsp;
		  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		  tOCT_UINT32                                        ulResult;
		  /*
		  * Prepare command data.
		  */
		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_DEF(&TermStartToneDetectorCmd);
		  TermStartToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;        
		  TermStartToneDetectorCmd.ulNumToneEntry            = 1;

		  TermStartToneDetectorCmd.aToneEntry[0].ulToneType  = cOCTVC1_TONE_ID_ENUM_GROUP_MF_BR2;
		  TermStartToneDetectorCmd.aToneEntry[0].ulEventMask = (cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT |
                                                              cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP);



		  mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_SWAP(&TermStartToneDetectorCmd);
		  
		  /*
		  * Execute the command.
		  */
		  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		  CmdExecuteParms.pCmd           = &TermStartToneDetectorCmd;
		  CmdExecuteParms.pRsp           = &TermStartToneDetectorRsp;
		  CmdExecuteParms.ulMaxRspLength = sizeof(TermStartToneDetectorRsp);
		  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		  if (cOCTVC1_RC_OK != ulResult)
		  {            
			  debug_print(LOG_ERR,"Error: OctStartBR2Detect cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID2 failed, rc = 0x%08x\n", ulResult);
			  debug_print(LOG_ERR,"OctStartBR2Detect (%s)\n\n", octvc1_rc2string(ulResult));
			  goto ErrorHandling;
		  }
		  
	  }
	  pCh->uNoVocCnt = 0;
	  //pCh->dwIntCnt = pCh->pB->dwIntCount;
	  pCh->bDetectFaxTone = FALSE;
	  debug_print(LOG_INFO, "In OCT: chid=%04d Start BR2 Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  return 0;
ErrorHandling:
	  return -1;
}
	  
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
	  
	Function:       OctStopToneDetect
	
	Description:    Stop Tone Detect
		  
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
//int OctStopToneDetect(WORD wBCh)
int OctStopToneDetect(PBCH_INFO pCh)
{
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD TermStopToneDetectorCmd;
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_RSP TermStopToneDetectorRsp;
	  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	  tOCT_UINT32                                        ulResult;
	  
	  /*
	  * Prepare command data.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_DEF(&TermStopToneDetectorCmd);
	  TermStopToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;         //这里要改
	  TermStopToneDetectorCmd.ulDisableAllFlag          = cOCT_TRUE;        //Disable all tones on the associated termination. 
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_SWAP(&TermStopToneDetectorCmd);
	  
	  /*
	  * Execute the command.
	  */
	  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	  CmdExecuteParms.pCmd           = &TermStopToneDetectorCmd;
	  CmdExecuteParms.pRsp           = &TermStopToneDetectorRsp;
	  CmdExecuteParms.ulMaxRspLength = sizeof(TermStopToneDetectorRsp);
	  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {            
		  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
		  
		  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		  
		  goto ErrorHandling;
	  }
	  pCh->ucDetectionState = 0;
	debug_print(LOG_INFO,"In OCT: chid=%04d Stop Tone Detect\n",pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	
	  return 0;
ErrorHandling:
	  return -1;
	  
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
	  
	Function:       OctStopToneDetect
	
	Description:    Stop Tone Detect
		  
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStopDtmfDetect(PBCH_INFO pCh)
{
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD TermStopToneDetectorCmd;
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_RSP TermStopToneDetectorRsp;
	  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	  tOCT_UINT32                                        ulResult;
	  
	  /*
	  * Prepare command data.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_DEF(&TermStopToneDetectorCmd);
	  TermStopToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;         //这里要改
	  TermStopToneDetectorCmd.ulNumToneType             = 1;
	  TermStopToneDetectorCmd.aulToneType[0]  = cOCTVC1_TONE_ID_ENUM_GROUP_DTMF;

	  //TermStopToneDetectorCmd.ulDisableAllFlag          = cOCT_TRUE;        //Disable all tones on the associated termination. 
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_SWAP(&TermStopToneDetectorCmd);
	  
	  /*
	  * Execute the command.
	  */
	  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	  CmdExecuteParms.pCmd           = &TermStopToneDetectorCmd;
	  CmdExecuteParms.pRsp           = &TermStopToneDetectorRsp;
	  CmdExecuteParms.ulMaxRspLength = sizeof(TermStopToneDetectorRsp);
	  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {
		  debug_print(LOG_ERR,"Error: OctStopDtmfDetect cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
		  debug_print(LOG_ERR,"(%s)\n\n", octvc1_rc2string(ulResult));
		  goto ErrorHandling;
	  }
	  debug_print(LOG_INFO, "In OCT: chid=%04d Stop Dtmf Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  return 0;
ErrorHandling:
	  return -1;
	  
}

int OctStopFR2Detect(PBCH_INFO pCh)
{
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD TermStopToneDetectorCmd;
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_RSP TermStopToneDetectorRsp;
	  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	  tOCT_UINT32                                        ulResult;
	  
	  /*
	  * Prepare command data.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_DEF(&TermStopToneDetectorCmd);
	  TermStopToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;         //这里要改
	  TermStopToneDetectorCmd.ulNumToneType             = 1;
	  TermStopToneDetectorCmd.aulToneType[0]  = cOCTVC1_TONE_ID_ENUM_GROUP_MF_FR2;

	  //TermStopToneDetectorCmd.ulDisableAllFlag          = cOCT_TRUE;        //Disable all tones on the associated termination. 
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_SWAP(&TermStopToneDetectorCmd);
	  
	  /*
	  * Execute the command.
	  */
	  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	  CmdExecuteParms.pCmd           = &TermStopToneDetectorCmd;
	  CmdExecuteParms.pRsp           = &TermStopToneDetectorRsp;
	  CmdExecuteParms.ulMaxRspLength = sizeof(TermStopToneDetectorRsp);
	  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {            
		  debug_print(LOG_ERR,"Error: OctStopFR2Detect cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
		  debug_print(LOG_ERR,"(%s)\n\n", octvc1_rc2string(ulResult));
		  goto ErrorHandling;
	  }
	  debug_print(LOG_INFO, "In OCT: chid=$04d Stop FR2 Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  return 0;
ErrorHandling:
	  return -1;
	  
}

int OctStopBR2Detect(PBCH_INFO pCh)
{
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD TermStopToneDetectorCmd;
	  tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_RSP TermStopToneDetectorRsp;
	  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	  tOCT_UINT32                                        ulResult;
	  
	  /*
	  * Prepare command data.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_DEF(&TermStopToneDetectorCmd);
	  TermStopToneDetectorCmd.hTerm                     = /*pCh->hVocTermTDM*/pCh->hVocTerm;         //这里要改
	  TermStopToneDetectorCmd.ulNumToneType             = 1;
	  TermStopToneDetectorCmd.aulToneType[0]  = cOCTVC1_TONE_ID_ENUM_GROUP_MF_BR2;

	  //TermStopToneDetectorCmd.ulDisableAllFlag          = cOCT_TRUE;        //Disable all tones on the associated termination. 
	  mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_SWAP(&TermStopToneDetectorCmd);
	  
	  /*
	  * Execute the command.
	  */
	  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	  CmdExecuteParms.pCmd           = &TermStopToneDetectorCmd;
	  CmdExecuteParms.pRsp           = &TermStopToneDetectorRsp;
	  CmdExecuteParms.ulMaxRspLength = sizeof(TermStopToneDetectorRsp);
	  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {            
		  debug_print(LOG_ERR,"Error: OctStopBR2Detect cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
		  debug_print(LOG_ERR,"OctStopBR2Detect (%s)\n\n", octvc1_rc2string(ulResult));
		  goto ErrorHandling;
	  }
	  debug_print(LOG_INFO, "In OCT: chid=%04d Stop BR2 Detect\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	  return 0;
ErrorHandling:
	  return -1;
	  
}
#if 0 
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctGenerateTone

Description:    Generate Tone according the parameter
  
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
unsigned int OctGenerateTone(unsigned short wF1, unsigned short wF2,int octid)
{
	  /*************************************************************************\
	  * Create a USER_TONE before Tone 
	  \*************************************************************************/
	  //printf("In %s: wF1 = %d, wF2 = %d\n",__FUNCTION__,wF1,wF2);
	  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD UserToneOpenCmd;
	  tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP UserToneOpenRsp;
	  tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
	  tOCT_UINT32                                        ulResult;
	  
	  /*
	  * Prepare command data.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(&UserToneOpenCmd);
	  UserToneOpenCmd.ulFrequency0 			   = wF1;
	  UserToneOpenCmd.ulFrequency1 			   = wF2;
	  UserToneOpenCmd.Detection.ulPositiveTwist	   = 5;
	  UserToneOpenCmd.Detection.ulNegativeTwist	   = 9;
	  UserToneOpenCmd.Detection.ulMinDurationMs	   = 300;      //最小持续时间
	  UserToneOpenCmd.Detection.ulMaxInterruptionMs	   = 20;      //最大间隔时间
	  //UserToneOpenCmd.Playout.lTwist	   		   = -24;
	  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_SWAP(&UserToneOpenCmd);
	  
	  /*
	  * Execute the command.
	  */
	  mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	  CmdExecuteParms.pCmd           = &UserToneOpenCmd;
	  CmdExecuteParms.pRsp           = &UserToneOpenRsp;
	  CmdExecuteParms.ulMaxRspLength = sizeof(UserToneOpenRsp);
	  ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {            
		  debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN failed, rc = 0x%08x\n", ulResult);
	    	  
		  debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	          
		  goto ErrorHandling;
	  }
	  
	  /*
	  * Swap the command response.
	  */
	  mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP_SWAP(&UserToneOpenRsp);
	  
	  return UserToneOpenRsp.hUserTone;
ErrorHandling:
//	  OCTCloseNetworkResources();
		  return 0;
		  
}
#endif

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 * Function:       OctStartRcvFSK
 *
 * Description:    Start Receive FSK.
 *
 * \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStartRcvFSK(PBCH_INFO pCh)
{
        tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD TermStartFskDetectorCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_RSP TermStartFskDetectorRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD_DEF(&TermStartFskDetectorCmd);
        TermStartFskDetectorCmd.hTerm                     = pCh->hVocTerm;
        //TermStartFskDetectorCmd.ulDisplayServiceDetectionType = cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_GR30;
        TermStartFskDetectorCmd.ulDisplayServiceDetectionType = g_AppCfg.ulFskMode;
        TermStartFskDetectorCmd.ulEventMask = cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK_FSK;
        //TermStartFskDetectorCmd.ulDeactivationTimer = 10000;
        TermStartFskDetectorCmd.ulDeactivationTimer = 0;
        mOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD_SWAP(&TermStartFskDetectorCmd);

        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermStartFskDetectorCmd;
        CmdExecuteParms.pRsp           = &TermStartFskDetectorRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermStartFskDetectorRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            return -1;
        }
		debug_print(LOG_INFO, "In OCT: chid=%04d Start Receive CallerID\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	
        return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 * Function:       OctStartRcvFSK
 *
 * Description:    Start Receive FSK.
 *
 * \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStopRcvFSK(PBCH_INFO pCh)
{
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD TermStopFskDetectorCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_RSP TermStopFskDetectorRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD_DEF(&TermStopFskDetectorCmd);
        TermStopFskDetectorCmd.hTerm                     = pCh->hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD_SWAP(&TermStopFskDetectorCmd);

        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermStopFskDetectorCmd;
        CmdExecuteParms.pRsp           = &TermStopFskDetectorRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermStopFskDetectorRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            return -1;
        }
		debug_print(LOG_INFO, "In OCT: chid=%04d Stop Receive CallerID\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	
        return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctStartSendFSK

Description:    Send FSK.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStartSendFSK(PBCH_INFO pCh)
{
	int i;
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD  TermStartFskCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_RSP  TermStartFskRsp;

        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD_DEF( &TermStartFskCmd );
	TermStartFskCmd.hTerm		     = pCh->hVocTerm;
	TermStartFskCmd.ulDisplayServiceType = cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_GR30;
	TermStartFskCmd.ulMessageType 	     = 0x04;
	TermStartFskCmd.ulMessageLength      = 8 + pCh->nFskLen;  //date+time+callerID
	TermStartFskCmd.ulNumMarkBits	     = 180;
	TermStartFskCmd.ulTransmitSeizureSignalFlag = cOCT_TRUE;
//	TermStartFskCmd.ulPreTransmitDelayMs = 500;
	TermStartFskCmd.lEnergyLevel 	     = -2;
	TermStartFskCmd.ulGenerateEndEventFlag = cOCT_FALSE;
	TermStartFskCmd.ulGenerateDtasFlag  = cOCT_FALSE;
	//Date and Time 
	TermStartFskCmd.abyMessage[0]	     = '0';
	TermStartFskCmd.abyMessage[1]	     = '5';
	TermStartFskCmd.abyMessage[2]	     = '1';
	TermStartFskCmd.abyMessage[3]	     = '0';
	TermStartFskCmd.abyMessage[4]	     = '1';
	TermStartFskCmd.abyMessage[5]	     = '7';
	TermStartFskCmd.abyMessage[6]	     = '1';
	TermStartFskCmd.abyMessage[7]	     = '1';
	//CallerID
	for(i=0; i<pCh->nFskLen; i++)
		TermStartFskCmd.abyMessage[8+i]	     = pCh->pwFskData[i];
        mOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD_SWAP(&TermStartFskCmd);

        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermStartFskCmd;
        CmdExecuteParms.pRsp           = &TermStartFskRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermStartFskRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        { 
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_FSK failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
	free(pCh->pwFskData);
	pCh->pwFskData = NULL;
	debug_print(LOG_INFO, "In OCT: chid=%04d Start Send CallerID\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	
	return 0;
ErrorHandling:
    return -1;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctStopSendFSK

Description:    Stop send FSK.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int OctStopSendFSK(PBCH_INFO pCh)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD  TermStopFskCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_RSP  TermStopFskRsp;

        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;
        
	mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD_DEF( &TermStopFskCmd );
	TermStopFskCmd.hTerm		     = pCh->hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD_SWAP(&TermStopFskCmd);

        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermStopFskCmd;
        CmdExecuteParms.pRsp           = &TermStopFskRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermStopFskRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        { 
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_FSK failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            return -1;
	}
		debug_print(LOG_INFO, "In OCT: chid=%04d Stop Send CallerID\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
	
	return 0;
}
 
	 
int InitOctInstance(tPOCTVOC_PKT_API_INFO pApiInfo,char* szHostMAC)
{
	  tOCTVC1_PKT_API_INST_GET_SIZE_PARMS InstGetSizeParms;
	  tOCTVC1_PKT_API_INST_INIT_PARMS     InstInitParms;
	  tOCT_UINT32                         ulResult;
	  tOCT_UINT16                         usTime;
	  

	  memcpy(byHostMac,szHostMAC,6);
	  
	  usTime = (tOCT_UINT16)OctOsalGetTimeMs( NULL );
	  mOCTVC1_PKT_API_INST_GET_SIZE_PARMS_DEF(&InstGetSizeParms);
	  InstGetSizeParms.pInitParms = &InstInitParms;
	  
	  mOCTVC1_PKT_API_INST_INIT_PARMS_DEF(&InstInitParms);
	  InstInitParms.ulMaxConnection = 1;
	  InstInitParms.ulMaxSession    = 1;
	  InstInitParms.ulMaxSyncCmd    = 200;
	  InstInitParms.ulMaxPendingRsp = 1280;
	  InstInitParms.ulMaxPendingEvt = 1280;
	  InstInitParms.ulMaxPendingData = 1280;
	  InstInitParms.ulMaxRetry      = 20;
	  InstInitParms.usSessionInstanceStart = usTime;
	  memcpy(InstInitParms.abyLocalMac,szHostMAC,6);
	  
	  ulResult = OctVc1PktApiInstGetSize(&InstGetSizeParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {
		  debug_print(LOG_INFO,"InitOctInstance fail at  OctVc1PktApiInstGetSize\n");
		  
		  goto ErrorHandling;
	  }
	  
	  //printf("%s InstGetSizeParms.ulRequiredSize is %d\n",__FUNCTION__,InstGetSizeParms.ulRequiredSize);
	  pApiInfo->pPktApiInst = (tPOCTVC1_PKT_API_INST)malloc(InstGetSizeParms.ulRequiredSize);	
	  if (NULL == pApiInfo->pPktApiInst)
	  {
		  debug_print(LOG_INFO,"InitOctInstance at malloc pPktApiInst\n");
		  
		  return cOCTVC1_PKT_API_RC_OS_ERROR;
	  }
	  
	  ulResult = OctVc1PktApiInstInit(pApiInfo->pPktApiInst, &InstInitParms);
	  if (cOCTVC1_RC_OK != ulResult)
	  {
		  debug_print(LOG_INFO,"InitOctInstance fail at OctVc1PktApiInstInit\n");
		  
		  goto ErrorHandling;
	  }
	  return cOCTVC1_RC_OK;
	  
ErrorHandling:
		  if (pApiInfo->pPktApiInst)
		  {
			  free(pApiInfo->pPktApiInst);
			  pApiInfo->pPktApiInst = NULL;
		  }
		  
		  return ulResult;
}
#if 0	  
int GetOctMac(tPOCTVOC_PKT_API_INFO f_pPktApiInfo,char* f_abyRemoteMacAddr,int octid)
{
	  		  
	  tOCTVC1_PKT_API_INST_DISCOVER_DEV_PARMS InstDiscoverDevParms = { 0 };
	  tOCT_UINT32                             ulDeviceIdx;
	  tOCT_UINT32                             ulSelectedDevIndex;
	  tPOCTVC1_PKT_API_DEV_INFO               pSelectedDevInfo = NULL;
	  tOCTVOCSAMPLES_DEV_PORT_INFO            DevPortInfo = { { 0 } };
	  tOCT_UINT32                             ulPortIndex;
	  tOCT_UINT32                             ulSelectedPortIndex = 0;
	  int 					  i; 
	  /*
	  * Discover the Vocallo devices reachable through the specified instance.
	  */
	  for(i=0; i< 20; i++){
		  mOCTVC1_PKT_API_INST_DISCOVER_DEV_PARMS_DEF(&InstDiscoverDevParms);
		  InstDiscoverDevParms.ulTimeoutMs = 2000;
		  OctVc1PktApiInstDiscoverDev(f_pPktApiInfo->pPktApiInst, &InstDiscoverDevParms);
		  if (0 == InstDiscoverDevParms.ulDeviceCnt){
			  printf("In OCT: try the %dth no Vocallo device found\n\n",i);
			  debug_print(LOG_INFO,"In OCT: try the %dth no Vocallo device found\n\n",i);
			  
		  }else{
		  	  break;
		  }
		  sleep(1);
	  }
	  if(20 == i)
		  return cOCTVC1_PKT_API_RC_TRANSPORT_ERROR;
		  
	  if (1 < InstDiscoverDevParms.ulDeviceCnt)
	  {
		  /*
		  * List all Vocallo devices.
		  */
		  printf("In OCT: Vocallo devices:\n");
		  for (ulDeviceIdx = 0; ulDeviceIdx < InstDiscoverDevParms.ulDeviceCnt; ulDeviceIdx++)
		  {
			  tPOCTVC1_PKT_API_DEV_INFO pDevInfo = &InstDiscoverDevParms.aDeviceInfo[ulDeviceIdx];
			  
			  printf(" [%u]: Vocallo %u\n", ulDeviceIdx, ulDeviceIdx + 1);
			  for (ulPortIndex = 0; ulPortIndex < pDevInfo->ulPortCnt; ulPortIndex++)
			  {
				  if (cOCTVC1_PKT_API_DEV_PORT_TYPE_ETH == pDevInfo->aPortInfo[ulPortIndex].ulPortType)
				  {
					  if (pDevInfo->aPortInfo[ulPortIndex].fReachable)
					  {
						  char szMacAddr[18];
						  
						  OctVocSamplesMacAddr2Str(szMacAddr, pDevInfo->aPortInfo[ulPortIndex].Type.Eth.abyMacAddr);
						  printf("  Port %u: %s\n", pDevInfo->aPortInfo[ulPortIndex].Type.Eth.ulPortId, szMacAddr);
					  }
				  }
			  }
		  }
		  
		  /*
		  * Prompt the user to select a Vocallo device.
		  */
		  while (cOCT_TRUE)
		  {
			  char szChoice[80];
			  
			  printf("Select a device [default: 0]: ");
			  fgets(szChoice, 80, stdin);
			  
			  ulSelectedDevIndex = atoi(szChoice);
			  if (ulSelectedDevIndex < ulDeviceIdx)
			  {
				  break;
			  }
		  }
		  fputc('\n', stdout);
	  }
	  else
	  {
	  /*
	  * Only one Vocallo device is present.
		  */
		  ulSelectedDevIndex = 0;
	  }
	  pSelectedDevInfo = &InstDiscoverDevParms.aDeviceInfo[ulSelectedDevIndex];
	  
	  /*
	  * Retrieve the port information of the selected device.
	  */
	  for (ulPortIndex = 0; ulPortIndex < pSelectedDevInfo->ulPortCnt; ulPortIndex++)
	  {
		  if (cOCTVC1_PKT_API_DEV_PORT_TYPE_ETH == pSelectedDevInfo->aPortInfo[ulPortIndex].ulPortType)
		  {
			  if (0 == pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.ulPortId)
			  {
				  /* Ethernet port 0. */
				  memcpy(DevPortInfo.abyPort0MacAddr, pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.abyMacAddr, 6);
				  DevPortInfo.fIsPort0Reachable = pSelectedDevInfo->aPortInfo[ulPortIndex].fReachable;
			  }
			  else if (1 == pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.ulPortId)
			  {
				  /* Ethernet port 1. */
				  memcpy(DevPortInfo.abyPort1MacAddr, pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.abyMacAddr, 6);
				  DevPortInfo.fIsPort1Reachable = pSelectedDevInfo->aPortInfo[ulPortIndex].fReachable;
			  }
		  }
	  }
	  
	  if (DevPortInfo.fIsPort0Reachable && DevPortInfo.fIsPort1Reachable)
	  {
		  char szMacAddr[18];
		  
		  /*
		  * List all reachable ports.
		  */
		  printf("Two reachable ports were found:\n");
		  OctVocSamplesMacAddr2Str(szMacAddr, DevPortInfo.abyPort0MacAddr);
		  printf(" [0]: Port 0: %s\n", szMacAddr);
		  OctVocSamplesMacAddr2Str(szMacAddr, DevPortInfo.abyPort1MacAddr);
		  printf(" [1]: Port 1: %s\n", szMacAddr);
		  
		  /*
		  * Prompt the user to select a port.
		  */
		  while (cOCT_TRUE)
		  {
			  char szChoice[80];
			  
			  printf("Select a port [default: 0]: ");
			  fgets(szChoice, 80, stdin);
			  
			  ulSelectedPortIndex = atoi(szChoice);
			  if (ulSelectedPortIndex < 2)
			  {
				  break;
			  }
		  }
		  fputc('\n', stdout);
	  }
	  else if (DevPortInfo.fIsPort0Reachable)
	  {
	  /*
	  * Only Ethernet port 0 is reachable.
		  */
		  ulSelectedPortIndex = 0;
	  }
	  else if (DevPortInfo.fIsPort1Reachable)
	  {
	  /*
	  * Only Ethernet port 1 is reachable.
		  */
		  ulSelectedPortIndex = 1;
	  }
	  
	  /*
	  * Return the selected port's MAC address.
	  */
	  if (0 == ulSelectedPortIndex)
	  {
		  memcpy(f_abyRemoteMacAddr, DevPortInfo.abyPort0MacAddr, 6);
		  f_pPktApiInfo->ulPktApiCnctPortIdx = 0;
	  }
	  else
	  {
		  memcpy(f_abyRemoteMacAddr, DevPortInfo.abyPort1MacAddr, 6);
		  f_pPktApiInfo->ulPktApiCnctPortIdx = 1;
	  }
	  
	  return cOCTVC1_RC_OK;
}
#endif
int InitOctConnection(tPOCTVOC_PKT_API_INFO pApiInfo,int octid)
{
	tOCT_UINT32 nRtn;
	tOCTVC1_PKT_API_CNCT_OPEN_PARMS CnctOpenParms;
#if !defined(MARVELL_LINUX) || defined(MARVELL_A9_LINUX) || defined(SR120)
	pApiInfo->ulPktApiCnctPortIdx = 0;	//alaways port 0
#else
	pApiInfo->ulPktApiCnctPortIdx = 1;	//alaways port 1
#endif	
    mOCTVC1_PKT_API_CNCT_OPEN_PARMS_DEF(&CnctOpenParms);
    memcpy(CnctOpenParms.abyRemoteMac, (char*)byOctMac[octid], 6);
	if (pApiInfo->pPktApiInst != NULL)
	{
		nRtn = OctVc1PktApiCnctOpen(pApiInfo->pPktApiInst, &CnctOpenParms);
		if (cOCTVC1_RC_OK != nRtn)
		{
			debug_print(LOG_INFO,"InitOctConnection fail at OctVc1PktApiCnctOpen\n");
			
			goto ErrorHandling;
		}
		pApiInfo->pPktApiCnct = CnctOpenParms.pConnection;
		return cOCTVC1_RC_OK;
	}
	else
	{
		return cOCTVC1_PKT_API_RC_OS_ERROR;	
	}
ErrorHandling:
    return nRtn;
}

int InitOctSession(tPOCTVOC_PKT_API_INFO pApiInfo)
{
	tOCT_UINT32 ulResult;
	tOCTVC1_PKT_API_SESS_OPEN_PARMS SessOpenParms;
	mOCTVC1_PKT_API_SESS_OPEN_PARMS_DEF(&SessOpenParms);
    SessOpenParms.ulControlProcessFifoId = cOCTVC1_FIFO_ID_MGW_CONTROL;

    ulResult = OctVc1PktApiSessOpen(pApiInfo->pPktApiCnct, &SessOpenParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
		debug_print(LOG_INFO,"InitOctSession fail at OctVc1PktApiSessOpen\n");
		
        return ulResult;
    }
    pApiInfo->pPktApiSess = SessOpenParms.pSession;

    return cOCTVC1_RC_OK;
}

//int OCTInitApplication(/*char* szHostMAC*/)
int OCTInitApplication(int octid)
{
    g_AppCtx[octid].hPcapFile               = NULL;
    g_AppCtx[octid].ulBufferSize = 1024*1024*10;    /* 1 Mo  靠靠*/
    tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD ModuleGetVersionCmd;
    tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_RSP ModuleGetVersionRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
	//	tPOCTVOC_PKT_API_INFO f_pPktApiSess = g_AppCtx[octid].PktApiInfo.pPktApiSess;
    tOCT_UINT32 ulResult;
    int i;
    unsigned char szHostMAC[6] ={0x00,0x00,0x00,0x00,0x00,0x00};

    ulResult = OctVocSelectLocalMacAddr(szHostMAC);	//获取主机MAC地址
    if(ulResult != cOCTVC1_RC_OK)
    {
		debug_print(LOG_INFO,"In OCT: OCTInitApplication faile at lone %d \n",__LINE__);
		
		goto ErrorHandling;
    }
	
    g_AppCtx[octid].ahEthLinks[0].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    g_AppCtx[octid].ahEthLinks[1].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    
    g_AppCtx[octid].hVocalloHost.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
	
	
	if( ((ulResult = InitOctInstance(&g_AppCtx[octid].PktApiInfo,szHostMAC)) != cOCTVC1_RC_OK) ||
		((ulResult = InitOctConnection(&g_AppCtx[octid].PktApiInfo,octid)) != cOCTVC1_RC_OK) ||
		((ulResult = InitOctSession(&g_AppCtx[octid].PktApiInfo)) != cOCTVC1_RC_OK)
		)
		goto ErrorHandling;
	
//	if (g_AppCfg.ulVocalloHostEthPortB != g_AppCtx[octid].PktApiInfo.ulPktApiCnctPortIdx)
//    {
//        printf("Updating Vocallo host Ethernet port configuration to %u\n\n", g_AppCtx[octid].PktApiInfo.ulPktApiCnctPortIdx);
        g_AppCtx[octid].ulVocalloHostEthPort = g_AppCtx[octid].PktApiInfo.ulPktApiCnctPortIdx;
//    }
		/*
		* Prepare command data.
	*/
    mOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD_DEF(&ModuleGetVersionCmd);
    mOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD_SWAP(&ModuleGetVersionCmd);
	
    /*
	* Execute the command.
	*/

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleGetVersionCmd;
    CmdExecuteParms.pRsp           = &ModuleGetVersionRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleGetVersionRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
		debug_print(LOG_INFO,"In OCT: OCTInitApplication faile at lone %d \n",__LINE__);
		debug_print(LOG_ERR, "Error: tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD failed, rc = 0x%08x\n", ulResult);
		debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
	        goto ErrorHandling;
    }
	
    /*
	* Swap the command response.
	*/
    mOCTVC1_MAIN_MSG_MODULE_GET_VERSION_RSP_SWAP(&ModuleGetVersionRsp);
    /*
     * Print the information.
     */
    printf("+-- MODULE VERSION INFORMATION -----------------------------------------------\n");
    printf("| FirmwareVersion    : %s\n", ModuleGetVersionRsp.szFirmwareVersion);
    printf("| MainApiVersion     : %s\n", ModuleGetVersionRsp.szMainApiVersion);
    printf("| CppApiVersion      : %s\n", ModuleGetVersionRsp.szCppApiVersion);
    printf("| VspMpVocApiVersion : %s\n", ModuleGetVersionRsp.szVspMpVocApiVersion);
    printf("| VspMpVidApiVersion : %s\n", ModuleGetVersionRsp.szVspMpVidApiVersion);
    printf("| NetApiVersion      : %s\n", ModuleGetVersionRsp.szNetApiVersion);
    printf("\n");


    debug_print(LOG_INFO,"In OCT: FirmwareVersion : %s\n", ModuleGetVersionRsp.szFirmwareVersion);
    
	
    /*
	* Free the resources previously allocated by the CPP, VSPMP and NET APIs.
	*/
    {
        tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD ModuleCleanupApiResourceCmd;
        tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_RSP ModuleCleanupApiResourceRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                CmdExecuteParms;
		
        /*
		* Prepare command data.
		*/
        mOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD_DEF(&ModuleCleanupApiResourceCmd);
        mOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD_SWAP(&ModuleCleanupApiResourceCmd);
		
        /*
		* Execute the command.
		*/
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ModuleCleanupApiResourceCmd;
        CmdExecuteParms.pRsp           = &ModuleCleanupApiResourceRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ModuleCleanupApiResourceRsp);

        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
    }
	
	{
		tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD  ForwardOpenCmd;
		tOCTVC1_CPP_MSG_FORWARD_OPEN_RSP  ForwardOpenRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
		tOCT_UINT32                       ulResult;
		
		/*
		*Prepare command data.
		*/
		mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_DEF(&ForwardOpenCmd);
		memcpy(ForwardOpenCmd.SrcMacAddress.abyMacAddress, byOctMac[octid], 6);
		memcpy(ForwardOpenCmd.DestMacAddress.abyMacAddress, byHostMac, 6);
		mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_SWAP(&ForwardOpenCmd);
		
		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd           = &ForwardOpenCmd;
		CmdExecuteParms.pRsp           = &ForwardOpenRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(ForwardOpenRsp);

		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{            
			debug_print(LOG_INFO, "Error: cOCTVC1_CPP_MSG_FORWARD_OPEN_CID failed, rc = 0x%08x\n", ulResult);
	    		
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			
			goto ErrorHandling;
		}
		
		/*
		* Swap the command response.
		*/
		mOCTVC1_CPP_MSG_FORWARD_OPEN_RSP_SWAP(&ForwardOpenRsp);
		
		/*
		* Save the handle of the opened forwarder as well as the FIFO ID
		* from which the object receives packets.
		*/
		g_AppCtx[octid].hForwarder        = ForwardOpenRsp.hForward;
		g_AppCtx[octid].ulForwarderFifoId = ForwardOpenRsp.ulFifoId;
	}
#if 1     //when need capture packet,open it
    /*************************************************************************\
     * Retrieve and set the configured events destination.
    \*************************************************************************/
    {
        tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD MainInfoEvtCmd;
        tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_RSP MainInfoEvtRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD_DEF(&MainInfoEvtCmd);
        mOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD_SWAP(&MainInfoEvtCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &MainInfoEvtCmd;
        CmdExecuteParms.pRsp           = &MainInfoEvtRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(MainInfoEvtRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_MODULE_INFO_EVT_RSP_SWAP(&MainInfoEvtRsp);

        if( cOCTVC1_HANDLE_INVALID == MainInfoEvtRsp.hEventDestObj.aulHandle[0] )
        {
            /* 
             * If no event destination is configured, set one
             */
            tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD MainEvtCmd;
            tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_RSP MainEvtRsp;

            /*
             * Prepare command data.
             */
            mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_DEF(&MainEvtCmd);
            MainEvtCmd.hEventDestObj        = g_AppCtx[octid].hForwarder;
            MainEvtCmd.ulEventDestObjPort   = 0;
            MainEvtCmd.ulEventDestObjFifoId = g_AppCtx[octid].ulForwarderFifoId;
            mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_SWAP(&MainEvtCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &MainEvtCmd;
            CmdExecuteParms.pRsp           = &MainEvtRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(MainEvtRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CID failed, rc = 0x%08x\n", ulResult);
		
                debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		
                goto ErrorHandling;
            }
        }
        else
        {
            /* 
             * If an event destination is configured, modify it to add another destination
             */
            tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD CppDestCmd;
            tOCTVC1_CPP_MSG_MODULE_ADD_DEST_RSP CppDestRsp;
        
            /*
             * Prepare command data.
             */
            mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_DEF(&CppDestCmd);
            CppDestCmd.hCppObj         = MainInfoEvtRsp.hEventDestObj;
            CppDestCmd.ulCppObjPort    = 1;
            CppDestCmd.hDestObj        = g_AppCtx[octid].hForwarder;
            CppDestCmd.ulDestObjPort   = 0;
            CppDestCmd.ulDestObjFifoId = g_AppCtx[octid].ulForwarderFifoId;
            mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_SWAP(&CppDestCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &CppDestCmd;
            CmdExecuteParms.pRsp           = &CppDestRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(CppDestRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CID failed, rc = 0x%08x\n", ulResult);
		
                debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		
                goto ErrorHandling;
            }
        }
    }
    
    /*************************************************************************\
     * Create Vocallo buffer for the tracing mechanism.
    \*************************************************************************/
    for( i = 0; i < cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER; i++ )
    {
        tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD  BufferOpenCmd;
        tOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP  BufferOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_DEF(&BufferOpenCmd);
        BufferOpenCmd.ulFormat     = cOCTVC1_BUFFER_FORMAT_MAIN_ENUM_PCAP_TRACE;
        BufferOpenCmd.ulByteLength = g_AppCtx[octid].ulBufferSize;
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_SWAP(&BufferOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferOpenCmd;
        CmdExecuteParms.pRsp           = &BufferOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_BUFFER_OPEN_CID failed, rc = 0x%08x\n", ulResult);
            
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP_SWAP(&BufferOpenRsp);

        printf("Buffer 0x%08x opened\n",BufferOpenRsp.hBuffer);
        /*
         * Save the handle of the opened buffer.
         */
        g_AppCtx[octid].ahBuffer[i] = BufferOpenRsp.hBuffer;
        g_AppCtx[octid].ulBufferSize = BufferOpenRsp.ulAllocatedByteLength;
    }
	//OCTStartTrace();
#endif

    return 0;
	
ErrorHandling:
	OCTCloseApplication(0);
	if (oct_num == 2)
	{
		OCTCloseApplication(1);
	}
	return -1;
}

static int SetMainModuleEvent(int octid)
{
	tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD MainModuleModEvtCmd;
	tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_RSP MainModuleModEvtRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    tOCT_UINT32                       ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_DEF(&MainModuleModEvtCmd);
	MainModuleModEvtCmd.ulEventMask = cOCTVC1_MAIN_EVT_MASK_PHY_STATUS;
	MainModuleModEvtCmd.hEventDestObj = g_AppCtx[octid].hForwarder;
	MainModuleModEvtCmd.ulEventDestObjFifoId = g_AppCtx[octid].ulForwarderFifoId;
	MainModuleModEvtCmd.ulEventDestObjPort = 0;
    mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_SWAP(&MainModuleModEvtCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MainModuleModEvtCmd;
    CmdExecuteParms.pRsp           = &MainModuleModEvtRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MainModuleModEvtRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    return 0;

ErrorHandling:
    return -1;
}

static int StartMonitorPhy(int octid)
{
	tOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_CMD MontiorPhyCmd;
	tOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_RSP MontiorPhyRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    tOCT_UINT32                       ulResult;

	/*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_CMD_DEF(&MontiorPhyCmd);
	MontiorPhyCmd.aulPhyAddress[0] = cOCTVEBAPI_PHY_0_MDIO_ADDRESS;
    mOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_CMD_SWAP(&MontiorPhyCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MontiorPhyCmd;
    CmdExecuteParms.pRsp           = &MontiorPhyRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MontiorPhyRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
        fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

	return 0;

ErrorHandling:
    return -1;
}

int OCTCloseApplication(int octid)
{
    tOCT_UINT32 ulResult;
	tPOCTVOC_PKT_API_INFO f_pPktApiInfo = &g_AppCtx[octid].PktApiInfo;
    /*
	* Close the packet API session.
	*/
    if (NULL != f_pPktApiInfo->pPktApiSess)
    {
        tOCTVC1_PKT_API_SESS_CLOSE_PARMS SessCloseParms;
		
        mOCTVC1_PKT_API_SESS_CLOSE_PARMS_DEF(&SessCloseParms);
		
        ulResult = OctVc1PktApiSessClose(f_pPktApiInfo->pPktApiSess, &SessCloseParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }
        f_pPktApiInfo->pPktApiSess = NULL;
    }
	
    /*
	* Close the packet API connection.
	*/
    if (NULL != f_pPktApiInfo->pPktApiCnct)
    {
        tOCTVC1_PKT_API_CNCT_CLOSE_PARMS CnctCloseParms;
		
        mOCTVC1_PKT_API_CNCT_CLOSE_PARMS_DEF(&CnctCloseParms);
		
        ulResult = OctVc1PktApiCnctClose(f_pPktApiInfo->pPktApiCnct, &CnctCloseParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }
        f_pPktApiInfo->pPktApiCnct = NULL;
    }
	
    /*
	* Close the packet API instance.
	*/
    if (NULL != f_pPktApiInfo->pPktApiInst)
    {
        tOCTVC1_PKT_API_INST_TERM_PARMS InstTermParms;
		
        mOCTVC1_PKT_API_INST_TERM_PARMS_DEF(&InstTermParms);
		
        ulResult = OctVc1PktApiInstTerm(f_pPktApiInfo->pPktApiInst, &InstTermParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }
        free(f_pPktApiInfo->pPktApiInst);
        f_pPktApiInfo->pPktApiInst = NULL;
    }
	
    return 0;
	
ErrorHandling:
    return -1;
}

int OCTOpenNetworkResources(PCOpenResource openS, int octid)
{
    tOCT_UINT32 i;
	
    /*************************************************************************\
	* Open Ethernet links.
    \*************************************************************************/

    for (i = 0; i < 2; i++)
    {
        tOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD EthLinkOpenCmd;
        tOCTVC1_NET_MSG_ETH_LINK_OPEN_RSP EthLinkOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
        tOCT_UINT32                       ulResult;
		
        /*
		* Prepare command data.
		*/
        mOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD_DEF(&EthLinkOpenCmd);
        EthLinkOpenCmd.ulEthPort         = i;
        EthLinkOpenCmd.IPv4.ulEnableFlag = cOCT_TRUE;
        EthLinkOpenCmd.IPv6.ulEnableFlag = cOCT_TRUE;
        mOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD_SWAP(&EthLinkOpenCmd);
		
        /*
		* Execute the command.
		*/
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &EthLinkOpenCmd;
        CmdExecuteParms.pRsp           = &EthLinkOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_ETH_LINK_OPEN_CID failed (Ethernet %u), rc = 0x%08x\n", i, ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
		
        /*
		* Swap the command response.
		*/
        mOCTVC1_NET_MSG_ETH_LINK_OPEN_RSP_SWAP(&EthLinkOpenRsp);
		
        /*
		* Save the handle of the opened Ethernet link.
		*/
        g_AppCtx[octid].ahEthLinks[i] = EthLinkOpenRsp.hEthLink;
    }
	
    /*************************************************************************\
	* Open Vocallo host.
    \*************************************************************************/
    {
        tOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD LocalHostOpenCmd;
        tOCTVC1_NET_MSG_LOCAL_HOST_OPEN_RSP LocalHostOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
		* Prepare command data.
		*/
        mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD_DEF(&LocalHostOpenCmd);
		LocalHostOpenCmd.IpAddress.ulIpVersion       = cOCTDEV_IP_VERSION_ENUM_4;
#if defined(SMG3064_MO) || defined(SBO2000_MO)
		LocalHostOpenCmd.IpAddress.aulIpAddress[0] = htonl(inet_addr(openS->szOCTIP));
#else
		LocalHostOpenCmd.IpAddress.aulIpAddress[0] = (octid == 0 ? 0xa9fe0003 : 0xa9fe0004); //169.254.0.3 and 169.254.0.4
#endif
		
		LocalHostOpenCmd.NetworkMask.ulIpVersion     = cOCTDEV_IP_VERSION_ENUM_4;
        LocalHostOpenCmd.NetworkMask.aulIpAddress[0] = 0xffffff00;


        LocalHostOpenCmd.hLink       = g_AppCtx[octid].ahEthLinks[g_AppCtx[octid].ulVocalloHostEthPort];
        mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD_SWAP(&LocalHostOpenCmd);
        /*
		* Execute the command.
		*/
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &LocalHostOpenCmd;
        CmdExecuteParms.pRsp           = &LocalHostOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
		
        /*
		* Swap the command response.
		*/
        mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_RSP_SWAP(&LocalHostOpenRsp);
		
        /*
		* Save the handle of the opened local host.
		*/
        g_AppCtx[octid].hVocalloHost = LocalHostOpenRsp.hLocalHost;
    }

    return 0;
	
ErrorHandling:
    OCTCloseNetworkResources(0);
	if (oct_num == 2)
	{
		OCTCloseNetworkResources(1);
	}
    return -1;
	
}

int OCTCloseNetworkResources(int octid)
{
    tOCT_UINT32 i;
	
    /*************************************************************************\
	* Close Vocallo host.
    \*************************************************************************/
	
    if (cOCTVC1_HANDLE_INVALID != g_AppCtx[octid].hVocalloHost.aulHandle[0])
    {
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD LocalHostCloseCmd;
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_RSP LocalHostCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;
		
        /*
		* Prepare command data.
		*/
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_DEF(&LocalHostCloseCmd);
        LocalHostCloseCmd.hLocalHost = g_AppCtx[octid].hVocalloHost;
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_SWAP(&LocalHostCloseCmd);
		
        /*
		* Execute the command.
		*/
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &LocalHostCloseCmd;
        CmdExecuteParms.pRsp           = &LocalHostCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
        g_AppCtx[octid].hVocalloHost.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }
	
    /*************************************************************************\
	* Close Ethernet links.
    \*************************************************************************/
	
    for (i = 0; i < 2; i++)
    {
        if (cOCTVC1_HANDLE_INVALID != g_AppCtx[octid].ahEthLinks[i].aulHandle[0])
        {
            tOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD EthLinkCloseCmd;
            tOCTVC1_NET_MSG_ETH_LINK_CLOSE_RSP EthLinkCloseRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS  CmdExecuteParms;
            tOCT_UINT32                        ulResult;
			
            /*
			* Prepare command data.
			*/
            mOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD_DEF(&EthLinkCloseCmd);
            EthLinkCloseCmd.hEthLink = g_AppCtx[octid].ahEthLinks[i];
            mOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD_SWAP(&EthLinkCloseCmd);
			
            /*
			* Execute the command.
			*/
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &EthLinkCloseCmd;
            CmdExecuteParms.pRsp           = &EthLinkCloseRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkCloseRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_ETH_LINK_CLOSE_CID failed (Ethernet %u), rc = 0x%08x\n", i, ulResult);
	    	
                debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    	
                goto ErrorHandling;
            }
            g_AppCtx[octid].ahEthLinks[i].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
        }
    }
	
    return 0;
	
ErrorHandling:
    return -1;
}

/*int Init_OctBoard()
{
if (0 != InitApplication())
{
return 1;
}

  
	* Create the voice path.
	
	  if ((0 != OpenNetworkResources()) ||
	  (0 != CreateVoicePath()))
	  {
	  goto ErrorHandling;
	  }
	  return 0;
	  ErrorHandling:
	  ExitApplication();
	  return 1;
}*/

int OCTCreate_IPSide(PCIPSideInfo pIPInfo)
{
/*************************************************************************\
* Open a forwarder to transmit the events generated by the voice
* termination to the control processor.
    \*************************************************************************/
	int i;
	POCT_BRDINFO pB = pBoardInfo[IP_BOARD_ID];

	pB->pChInfo = (PBCH_INFO) malloc(sizeof(BCH_INFO)*SGW_IP_CH_NUM);
	memset(pB->pChInfo, 0, sizeof(BCH_INFO)*SGW_IP_CH_NUM);
	for (i = 0;i < SGW_IP_CH_NUM;++i)
	{
		/*pBoardInfo[0]->pChInfo[i].hVocTermIP.aulHandle[0]  = cOCTVC1_HANDLE_INVALID;*/
		pB->pChInfo[i].hVocTerm.aulHandle[0]  = cOCTVC1_HANDLE_INVALID;
		pB->pChInfo[i].hRtpSession.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		pB->pChInfo[i].ulRtpMemberId = cOCTVC1_HANDLE_INVALID;

#if defined(SMG3064_MO) || defined(SBO2000_MO)
		pB->pChInfo[i].RtpMemberInfo.ulHostIPAddr = htonl(inet_addr(pIPInfo->szHostIPAddr));
#else
		pB->pChInfo[i].RtpMemberInfo.ulHostIPAddr = 0xa9fe0002;	//169.254.0.2
#endif
		pB->pChInfo[i].RtpMemberInfo.usRtpPort    = pIPInfo->usRtpPortLow++;
		pB->pChInfo[i].RtpMemberInfo.usRtcpPort   = pIPInfo->usRtpPortLow++;
		pIPInfo->usRtpPortLow += 2;
//		pBoardInfo[0]->pChInfo[i].RtpMemberInfo.bActive      = FALSE;
//		t38_attribute[i].ulFaxMaxRate = 0;
//		t38_attribute[i].ulOperState = 0;
		pBoardInfo[0]->pChInfo[i].wBCh = i;
		pBoardInfo[0]->pChInfo[i].nBId = 0;           //IP card
		pBoardInfo[0]->pChInfo[i].pB = pBoardInfo[0]; 
		pBoardInfo[0]->pChInfo[i].nConnectBCh = -1;
		pBoardInfo[0]->pChInfo[i].nConnectCh = -1;
		pBoardInfo[0]->pChInfo[i].octid = 0; //这个值会在open term的时候被修改！
		t38_attribute[i].ulFaxVersion = 0xff;
		t38_attribute[i].ulFaxMaxRate = 0xff;
		t38_attribute[i].ulFaxRateManagement = 0xff;
		t38_attribute[i].ulFaxEccType = 0xff;
		t38_attribute[i].ulPortDiffer = 0xff;

	}
	pB->nDtmfSendType = pIPInfo->nDtmfSendType;
	pB->nDtmfPayload  = pIPInfo->nDtmfPayload; 

	pB->nSizeG711ALaw = pIPInfo->nSizeG711ALaw * 8;
	pB->nSizeG711ULaw = pIPInfo->nSizeG711ULaw * 8;
	pB->nSizeGSM      = pIPInfo->nSizeGSM      * 8;
	pB->nSizeG729     = pIPInfo->nSizeG729     * 8;
	pB->nSizeG723     = pIPInfo->nSizeG723     * 8;
	pB->nSizeIlbc     = pIPInfo->nSizeIlbc     * 8;
	pB->nSizeG722     = pIPInfo->nSizeG722     * 8;
	pB->nSizeAMR      = pIPInfo->nSizeAMR	   * 8;
	pB->nSizeSilk	  = pIPInfo->nSizeSilk * 8;
	pB->nSizeOpus	  = pIPInfo->nSizeOpus * 8;
	pB->nSizeSilk_8K  = pIPInfo->nSizeSilk_8K * 8;
	pB->nSizeOpus_8K  = pIPInfo->nSizeOpus_8K * 8;
	
	pB->nRateG711ALaw = pIPInfo->nRateG711ALaw;
	pB->nRateG711ULaw = pIPInfo->nRateG711ULaw;
	pB->nRateGSM      = pIPInfo->nRateGSM;
	pB->nRateG729     = pIPInfo->nRateG729;
	pB->nRateG723     = pIPInfo->nRateG723;
	pB->nRateIlbc     = pIPInfo->nRateIlbc;
	pB->nRateG722     = pIPInfo->nRateG722;
	pB->nRateAMR      = pIPInfo->nRateAMR;
	pB->nRateSilk	  = pIPInfo->nRateSilk;
	pB->nRateOpus	  = pIPInfo->nRateOpus;
	pB->nRateSilk_8K  = pIPInfo->nRateSilk_8K;
	pB->nRateOpus_8K  = pIPInfo->nRateOpus_8K;

	{
		tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD  ForwardOpenCmd;
		tOCTVC1_CPP_MSG_FORWARD_OPEN_RSP  ForwardOpenRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
		tOCT_UINT32                       ulResult;
		
		/*
		*Prepare command data.
		*/
		mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_DEF(&ForwardOpenCmd);
		memcpy(ForwardOpenCmd.SrcMacAddress.abyMacAddress, byOctMac[0], 6);
		memcpy(ForwardOpenCmd.DestMacAddress.abyMacAddress, byHostMac, 6);
		mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_SWAP(&ForwardOpenCmd);
		
		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd           = &ForwardOpenCmd;
		CmdExecuteParms.pRsp           = &ForwardOpenRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(ForwardOpenRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[0].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{            
			debug_print(LOG_INFO, "Error: cOCTVC1_CPP_MSG_FORWARD_OPEN_CID failed, rc = 0x%08x\n", ulResult);
			
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		        
			goto ErrorHandling;
		}
		
		/*
		* Swap the command response.
		*/
		mOCTVC1_CPP_MSG_FORWARD_OPEN_RSP_SWAP(&ForwardOpenRsp);
		
		/*
		* Save the handle of the opened forwarder as well as the FIFO ID
		* from which the object receives packets.
		*/
		g_AppCtx[0].hForwarder        = ForwardOpenRsp.hForward;
		g_AppCtx[0].ulForwarderFifoId = ForwardOpenRsp.ulFifoId;
	}

	if (oct_num == 2)
	{
		{
			tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD  ForwardOpenCmd;
			tOCTVC1_CPP_MSG_FORWARD_OPEN_RSP  ForwardOpenRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
			tOCT_UINT32                       ulResult;

			/*
			*Prepare command data.
			*/
			mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_DEF(&ForwardOpenCmd);
			memcpy(ForwardOpenCmd.SrcMacAddress.abyMacAddress, byOctMac[1], 6);
			memcpy(ForwardOpenCmd.DestMacAddress.abyMacAddress, byHostMac, 6);
			mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_SWAP(&ForwardOpenCmd);

			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &ForwardOpenCmd;
			CmdExecuteParms.pRsp = &ForwardOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ForwardOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[1].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				debug_print(LOG_INFO, "Error: cOCTVC1_CPP_MSG_FORWARD_OPEN_CID failed, rc = 0x%08x\n", ulResult);
				
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
				goto ErrorHandling;
			}

			/*
			* Swap the command response.
			*/
			mOCTVC1_CPP_MSG_FORWARD_OPEN_RSP_SWAP(&ForwardOpenRsp);

			/*
			* Save the handle of the opened forwarder as well as the FIFO ID
			* from which the object receives packets.
			*/
			g_AppCtx[1].hForwarder = ForwardOpenRsp.hForward;
			g_AppCtx[1].ulForwarderFifoId = ForwardOpenRsp.ulFifoId;
		}
	}

    return 0;
	
ErrorHandling:
    OCTClose_IPSide();
    return -1;
}

int OCTClose_IPSide()
{
/*************************************************************************\
* Deactivate RTP member.
    \*************************************************************************/
	int i;
	POCT_BRDINFO pB = pBoardInfo[IP_BOARD_ID];
	for(i = 0;i < SGW_IP_CH_NUM;++i)
	{
		if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].ulRtpMemberId)
		{
			tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
			tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
			tOCT_UINT32                                       ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
			RtpSessionDeactivateMemberCmd.hRtpSession     = pB->pChInfo[i].hRtpSession;
			RtpSessionDeactivateMemberCmd.ulLocalMemberId = pB->pChInfo[i].ulRtpMemberId;
			mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);
			
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &RtpSessionDeactivateMemberCmd;
			CmdExecuteParms.pRsp           = &RtpSessionDeactivateMemberRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[i].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed, rc = 0x%08x\n", ulResult);
		        	
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
				//goto ErrorHandling;
			}
			else
			{
				pB->pChInfo[i].ulRtpMemberId = cOCTVC1_HANDLE_INVALID;
			}
    	}
		
			  /*************************************************************************\
			  * Close RTP session.
		\*************************************************************************/
		
		if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hRtpSession.aulHandle[0])
		{
			tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
			tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
			tOCT_UINT32                           ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
			RtpSessionCloseCmd.hRtpSession = pB->pChInfo[i].hRtpSession;
			mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);
			
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &RtpSessionCloseCmd;
			CmdExecuteParms.pRsp           = &RtpSessionCloseRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[i].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
				
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
				//goto ErrorHandling;
			}
			else
			{
				pB->pChInfo[i].hRtpSession.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			}
		}
		
		/*************************************************************************\
		* Close voice termination.
		\*************************************************************************/
		
		/*if (cOCTVC1_HANDLE_INVALID != pBoardInfo[0]->pChInfo[i].hVocTermIP.aulHandle[0])*/
		if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hVocTerm.aulHandle[0])
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
			tOCT_UINT32                          ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
			/*TermCloseCmd.hTerm = pBoardInfo[0]->pChInfo[i].hVocTermIP;*/
			TermCloseCmd.hTerm = pB->pChInfo[i].hVocTerm;
			mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);
			
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &TermCloseCmd;
			CmdExecuteParms.pRsp           = &TermCloseRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[i].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
				
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
				//goto ErrorHandling;
			}
			else
			{
				pB->pChInfo[i].hVocTerm.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			}
		}
		
	}
	free(pB->pChInfo);
	pB->pChInfo = NULL;
	/*************************************************************************\
	*	      * Close forwarder.
	*          \*************************************************************************/
    
	if (cOCTVC1_HANDLE_INVALID != g_AppCtx[0].hForwarder.aulHandle[0])
	{
		tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD ForwardCloseCmd;
		tOCTVC1_CPP_MSG_FORWARD_CLOSE_RSP ForwardCloseRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
		tOCT_UINT32                       ulResult;
		
		/*
		*          * Prepare command data.
		*                   */
		mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_DEF(&ForwardCloseCmd);
		ForwardCloseCmd.hForward = g_AppCtx[0].hForwarder;
		mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_SWAP(&ForwardCloseCmd);
		
		/*
		*          * Execute the command.
		*                   */
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd           = &ForwardCloseCmd;
		CmdExecuteParms.pRsp           = &ForwardCloseRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(ForwardCloseRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[0].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{            
			debug_print(LOG_INFO, "Error: cOCTVC1_CPP_MSG_FORWARD_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
			
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			
			goto ErrorHandling;
		}
		g_AppCtx[0].hForwarder.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
	}
	if (oct_num == 2)
	{
		if (cOCTVC1_HANDLE_INVALID != g_AppCtx[1].hForwarder.aulHandle[0])
		{
			tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD ForwardCloseCmd;
			tOCTVC1_CPP_MSG_FORWARD_CLOSE_RSP ForwardCloseRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
			tOCT_UINT32                       ulResult;

			/*
			*          * Prepare command data.
			*                   */
			mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_DEF(&ForwardCloseCmd);
			ForwardCloseCmd.hForward = g_AppCtx[1].hForwarder;
			mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_SWAP(&ForwardCloseCmd);

			/*
			*          * Execute the command.
			*                   */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &ForwardCloseCmd;
			CmdExecuteParms.pRsp = &ForwardCloseRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ForwardCloseRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[1].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				debug_print(LOG_INFO, "Error: cOCTVC1_CPP_MSG_FORWARD_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
				
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
				goto ErrorHandling;
			}
			g_AppCtx[1].hForwarder.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}
	}
	
	return 0;
	
ErrorHandling:
    return -1;
}


int OCT_TermEchoCancel(PBCH_INFO pCh)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD TermModifyEcCmd;	
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_RSP TermModifyEcRsp;	
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
	tOCTVC1_PKT_API_CMD_SEND_PARMS    CmdSendParms;
	tOCT_UINT32                         ulResult;

	mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD_DEF(&TermModifyEcCmd);
	TermModifyEcCmd.Header.ulUserInfo = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;
	TermModifyEcCmd.hTerm = pCh->hVocTerm;
	TermModifyEcCmd.ulAfResetFlag = cOCT_TRUE;
	TermModifyEcCmd.ulEcProfileModifiedFlag = cOCT_TRUE;
	if(pCh->bEcOpen)	
	{
		TermModifyEcCmd.EcProfile.ulNlpOperationMode = cOCTVC1_VSPMP_VOC_EC_NLP_ENUM_ENABLE;
		TermModifyEcCmd.EcProfile.ulAfOperationMode  = cOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM_ENABLE;
		TermModifyEcCmd.EcProfile.ulEchoType         = cOCTVC1_VSPMP_VOC_EC_MODE_ENUM_LINE_ECHO;
		if (g_nInitBoard == OCT_BOARD_NUM)
		{
			debug_print(LOG_INFO, "In OCT: chid=%04d open Echo Cancel\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
		}
		
	}
	else
	{
		TermModifyEcCmd.EcProfile.ulNlpOperationMode = cOCTVC1_VSPMP_VOC_EC_NLP_ENUM_DISABLE;
		TermModifyEcCmd.EcProfile.ulAfOperationMode  = cOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM_DISABLE;
		TermModifyEcCmd.EcProfile.ulEchoType         = cOCTVC1_VSPMP_VOC_EC_MODE_ENUM_DISABLE;
		if (g_nInitBoard == OCT_BOARD_NUM)
		{
			debug_print(LOG_INFO, "In OCT: chid=%04d close Echo Cancel\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
		}
		
	}
        mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD_SWAP(&TermModifyEcCmd);
#ifndef FAST_OCT
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &TermModifyEcCmd;
	CmdExecuteParms.pRsp           = &TermModifyEcRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(TermModifyEcRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &TermModifyEcCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdSendParms);
#endif
	if (cOCTVC1_RC_OK != ulResult)
        {            
            debug_print(LOG_INFO, "Error: cOCTVC1 _VSPMP _VOC _MSG _MODULE_MODIFY_PROFILE_EC_CID failed , rc = 0x%08x\n",ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
	return 0;
ErrorHandling:
	return -1;
}

int OCTCreate_TDMSide(int nBId, unsigned int* ts, int nPayload, int nCardType, int nAuthPCM)
{
	/*************************************************************************\
	* Set the media-coder parameters of the voice termination profile A.
	\*************************************************************************/
	int i, j = 0;
	int k = 0;
	int bTdmInit0 = 0;
	int bTdmInit1 = 0;
	pBoardInfo[nBId]->pChInfo = (PBCH_INFO)malloc(sizeof(BCH_INFO)*SGW_TDM_CH_NUM);
	memset(pBoardInfo[nBId]->pChInfo, 0, sizeof(BCH_INFO)*SGW_TDM_CH_NUM);
	for (i = 0; i < SGW_TDM_CH_NUM; ++i)
	{
		/*pBoardInfo[nBId]->pChInfo[i].hVocTermTDM.aulHandle[0] = cOCTVC1_HANDLE_INVALID;*/
		pBoardInfo[nBId]->pChInfo[i].hVocTerm.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
	}

	//2652x和oct之间时隙对应关系 
	//2652x: 0000 1111  2222   3333      4444     5555 6666 7777 8888 9999
	//oct:  0123 4567 891011 12131415  16171819
	//每128时隙作为1组。需要先算出4个e1里有效的b通道，每个通道的pcm号，时隙号，根据这两个信息就可以精确得到对应oct的时隙号！octts=ts*4+pcm
	//octts=ts*4+pcm. 前4个pcm直接加。后4个要%4，另起一条oct时隙编号。后8pcm要另一片oct。
	//E1,T1算法稍微有点不一样,参考驱动代码InitBPcm
	int interval[3];
	int pcm = 0;
	int chts = 0;
	unsigned datxlt_t1[] =
	{
		1 , 2 , 3 , 5 , 6 , 7 , 9 , 10, 11, 13, 14, 15, 17, 18, 19, 21, 22, 23, 25, 26, 27, 29, 30,31
	};

	//e1里的空位就是t1用不到的时隙
	unsigned datxlt_t1_e1[32] =
	{
		0, 1, 2, 3, 0, 5, 6, 7, 0, 9, 10, 11, 0, 13, 14, 15, 0, 17, 18, 19, 0, 21, 22, 23, 0, 25, 26, 27, 0, 29, 30, 31
	};

	i = 0;

	for (k = 0; k < 16 * 32; k++)	//k is time slot of 2652x
    {
		if (nCardType == 0)//nCardType=0 E1
		{
			//skip its%32=0 skip its%32=ts
			if (k%32 == 0)
			{
				continue;
			}
			if (ts[k / 32] & (1<<(k % 32))) //跳过信令时隙
			{
				continue;
			}
			pcm = k / 32;
			chts = k % 32;
		}
		else   //T1
		{
			if (datxlt_t1_e1[k % 32] == 0 || datxlt_t1_e1[k % 32] == 31)
			{
				continue;
			}
			pcm = k / 32;
			chts = k % 32;
		}

		//printf("BCh[%03d] = pcm[%2d]ts[%2d] = oct[%d]tdm[%d]ts[%03d]\n", i, pcm, chts, pcm / 8, (pcm % 8) / 4, chts * 4 + (pcm % 4));

		if ((nAuthPCM != 0xff) && (nAuthPCM >= 0 && pcm + 1 > nAuthPCM))
		{
			continue; //超过授权数量，不申请资源
		}
		
		if (bTdmInit0 == 0 && (pcm/8 == 0))
		{
			bTdmInit0 = 1;
			{
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
				tOCT_UINT32                                        ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
				ModuleModifyProfileMcCmd.ulProfileIndex = nBId;
				ModuleModifyProfileMcCmd.ulRestoreDefaultFlag = cOCT_TRUE;
				ModuleModifyProfileMcCmd.McProfile.ulPcmLaw = /*cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A*/TransferPcmPayload(nPayload);
				ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOffTimeMs = 80;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOnTimeMs = 120;
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &ModuleModifyProfileMcCmd;
				CmdExecuteParms.pRsp = &ModuleModifyProfileMcRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[0].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed (Side A), rc = 0x%08x\n", ulResult);
					
					debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
					
					goto ErrorHandling;
				}
			}

			/*************************************************************************\
			* Modiry VQE Profile.
			\*************************************************************************/
			{
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD ModuleModifyProfileVqeCmd;
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP ModuleModifyProfileVqeRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
				tOCT_UINT32                                        ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_DEF(&ModuleModifyProfileVqeCmd);
				ModuleModifyProfileVqeCmd.ulProfileIndex = nBId;
				if(g_AppCfg.nEnablePSTNAGC > 0)
				{
					ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC;
					ModuleModifyProfileVqeCmd.VqeProfile.lTxAutomaticLevelControlTargetDbm0 = g_AppCfg.lTDMTxAgcEnergy;
				}
				else
				{
					ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL;
					ModuleModifyProfileVqeCmd.VqeProfile.lTxLevelControlGainDb = g_AppCfg.lTDMEnergy;
				}
				//add by ym for OS-7304 2012/11/3 SS1增加静音检测
				ModuleModifyProfileVqeCmd.VqeProfile.ulRxVoiceActivityDetectorEnableFlag = g_AppCfg.lSilenceDetectFlag;
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_SWAP(&ModuleModifyProfileVqeCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &ModuleModifyProfileVqeCmd;
				CmdExecuteParms.pRsp = &ModuleModifyProfileVqeRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileVqeRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[0].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID failed (Side A), rc = 0x%08x\n", ulResult);
					
					debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
					
					goto ErrorHandling;
				}
			}
		}


		if (bTdmInit1 == 0 && (pcm / 8 == 1))
		{
			bTdmInit1 = 1;
			{
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
				tOCT_UINT32                                        ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
				ModuleModifyProfileMcCmd.ulProfileIndex = nBId;
				ModuleModifyProfileMcCmd.ulRestoreDefaultFlag = cOCT_TRUE;
				ModuleModifyProfileMcCmd.McProfile.ulPcmLaw = /*cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A*/TransferPcmPayload(nPayload);
				ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOffTimeMs = 80;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOnTimeMs = 120;
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &ModuleModifyProfileMcCmd;
				CmdExecuteParms.pRsp = &ModuleModifyProfileMcRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[1].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed (Side A), rc = 0x%08x\n", ulResult);
					
					debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
					
					goto ErrorHandling;
				}
			}

			/*************************************************************************\
			* Modiry VQE Profile.
			\*************************************************************************/
			{
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD ModuleModifyProfileVqeCmd;
				tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP ModuleModifyProfileVqeRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
				tOCT_UINT32                                        ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_DEF(&ModuleModifyProfileVqeCmd);
				ModuleModifyProfileVqeCmd.ulProfileIndex = nBId;

				if(g_AppCfg.nEnablePSTNAGC > 0)
				{
					ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC;
					ModuleModifyProfileVqeCmd.VqeProfile.lTxAutomaticLevelControlTargetDbm0 = g_AppCfg.lTDMTxAgcEnergy;
				}
				else
				{
					ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL;
					ModuleModifyProfileVqeCmd.VqeProfile.lTxLevelControlGainDb = g_AppCfg.lTDMEnergy;
				}
				//add by ym for OS-7304 2012/11/3 SS1增加静音检测
				ModuleModifyProfileVqeCmd.VqeProfile.ulRxVoiceActivityDetectorEnableFlag = g_AppCfg.lSilenceDetectFlag;
				mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_SWAP(&ModuleModifyProfileVqeCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &ModuleModifyProfileVqeCmd;
				CmdExecuteParms.pRsp = &ModuleModifyProfileVqeRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileVqeRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[1].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID failed (Side A), rc = 0x%08x\n", ulResult);
					
					debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
					
					goto ErrorHandling;
				}
			}
		}

	/*************************************************************************\
	* Open voice termination A.
		\*************************************************************************/
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
			tOCT_UINT32                         ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
			TermOpenCmd.ulProfileIndex          = nBId;
			TermOpenCmd.ulOperState             = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
			

			TermOpenCmd.ulTxTsstId              = mOCTVC1_MAKE_TSST_ID((pcm%8)/4, chts * 4 + (pcm % 4));
			TermOpenCmd.ulRxTsstId				= mOCTVC1_MAKE_TSST_ID((pcm%8)/4, chts * 4 + (pcm % 4));
			TermOpenCmd.hEventDestObj           = g_AppCtx[pcm/8].hForwarder;
			TermOpenCmd.ulEventDestObjPort      = 0;
			TermOpenCmd.ulEventDestObjFifoId    = g_AppCtx[pcm/8].ulForwarderFifoId;
			TermOpenCmd.ulEventMask             = cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_STATE_CHANGE | cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_PLAYOUT_STOP;
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);
			
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &TermOpenCmd;
			CmdExecuteParms.pRsp           = &TermOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pcm/8].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
			        
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			        
				goto ErrorHandling;
			}
			
			/*
			* Swap the command response.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);
			
			/*pBoardInfo[nBId]->pChInfo[i].hVocTermTDM = TermOpenRsp.hTerm;*/
			pBoardInfo[nBId]->pChInfo[i].hVocTerm = TermOpenRsp.hTerm;
			pBoardInfo[nBId]->pChInfo[i].wBCh = i;
			pBoardInfo[nBId]->pChInfo[i].nBId = pBoardInfo[nBId]->nBId;
			pBoardInfo[nBId]->pChInfo[i].octid = pcm / 8;	//TDM侧通道（Term）在初始化时确定octid，IP侧在动态Open的时候再确定其octid（即动态绑定！）
			pBoardInfo[nBId]->pChInfo[i].pB = pBoardInfo[nBId]; 
			pBoardInfo[nBId]->pChInfo[i].nConnectBCh = -1;
			pBoardInfo[nBId]->pChInfo[i].nConnectCh = -1;
			pBoardInfo[nBId]->pChInfo[i].chts = chts;
			pBoardInfo[nBId]->pChInfo[i].pcm = pcm;
            
			pBoardInfo[nBId]->pChInfo[i].ndetecteTonetype = OCT_DETECT_NONE;
			if (-1 != OctStartToneDetect(&pBoardInfo[nBId]->pChInfo[i]))
			{
				pBoardInfo[nBId]->pChInfo[i].ndetecteTonetype = OCT_DETECT_DTMF;
			}
		}
		if(OPEN_ECHO_CANCEL == g_AppCfg.lEchoMask){
			pBoardInfo[nBId]->pChInfo[i].bEcOpen = TRUE;
			OCT_TermEchoCancel(&pBoardInfo[nBId]->pChInfo[i]);
		}

		i++;	//语音通道号+1
		if (i == SGW_TDM_CH_NUM)	//所有通道初始化完毕
		{
			break;
		}
    }
    g_bTdmCreated = TRUE;
    return 0;
	
ErrorHandling:
    OCTClose_TDMSide(nBId);
    return -1;
}

int OCTClose_TDMSide(int nBId)
{
/*************************************************************************\
* Close voice termination A.
    \*************************************************************************/
	int i;
	POCT_BRDINFO pB = pBoardInfo[nBId];

	for(i = 0;i < SGW_TDM_CH_NUM;++i)
	{
		/*if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hVocTermTDM.aulHandle[0])*/
		if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hVocTerm.aulHandle[0])
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
			tOCT_UINT32                          ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
			/*TermCloseCmd.hTerm = pB->pChInfo[i].hVocTermTDM;*/
			TermCloseCmd.hTerm = pB->pChInfo[i].hVocTerm;
			mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);
			
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &TermCloseCmd;
			CmdExecuteParms.pRsp           = &TermCloseRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[i].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side A), rc = 0x%08x\n", ulResult);
			        
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			        
				goto ErrorHandling;
			}
			/*pB->pChInfo[i].hVocTermTDM.aulHandle[0] = cOCTVC1_HANDLE_INVALID;*/
			pB->pChInfo[i].hVocTerm.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			pB->pChInfo[i].ndetecteTonetype = OCT_DETECT_NONE;
		}
	}
	g_bTdmCreated = FALSE;
	free(pB->pChInfo);
	pB->pChInfo = NULL;
	
	return 0;
	
ErrorHandling:
    return -1;
}
//上层来保证两个term位于同一片oct。
int OCTConnectTerms(int nBId1, int ch1, int nBId2, int ch2)
{
	POCT_BRDINFO pB1 = pBoardInfo[nBId1];
	POCT_BRDINFO pB2 = pBoardInfo[nBId2];


	if (pB1->pChInfo[ch1].hVocTerm.aulHandle[0] == cOCTVC1_HANDLE_INVALID 
		|| pB2->pChInfo[ch2].hVocTerm.aulHandle[0] == cOCTVC1_HANDLE_INVALID)
	{
		debug_print(LOG_ERR, "Info: chid=%04d(%x)  and chid=%04d(%x)  no need connect now!",
			ch1,pB1->pChInfo[ch1].hVocTerm.aulHandle[0],ch2,pB2->pChInfo[ch2].hVocTerm.aulHandle[0]);
		return 0;
	}

    tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD TermConnectCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP TermConnectRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
	tOCTVC1_PKT_API_CMD_SEND_PARMS      CmdSendParms;
    tOCT_UINT32                            ulResult;
	
    /*
	* Prepare command data.
	*/
    mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_DEF(&TermConnectCmd);
	TermConnectCmd.Header.ulUserInfo = nBId1*SGW_IP_CH_NUM + ch1;
    TermConnectCmd.ulForceFlag = cOCT_TRUE;	//Close the port event if a connection is active
	
	TermConnectCmd.hTermFirst  = /*g_AppCtx[octid].hVocTermIP[ch1];*/pB1->pChInfo[ch1].hVocTerm;

    TermConnectCmd.hTermSecond = /*g_AppCtx[octid].hVocTermTDM[ch2 - SGW_IP_CH_NUM];*/pB2->pChInfo[ch2].hVocTerm;

    mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_SWAP(&TermConnectCmd);
#ifndef FAST_OCT	
    /*
	* Execute the command.
	*/
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermConnectCmd;
    CmdExecuteParms.pRsp           = &TermConnectRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermConnectRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB1->pChInfo[ch1].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
    /*
	* Send the command.
	*/
    mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
    CmdSendParms.pCmd           = &TermConnectCmd;
	ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pB1->pChInfo[ch1].octid].PktApiInfo.pPktApiSess, &CmdSendParms);
#endif 
    if (cOCTVC1_RC_OK != ulResult)
    {            
        if (nBId1 == nBId2)
        {
			if(nBId1 == 0)
			{
				debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ch1, ch2, ulResult);
			}
			else
			{
				debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ch1 + SGW_IP_CH_NUM, ch2 + SGW_IP_CH_NUM, ulResult);
			}
        }
		else
		{
			if(nBId1 == 0)
			{
				debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ch1, ch2 + SGW_IP_CH_NUM, ulResult);
			}
			else
			{
				debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ch1 + SGW_IP_CH_NUM, ch2, ulResult);
			}
		}

	debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));

        goto ErrorHandling;
    }
	
    return 0;
	
ErrorHandling:
    return -1;
}

int OCTDisconnectTerms(int nBId1, int ch1, int nBId2, int ch2)
{
	POCT_BRDINFO pB = pBoardInfo[nBId1];

    if (cOCTVC1_HANDLE_INVALID != /*g_AppCtx[octid].hVocTermIP[ch].aulHandle[0]*/pB->pChInfo[ch1].hVocTerm.aulHandle[0])
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD TermDisconnectCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP TermDisconnectRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS         CmdSendParms;
        tOCT_UINT32                               ulResult;
		
        /*
		* Prepare command data.
		*/
        mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_DEF(&TermDisconnectCmd);
		TermDisconnectCmd.Header.ulUserInfo = nBId1*SGW_IP_CH_NUM + ch1;
        TermDisconnectCmd.hTerm = /*g_AppCtx[octid].hVocTermIP[ch]*/pB->pChInfo[ch1].hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_SWAP(&TermDisconnectCmd);
#ifndef FAST_OCT
        /*
		* Execute the command.
		*/
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermDisconnectCmd;
        CmdExecuteParms.pRsp           = &TermDisconnectRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermDisconnectRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[ch1].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
        /*
		* Send the command.
		*/
        mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
        CmdSendParms.pCmd           = &TermDisconnectCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pB->pChInfo[ch1].octid].PktApiInfo.pPktApiSess, &CmdSendParms);

#endif      
		if (cOCTVC1_RC_OK != ulResult)
        {            
            if (nBId1 == nBId2)
			{
				if (nBId1 == 0)
				{
					debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID failed, rc = 0x%08x\n", ch1, ch2, ulResult);
				}
				else
				{
					debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID failed, rc = 0x%08x\n", ch1 + SGW_IP_CH_NUM, ch2 + SGW_IP_CH_NUM, ulResult);
				}
			}
			else
			{
				if (nBId1 == 0)
				{
					debug_print(LOG_ERR, "Error:chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID failed, rc = 0x%08x\n", ch1, ch2 + SGW_IP_CH_NUM, ulResult);
				}
				else
				{
					debug_print(LOG_ERR, "Error:chid=%04d and chid=%04d cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID failed, rc = 0x%08x\n", ch1 + SGW_IP_CH_NUM, ch2, ulResult);
				}
			}

			debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }
	else
	{
		if (nBId1 == nBId2)
		{
			if (nBId1 == 0)
			{
				debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_HANDLE_INVALID, rc = 0x%08x\n", ch1, ch2, pB->pChInfo[ch1].hVocTerm.aulHandle[0]);
			}
			else
			{
				debug_print(LOG_ERR, "Error: chid=%04d and chid=%04d cOCTVC1_HANDLE_INVALID, rc = 0x%08x\n", ch1 + SGW_IP_CH_NUM, ch2 + SGW_IP_CH_NUM, pB->pChInfo[ch1].hVocTerm.aulHandle[0]);
			}
		}
		else
		{
			if (nBId1 == 0)
			{
				debug_print(LOG_ERR, "Error:chid=%04d and chid=%04d cOCTVC1_HANDLE_INVALID, rc = 0x%08x\n", ch1, ch2 + SGW_IP_CH_NUM, pB->pChInfo[ch1].hVocTerm.aulHandle[0]);
			}
			else
			{
				debug_print(LOG_ERR, "Error:chid=%04d and chid=%04d cOCTVC1_HANDLE_INVALID, rc = 0x%08x\n", ch1 + SGW_IP_CH_NUM, ch2, pB->pChInfo[ch1].hVocTerm.aulHandle[0]);
			}
		}
		goto ErrorHandling;
	}

    return 0;
	
ErrorHandling:
    return -1;
}

//add by ym for OS-7304 增加静音检测 for ss1 2015/11/03
int OCTGetVoiceEnergy(PBCH_INFO pCh,int octid)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD TermStatsVQECmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP TermStatsVQERsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS    CmdSendParms;
        tOCT_UINT32                               ulResult;
        //tOCT_INT32                             lRxEnergyDb;
	
	tOCTVC1_CURSOR_HANDLE_GET CursorHandleGet;
	CursorHandleGet.hObject  = pCh->hVocTerm;	
	CursorHandleGet.ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;	
        /*
		* Prepare command data.
		*/
        mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD_DEF(&TermStatsVQECmd);
        //TermDisconnectCmd.hTerm = /*g_AppCtx[octid].hVocTermIP[ch]*/pB->pChInfo[ch].hVocTerm;
        TermStatsVQECmd.ObjectGet = CursorHandleGet;
        mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD_SWAP(&TermStatsVQECmd);
		TermStatsVQECmd.Header.ulUserInfo = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;

#ifndef FAST_OCT
        /*
		* Execute the command.
		*/
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermStatsVQECmd;
        CmdExecuteParms.pRsp           = &TermStatsVQERsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsVQERsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }

	pCh->nCurrentEnergy = TermStatsVQERsp.lRxInputEnergyDbm0;    //获取的能量范围时-87～6 //+87
	return 1;
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &TermStatsVQECmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CID failed, rc = 0x%08x\n", ulResult);

			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			goto ErrorHandling;
		}
		pCh->bSendDetectedEnergyCmd = TRUE;
		return 1;
#endif
ErrorHandling:
return -1;
}

//add by ym for OS-7304 增加静音检测 for ss1 2015/11/03
//nRange 检测的范围 0：全部通道 1：前半通道  2：后半通道
void DetectedVoiceEnergy(int nRange, POCT_BRDINFO pB)
{
	PBCH_INFO pCh = NULL;
	unsigned char ucTone;
	int nBId, i, nIndex, count;
	struct timeval timeSilenceCurrent;
	/*只对数字卡卡检测*/
	if (pB->nBId != TDM_BOARD_ID)
		return;
	if (nRange == 0)
	{
		nIndex = 0;
		count = SGW_TDM_CH_NUM;
	}
	else if (nRange == 1)
	{
		nIndex = 0;
		count = SGW_TDM_CH_NUM / 2;
	}
	else
	{
		nIndex = SGW_TDM_CH_NUM / 2;
		count = SGW_TDM_CH_NUM;
	}
	//gettimeofday(&timeSilenceCurrent, NULL);
	for (i = nIndex; i < count; i++)
	{
		if ((pCh = &pB->pChInfo[i]) == NULL || pCh->nConnectCh < 0 || pCh->bSendDetectedEnergyCmd)//
			continue;
		if (OCTGetVoiceEnergy(pCh, pCh->octid) == -1)
			continue;
		//printf("In OCT: Board %d ch %d energy %d\n", pCh->pB->nBId,pCh->wBCh, pCh->nCurrentEnergy);
		/*if (pCh->nCurrentEnergy > g_AppCfg.lSilenceEnergyThreshold)
		{
		pCh->nSilenceDuration = 0;
		}
		else
		{
		if (pCh->nSilenceDuration == 0)
		{
		gettimeofday(&pCh->timeSilenceStart, NULL);
		pCh->nSilenceDuration++;
		}
		else
		{
		pCh->nSilenceDuration = (timeSilenceCurrent.tv_sec * 1000 + timeSilenceCurrent.tv_usec / 1000) - \
		(pCh->timeSilenceStart.tv_sec * 1000 + pCh->timeSilenceStart.tv_usec / 1000);
		}
		if (pCh->nSilenceDuration > g_AppCfg.lSilenceTimeThreshold)
		{
		ucTone = NOVOC_TONE;
		OCTSendMsgToSys(OCTCMD_DETECTED_TONE,
		pCh->pB->nBId,
		pCh->wBCh,
		1,
		&ucTone,
		NULL);
		pCh->nSilenceDuration = 0;
		debug_print(LOG_INFO, "In OCT: chid=%04d detect no_voice!\n\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
		//printf("In OCT: chid=%04d detect no_voice!\n\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
		}
		}*/
	}//i
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OCTStartTrace

Description:    Start the tracing mechanism.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int OCTStartTrace(int octid)
{
    tOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD    TracingStartCmd;
    tOCTVC1_MAIN_MSG_MODULE_START_TRACING_RSP    TracingStartRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS            CmdExecuteParms;
    tOCT_UINT32                                 i;
    tOCT_UINT32                                 ulResult;

	debug_print(LOG_INFO,"In OCT: Start Trace...\n");
	
    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD_DEF(&TracingStartCmd);
    //TracingStartCmd.ulTracingMode = g_AppCtx[octid].ulTracingMode;
    //TracingStartCmd.ulTracingType = g_AppCtx[octid].ulTracingType;
    TracingStartCmd.ulTracingMode = cOCTVC1_MAIN_TRACING_MODE_ENUM_AUTO_WRAP;
    TracingStartCmd.ulTracingType = cOCTVC1_MAIN_TRACING_TYPE_ENUM_ALL;
    TracingStartCmd.ulNumBuffer   = cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER;
    for( i = 0; i < cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER; i++ )
    {
        TracingStartCmd.aBufferId[i] = g_AppCtx[octid].ahBuffer[i];
    }
    mOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD_SWAP(&TracingStartCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TracingStartCmd;
    CmdExecuteParms.pRsp           = &TracingStartRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TracingStartRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_MODULE_START_TRACING_CID failed, rc = 0x%08x\n", ulResult);
	
        debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	
        goto ErrorHandling;
    }

    g_AppCtx[octid].hPcapFile = fopen( "EventRsp.pcap", "wb" );

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OCTStopTrace

Description:    Stop the tracing mechanism.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OCTStopTrace(int octid)
{
    tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD TracingStopCmd;
    tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_RSP TracingStopRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
    tOCT_UINT32                              ulResult;

	debug_print(LOG_INFO,"In OCT: Stop Trace...\n");
	
    //g_AppCtx[octid].ulTracingActiveFlag = cOCT_FALSE;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD_DEF(&TracingStopCmd);
    mOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD_SWAP(&TracingStopCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TracingStopCmd;
    CmdExecuteParms.pRsp           = &TracingStopRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TracingStopRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        debug_print(LOG_INFO, "Error: cOCTVC1_CMAIN_MSG_MODULE_STOP_TRACING_CID failed, rc = 0x%08x\n", ulResult);
	
        debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	
        goto ErrorHandling;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OCTReadBuffer

Description:    Read a buffer from the Vocallo's memory.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int OCTReadBuffer(tOCTVC1_HANDLE_OBJECT    f_hBuffer, int octid)
{
    tOCTVC1_MAIN_MSG_BUFFER_READ_CMD    BufferReadCmd;
    tOCTVC1_MAIN_MSG_BUFFER_READ_RSP    BufferReadRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    tOCT_UINT32                         ulResult;

    tOCT_UINT32        ulNumByteRead = 0;
    tOCT_UINT32        ulNumByteToRead = g_AppCtx[octid].ulBufferSize;
    tOCT_UINT8         *pbyBuffer = (tOCT_UINT8 *)malloc(ulNumByteToRead);
    do
    {
        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_READ_CMD_DEF(&BufferReadCmd);
        BufferReadCmd.hBuffer             = f_hBuffer;
        BufferReadCmd.ulReadByteOffset    = ulNumByteRead;
        BufferReadCmd.ulMaxReadByteLength = ulNumByteToRead;
        if(BufferReadCmd.ulMaxReadByteLength > cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE)
        {
            BufferReadCmd.ulMaxReadByteLength = cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE;
        }
        mOCTVC1_MAIN_MSG_BUFFER_READ_CMD_SWAP(&BufferReadCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferReadCmd;
        CmdExecuteParms.pRsp           = &BufferReadRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferReadRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_MAIN_MSG_BUFFER_READ_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_BUFFER_READ_RSP_SWAP(&BufferReadRsp);

        memcpy( &pbyBuffer[ulNumByteRead], BufferReadRsp.abyData, BufferReadRsp.ulNumByteRead );
        ulNumByteRead   += BufferReadRsp.ulNumByteRead;
        ulNumByteToRead -= BufferReadRsp.ulNumByteRead;
    }
    while( ulNumByteToRead > 0 && BufferReadRsp.ulDoneFlag == cOCT_FALSE );

    fwrite( pbyBuffer, 1, ulNumByteRead, g_AppCtx[octid].hPcapFile );
    fflush( g_AppCtx[octid].hPcapFile );
    free( pbyBuffer );
    pbyBuffer = NULL;

    return 0;

ErrorHandling:
    if( NULL != pbyBuffer )
    {
        free( pbyBuffer );
    }
    return -1;
}

int OCTGetEthStats(int octid)
{
    tOCTVC1_MAIN_MSG_ETH_STATS_CMD EthStatsCmd;
    tOCTVC1_MAIN_MSG_ETH_STATS_RSP EthStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
    tOCT_UINT32                              ulResult;
    int i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_ETH_STATS_CMD_DEF(&EthStatsCmd);
    mOCTVC1_MAIN_MSG_ETH_STATS_CMD_SWAP(&EthStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &EthStatsCmd;
    CmdExecuteParms.pRsp           = &EthStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(EthStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        debug_print(LOG_INFO, "Error: cOCTVC1_CMAIN_MSG_ETH_STATS_CID failed, rc = 0x%08x\n", ulResult);
	
        debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		
		printf("Error: cOCTVC1_CMAIN_MSG_ETH_STATS_CID failed, rc = 0x%08x\n", ulResult);
		printf("(%s)\n\n", octvc1_rc2string(ulResult));

        goto ErrorHandling;
    }
#if 0
    for(i=0; i<2; i++){	 
	    debug_print(LOG_INFO,"In OCT: Port%d eth states:\n",i);
	    

	    debug_print(LOG_INFO,"ulRxPktErrorCnt = %d  ulRxOddNibbleCnt = %d\n",\
			    EthStatsRsp.aStats[i].ulRxPktErrorCnt,EthStatsRsp.aStats[i].ulRxOddNibbleCnt);
	    

	    debug_print(LOG_INFO,"RxPauseFrameCnt = %d  TxPauseFrameCnt = %d\n",\
			    EthStatsRsp.aStats[i].ulRxPauseFrameCnt,EthStatsRsp.aStats[i].ulTxPauseFrameCnt);
	    

	    debug_print(LOG_INFO,"ulRxCrcErrorCnt= %d  ulRxSfdAbsentCnt = %d\n",\
			    EthStatsRsp.aStats[i].ulRxCrcErrorCnt,EthStatsRsp.aStats[i].ulRxSfdAbsentCnt);
	    

	    debug_print(LOG_INFO,"ulRxShortFrameCnt = %d  ulRxLongFrameCnt = %d\n",\
			    EthStatsRsp.aStats[i].ulRxShortFrameCnt,EthStatsRsp.aStats[i].ulRxLongFrameCnt);
	    

	    debug_print(LOG_INFO,"ulRxFalseCarrierCnt = %d  ulRxMemOverflowCnt = %d\n",\
			    EthStatsRsp.aStats[i].ulRxFalseCarrierCnt,EthStatsRsp.aStats[i].ulRxMemOverflowCnt);
	    

	    debug_print(LOG_INFO,"ulRxBufferOverflowCnt = %d  ulTxMemChecksum = %d\n",\
			    EthStatsRsp.aStats[i].ulRxBufferOverflowCnt,EthStatsRsp.aStats[i].ulTxMemChecksum);
	    

	    debug_print(LOG_INFO,"ulTxBufferUnderflowCnt = %d ulDefaultMacAddressUsedFlag = %d\n",
			    EthStatsRsp.aStats[i].ulTxBufferUnderflowCnt,EthStatsRsp.aStats[i].ulDefaultMacAddressUsedFlag);
	    
    }
#endif
    return 0;

ErrorHandling:
	return ulResult;
}

//参数：pCh IP通道指针！
void ChangeToFaxState(PBCH_INFO pCh)
{
	/*PBCH_INFO pBindCh = NULL;
	if(pCh->nConnectCh != -1)
		pBindCh = &pBoardInfo[pCh->nConnectBId]->pChInfo[ pCh->nConnectBCh];*/
	debug_print(LOG_INFO, "In ChangeToFaxState: faxmode is %d\n", g_AppCfg.lFaxMode);
	if(T38_MODE == g_AppCfg.lFaxMode)
	{
		if (cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_FAX_RELAY != OctTermInfo(pCh))
		{
			OctModifyTermState(pCh, cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_FAX_RELAY);
			debug_print(LOG_INFO, "ch %d is change to fax_relay status\n", pCh->wBCh);
		}
		else
		{
			debug_print(LOG_INFO, "ch %d is already in fax_relay status\n", pCh->wBCh);
			
		}
		/*if(pBindCh != NULL)
		{
			if (cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VB_DATA != OctTermInfo(pBindCh))
			{
				OctModifyTermState(pBindCh, cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VB_DATA);
				debug_print(LOG_INFO, "ch %d is change to in vbdata status\n", pBindCh->wBCh);
			}
			else
			{
				debug_print(LOG_INFO, "ch %d is already in vbdata status\n", pBindCh->wBCh);
				
			}
		}*/
	}
	else if(VBD_MODE == g_AppCfg.lFaxMode)
	{
		if (cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VB_DATA != OctTermInfo(pCh))
		{
			OctModifyTermState(pCh, cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VB_DATA);
		}	
		else
		{
			debug_print(LOG_INFO, "ch %d is already in vbd status\n", pCh->wBCh);
			
		}
	}
}

int OctModifyTermState(PBCH_INFO pCh, tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM ulOperState)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD TermModifyCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_RSP TermModifyRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;
    	
    mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD_DEF(&TermModifyCmd);
    TermModifyCmd.hTerm			= pCh->hVocTerm;
    TermModifyCmd.ulOperState		= ulOperState;
    mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD_SWAP(&TermModifyCmd);

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermModifyCmd;
    CmdExecuteParms.pRsp           = &TermModifyRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermModifyRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
	    debug_print(LOG_INFO,"Error: cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_CID failed, rc = 0x%08x\n", ulResult);
	    
	    debug_print(LOG_INFO,"(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
    }
    debug_print(LOG_INFO,"In OCT: chid=%04d change term operation to %s\n",pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh,term_stat[ulOperState]);
    
    return 0;
	
ErrorHandling:
    return -1;
}

unsigned int format_translate(int format)
{
	unsigned int res = 0;
	switch(format)
	{
		case PCM8:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_LINEAR_8KSS;
			break;
		case A_LAW:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G711_PCM_A_LAW;
			break;
		case U_LAW:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G711_PCM_U_LAW;
			break;
		case PCM16:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_LINEAR_16KSS;
			break;
		case VOX:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_FILE_VOX;
			break;
		case WAV:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_FILE_WAV;
			break;
		case G726:
			res = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G726_32KBPS;
			break;
		default:
			break;
	}
	return res;
}


int OctAllocBuf(int octid, int index, unsigned int format, unsigned int length)
{
	char szlog[1024] = "";
	tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD OpenBufferCmd;
	tOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP OpenBufferRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
	tOCT_UINT32                            ulResult;

	if(cOCTVC1_HANDLE_INVALID != play_buffer[octid][index]->handle)  /*该引索的buffer已创建*/
	{
		sprintf(szlog, "buffer %d has load memory, clear it first!", index);
		debug_print(LOG_ERR, szlog);
		goto ErrorHandling;
	}
    	mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_DEF(&OpenBufferCmd);
	OpenBufferCmd.ulFormat = format;
	OpenBufferCmd.ulByteLength = length;
	sprintf((char *)OpenBufferCmd.szBufferName, "index_%d", index);
    	mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_SWAP(&OpenBufferCmd);

	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &OpenBufferCmd;
	CmdExecuteParms.pRsp           = &OpenBufferRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(OpenBufferRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{            
	    sprintf(szlog,"In OCT: tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD failed, rc = %s\n", octvc1_rc2string(ulResult));
	    debug_print(LOG_INFO,szlog);
	    goto ErrorHandling;
	}

	mOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP_SWAP(&OpenBufferRsp);


	play_buffer[octid][index]->handle = OpenBufferRsp.hBuffer;
	
	/*避免拷贝缓冲区外的数据*/
	play_buffer[octid][index]->len = (length < OpenBufferRsp.ulAllocatedByteLength) ? length : OpenBufferRsp.ulAllocatedByteLength;
	play_buffer[octid][index]->format = format;
	sprintf(szlog, "In OCT:handle=%x alloc length %d buffer for index %d success\n", play_buffer[octid][index]->handle, play_buffer[octid][index]->len, index);
	debug_print(LOG_INFO, szlog);

	return 0;

ErrorHandling:
    return -1;
}

/*如果数据写入buf失败，会把buf释放掉*/
int OctWriteBuf(int octid, int index, unsigned char *buf)
{
	char szlog[1024] = "";
	int len = play_buffer[octid][index]->len;
	int offset = 0;
	tOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD WriteBufferCmd;
	tOCTVC1_MAIN_MSG_BUFFER_WRITE_RSP WriteBufferRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
	tOCT_UINT32                            ulResult;


	int blocklen = 0;

	do
	{
		mOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD_DEF(&WriteBufferCmd);
		WriteBufferCmd.hBuffer = play_buffer[octid][index]->handle;
		WriteBufferCmd.ulWriteByteLength = (len < cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE) ? len : cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE;
		WriteBufferCmd.ulWriteByteOffset = offset;
		memcpy(&WriteBufferCmd.abyWriteData, buf+offset, WriteBufferCmd.ulWriteByteLength);

		blocklen = WriteBufferCmd.ulWriteByteLength;

		mOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD_SWAP(&WriteBufferCmd);

		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd           = &WriteBufferCmd;
		CmdExecuteParms.pRsp           = &WriteBufferRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(WriteBufferRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{            
		    sprintf(szlog,"In OCT: Error: tOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD failed, rc = %s\n", octvc1_rc2string(ulResult));
		    debug_print(LOG_INFO,szlog);
		    goto ErrorHandling;
		}
	
		len -= blocklen;
		offset += blocklen;
	} while (len>0);
	
	if (offset == play_buffer[octid][index]->len)
	{
	    sprintf(szlog,"In OCT: write correct length of date to oct index %d buffer\n",index);
	    debug_print(LOG_INFO,szlog);
	}
	else
	{
	    sprintf(szlog,"In OCT: write incorrect length of date to oct index %d buffer\n",index);
	    debug_print(LOG_ERR,szlog);
	    OctFreeBuf(octid, index);
	}
	return 0;

ErrorHandling:
    return -1;
}

int OctFreeBuf(int octid, int index)
{
	tOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD CloseBufferCmd;
	tOCTVC1_MAIN_MSG_BUFFER_CLOSE_RSP CloseBufferRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
	tOCT_UINT32                            ulResult;
	
    	mOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD_DEF(&CloseBufferCmd);
	CloseBufferCmd.hBuffer = play_buffer[octid][index]->handle;
    	mOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD_SWAP(&CloseBufferCmd);

	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &CloseBufferCmd;
	CmdExecuteParms.pRsp           = &CloseBufferRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(CloseBufferRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{            
	    debug_print(LOG_INFO,"In OCT: Error: tOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD failed, rc = %s\n", octvc1_rc2string(ulResult));
	    goto ErrorHandling;
	}
	play_buffer[octid][index]->handle = cOCTVC1_HANDLE_INVALID;
	debug_print(LOG_INFO,"In OCT: free index %d buffer success\n", index);
	return 0;

ErrorHandling:
    return -1;
}

BOOL OCTSendMsgToSys(UCHAR ucCmd, int nBId, WORD wPara, WORD wLen, PUCHAR pucData, CRITICAL_SECTION* pCS)
{
    BOOL bResult;
    FIFOMSGITEM  Item;
    POCT_BRDINFO pB = pBoardInfo[nBId];
	struct timeval tv;

    if (pB->pQ_OctToSys)
    {
        Item.Head.ucCommand = ucCmd;
        Item.Head.wPara = wPara;
        Item.Head.wDataLen = wLen;
		
        if (wLen) memcpy(Item.Msg.ucN, pucData, wLen);
		
		if(OCTCMD_INITBOARD_CB == ucCmd)
		{
			gettimeofday(&tv,NULL);
			debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
			
		}

		pthread_mutex_lock(&cri_mutex);

		if(OCTCMD_INITBOARD_CB == ucCmd)
		{
			gettimeofday(&tv,NULL);
			debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
			
		}

        bResult = FIFO_AppendMsg(pB->pQ_OctToSys,
			sizeof(FIFOMSGHEAD) + Item.Head.wDataLen,
			(unsigned char *) & Item);

		if(OCTCMD_INITBOARD_CB == ucCmd)
		{
			gettimeofday(&tv,NULL);
			debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
			
		}

		pthread_mutex_unlock(&cri_mutex);

		if(OCTCMD_INITBOARD_CB == ucCmd)
		{
			gettimeofday(&tv,NULL);
			debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
			
		}
    }
	//    return bResult;
}



void OctToCmd_INTERRUPT()
{
	OCTSendMsgToSys(OCTCMD_INTERRUPT,
		1,
		1,
		0,
		NULL,
		NULL);
}

void SysToOctCmd_INTERRUPT(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	//printf("come into %s\n",__FUNCTION__);
	//反塞回去
    //FIFOMSGITEM  Item;
    pB->dwIntCount = pItem->Msg.dwN[0];       //sht card
    /*
    if (pB->pQ_OctToSys)
    {
        Item.Head.ucCommand = OCTCMD_INTERRUPT;
        Item.Head.wDataLen = 0;
		
		pthread_mutex_lock(&cri_mutex);

        FIFO_AppendMsg(pB->pQ_OctToSys,
			sizeof(FIFOMSGHEAD) + Item.Head.wDataLen,
			(unsigned char *) & Item);

		pthread_mutex_unlock(&cri_mutex);
    }
    */
}
/*
* pItem 内容说明：
* 0： 信号音类型，即DTMF还是信号音
* 1： DTMF值
* 2、3：信号音第1、2频率
* 4、5：信号音高低电平持续时间  
*/
void SysToOctCmd_SENDTONE(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int wBCh; 
	int i;
	tOCTVC1_HANDLE_OBJECT ulDtmfTone;
	//printf("come into %s nBId = %d\n",__FUNCTION__,pB->nBId);
	//wBCh = (pB->nBId-1)*16 + pItem->Head.wPara;
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	
	//	for(i=0; i<6; i++)
	//		printf("%d\n",pItem->Msg.wN[i]);
	if(pItem->Msg.wN[0] == DTMF)
	{
		pCh->ulDtmfTone = OctGenerateDtmf(pItem->Msg.wN[1]);
		//printf("wBCh = %d ToneId = %d\n",wBCh, ulDtmfTone);
		pCh->nDT_Tone = DTMF;
		OctStartSendTone(pCh,0);
	}
	else if (pItem->Msg.wN[0] == FR2)
	{//发送前向R2 
		pCh->ulDtmfTone = OctGenerateFR2(pItem->Msg.wN[1]);
		//printf("oct send fr2:ch = %d key = %d,wBCh = %d ToneId = %d\n",pCh->wBCh,pItem->Msg.wN[1],wBCh, pCh->ulDtmfTone);
		pCh->nDT_Tone = FR2;
		OctStartSendTone(pCh,0);
	}
	else if (pItem->Msg.wN[0] == BR2)
	{//发送后向R2
		pCh->ulDtmfTone = OctGenerateBR2(pItem->Msg.wN[1]);
		//printf("oct send br2:ch = %d key = %d,wBCh = %d ToneId = %d\n",pCh->wBCh,pItem->Msg.wN[1],wBCh, pCh->ulDtmfTone);
		pCh->nDT_Tone = BR2;
		OctStartSendTone(pCh,0);
	}
	else if(pItem->Msg.wN[0] == TONE)
	{
		pCh->ulDtmfTone = g_AppCtx[pCh->octid].hPlayTone;
		pCh->nDT_Tone = TONE;
		pCh->dwHighLevelKeepTime = pItem->Msg.wN[4];
		pCh->dwLowLevelKeepTime = pItem->Msg.wN[5];
		OctStartSendTone(pCh, pItem->Msg.wN[6]);
	}
	return;	
}

void SysToOctCmd_STOPSENDTONE(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	//int wBCh; 
	//printf("come into %s\n",__FUNCTION__);
	//wBCh = (pB->nBId-1)*16 + pItem->Head.wPara;
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	OctStopSendTone(pCh);
}

//开启R2的检测
void SysToOctCmd_STARTDETECTEDR2(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	int nRt = 0;

	if(pItem->Msg.wN[0] == FR2)
	{
		if (pCh->ndetecteTonetype == OCT_DETECT_DTMF)
		{
			//先关闭DT的检测 OCT一个通道值支持32种不同频率的声音检测 检测R2的时候必须关闭DTMF的检测
			nRt = OctStopDtmfDetect(pCh);
		}
		if (pCh->ndetecteTonetype == OCT_DETECT_NONE || nRt != -1)
		{
			if (OctStartFR2Detect(pCh) != -1)
			{
				pCh->ndetecteTonetype = OCT_DETECT_R2;
			}
			else
			{
				pCh->ndetecteTonetype = OCT_DETECT_NONE;
			}
		}
	}
	else if (pItem->Msg.wN[0] == BR2)
	{
		if (pCh->ndetecteTonetype == OCT_DETECT_DTMF)
		{
			//先关闭DT的检测 OCT一个通道值支持32种不同频率的声音检测 检测R2的时候必须关闭DTMF的检测
			nRt = OctStopDtmfDetect(pCh);
		}
		if (pCh->ndetecteTonetype == OCT_DETECT_NONE || nRt != -1)
		{
			if (OctStartBR2Detect(pCh) != -1)
			{
				pCh->ndetecteTonetype = OCT_DETECT_R2;
			}
			else
			{
				pCh->ndetecteTonetype = OCT_DETECT_NONE;
			}
			
		}
	}
	else
	{
		return;
	}

}
//关闭R2的检测
void SysToOctCmd_STOPDETECTEDR2(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int nRt = 0;
	if(pItem->Head.wPara >= SGW_TDM_CH_NUM)
	{
		return;
	}
	PBCH_INFO pCh = &pB->pChInfo[pItem->Head.wPara];

	if (pCh->ndetecteTonetype == OCT_DETECT_R2)
	{
		if(pItem->Msg.wN[0] == FR2)
		{
			nRt = OctStopFR2Detect(pCh);
		}
		else if (pItem->Msg.wN[0] == BR2)
		{
			nRt = OctStopBR2Detect(pCh);
		}
		if (nRt != -1 )
		{
			if (-1 != OctStartDtmfDetect(pCh))
			{
				pCh->ndetecteTonetype = OCT_DETECT_DTMF;
			}
			else
			{
				pCh->ndetecteTonetype = OCT_DETECT_NONE;
			}
		}
	}
}

void SysToOctCmd_SET_TA_PARA(POCT_BRDINFO pB, PFIFOMSGITEM pItem)
{
	int i;
	//printf("come into %s\n",__FUNCTION__);
	//for(i=0; i<12; i++)
	//	printf("%d\n",pItem->Msg.wN[i]);
	OctSetToneDetectorPara(pItem->Msg.wN, 0);
	if (oct_num == 2)
	{
		OctSetToneDetectorPara(pItem->Msg.wN, 1);
	}
}

void SysToOctCmd_START_TA(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	//printf("come into %s\n",__FUNCTION__);
	return;	                               /*digital gateway,detect tone when create tdm termination*/
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	OctStartToneDetect(pCh);
}

void SysToOctCmd_STOP_TA(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	//printf("come into %s\n",__FUNCTION__);
	return;				      /*digital gateway,detect tone when create tdm termination*/
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	OctStopToneDetect(pCh);
}



static int StopTapBuffer(tOCTVC1_HANDLE f_hVocTerm, int octid)
{
    /*************************************************************************\
     * Stop the recording of the tap buffer.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD VocTermTapStopCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_RSP VocTermTapStopRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecute;
        tOCT_UINT32                             ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_DEF(&VocTermTapStopCmd);
        VocTermTapStopCmd.hTerm = f_hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_SWAP(&VocTermTapStopCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &VocTermTapStopCmd;
        CmdExecute.pRsp           = &VocTermTapStopRsp;
        CmdExecute.ulMaxRspLength = sizeof(VocTermTapStopRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

void SysToOctCmd_InitIPSide(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	struct timeval tv;
	CIPSideInfo IPInfo;
	COpenResource openS;
	OCT_ASSERT(IP_BOARD_ID == pB->nBId);  //必须是IP卡
	OCT_ASSERT(sizeof(CIPSideInfo) == pItem->Head.wDataLen);
	
	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);

	memcpy(&IPInfo,pItem->Msg.ucN,sizeof(CIPSideInfo));
	
	OCT_ASSERT(IPInfo.usRtpPortLow > 0);
	OCT_ASSERT(IPInfo.usRtpPortHigh > IPInfo.usRtpPortLow);
	OCT_ASSERT(IPInfo.usRtpPortHigh - IPInfo.usRtpPortLow >= 2 * SGW_IP_CH_NUM);
	
	nRecModeEnable = IPInfo.nRecModeEnable;
	debug_print(LOG_INFO,"In OCT: SysToOctCmd_InitIPSide nRecModeEnable= %d\n",nRecModeEnable);
	
	if(FALSE == g_bOctExist)
	{
		debug_print(LOG_INFO,"In OCT: OCTInitApplication fail at line %d\n",__LINE__);
		
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_FAIL,0,NULL,NULL);
		return;
	}

	strcpy(openS.szOCTIP, IPInfo.szOctIPAddr[0]);
	if(OCTOpenNetworkResources(&openS,0) != 0)
	{
		debug_print(LOG_INFO,"In OCT: OCTOpenNetworkResources failed\n");
		
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_FAIL,0,NULL,NULL);
		return;
	}
	if (oct_num == 2)
	{
		strcpy(openS.szOCTIP, IPInfo.szOctIPAddr[1]);
		if (OCTOpenNetworkResources(&openS,1) != 0)
		{
			debug_print(LOG_INFO, "In OCT: OCTOpenNetworkResources failed\n");
			
			OCTSendMsgToSys(OCTCMD_INITBOARD_CB, pB->nBId, OCT_FAIL, 0, NULL, NULL);
			return;
		}
	}

	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	
	if(OCTCreate_IPSide(&IPInfo) != 0)
	{
		debug_print(LOG_INFO,"In OCT: OCTCreate_IPSide failed\n");
		
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_FAIL,0,NULL,NULL);
		return;
	}
	
	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	

//	pB->pChInfo[0].ulDtmfTone = OctGenerateDtmf(5);

	g_nInitBoard++;

	if(OCT_BOARD_NUM == g_nInitBoard)
	{
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_SUCCESS,0,NULL,NULL);
	}
	
}

void SysToOctCmd_ResetIPSide(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	OCT_ASSERT(IP_BOARD_ID == pB->nBId);
	
	pB->nDtmfSendType = pItem->Msg.nN[0];
	pB->nDtmfPayload  = pItem->Msg.nN[1]; 

	pB->nSizeG711ALaw = pItem->Msg.nN[2] * 8;
	pB->nSizeG711ULaw = pItem->Msg.nN[3] * 8;
	pB->nSizeGSM      = pItem->Msg.nN[4] * 8;
	pB->nSizeG729     = pItem->Msg.nN[5] * 8;
	pB->nSizeG723     = pItem->Msg.nN[6] * 8;
	pB->nSizeIlbc     = pItem->Msg.nN[7] * 8;
	pB->nSizeG722     = pItem->Msg.nN[8] * 8;
	pB->nSizeAMR      = pItem->Msg.nN[9] * 8;
	pB->nSizeSilk	  = pItem->Msg.nN[10] * 8;
	pB->nSizeOpus	  = pItem->Msg.nN[11] * 8;
	pB->nSizeSilk_8K  = pItem->Msg.nN[12] * 8;
	pB->nSizeOpus_8K  = pItem->Msg.nN[13] * 8;
	
	pB->nRateG711ALaw = pItem->Msg.nN[14];
	pB->nRateG711ULaw = pItem->Msg.nN[15];
	pB->nRateGSM	  = pItem->Msg.nN[16];
	pB->nRateG729	  = pItem->Msg.nN[17];
	pB->nRateG722	  = pItem->Msg.nN[18];
	pB->nRateG723	  = pItem->Msg.nN[19];
	pB->nRateIlbc	  = pItem->Msg.nN[20];
	pB->nRateAMR	  = pItem->Msg.nN[21];
	pB->nRateSilk	  = pItem->Msg.nN[22];
	pB->nRateOpus	  = pItem->Msg.nN[23];
	pB->nRateSilk_8K  = pItem->Msg.nN[24];
	pB->nRateOpus_8K  = pItem->Msg.nN[25];

	g_AppCfg.ulTxEnableSilenceSuppressionFlag = pItem->Msg.nN[26];
	g_AppCfg.ulJitterBuffer = (80 + pItem->Msg.nN[27]) * 8;
	g_AppCfg.lIPEnergy = pItem->Msg.nN[28];
	g_AppCfg.nEnableIPAGC = pItem->Msg.nN[36];
	g_AppCfg.lIPTxAgcEnergy = pItem->Msg.nN[37];
	g_AppCfg.ulRxAdaptiveNoiseReductionFlag = pItem->Msg.nN[29];

	g_AppCfg.ulRxJitterMode = pItem->Msg.nN[30];
	g_AppCfg.ulRxJitterUnderrunLead = pItem->Msg.nN[31] * 8;
	g_AppCfg.ulRxJitterOverrunLead = pItem->Msg.nN[32] * 8;
	g_AppCfg.ulRxJitterMinDelay = pItem->Msg.nN[33] * 8;
	g_AppCfg.ulRxJitterDelayDecreaseRatio = pItem->Msg.nN[34];
	g_AppCfg.ulRxJitterDelayIncreaseMax = pItem->Msg.nN[35] * 8;

}

void SysToOctCmd_InitTDMSide(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int i;
	struct timeval tv;

	//for E1,T1
	int nCardType = 0;
	int nPayload = 0;
	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	
#if defined(SBC_500)||defined(SBC_1000)||defined(SBC60)
#else
	OCT_ASSERT( (0 < pItem->Head.wPara) && (pItem->Head.wPara < OCT_BOARD_NUM) );
	if (pB->nBId == 1)                           //执行一次就够了 
	{
#endif
		g_AppCfg.ulTxEnableSilenceSuppressionFlag = pItem->Msg.nN[0];  
		g_AppCfg.ulJitterBuffer = (80+pItem->Msg.nN[1])*8;
		g_AppCfg.ulFskMode = pItem->Msg.nN[2];
		g_AppCfg.lDtmfEnergy = pItem->Msg.nN[3];
		g_AppCfg.lToneEnergy = pItem->Msg.nN[4];
		g_AppCfg.lEchoMask = pItem->Msg.nN[5];
		g_AppCfg.lDebugLevel = pItem->Msg.nN[6];

		g_AppCfg.lT38FaxRateManagement = pItem->Msg.nN[23];
		g_AppCfg.lT38EcmEnableFlag = pItem->Msg.nN[24];
		g_AppCfg.lT38FaxUdpEC = pItem->Msg.nN[25];
		g_AppCfg.lT38MaxBitRate = pItem->Msg.nN[26];
		g_AppCfg.lT38Version = pItem->Msg.nN[27];
		g_AppCfg.lFaxMode = pItem->Msg.nN[28];
		g_AppCfg.lPassThroughPayload = pItem->Msg.nN[29];
		nPayload = pItem->Msg.nN[30];	//payload
		nCardType =  pItem->Msg.nN[31];//for E1,T1
		g_AppCfg.lIPEnergy = pItem->Msg.nN[32];
		g_AppCfg.lTDMEnergy = pItem->Msg.nN[33];
		
		g_AppCfg.nEnablePSTNAGC = pItem->Msg.nN[57];
		g_AppCfg.lTDMTxAgcEnergy = pItem->Msg.nN[58];
		
		g_AppCfg.nEnableIPAGC = pItem->Msg.nN[59];
		g_AppCfg.lIPTxAgcEnergy = pItem->Msg.nN[60];

		/*printf("in %s at line %d in file %s,g_AppCfg.lTDMTxAgcEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lTDMTxAgcEnergy);
		printf("in %s at line %d in file %s,g_AppCfg.nEnablePSTNAGC = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.nEnablePSTNAGC);
		printf("in %s at line %d in file %s,g_AppCfg.lTDMEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lTDMEnergy);

		printf("in %s at line %d in file %s,g_AppCfg.nEnableIPAGC = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.nEnableIPAGC);
		printf("in %s at line %d in file %s,g_AppCfg.lIPTxAgcEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lIPTxAgcEnergy);*/

		g_AppCfg.l1100hzMinDurationMs = pItem->Msg.nN[34];
		g_AppCfg.l2100hzMinDurationMs = pItem->Msg.nN[35];
		g_AppCfg.ulRxAdaptiveNoiseReductionFlag = pItem->Msg.nN[36];
		
		g_AppCfg.ulRxJitterMode = pItem->Msg.nN[37];
		g_AppCfg.ulRxJitterUnderrunLead = pItem->Msg.nN[38]*8;
		g_AppCfg.ulRxJitterOverrunLead = pItem->Msg.nN[39]*8;
		g_AppCfg.ulRxJitterMinDelay = pItem->Msg.nN[40]*8;
		g_AppCfg.ulRxJitterDelayDecreaseRatio = pItem->Msg.nN[41];
		g_AppCfg.ulRxJitterDelayIncreaseMax = pItem->Msg.nN[42]*8;

		//add by ym for OS-7304 2012/11/3 SS1增加静音检测
		g_AppCfg.lSilenceDetectFlag = pItem->Msg.nN[43];
		g_AppCfg.lSilenceEnergyThreshold = pItem->Msg.nN[44];
		g_AppCfg.lSilenceTimeThreshold = pItem->Msg.nN[45] * 1000;


		nRecModeEnable = pItem->Msg.nN[52];
		
		//增加参数，别忘了修改这个索引，通道总数总是在最后一个位置
		SGW_TDM_CH_NUM = pItem->Msg.nN[62];





		debug_print(LOG_INFO,"In OCT: ulJitterBuffer= %d\n",g_AppCfg.ulJitterBuffer);
		
		debug_print(LOG_INFO,"In OCT: SilenceSuppression = %d\n",g_AppCfg.ulTxEnableSilenceSuppressionFlag);
		
		debug_print(LOG_INFO,"In OCT: ulFskMode= %d\n",g_AppCfg.ulFskMode);
		
		debug_print(LOG_INFO,"In OCT: lDtmfEneryg= %d\n",g_AppCfg.lDtmfEnergy);
		
		debug_print(LOG_INFO,"In OCT: lToneEneryg= %d\n",g_AppCfg.lToneEnergy);
		
		debug_print(LOG_INFO,"In OCT: lEchoMask= %x\n",g_AppCfg.lEchoMask);
		
		debug_print(LOG_INFO,"In OCT: lDebugLevel= %x\n",g_AppCfg.lDebugLevel);
		
		debug_print(LOG_INFO,"In OCT: lT38FaxRateManagement= %x\n",g_AppCfg.lT38FaxRateManagement);
		
		debug_print(LOG_INFO,"In OCT: lT38EcmEnableFlag= %x\n",g_AppCfg.lT38EcmEnableFlag);
		
		debug_print(LOG_INFO,"In OCT: lT38FaxUdpEC= %x\n",g_AppCfg.lT38FaxUdpEC);
		
		debug_print(LOG_INFO,"In OCT: lT38MaxBitRate= %x\n",g_AppCfg.lT38MaxBitRate);
		
		debug_print(LOG_INFO,"In OCT: lT38Version= %x\n",g_AppCfg.lT38Version);
		
		debug_print(LOG_INFO,"In OCT: lFaxMode= %x\n",g_AppCfg.lFaxMode);
		
		debug_print(LOG_INFO,"In OCT: lPassThroughPayload= %d\n",g_AppCfg.lPassThroughPayload);
		
		debug_print(LOG_INFO,"In OCT: nCardType= %d\n",nCardType);
		
		debug_print(LOG_INFO, "In OCT: nPayload= %d\n", nPayload);
		
		debug_print(LOG_INFO,"In OCT: lIPEnergy= %d\n",g_AppCfg.lIPEnergy);
		
		debug_print(LOG_INFO,"In OCT: lTDMEnergy= %d\n",g_AppCfg.lTDMEnergy);
		
		debug_print(LOG_INFO,"In OCT: NoiseReduction= %d\n",g_AppCfg.ulRxAdaptiveNoiseReductionFlag);

		debug_print(LOG_INFO,"In OCT: ulRxJitterMode= %d\n",g_AppCfg.ulRxJitterMode);

		debug_print(LOG_INFO,"In OCT: ulRxJitterUnderrunLead= %d\n",g_AppCfg.ulRxJitterUnderrunLead);

		debug_print(LOG_INFO,"In OCT: ulRxJitterOverrunLead= %d\n",g_AppCfg.ulRxJitterOverrunLead);

		debug_print(LOG_INFO,"In OCT: ulRxJitterMinDelay= %d\n",g_AppCfg.ulRxJitterMinDelay);

		debug_print(LOG_INFO,"In OCT: ulRxJitterDelayDecreaseRatio= %d\n",g_AppCfg.ulRxJitterDelayDecreaseRatio);

		debug_print(LOG_INFO,"In OCT: ulRxJitterDelayIncreaseMax= %d\n",g_AppCfg.ulRxJitterDelayIncreaseMax);

		debug_print(LOG_INFO, "In OCT: lSilenceDetectFlag= %d\n", g_AppCfg.lSilenceDetectFlag);

		debug_print(LOG_INFO, "In OCT: lSilenceEnergyThreshold= %d\n", g_AppCfg.lSilenceEnergyThreshold);

		debug_print(LOG_INFO, "In OCT: lSilenceTimeThreshold= %d\n", g_AppCfg.lSilenceTimeThreshold);
		
		debug_print(LOG_INFO,"In OCT: SGW_TDM_CH_NUM= %d, AUTHE1 %d\n",SGW_TDM_CH_NUM, pItem->Msg.nN[61]);

		debug_print(LOG_INFO,"In OCT: nRecModeEnable= %d\n",nRecModeEnable);

		/*初始化记录play buffer的结构体数组*/
		for(i=0; i< MAX_BUF_NUM; i++)
		{
			play_buffer[0][i] = (PLAY_BUF *)malloc(sizeof(PLAY_BUF));
			if(NULL == play_buffer[0][i])
			{
				debug_print(LOG_ERR, "malloc play_buffer[%d] failed\n", i);
				return;
			}
			memset(play_buffer[0][i], 0, sizeof(PLAY_BUF));
			play_buffer[0][i]->handle = cOCTVC1_HANDLE_INVALID;
		}

		if (oct_num == 2)
		{
			for(i=0; i< MAX_BUF_NUM; i++)
			{
				play_buffer[1][i] = (PLAY_BUF *)malloc(sizeof(PLAY_BUF));
				if (NULL == play_buffer[1][i])
				{
					debug_print(LOG_ERR, "malloc play_buffer[%d] failed\n", i);
					return;
				}
				memset(play_buffer[1][i], 0, sizeof(PLAY_BUF));
				play_buffer[1][i]->handle = cOCTVC1_HANDLE_INVALID;
			}
		}

		
#if defined(SBC_500)||defined(SBC_1000)||defined(SBC60)
		return;
#else
	}
#endif

	//这个其实不必要
	if(FALSE == g_bOctExist)
	{
		debug_print(LOG_INFO,"In OCT: OCTInitApplication fail at line %d\n",__LINE__);
		
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_FAIL,0,NULL,NULL);
		return;
	}
	
	int ts[16];
	ts[0] = pItem->Msg.nN[7];
	ts[1] = pItem->Msg.nN[8];
	ts[2] = pItem->Msg.nN[9];
	ts[3] = pItem->Msg.nN[10];
	ts[4] = pItem->Msg.nN[11];
	ts[5] = pItem->Msg.nN[12];
	ts[6] = pItem->Msg.nN[13];
	ts[7] = pItem->Msg.nN[14];
	ts[8] = pItem->Msg.nN[15];
	ts[9] = pItem->Msg.nN[16];
	ts[10] = pItem->Msg.nN[17];
	ts[11] = pItem->Msg.nN[18];
	ts[12] = pItem->Msg.nN[19];
	ts[13] = pItem->Msg.nN[20];
	ts[14] = pItem->Msg.nN[21];
	ts[15] = pItem->Msg.nN[22];


	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	

	//create user tone before create tdm side!
	WORD wDefaultPara[20];
	wDefaultPara[0] = pItem->Msg.nN[46];// 450;
	wDefaultPara[1] = pItem->Msg.nN[47];// 0;
	wDefaultPara[2] = 1100;
	wDefaultPara[3] = 2100;
	wDefaultPara[4] = 12850;
	wDefaultPara[5] = 20560;
	wDefaultPara[6] = pItem->Msg.nN[48];//BusyTonePeriod 700;
	wDefaultPara[7] = 1488;
	wDefaultPara[8] = 800;
	wDefaultPara[9] = 1200;
	wDefaultPara[10] = 1500;
	wDefaultPara[11] = 995;
	wDefaultPara[12] = pItem->Msg.nN[49];//BusyTonePeriod1 700;
	wDefaultPara[13] = pItem->Msg.nN[50];//BusyTonePeriod2 700;
	wDefaultPara[14] = pItem->Msg.nN[51];//BusyTonePeriod3 700;
	wDefaultPara[15] = pItem->Msg.nN[53];  //TDM侧提供回铃音的频率设置
	wDefaultPara[16] = pItem->Msg.nN[54];
	wDefaultPara[17] = pItem->Msg.nN[55];  //IP侧提供回铃音的频率设置
	wDefaultPara[18] = pItem->Msg.nN[56];
	wDefaultPara[19] = pItem->Msg.nN[61]; //授权的PCM资源数

	g_nAuthPCM = wDefaultPara[19];

	OctSetToneDetectorPara(wDefaultPara, 0);
	if (oct_num == 2)
	{
		OctSetToneDetectorPara(wDefaultPara, 1);
	}


	if(OCTCreate_TDMSide(pItem->Head.wPara,ts,nPayload,nCardType,wDefaultPara[19]) != 0)
	{
		debug_print(LOG_INFO,"OCTCreate_TDMSide fail at line %d\n",__LINE__);
		
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_FAIL,0,NULL,NULL);
		return;
	}
	
	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	

	g_nInitBoard++;

	if(OCT_BOARD_NUM == g_nInitBoard)
	{
		OCTSendMsgToSys(OCTCMD_INITBOARD_CB,pB->nBId,OCT_SUCCESS,0,NULL,NULL);
	}
	
	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	

	if (pItem->Head.wPara == 1)     //创建一次就够了
	{
		OctCreatePlayTone(0, wDefaultPara);   //用于播放的信号音先创建好
		if (oct_num == 2)
		{
			OctCreatePlayTone(1, wDefaultPara);   //用于播放的信号音先创建好
		}
		//OctCreateDTMFTone();
	}

	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u\n",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);
	
}

void SysToOctCmd_ResetTDMSide(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int i;
	struct timeval tv;

	//for E1,T1
	int nCardType = 0;
	int nPayload = 0;
	gettimeofday(&tv,NULL);
	debug_print(LOG_INFO,"%s at line %d %u:%u",__FUNCTION__,__LINE__,tv.tv_sec,tv.tv_usec);

	OCT_ASSERT( (0 < pItem->Head.wPara) && (pItem->Head.wPara < OCT_BOARD_NUM) );
		
	g_AppCfg.ulFskMode = pItem->Msg.nN[1];
	g_AppCfg.lDtmfEnergy = pItem->Msg.nN[2];
	g_AppCfg.lToneEnergy = pItem->Msg.nN[3];
	if (g_AppCfg.lTDMEnergy != pItem->Msg.nN[0] 
		|| g_AppCfg.lEchoMask != pItem->Msg.nN[4] 
		|| g_AppCfg.lSilenceDetectFlag != pItem->Msg.nN[14])//add by ym for OS-7304 2012/11/3 SS1增加静音检测
	{
		int nBCh;
		PBCH_INFO pCh = NULL;
		if (g_AppCfg.lTDMEnergy != pItem->Msg.nN[0] 
			|| g_AppCfg.lSilenceDetectFlag != pItem->Msg.nN[14])//add by ym for OS-7304 2012/11/3 SS1增加静音检测
		{
			g_AppCfg.lTDMEnergy = pItem->Msg.nN[0];
			g_AppCfg.nEnablePSTNAGC = pItem->Msg.nN[17];
			g_AppCfg.lTDMTxAgcEnergy = pItem->Msg.nN[18];

			g_AppCfg.lSilenceDetectFlag = pItem->Msg.nN[14];
			ModTDMTerm(pItem->Head.wPara);
		}
		if(g_AppCfg.lEchoMask != pItem->Msg.nN[4])
		{
			g_AppCfg.lEchoMask = pItem->Msg.nN[4];
		}
		for(nBCh = 0;nBCh < SGW_TDM_CH_NUM; nBCh ++)
		{
			pCh = &pBoardInfo[TDM_BOARD_ID]->pChInfo[nBCh];
			if(pCh->nConnectCh == -1)
			{
				CloseTDMTerm(pCh);
				//OpenTDMTerm(pCh);
			}
		}
	}

	g_AppCfg.lT38FaxRateManagement = pItem->Msg.nN[5];
	g_AppCfg.lT38EcmEnableFlag = pItem->Msg.nN[6];
	g_AppCfg.lT38FaxUdpEC = pItem->Msg.nN[7];
	g_AppCfg.lT38MaxBitRate = pItem->Msg.nN[8];
	g_AppCfg.lT38Version = pItem->Msg.nN[9];
	g_AppCfg.lFaxMode = pItem->Msg.nN[10];
	g_AppCfg.lPassThroughPayload = pItem->Msg.nN[11];
	g_AppCfg.l1100hzMinDurationMs = pItem->Msg.nN[12];
	g_AppCfg.l2100hzMinDurationMs = pItem->Msg.nN[13];

	//add by ym for OS-7304 2012/11/3 SS1增加静音检测
	g_AppCfg.lSilenceEnergyThreshold = pItem->Msg.nN[15];
	g_AppCfg.lSilenceTimeThreshold = pItem->Msg.nN[16] * 1000;

}

void SysToOctCmd_CloseOCT(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	int i;
	OCT_ASSERT( (0 <= pItem->Head.wPara) && (pItem->Head.wPara < OCT_BOARD_NUM) );
	if(g_nInitBoard-- == 0)
	{
		return;
	}
//#if 0
	if(IP_BOARD_ID == pItem->Head.wPara)
	{
		//OCT_ASSERT(OCTClose_IPSide() == 0);
		OCTClose_IPSide();
	}
	else
	{
		OCT_ASSERT(OCTClose_TDMSide(pItem->Head.wPara) == 0);
		CloseUserTone(0);
		FreePlayList(0);
		if (oct_num == 2)
		{
			CloseUserTone(1);
			FreePlayList(1);
		}
	}
#if 0
	OCT_ASSERT(OCTClose_IPSide() == 0);
	for(i = 1;i < OCT_BOARD_NUM;++i)
	{
		OCT_ASSERT(OCTClose_TDMSide(i) == 0);
	}
#endif
	
	//printf("SysToOctCmd_CloseOCT\n");
}

void SysToOctCmd_START_RCVFSK(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
    //printf("come into %s\n",__FUNCTION__);

    PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
    //printf("Board %d ch %d Start Rcv CallerID\n",pCh->nBId,pCh->wBCh);
    OctStartRcvFSK(pCh);
}

void SysToOctCmd_STOP_RCVFSK(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
    //printf("come into %s\n",__FUNCTION__);

    PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
    //printf("Board %d ch %d Stop Rcv CallerID\n",pCh->nBId,pCh->wBCh);
    OctStopRcvFSK(pCh);
}

void SysToOctCmd_SENDFSK(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int i;
	//printf("come into %s\n",__FUNCTION__);
	
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	
	pCh->nFskLen = pItem->Head.wDataLen/sizeof(WORD);	
	pCh->pwFskData = (char *)malloc(sizeof(WORD)*pCh->nFskLen);
	memcpy(pCh->pwFskData,pItem->Msg.wN,sizeof(WORD)*pCh->nFskLen);
	//for(i=0; i<pCh->nFskLen; i++)
		//printf("octfsk[%d] = %d\n",i,pCh->pwFskData[i]);
	OctStartSendFSK(pCh);
}

void SysToOctCmd_STOP_SENDFSK(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	//printf("come into %s\n",__FUNCTION__);

	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	
	OctStopSendFSK(pCh);
}

void SysToOctCmd_START_DETECT_VOICE(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	//printf("come into %s\n",__FUNCTION__);
	if(pCh->ucDetectionState == 0)
	{
		pCh->ucDetectionState = 1;
		pCh->nDetectionCnt = 0;
		pCh->nValidEnergyCnt = 0;
	}
}

void SysToOctCmd_OPEN_EC(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	pCh->bEcOpen = TRUE;
	//OCT_TermEchoCancel(pCh);
}


void SysToOctCmd_CLOSE_EC(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	pCh->bEcOpen = FALSE;
	//OCT_TermEchoCancel(pCh);
}

void SysToOctCmd_SetSyslogLevel(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	g_AppCfg.lDebugLevel = pItem->Head.wPara;
}

void SysToOctCmd_OPEN_CapPacket(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	OCTStartTrace(0);
#ifdef MAVELL_LINUX
	OCTStartTrace(1);
#endif
	return;
}

void SysToOctCmd_CLOSE_CapPacket(POCT_BRDINFO pB, PFIFOMSGITEM pItem)
{
	OCTStopTrace(0);
	if (oct_num == 2)
	{
		OCTStopTrace(1);
	}
	return;
}

int Ch2BId(int* nCh)
{
	int i;
	int temp_ch = *nCh - SGW_IP_CH_NUM;
	if(temp_ch < 0)
	{
		return IP_BOARD_ID;
	}
	
	*nCh -= SGW_IP_CH_NUM;

	for (i = 1;i < OCT_BOARD_NUM;++i)
	{
		temp_ch -= SGW_TDM_CH_NUM;
		if(temp_ch < 0)
		{
			return i;
		}
		
		*nCh -= SGW_TDM_CH_NUM ;
	}
	return -1;
}
//是否支持这种打包时长
//nRtpPayload 编码格式 nPtime 打包时长
BOOL IsSupportPtime(int nRtpPayload, int nPtime)
{
	int i = 0;
	static int nPtimeArr_AU[] = { 10, 20, 30, 40, 50, 60 };
	static int nPtimeArr_G722[] = { 10, 20, 30, 40 };             //Modify 2016-04-27 fangbo 打包时长去掉5，驱动不支持
	static int nPtimeArr_G723[] = { 30, 60 };
	static int nPtimeArr_G729[] = { 10, 20, 30, 40, 50, 60 };     //Modify by fangbo 2016-05-03 for MN-1432 是否支持10ms--90ms打包时长 
	static int nPtimeArr_AMR[] = { 20, 40, 60};
	static int nPtimeArr_ILBC[] = { 20, 30, 40, 60 };
	static int nPtimeArr_SILK[] = { 20, 40, 60, 80, 100 };
	static int nPtimeArr_OPUS[] = { 10, 20, 40, 60 };
	switch (nRtpPayload)
	{
	case 0://U 率
	case 8://A 率
		for (i = 0; i < sizeof(nPtimeArr_AU) / sizeof(int); i++)
		{
			if (nPtimeArr_AU[i] == nPtime) return TRUE;
		}
		break;
	case 4://G723
		for (i = 0; i < sizeof(nPtimeArr_G723) / sizeof(int); i++)
		{
			if (nPtimeArr_G723[i] == nPtime) return TRUE;
		}
		break;
	case 9://G722
		for (i = 0; i < sizeof(nPtimeArr_G722) / sizeof(int); i++)
		{
			if (nPtimeArr_G722[i] == nPtime) return TRUE;
		}
		break;
	case 18://G729
        for (i = 0; i < sizeof(nPtimeArr_G729) / sizeof(int); i++)
		{
			if (nPtimeArr_G729[i] == nPtime) return TRUE;
		}
		break;
	case 96://AMR	
		for (i = 0; i < sizeof(nPtimeArr_AMR) / sizeof(int); i++)
		{
			if (nPtimeArr_AMR[i] == nPtime) return TRUE;
		}
		break;
	case 98://ILBC
		for (i = 0; i < sizeof(nPtimeArr_ILBC) / sizeof(int); i++)
		{
			if (nPtimeArr_ILBC[i] == nPtime) return TRUE;
		}
		break;
	case 100://silk
	case 103://silk_8K
		for (i = 0; i < sizeof(nPtimeArr_SILK) / sizeof(int); i++)
		{
			if (nPtimeArr_SILK[i] == nPtime) return TRUE;
		}
		break;
	case 102://opus
	case 104://opus_8K
		for (i = 0; i < sizeof(nPtimeArr_OPUS) / sizeof(int); i++)
		{
			if (nPtimeArr_OPUS[i] == nPtime) return TRUE;
		}
		break;
	}
	return FALSE;
}
unsigned long GetPacketSize(int nRtpPayload)
{
	switch(nRtpPayload)
	{
	case 0:
		return pBoardInfo[0]->nSizeG711ULaw;
	case 4:
		return pBoardInfo[0]->nSizeG723;
	case 8:
		return pBoardInfo[0]->nSizeG711ALaw;
	case 9:
		return pBoardInfo[0]->nSizeG722;
	case 18:
		return pBoardInfo[0]->nSizeG729;
	case 96:
		return pBoardInfo[0]->nSizeAMR;
	case 98:
		return pBoardInfo[0]->nSizeIlbc;
	case 100://silk
		return pBoardInfo[0]->nSizeSilk;
	case 102://opus
		return pBoardInfo[0]->nSizeOpus;
	case 103://silk_8K
		return pBoardInfo[0]->nSizeSilk_8K;
	case 104://opus_8K
		return pBoardInfo[0]->nSizeOpus_8K;
	}
	return -1;
}

unsigned long GetPacketRate(int nRtpPayload)
{
	switch(nRtpPayload)
	{
	case 0:
		return pBoardInfo[0]->nRateG711ULaw;
	case 4:
		return pBoardInfo[0]->nRateG723;
	case 8:
		return pBoardInfo[0]->nRateG711ALaw;
	case 9:
		return pBoardInfo[0]->nRateG722;
	case 18:
		return pBoardInfo[0]->nRateG729;
	case 96:
		return pBoardInfo[0]->nRateAMR;
	case 98:
		return pBoardInfo[0]->nRateIlbc;
	case 100://silk
		return pBoardInfo[0]->nRateSilk;
	case 102://opus
		return pBoardInfo[0]->nRateOpus;
	case 103://silk_8K
		return pBoardInfo[0]->nRateSilk_8K;
	case 104://opus_8K
		return pBoardInfo[0]->nRateOpus_8K;
	}
	return -1;
}

unsigned long TransferEncodingCode(int nRtpPayload)
{
	switch(nRtpPayload)
	{
	case 0:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW;
	case 4:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_G723_1;
	case 8:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
	case 9:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_G722_64;
	case 18:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_G729AB_8;
	case 96:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_AMR_RTP;
	case 98:
		return cOCTVOCNET_PKT_D_TYPE_ENUM_ILBC;
	case 100://silk
		return cOCTVOCNET_PKT_D_TYPE_ENUM_SILK_16_KHZ;
	case 102://opus
	case 104://opus_8K
		return cOCTVOCNET_PKT_D_TYPE_ENUM_OPUS;
	case 103://silk_8K
		return cOCTVOCNET_PKT_D_TYPE_ENUM_SILK_8_KHZ;
	}
	return -1;
}

BOOL IsPayloadG729(int nRtpPayload)
{
    return (18 == nRtpPayload);
}

BOOL IsPayloadG723(int nRtpPayload)
{
    return (4 == nRtpPayload);
}

BOOL IsPayloadILBC(int nRtpPayload)
{
    return (98 == nRtpPayload);
}

BOOL IsPayloadG711(int nRtpPayload)
{
    return (0 == nRtpPayload || 8 == nRtpPayload);
}

//+++start add by ym for MN-1156  G723，amr编码使用量需要限制
BOOL IsPayloadG723orAMR(int nRtpPayload)
{
    return (4 == nRtpPayload || 96 == nRtpPayload);
}
//+++end add by ym for MN-1156  G723，amr编码使用量需要限制

BOOL IsPayloadSilk(int nRtpPayload)
{
	return (100 == nRtpPayload || 103 == nRtpPayload);
}

BOOL IsPayloadOpus(int nRtpPayload)
{
	return (102 == nRtpPayload || 104 == nRtpPayload);
}
BOOL IsPayloadAMR(int nRtpPayload)
{
	return (96 == nRtpPayload);
}

unsigned long TransferPcmPayload(int nRtpPayload)
{
	switch(nRtpPayload)
	{
	case 0:
		return cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_U;
	case 8:
		return cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A;
		//暂时不知道g729是多少
	default:
		return cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A;
	}
	return -1; 
}

BOOL CloseRtpSession(int nBCh)
{
	if((nBCh < 0) || (nBCh >= SGW_IP_CH_NUM))
	{
		debug_print(LOG_INFO,"CloseRtpSession fail at invalid parameter\n");
		
		return FALSE;
	}
	POCT_BRDINFO pB = pBoardInfo[IP_BOARD_ID];
#ifdef DEBUG
	struct timeval tv;
	gettimeofday(&tv,NULL);
#endif
    if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[nBCh].ulRtpMemberId)
    {
        tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS                 CmdSendParms;
        tOCT_UINT32                                       ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
		RtpSessionDeactivateMemberCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
        RtpSessionDeactivateMemberCmd.hRtpSession     = pB->pChInfo[nBCh].hRtpSession;
        RtpSessionDeactivateMemberCmd.ulLocalMemberId = pB->pChInfo[nBCh].ulRtpMemberId;
        mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);
#ifndef FAST_OCT
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionDeactivateMemberCmd;
        CmdExecuteParms.pRsp           = &RtpSessionDeactivateMemberRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);

        if (cOCTVC1_RC_OK != ulResult)
        {            
            debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			
            //return FALSE;
        }
		else
		{
			pB->pChInfo[nBCh].ulRtpMemberId = cOCTVC1_HANDLE_INVALID;
		}
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &RtpSessionDeactivateMemberCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdSendParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			//return FALSE;
		}
#endif
    }

    /*************************************************************************\
     * Close RTP session B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[nBCh].hRtpSession.aulHandle[0])
    {
        tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS     CmdSendParms;
        tOCT_UINT32                           ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
		RtpSessionCloseCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
        RtpSessionCloseCmd.hRtpSession = pB->pChInfo[nBCh].hRtpSession;
        mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);
#ifndef FAST_OCT
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionCloseCmd;
        CmdExecuteParms.pRsp           = &RtpSessionCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);

        if (cOCTVC1_RC_OK != ulResult)
        {            
            debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			
            //return FALSE;
        }
		else
		{
			pB->pChInfo[nBCh].hRtpSession.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &RtpSessionCloseCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdSendParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			//return FALSE;
		}
#endif
    }

    /*************************************************************************\
     * Close voice termination B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[nBCh].hVocTerm.aulHandle[0])
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS    CmdSendParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
		TermCloseCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
        TermCloseCmd.hTerm = pB->pChInfo[nBCh].hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);
#ifndef FAST_OCT
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermCloseCmd;
        CmdExecuteParms.pRsp           = &TermCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			
            return FALSE;
        }
		else
		{
			pB->pChInfo[nBCh].hVocTerm.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &TermCloseCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdSendParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			return FALSE;
		}
#endif
    }

    return TRUE;
}

int CloseTDMTerm(PBCH_INFO pCh)
{
	if (cOCTVC1_HANDLE_INVALID != pCh->hVocTerm.aulHandle[0])
	{
		tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
		tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS    CmdSendParms;
		tOCT_UINT32                          ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
		TermCloseCmd.Header.ulUserInfo = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;
		/*TermCloseCmd.hTerm = pB->pChInfo[i].hVocTermTDM;*/
		TermCloseCmd.hTerm = pCh->hVocTerm;
		mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);
#ifndef FAST_OCT
		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &TermCloseCmd;
		CmdExecuteParms.pRsp = &TermCloseRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);

		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side A) chid=%04d, rc = 0x%08x\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, ulResult);

			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			goto ErrorHandling;
		}
		/*pB->pChInfo[i].hVocTermTDM.aulHandle[0] = cOCTVC1_HANDLE_INVALID;*/
		pCh->hVocTerm.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &TermCloseCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdSendParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side A) chid=%04d, rc = 0x%08x\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, ulResult);

			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			goto ErrorHandling;
		}
#endif
	}
	else   //如果句柄已经是空了，说明之前关闭过了，这里正常不应该进来的。加上open的目的是为了防止忘记打开！
	{
		debug_print(LOG_INFO, "Info: chid=%04d close tdm,but handle is invalid!\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh);
		if ((g_nAuthPCM == 0xff) || (g_nAuthPCM > pCh->pcm))
		{
			OpenTDMTerm(pCh);
		}
	}

	return 0;

ErrorHandling:
	return -1;
}

int OpenTDMTerm(PBCH_INFO pCh)
{
	/*************************************************************************\
	* Open voice termination A.
	\*************************************************************************/
	{
		tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
		tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
		tOCTVC1_PKT_API_CMD_SEND_PARMS    CmdSendParms;
		tOCT_UINT32                         ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
		TermOpenCmd.Header.ulUserInfo = pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh;
		TermOpenCmd.ulProfileIndex = pCh->nBId;
		TermOpenCmd.ulOperState = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;
		TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
		TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
		TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
			|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);


		TermOpenCmd.ulTxTsstId = mOCTVC1_MAKE_TSST_ID((pCh->pcm % 8) / 4, pCh->chts * 4 + (pCh->pcm % 4));
		TermOpenCmd.ulRxTsstId = mOCTVC1_MAKE_TSST_ID((pCh->pcm % 8) / 4, pCh->chts * 4 + (pCh->pcm % 4));
		TermOpenCmd.hEventDestObj = g_AppCtx[pCh->pcm / 8].hForwarder;
		TermOpenCmd.ulEventDestObjPort = 0;
		TermOpenCmd.ulEventDestObjFifoId = g_AppCtx[pCh->pcm / 8].ulForwarderFifoId;
		TermOpenCmd.ulEventMask = cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_STATE_CHANGE | cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_PLAYOUT_STOP;
		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);
#ifndef FAST_OCT
		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &TermOpenCmd;
		CmdExecuteParms.pRsp = &TermOpenRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->pcm / 8].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A),chid=%04d, rc = 0x%08x\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, ulResult);

			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			goto ErrorHandling;
		}

		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);

		/*pBoardInfo[nBId]->pChInfo[i].hVocTermTDM = TermOpenRsp.hTerm;*/
		pCh->hVocTerm = TermOpenRsp.hTerm;

		pCh->ndetecteTonetype = OCT_DETECT_NONE;
		if (-1 != OctStartToneDetect(pCh))
		{
			pCh->ndetecteTonetype = OCT_DETECT_DTMF;
		}
		if (OPEN_ECHO_CANCEL == g_AppCfg.lEchoMask)
		{
			pCh->bEcOpen = TRUE;		
		}
		else
		{
			pCh->bEcOpen = FALSE;
		}
		OCT_TermEchoCancel(pCh);
#else
		/*
		* Send the command.
		*/
		mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
		CmdSendParms.pCmd = &TermOpenCmd;
		ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[pCh->pcm / 8].PktApiInfo.pPktApiSess, &CmdSendParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A),chid=%04d, rc = 0x%08x\n", pCh->nBId*SGW_IP_CH_NUM + pCh->wBCh, ulResult);

			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			goto ErrorHandling;
		}
#endif
	}

	return 0;
ErrorHandling:
	return -1;
}

int ModTDMTerm(int nBID)
{
	int i = 0;
	for(i = 0; i < oct_num; i++)
	{
		/*************************************************************************\
		* Modiry VQE Profile.
		\*************************************************************************/
		{
			tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD ModuleModifyProfileVqeCmd;
			tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP ModuleModifyProfileVqeRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS				   CmdExecuteParms;
			tOCT_UINT32 									   ulResult;

			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_DEF(&ModuleModifyProfileVqeCmd);
			ModuleModifyProfileVqeCmd.ulProfileIndex = nBID;
			if(g_AppCfg.nEnablePSTNAGC > 0)
			{
				ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC;
				ModuleModifyProfileVqeCmd.VqeProfile.lTxAutomaticLevelControlTargetDbm0 = g_AppCfg.lTDMTxAgcEnergy;

				//printf("in %s at line %d in file %s,g_AppCfg.lTDMEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lTDMTxAgcEnergy);
				//ModuleModifyProfileVqeCmd.VqeProfile.ulRxLevelControlMode = ;
				//ModuleModifyProfileVqeCmd.VqeProfile.lRxAutomaticLevelControlTargetDbm0 = g_AppCfg.lTDMTxAgcEnergy;
			}
			else
			{
				ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL;
				ModuleModifyProfileVqeCmd.VqeProfile.lTxLevelControlGainDb = g_AppCfg.lTDMEnergy;
			}
			//printf("in %s at line %d in file %s,g_AppCfg.lTDMEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lTDMEnergy);
			//add by ym for OS-7304 2012/11/3 SS1增加静音检测
			ModuleModifyProfileVqeCmd.VqeProfile.ulRxVoiceActivityDetectorEnableFlag = g_AppCfg.lSilenceDetectFlag;
			mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_SWAP(&ModuleModifyProfileVqeCmd);

			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &ModuleModifyProfileVqeCmd;
			CmdExecuteParms.pRsp = &ModuleModifyProfileVqeRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileVqeRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[i].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID failed (Side A), rc = 0x%08x\n", ulResult);
				
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
				return -1;
			}
		}
	}
	return 0;
}


void SysToOctCmd_DeActiveRtpMember(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int nBCh = pItem->Head.wPara;
	if (nBCh < SGW_IP_CH_NUM)
	{
		if ((nBCh < 0) || (nBCh >= SGW_IP_CH_NUM))
		{
			debug_print(LOG_INFO, "SysToOctCmd_DeActiveRtpMember fail param error at line %d %d %d\n", nBCh, pB->nBId, __LINE__);

			OCTSendMsgToSys(OCTCMD_DEACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
			return;
		}
		if (CloseRtpSession(nBCh))
		{
			OCTSendMsgToSys(OCTCMD_DEACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_SUCCESS, NULL);
		}
		else
		{
			OCTSendMsgToSys(OCTCMD_DEACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
		}
	}
	else
	{
		nBCh=nBCh-SGW_IP_CH_NUM;
		//printf("rebuild tdm term pB->nBId =%d nBCh=%d \n", pB->nBId,nBCh);
		if ((nBCh < 0) || (nBCh >= SGW_TDM_CH_NUM))
		{
			debug_print(LOG_INFO, "SysToOctCmd_DeActiveRtpMember fail param error at line %d %d %d\n", nBCh, TDM_BOARD_ID, __LINE__);
			return;
		}

		if (pBoardInfo[TDM_BOARD_ID]->pChInfo[nBCh].bCaptureFlag)
		{
			debug_print(LOG_INFO, "tdm chid=%04d is in capture,so just return. line %d\n", nBCh + SGW_IP_CH_NUM, __LINE__);
			return;
		}

		CloseTDMTerm(&pBoardInfo[TDM_BOARD_ID]->pChInfo[nBCh]);
		//OpenTDMTerm(&pBoardInfo[TDM_BOARD_ID]->pChInfo[nBCh]);
	}

	return;
}

//对指定term进行监听
void SysToOctCmd_StartRecorder(POCT_BRDINFO pB, PFIFOMSGITEM pItem)
{

	int nBCh = pItem->Head.wPara;

	int nRtpPayload = 8;
	//被监听通道在哪一片，监听通道就在哪一片。同一时刻只保留一片
	int octid = pB->pChInfo[nBCh].octid;	//取自被监听通道octid
	unsigned long ulEncodingCode = TransferEncodingCode(nRtpPayload);
	unsigned long ulRtpPacketSize = GetPacketSize(nRtpPayload);
	unsigned long ulRtpPacketRate = GetPacketRate(nRtpPayload);


	/*************************************************************************\
	* Set the media-coder parameters of the voice termination profile.
	\*************************************************************************/
	{
		tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
		tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		tOCT_UINT32                                        ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
		ModuleModifyProfileMcCmd.ulProfileIndex = /*cOCTVOCSAMPLES_TERM_PROFILE_INDEX*/IP_BOARD_ID;
		ModuleModifyProfileMcCmd.ulRestoreDefaultFlag = cOCT_TRUE;
		ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag = g_AppCfg.ulTxEnableSilenceSuppressionFlag;

		//静音抑制到时需改成可配置,但是要开启语言活动检测必须设置该项为TRUE
		//printf("***Silence Suppression Flag is %d\n",ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag);
		if (g_AppCfg.ulRxJitterMode == 1)
		{
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterMode = cOCTVC1_VSPMP_VOC_JITTER_ENUM_ADAPTIVE;
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterMinDelay = g_AppCfg.ulRxJitterMinDelay;
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterDelayDecreaseRatio = g_AppCfg.ulRxJitterDelayDecreaseRatio;
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterDelayIncreaseMax = g_AppCfg.ulRxJitterDelayIncreaseMax;
		}
		else
		{
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterMode = cOCTVC1_VSPMP_VOC_JITTER_ENUM_STATIC_ADJUSTMENT;
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterUnderrunLead = g_AppCfg.ulRxJitterUnderrunLead;
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterOverrunLead = g_AppCfg.ulRxJitterOverrunLead;
		}
		ModuleModifyProfileMcCmd.McProfile.ulRxJitterInitialDelay = g_AppCfg.ulJitterBuffer;

		BOOL bG729 = IsPayloadG729(nRtpPayload);
		BOOL bILBC = IsPayloadILBC(nRtpPayload);
		BOOL bG723 = IsPayloadG723(nRtpPayload);
		BOOL bG711 = IsPayloadG711(nRtpPayload);
		if (bG711)
		{
			ModuleModifyProfileMcCmd.McProfile.ulPcmLaw = /*cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_U*/TransferPcmPayload(nRtpPayload);

			if (-1 == ModuleModifyProfileMcCmd.McProfile.ulPcmLaw)
			{
				return;
			}
		}
		if (VBD_MODE == g_AppCfg.lFaxMode)
			ModuleModifyProfileMcCmd.McProfile.ulVbdPktEncodingEnableFlag = cOCT_TRUE;

		mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &ModuleModifyProfileMcCmd;
		CmdExecuteParms.pRsp = &ModuleModifyProfileMcRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			return;
		}
	}
	/*************************************************************************\
	* Modiry VQE Profile.
	\*************************************************************************/
	{
		tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD ModuleModifyProfileVqeCmd;
		tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP ModuleModifyProfileVqeRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		tOCT_UINT32                                        ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_DEF(&ModuleModifyProfileVqeCmd);
		ModuleModifyProfileVqeCmd.ulProfileIndex = 0;
		if(g_AppCfg.nEnableIPAGC > 0)
		{
			ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC;
			ModuleModifyProfileVqeCmd.VqeProfile.lTxAutomaticLevelControlTargetDbm0 = g_AppCfg.lIPTxAgcEnergy;
			//printf("in %s at line %d in file %s,g_AppCfg.lIPTxAgcEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lIPTxAgcEnergy);
		}
		else
		{
			ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL;
			ModuleModifyProfileVqeCmd.VqeProfile.lTxLevelControlGainDb = g_AppCfg.lIPEnergy;
		}
		ModuleModifyProfileVqeCmd.VqeProfile.ulRxAdaptiveNoiseReductionFlag = g_AppCfg.ulRxAdaptiveNoiseReductionFlag;//cOCT_TRUE;
		mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_SWAP(&ModuleModifyProfileVqeCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &ModuleModifyProfileVqeCmd;
		CmdExecuteParms.pRsp = &ModuleModifyProfileVqeRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileVqeRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID failed (Side B),chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		}
	}
	/*************************************************************************\
	* Open voice termination.
	\*************************************************************************/
	{
		tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
		tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
		tOCT_UINT32                         ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
		TermOpenCmd.ulProfileIndex = /*cOCTVOCSAMPLES_TERM_PROFILE_INDEX*/IP_BOARD_ID;

		TermOpenCmd.ulOperState = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;

		switch (nRtpPayload)
		{
		case 0:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
			break;
		case 4:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1;
			TermOpenCmd.ulTxEncdrRate = ulRtpPacketRate;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1);
			break;
		case 8:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
			break;
		case 9:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722);
			break;
		case 18:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8);
			break;
		case 96:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR;
			TermOpenCmd.ulTxEncdrRate = ulRtpPacketRate;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR);
			break;
		case 98:
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC;
			TermOpenCmd.ulTxEncdrRate = ulRtpPacketRate;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC);
			break;
		default:
			break;
		}
		//TermOpenCmd.ulMode                  = cOCTVC1_VSPMP_TERM_MODE_ENUM_TX_ONLY;
		TermOpenCmd.ulMode = cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL;
		TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_T38)]
			|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_T38);

		TermOpenCmd.ulEventMask = cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_STATE_CHANGE /*| cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_RX_TONE_RELAY_PRESENT*/;
		TermOpenCmd.ulFaxEventMask = (cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_IDLE |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PREPARE |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_NEGOTIATING |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_TRAINR |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_TRAINT |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_CONNECTED |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_EOP |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PROCINTERRUPT |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_EOF |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PI |
			cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_DISCONNECT);
		TermOpenCmd.hEventDestObj = g_AppCtx[octid].hForwarder;
		TermOpenCmd.ulEventDestObjPort = 0;
		TermOpenCmd.ulEventDestObjFifoId = g_AppCtx[octid].ulForwarderFifoId;
		TermOpenCmd.ulTxOutPktSize = ulRtpPacketSize;

		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &TermOpenCmd;
		CmdExecuteParms.pRsp = &TermOpenRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		//printf("%s at line %d,playload=%d,size=%d,rate=%d\n",__FUNCTION__,__LINE__,nRtpPayload,ulRtpPacketSize,ulRtpPacketRate);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			return;
		}

		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);

		/*
		* Save the handle of the opened voice termination.
		*/
		/*pBoardInfo[0]->pChInfo[i].hVocTermIP = TermOpenRsp.hTerm;*/
		g_hVocTermRecorder = TermOpenRsp.hTerm;
		g_RecorderOctid = octid;
		//			g_AppCtx[octid].hVocTermB = TermOpenRsp.hTerm;
	}

	/*************************************************************************\
	* Open RTP session.
	\*************************************************************************/
	{
		tOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD RtpSessionOpenCmd;
		tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP RtpSessionOpenRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
		tOCT_UINT32                          ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_DEF(&RtpSessionOpenCmd);
		RtpSessionOpenCmd.hLocalHost = g_AppCtx[octid].hVocalloHost;
		RtpSessionOpenCmd.ulRtcpEnableFlag = cOCT_TRUE;
		RtpSessionOpenCmd.hEventDestObj = g_AppCtx[octid].hForwarder;
		RtpSessionOpenCmd.ulEventDestObjPort = 0;
		RtpSessionOpenCmd.ulEventDestObjFifoId = g_AppCtx[octid].ulForwarderFifoId;
		RtpSessionOpenCmd.ulRtcpEventMask = cOCTVC1_NET_RTCP_EVT_MASK_ALL;
		mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_SWAP(&RtpSessionOpenCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &RtpSessionOpenCmd;
		CmdExecuteParms.pRsp = &RtpSessionOpenRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionOpenRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			return;
		}

		/*
		* Swap the command response.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP_SWAP(&RtpSessionOpenRsp);

		/*
		* Save the handle of the opened RTP session.
		*/
		g_hRtpSessionRecorder = RtpSessionOpenRsp.hRtpSession;
		g_RecorderOctid = octid;
	}

	/*************************************************************************\
	* Activate RTP member.
	\*************************************************************************/
	{
		tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD RtpSessionActivateMemberCmd;
		tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP RtpSessionActivateMemberRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS               CmdExecuteParms;
		tOCT_UINT32                                     ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_DEF(&RtpSessionActivateMemberCmd);
		RtpSessionActivateMemberCmd.hRtpSession = g_hRtpSessionRecorder;
		RtpSessionActivateMemberCmd.hTerm = g_hVocTermRecorder;
		RtpSessionActivateMemberCmd.ulRxPktFilter = cOCTVC1_NET_RX_PKT_FILTER_ENUM_NONE;
		RtpSessionActivateMemberCmd.ulLocalUdpPortRtp = pBoardInfo[IP_BOARD_ID]->pChInfo[SGW_IP_CH_NUM - 1].RtpMemberInfo.usRtpPort + (REAL_OCT_NUM-1)*SGW_IP_CH_NUM * 4 + 4;
		RtpSessionActivateMemberCmd.ulLocalUdpPortRtcp = pBoardInfo[IP_BOARD_ID]->pChInfo[SGW_IP_CH_NUM - 1].RtpMemberInfo.usRtpPort + (REAL_OCT_NUM - 1)*SGW_IP_CH_NUM * 4 + 4 + 1;
		RtpSessionActivateMemberCmd.ulLocalUdpPortT38 = pBoardInfo[IP_BOARD_ID]->pChInfo[SGW_IP_CH_NUM - 1].RtpMemberInfo.usRtpPort + (REAL_OCT_NUM - 1)*SGW_IP_CH_NUM * 4 + 4;
		RtpSessionActivateMemberCmd.ulLocalCnameLength = strlen(szOctRtcpCname);
		strncpy((char *)RtpSessionActivateMemberCmd.achLocalCname, szOctRtcpCname, cOCTVC1_NET_MAX_CNAME_LENGTH);
		RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;
		RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.aulIpAddress[0] = pBoardInfo[IP_BOARD_ID]->pChInfo[0].RtpMemberInfo.ulHostIPAddr;
		RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort = pBoardInfo[IP_BOARD_ID]->pChInfo[SGW_IP_CH_NUM - 1].RtpMemberInfo.usRtpPort + (REAL_OCT_NUM - 1)*SGW_IP_CH_NUM * 4 + 4;
		RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;
		RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.aulIpAddress[0] = pBoardInfo[IP_BOARD_ID]->pChInfo[0].RtpMemberInfo.ulHostIPAddr;
		RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.ulUdpPort = pBoardInfo[IP_BOARD_ID]->pChInfo[SGW_IP_CH_NUM - 1].RtpMemberInfo.usRtpPort + (REAL_OCT_NUM - 1)*SGW_IP_CH_NUM * 4 + 4 + 1;
		RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;
		RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.aulIpAddress[0] = pBoardInfo[IP_BOARD_ID]->pChInfo[0].RtpMemberInfo.ulHostIPAddr;
		RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort = pBoardInfo[IP_BOARD_ID]->pChInfo[SGW_IP_CH_NUM - 1].RtpMemberInfo.usRtpPort + (REAL_OCT_NUM - 1)*SGW_IP_CH_NUM * 4 + 4;
		RtpSessionActivateMemberCmd.ulRemoteCnameLength = strlen(szHostRtcpCname);
		strncpy((char *)RtpSessionActivateMemberCmd.achRemoteCname, szHostRtcpCname, cOCTVC1_NET_MAX_CNAME_LENGTH);
		if (VBD_MODE == g_AppCfg.lFaxMode)
			RtpSessionActivateMemberCmd.ulNumProfEntry = 3;
		else
			RtpSessionActivateMemberCmd.ulNumProfEntry = 2;
		RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulPktEncodingType = ulEncodingCode;
		RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulRtpPayloadType = nRtpPayload;

		RtpSessionActivateMemberCmd.aRtpProfEntry[1].ulPktEncodingType = cOCTVOCNET_PKT_D_TYPE_ENUM_TONE;
		RtpSessionActivateMemberCmd.aRtpProfEntry[1].ulRtpPayloadType = /*101*/pBoardInfo[IP_BOARD_ID]->nDtmfPayload;

		if (VBD_MODE == g_AppCfg.lFaxMode)
		{
			RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulPktEncodingType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW_VBD;
			if ((g_AppCfg.lPassThroughPayload == -1) || (g_AppCfg.lPassThroughPayload == nRtpPayload)
				|| (g_AppCfg.lPassThroughPayload == pBoardInfo[IP_BOARD_ID]->nDtmfPayload))
			{
				RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulRtpPayloadType = 102;
				debug_print(LOG_INFO, "In OCT: VBD Payload is a involid value %d, change to 102\n", g_AppCfg.lPassThroughPayload);

			}
			else
				RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulRtpPayloadType = g_AppCfg.lPassThroughPayload;
		}

		//mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);
		debug_print(LOG_ERR, "chid=%04d Active Rtp LocalRtpPort %d, RemoteRtpPort:%d; LocalRtpT38:%d, RemoteRtpT38:%d\n", \
			nBCh, RtpSessionActivateMemberCmd.ulLocalUdpPortRtp, RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort, \
			RtpSessionActivateMemberCmd.ulLocalUdpPortT38, RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort);
		//将字节反转放到打印之后进行，防止sprintf时，由于数据太大会导致内存溢出
		mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);
		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &RtpSessionActivateMemberCmd;
		CmdExecuteParms.pRsp = &RtpSessionActivateMemberRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionActivateMemberRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			return;
		}

		/*
		* Swap the command response.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP_SWAP(&RtpSessionActivateMemberRsp);

		/*
		* Save the ID of the activated RTP member.
		*/
		g_ulRtpMemberIdRecorder = RtpSessionActivateMemberRsp.ulLocalMemberId;
		g_RecorderOctid = octid;
	}

	/*************************************************************************\
	* Add Recoder to some term.
	\*************************************************************************/
	{
		tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD  TermAddRecoderCmd;
		tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_RSP  TermAddRecoderRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
		tOCT_UINT32                          ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD_DEF(&TermAddRecoderCmd);
		TermAddRecoderCmd.hTerm = pB->pChInfo[nBCh].hVocTerm;
		TermAddRecoderCmd.hTermRecorder = g_hVocTermRecorder;
		mOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD_SWAP(&TermAddRecoderCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &TermAddRecoderCmd;
		CmdExecuteParms.pRsp = &TermAddRecoderRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(TermAddRecoderRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);

		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			return;
		}

		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_RSP_SWAP(&TermAddRecoderRsp);
		g_hRecorder = TermAddRecoderRsp.hRecorder;
		g_RecorderOctid = octid;
	}

	debug_print(LOG_INFO, "chid=%04d, start recorder listener success!\n", nBCh+pB->nBId*SGW_IP_CH_NUM);

	return;
}

void SysToOctCmd_StopRecorder(POCT_BRDINFO pB, PFIFOMSGITEM pItem)
{
	int nBCh = pItem->Head.wPara;
	int octid = pB->pChInfo[nBCh].octid;	//取自被监听通道octid
	/*************************************************************************\
	* Remove Recoder from some term.
	\*************************************************************************/
	{
		tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD  TermRemoveRecoderCmd;
		tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_RSP  TermRemoveRecoderRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
		tOCT_UINT32                          ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD_DEF(&TermRemoveRecoderCmd);
		TermRemoveRecoderCmd.hTerm = pB->pChInfo[nBCh].hVocTerm;
		TermRemoveRecoderCmd.hRecorder = g_hRecorder;
		mOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD_SWAP(&TermRemoveRecoderCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &TermRemoveRecoderCmd;
		CmdExecuteParms.pRsp = &TermRemoveRecoderRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(TermRemoveRecoderRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);

		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
			//return;
		}
		/*
		* Swap the command response.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_RSP_SWAP(&TermRemoveRecoderRsp);
	}

	if (cOCTVC1_HANDLE_INVALID != g_ulRtpMemberIdRecorder)
	{
		tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
		tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
		tOCT_UINT32                                       ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
		RtpSessionDeactivateMemberCmd.hRtpSession = g_hRtpSessionRecorder;
		RtpSessionDeactivateMemberCmd.ulLocalMemberId = g_ulRtpMemberIdRecorder;
		mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &RtpSessionDeactivateMemberCmd;
		CmdExecuteParms.pRsp = &RtpSessionDeactivateMemberRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		}
		else
		{
			g_ulRtpMemberIdRecorder = cOCTVC1_HANDLE_INVALID;
		}
	}

	/*************************************************************************\
	* Close RTP session B.
	\*************************************************************************/

	if (cOCTVC1_HANDLE_INVALID != g_hRtpSessionRecorder.aulHandle[0])
	{
		tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
		tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
		tOCT_UINT32                           ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
		RtpSessionCloseCmd.hRtpSession = g_hRtpSessionRecorder;
		mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &RtpSessionCloseCmd;
		CmdExecuteParms.pRsp = &RtpSessionCloseRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
		}
		else
		{
			g_hRtpSessionRecorder.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}
	}

	/*************************************************************************\
	* Close voice termination B.
	\*************************************************************************/

	if (cOCTVC1_HANDLE_INVALID != g_hVocTermRecorder.aulHandle[0])
	{
		tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
		tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
		tOCT_UINT32                          ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
		TermCloseCmd.hTerm = g_hVocTermRecorder;
		mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &TermCloseCmd;
		CmdExecuteParms.pRsp = &TermCloseRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nBCh].octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
			debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			return FALSE;
		}
		else
		{
			g_hVocTermRecorder.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}
	}

	debug_print(LOG_INFO, "chid=%04d, stop recorder listener success!\n", nBCh + pB->nBId*SGW_IP_CH_NUM);

	return;
}

//对于有两片oct的情况：这个IP term建立在那一片oct上面，由上层指定！也就是将这个语音资源建立在哪片oct上！要和tdm侧绑定的通道建立在同一个oct上面。
//判断建立在哪个oct上面比较简单，难的是用哪个端口？本地端口应该还是固定的。两个oct各256个端口资源（网卡驱动决定。）
//所以很简单，每个ip通道建立时都可以选择oct0或者oct1（相应的端口是否+256*4而已。）
void SysToOctCmd_ActiveRtpMember(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int nBCh = pItem->Head.wPara;
	
	int nRtpPayload = pItem->Msg.dwN[0];
	int octid = pItem->Msg.dwN[1];	//上层传递这个值下来！
	int nOctPayload = pItem->Msg.dwN[2];
	int nPtime = pItem->Msg.dwN[3];
	int nAmrAlign = pItem->Msg.dwN[4];
	int nSendDTMFType = pItem->Msg.dwN[5];
	int nFaxMode = pItem->Msg.dwN[6];
	unsigned long ulEncodingCode = TransferEncodingCode(nRtpPayload);
	unsigned long ulRtpPacketSize = GetPacketSize(nRtpPayload);
	unsigned long ulRtpPacketRate = GetPacketRate(nRtpPayload);

    //+++ start add by ym for DS-40643 ptime自适应 2015/11/05
	if (nPtime != -1)
	{
		if (IsSupportPtime(nRtpPayload, nPtime))
			ulRtpPacketSize = nPtime * 8;
	}

	//printf("In Oct2:at last lRtpPacketSize=%d\n", ulRtpPacketSize);
	//+++ end add by ym for DS-40643 ptime自适应 2015/11/05	
	if ((nBCh < 0) || (nBCh >= SGW_IP_CH_NUM) || (ulEncodingCode == -1) || (-1 == ulRtpPacketSize) || (nOctPayload == -1))
	{
		debug_print(LOG_ERR, "SysToOctCmd_ActiveRtpMember fail param error at line chid=%04d %d %d\n", nBCh, pB->nBId, __LINE__);
		OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
		return;
	}		

	CloseRtpSession(nBCh);

	//老的资源释放之后再赋值pCh->octid.
	pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].octid = octid;
	pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].ulEncodingCode = ulEncodingCode;
	pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].nRtpPayload = nRtpPayload;
	pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].nOctPayload = nOctPayload;


#ifdef DEBUG
	struct timeval tv;
	gettimeofday(&tv,NULL);
#endif
	//+++start add by ym for MN-1156  G723，amr编码使用量需要限制
	BOOL bIsG723orARM = IsPayloadG723orAMR(nRtpPayload);
	//+++end add by ym for MN-1156  G723，amr编码使用量需要限制
	BOOL bIsSilk = IsPayloadSilk(nRtpPayload);
	BOOL bIsOpus = IsPayloadOpus(nRtpPayload);
	BOOL BIsAMR = IsPayloadAMR(nRtpPayload);
#if 0
	if (cOCTVC1_HANDLE_INVALID != pB->pChInfo[nBCh].hRtpSession.aulHandle[0])
	{
		if(pB->pChInfo[nBCh].RtpMemberInfo.bActive)
		{
			/*
			 * Deactive
			 */
			tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
			tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
			tOCT_UINT32                                       ulResult;
				
			/*
			* Prepare command data.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
			RtpSessionDeactivateMemberCmd.hRtpSession     = pB->pChInfo[nBCh].hRtpSession;
			RtpSessionDeactivateMemberCmd.ulLocalMemberId = pB->pChInfo[nBCh].ulRtpMemberId;
			mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);
				
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &RtpSessionDeactivateMemberCmd;
			CmdExecuteParms.pRsp           = &RtpSessionDeactivateMemberRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed, rc = 0x%08x\n", ulResult);
	                        
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	                        
				return;
			}
//			pB->pChInfo[nBCh].RtpMemberInfo.bActive = FALSE;
		}
	}
#endif

	/*************************************************************************\
	* Set the media-coder parameters of the voice termination profile.
		\*************************************************************************/
		{
			tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
			tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
			tOCTVC1_PKT_API_CMD_SEND_PARMS						CmdSendParms;
			tOCT_UINT32                                        ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd); 
			ModuleModifyProfileMcCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
			ModuleModifyProfileMcCmd.ulProfileIndex                             = /*cOCTVOCSAMPLES_TERM_PROFILE_INDEX*/IP_BOARD_ID;
			ModuleModifyProfileMcCmd.ulRestoreDefaultFlag                       = cOCT_TRUE;
			ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag = g_AppCfg.ulTxEnableSilenceSuppressionFlag; 
			//+++start add by ym for MN-1156  G723，amr编码使用量需要限制
			if (bIsG723orARM)
			{
				if (!nRecModeEnable)
				{
					ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag = cOCT_TRUE;
				}	
			}
			//+++end add by ym for MN-1156  G723，amr编码使用量需要限制
			if(T38_MODE == g_AppCfg.lFaxMode)
			{
				ModuleModifyProfileMcCmd.McProfile.ulFaxTransportProtocol	    = cOCTVC1_VSPMP_VOC_FAX_TRANSPORT_PROTOCOL_ENUM_UDPTL;
				ModuleModifyProfileMcCmd.McProfile.ulFaxEcmEnableFlag    	    = g_AppCfg.lT38EcmEnableFlag;
				ModuleModifyProfileMcCmd.McProfile.ulFaxEccDepthSignal    		    = 2;
				ModuleModifyProfileMcCmd.McProfile.ulFaxEccDepthData    		    = 2;
				if(t38_attribute[nBCh].ulFaxVersion == 0xff)
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxVersion	    		    = g_AppCfg.lT38Version;
				}
				else
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxVersion	    		    = t38_attribute[nBCh].ulFaxVersion;
					debug_print(LOG_INFO,"In OCT: ch %d ulFaxVersion= %d\n",nBCh,t38_attribute[nBCh].ulFaxVersion);
					
				}

				if(t38_attribute[nBCh].ulFaxMaxRate == 0xff)
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxMaxRate	    		    = g_AppCfg.lT38MaxBitRate;
				}
				else
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxMaxRate	    		    = t38_attribute[nBCh].ulFaxMaxRate;
					debug_print(LOG_INFO,"In OCT: ch %d ulFaxMaxRate= %d\n",nBCh,t38_attribute[nBCh].ulFaxMaxRate);
					
				}
				
				if(t38_attribute[nBCh].ulFaxRateManagement == 0xff)
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxRateManagement	    		    = g_AppCfg.lT38FaxRateManagement;
				}
				else
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxRateManagement	    		    = t38_attribute[nBCh].ulFaxRateManagement;
					debug_print(LOG_INFO,"In OCT: ch %d ulFaxRateManagement= %d\n",nBCh,t38_attribute[nBCh].ulFaxRateManagement);
					
				}

				if(t38_attribute[nBCh].ulFaxEccType == 0xff)
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxEccType	    		    = g_AppCfg.lT38FaxUdpEC;
				}
				else
				{
					ModuleModifyProfileMcCmd.McProfile.ulFaxEccType	    		    = t38_attribute[nBCh].ulFaxEccType;
					debug_print(LOG_INFO,"In OCT: ch %d ulFaxEccType= %d\n",nBCh,t38_attribute[nBCh].ulFaxEccType);
					
				}
			}
			
			if(0 == nSendDTMFType)
			{
				ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask    = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_RELAY;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRelayConfigMask = cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_DTMF
					| cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_REDUNDANCY_END | cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_REMOVE_VOICE_PKT;
			}

			if((0 == nSendDTMFType) || (1 == nSendDTMFType))
			{
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRemovalMask = cOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK_INBAND_GROUP_DTMF;
			}


#if defined(SBC_500)||defined(SBC_1000)||defined(SBC60)
			
			if(0 == nSendDTMFType) //SBORFC2833模式发送DT，需要开启带内中继功能，且为自动模式，因为连接的term没有开启dt检测功能！
			{
				ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask    = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_RELAY_AUTO;
			}

			if(2 == nSendDTMFType) //SBO带内模式发送DT，需要开启带内中继功能
			{
				ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask    = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOffTimeMs = 80;
				ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOnTimeMs = 120;
			}
#endif

/*			else if(2 == pBoardInfo[0]->nDtmfSendType)
			{
				ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask    = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND;
			}
*/
			if (bIsSilk)
			{//silk
				if (nRtpPayload == 100)
				{//16k
					ModuleModifyProfileMcCmd.McProfile.SilkConfig.ulTxMaxInternalSamplingFrequency = cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_16_KHZ;
				}
				else if (nRtpPayload == 103)
				{//8k
					ModuleModifyProfileMcCmd.McProfile.SilkConfig.ulTxMaxInternalSamplingFrequency = cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_8_KHZ;
				}

			}
			if (bIsOpus)
			{//opus
				if (nRtpPayload == 102)
				{//16k
					ModuleModifyProfileMcCmd.McProfile.OpusConfig.ulTxSamplingFrequency = cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_16_KHZ;
					ModuleModifyProfileMcCmd.McProfile.OpusConfig.ulRxSamplingFrequency = cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_16_KHZ;
				}
				else if (nRtpPayload == 104)
				{//8k
					ModuleModifyProfileMcCmd.McProfile.OpusConfig.ulTxSamplingFrequency = cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_8_KHZ;
					ModuleModifyProfileMcCmd.McProfile.OpusConfig.ulRxSamplingFrequency = cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_8_KHZ;
				}
			}
			if (BIsAMR)
			{//AMR
				ModuleModifyProfileMcCmd.McProfile.ulTxAmrFormat = cOCTVC1_VSPMP_VOC_AMR_FMT_ENUM_RTP;
				if (nAmrAlign == 0)
				{
					ModuleModifyProfileMcCmd.McProfile.ulAmrPayloadFormatMask = 0; //bit对齐模式
				}
				else
				{
					ModuleModifyProfileMcCmd.McProfile.ulAmrPayloadFormatMask = cOCTVC1_VSPMP_VOC_AMR_PAYLOAD_FMT_MASK_OCTET_ALIGN; //字节对齐模式
				}
				
				ModuleModifyProfileMcCmd.McProfile.ulTxCmrValue = ulRtpPacketRate;
			}
				

			//静音抑制到时需改成可配置,但是要开启语言活动检测必须设置该项为TRUE
			//printf("[%s %d] Silence Suppression Flag is %d, g_AppCfg.ulRxJitterMode = %d\n",
            //        __FILE__, __LINE__, ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag,
            //        g_AppCfg.ulRxJitterMode);
			if (g_AppCfg.ulRxJitterMode == 1)
			{
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterMode = cOCTVC1_VSPMP_VOC_JITTER_ENUM_ADAPTIVE;
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterMinDelay = g_AppCfg.ulRxJitterMinDelay;
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterDelayDecreaseRatio = g_AppCfg.ulRxJitterDelayDecreaseRatio;
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterDelayIncreaseMax = g_AppCfg.ulRxJitterDelayIncreaseMax;
			}
			else       //静态模式
			{
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterMode  = cOCTVC1_VSPMP_VOC_JITTER_ENUM_STATIC_ADJUSTMENT;
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterUnderrunLead  = g_AppCfg.ulRxJitterUnderrunLead;
				ModuleModifyProfileMcCmd.McProfile.ulRxJitterOverrunLead   = g_AppCfg.ulRxJitterOverrunLead;
			}
			ModuleModifyProfileMcCmd.McProfile.ulRxJitterInitialDelay  = g_AppCfg.ulJitterBuffer;

			//printf("***RxJitterInitialDelay is %d\n",ModuleModifyProfileMcCmd.McProfile.ulRxJitterInitialDelay);
			//if(!IsPayloadG729(nRtpPayload))
			BOOL bG729 = IsPayloadG729(nRtpPayload);
			BOOL bILBC = IsPayloadILBC(nRtpPayload);
			BOOL bG723 = IsPayloadG723(nRtpPayload);
			BOOL bG711 = IsPayloadG711(nRtpPayload);
			if(bG711)
			{
			    ModuleModifyProfileMcCmd.McProfile.ulPcmLaw      = /*cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_U*/TransferPcmPayload(nRtpPayload);

				if(-1 == ModuleModifyProfileMcCmd.McProfile.ulPcmLaw)
				{
					printf("TransferPcmPayload fail at line %d %d\n",__LINE__,nRtpPayload);
					OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
					CloseRtpSession(nBCh);
					return;
				}
			}
			if(VBD_MODE == g_AppCfg.lFaxMode)
				ModuleModifyProfileMcCmd.McProfile.ulVbdPktEncodingEnableFlag = cOCT_TRUE;

			mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);
			
#ifndef FAST_OCT
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &ModuleModifyProfileMcCmd;
			CmdExecuteParms.pRsp           = &ModuleModifyProfileMcRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
			/*
			* Send the command.
			*/
			mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
			CmdSendParms.pCmd           = &ModuleModifyProfileMcCmd;
			ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);

#endif
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);
	            
#ifdef DEBUG
				printf("%u:%u Error: ch %d cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec,tv.tv_usec,nBCh,ulResult,__LINE__,octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	            
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				//CloseRtpSession(nBCh);
				return;
			}
		}
		/*************************************************************************\
		* Modiry VQE Profile.
		\*************************************************************************/
		{
			tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD ModuleModifyProfileVqeCmd;
			tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP ModuleModifyProfileVqeRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
			tOCTVC1_PKT_API_CMD_SEND_PARMS						CmdSendParms;
			tOCT_UINT32                                        ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_DEF(&ModuleModifyProfileVqeCmd);
			ModuleModifyProfileVqeCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
			ModuleModifyProfileVqeCmd.ulProfileIndex       = 0;
			if(g_AppCfg.nEnableIPAGC > 0)
			{
				ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC;
				ModuleModifyProfileVqeCmd.VqeProfile.lTxAutomaticLevelControlTargetDbm0 = g_AppCfg.lIPTxAgcEnergy;
				//printf("in %s at line %d in file %s,g_AppCfg.lIPTxAgcEnergy = %d.\n",__FILE__,__LINE__,__func__,g_AppCfg.lIPTxAgcEnergy);
			}
			else
			{
				ModuleModifyProfileVqeCmd.VqeProfile.ulTxLevelControlMode  = cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL;
				ModuleModifyProfileVqeCmd.VqeProfile.lTxLevelControlGainDb = g_AppCfg.lIPEnergy;
			}
			ModuleModifyProfileVqeCmd.VqeProfile.ulRxAdaptiveNoiseReductionFlag = g_AppCfg.ulRxAdaptiveNoiseReductionFlag;//cOCT_TRUE;
			//+++start add by ym for MN-1156  G723，amr编码使用量需要限制
			if (bIsG723orARM)
			{
				ModuleModifyProfileVqeCmd.VqeProfile.ulRxAdaptiveNoiseReductionFlag = cOCT_FALSE;
			}
			//+++end add by ym for MN-1156  G723，amr编码使用量需要限制
			mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_SWAP(&ModuleModifyProfileVqeCmd);
#ifndef FAST_OCT
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &ModuleModifyProfileVqeCmd;
			CmdExecuteParms.pRsp           = &ModuleModifyProfileVqeRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileVqeRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
			/*
			* Send the command.
			*/
			mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
			CmdSendParms.pCmd           = &ModuleModifyProfileVqeCmd;
			ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);
#endif
			if (cOCTVC1_RC_OK != ulResult)
			{            
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID failed (Side B),chid=%04d, rc = 0x%08x\n",nBCh, ulResult);
				
#ifdef DEBUG
				printf("%u:%u Error: ch %d cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID failed, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec,tv.tv_usec,nBCh,ulResult,__LINE__,octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				
			}
		}
		/*************************************************************************\
		* Open voice termination.
		\*************************************************************************/
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
			tOCTVC1_PKT_API_CMD_SEND_PARMS		CmdSendParms;
			tOCT_UINT32                         ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);

			TermOpenCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;

			TermOpenCmd.ulProfileIndex          = /*cOCTVOCSAMPLES_TERM_PROFILE_INDEX*/IP_BOARD_ID;
			
			TermOpenCmd.ulOperState             = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;

			/*
			if(!IsPayloadG729(nRtpPayload))
			{
			    TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			}
			else
			{
			    TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8;
			}
			*/
			switch(nRtpPayload)
			{
			case 0:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
				break;
			case 4:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1;
				TermOpenCmd.ulTxEncdrRate			= ulRtpPacketRate;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1);
				break;
			case 8:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
				break;
			case 9:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722);
				break;
			case 18:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8);
				break;
			case 96:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR;
				TermOpenCmd.ulTxEncdrRate			= ulRtpPacketRate;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR);
				break;
			case 98:
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC;
			    TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC;
				TermOpenCmd.ulTxEncdrRate			= ulRtpPacketRate;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC);
				break;
			case 100://silk
			case 103://silk_8K
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_SILK;
				TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_SILK;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_SILK)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_SILK);
				break;
			case 102://opus
			case 104://opus_8K
				TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_OPUS;
				TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_OPUS;
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_OPUS)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_OPUS);
				break;

			default:
				break;
			}
			//TermOpenCmd.ulMode                  = cOCTVC1_VSPMP_TERM_MODE_ENUM_TX_ONLY;
			TermOpenCmd.ulMode                  = cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL;
			if(nFaxMode != 0)
			{
				TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_T38)]
					|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_T38);
			}
			
			TermOpenCmd.ulEventMask = cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_STATE_CHANGE | cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_PLAYOUT_STOP /*| cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_RX_TONE_RELAY_PRESENT*/;
			TermOpenCmd.ulFaxEventMask          = (cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_IDLE |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PREPARE |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_NEGOTIATING |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_TRAINR |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_TRAINT |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_CONNECTED |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_EOP |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PROCINTERRUPT |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_EOF |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PI |
							       cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_DISCONNECT);
			TermOpenCmd.hEventDestObj           = g_AppCtx[octid].hForwarder;
			TermOpenCmd.ulEventDestObjPort      = 0;
			TermOpenCmd.ulEventDestObjFifoId    = g_AppCtx[octid].ulForwarderFifoId;
			TermOpenCmd.ulTxOutPktSize           = ulRtpPacketSize;

			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);
			
#ifndef FAST_OCT
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &TermOpenCmd;
			CmdExecuteParms.pRsp           = &TermOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			//printf("%s at line %d, playload=%d, ulRtpPacketSize=%d,ulRtpPacketRate=%d\n",
            //        __FUNCTION__, __LINE__, nRtpPayload,ulRtpPacketSize,ulRtpPacketRate);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed,chid=%04d, rc = 0x%08x\n",nBCh, ulResult);
	            
#ifdef DEBUG
				printf("%u:%u Error: ch %d cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec,tv.tv_usec,nBCh,ulResult,__LINE__,octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	            
				//CloseRtpSession(nBCh);
				return;
			}
			
			/*
			* Swap the command response.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);
			
			/*
			* Save the handle of the opened voice termination.
			*/
			/*pBoardInfo[0]->pChInfo[i].hVocTermIP = TermOpenRsp.hTerm;*/
			pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hVocTerm  = TermOpenRsp.hTerm;
#ifdef DEBUG
			printf("%u:%u ch %d do open term ,success,return termhandle[1] = 0x%08x\n",tv.tv_sec,tv.tv_usec,nBCh,pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hVocTerm.aulHandle[1]);
#endif
//			g_AppCtx[octid].hVocTermB = TermOpenRsp.hTerm;
#else
			/*
			* Send the command.
			*/
			mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
			CmdSendParms.pCmd = &TermOpenCmd;
			ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed,chid=%04d, rc = 0x%08x\n",nBCh, ulResult);
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
				return;
			}
#endif
		}
#if 0 //关闭ip侧带内dtmf检测功能，提高效率。
		/*************************************************************************\
		* Activate detection of DTMF tones on the voice termination.
		\*************************************************************************/
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD TermStartToneDetectorCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP TermStartToneDetectorRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
			tOCTVC1_PKT_API_CMD_SEND_PARMS						CmdSendParms;
			tOCT_UINT32                                        ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_DEF(&TermStartToneDetectorCmd);
			/*TermStartToneDetectorCmd.hTerm                        = pBoardInfo[0]->pChInfo[i].hVocTermIP;*/
			TermStartToneDetectorCmd.hTerm                        = pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hVocTerm;
			TermStartToneDetectorCmd.ulNumToneEntry               = 1;
			TermStartToneDetectorCmd.aToneEntry[0].ulToneType     = cOCTVC1_TONE_ID_ENUM_GROUP_DTMF;
			TermStartToneDetectorCmd.aToneEntry[0].ulEventMask = cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP;
			mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_SWAP(&TermStartToneDetectorCmd);
#ifndef FAST_OCT
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &TermStartToneDetectorCmd;
			CmdExecuteParms.pRsp           = &TermStartToneDetectorRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermStartToneDetectorRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
#else
			/*
			* Send the command.
			*/
			mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
			CmdSendParms.pCmd           = &TermStartToneDetectorCmd;
			ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);

#endif
			if (cOCTVC1_RC_OK != ulResult)
			{            
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID failed, rc = 0x%08x\n", ulResult);
	            
#ifdef DEBUG
				printf("%u:%u Error: ch %d cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID failed, termhandle[1] = 0x%08x, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec,tv.tv_usec,nBCh,pB->pChInfo[nBCh].hVocTerm.aulHandle[1],ulResult,__LINE__,octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	            
				CloseRtpSession(nBCh);
				return;
			}	
		}
#endif

#ifndef FAST_OCT

		/*************************************************************************\
		* Open RTP session.
		\*************************************************************************/
		{
			tOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD RtpSessionOpenCmd;
			tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP RtpSessionOpenRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
			tOCTVC1_PKT_API_CMD_SEND_PARMS		CmdSendParms;
			tOCT_UINT32                          ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_DEF(&RtpSessionOpenCmd);
			RtpSessionOpenCmd.Header.ulUserInfo = IP_BOARD_ID*SGW_IP_CH_NUM + nBCh;
			RtpSessionOpenCmd.hLocalHost       = g_AppCtx[octid].hVocalloHost;
			RtpSessionOpenCmd.ulRtcpEnableFlag = cOCT_TRUE;
			RtpSessionOpenCmd.hEventDestObj           = g_AppCtx[octid].hForwarder;
			RtpSessionOpenCmd.ulEventDestObjPort      = 0;
			RtpSessionOpenCmd.ulEventDestObjFifoId    = g_AppCtx[octid].ulForwarderFifoId;
			RtpSessionOpenCmd.ulRtcpEventMask = cOCTVC1_NET_RTCP_EVT_MASK_ALL;
			mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_SWAP(&RtpSessionOpenCmd);
#ifndef FAST_OCT
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &RtpSessionOpenCmd;
			CmdExecuteParms.pRsp           = &RtpSessionOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed,chid=%04d, rc = 0x%08x\n",nBCh, ulResult);
	            
#ifdef DEBUG
				printf("%u:%u Error: ch %d cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed, termhandle[1] = 0x%08x, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec,tv.tv_usec,nBCh,pB->pChInfo[nBCh].hVocTerm.aulHandle[1],ulResult,__LINE__,octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	            
				CloseRtpSession(nBCh);
				return;
			}
			
			/*
			* Swap the command response.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP_SWAP(&RtpSessionOpenRsp);
			
			/*
			* Save the handle of the opened RTP session.
			*/
			pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hRtpSession = RtpSessionOpenRsp.hRtpSession;
#ifdef DEBUG
			printf("%u:%u ch %d do open rtp session,success,return rtphandle[1] = 0x%08x\n",tv.tv_sec,tv.tv_usec,nBCh,pBoardInfo[IP_BOARD_ID]->pChInfo[nBCh].hRtpSession.aulHandle[1]);
#endif
//			g_AppCtx[octid].hRtpSessionB = RtpSessionOpenRsp.hRtpSession;
#else
			/*
			* Send the command.
			*/
			mOCTVC1_PKT_API_CMD_SEND_PARMS_DEF(&CmdSendParms);
			CmdSendParms.pCmd = &RtpSessionOpenCmd;
			ulResult = OctVc1PktApiSessCmdSend(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdSendParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB, IP_BOARD_ID, nBCh, sizeof(int), &OCT_FAIL, NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed,chid=%04d, rc = 0x%08x\n", nBCh, ulResult);

#ifdef DEBUG
				printf("%u:%u Error: ch %d cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed, termhandle[1] = 0x%08x, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec, tv.tv_usec, nBCh, pB->pChInfo[nBCh].hVocTerm.aulHandle[1], ulResult, __LINE__, octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

				CloseRtpSession(nBCh);
				return;
			}
#endif
		}


		/*************************************************************************\
		* Activate RTP member.
		\*************************************************************************/
		{
			tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD RtpSessionActivateMemberCmd;
			tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP RtpSessionActivateMemberRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS               CmdExecuteParms;
			tOCT_UINT32                                     ulResult;
			
			/*
			* Prepare command data.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_DEF(&RtpSessionActivateMemberCmd);
			RtpSessionActivateMemberCmd.hRtpSession                                    = pB->pChInfo[nBCh].hRtpSession;
			RtpSessionActivateMemberCmd.hTerm                                          = pB->pChInfo[nBCh].hVocTerm;
			RtpSessionActivateMemberCmd.ulRxPktFilter                                  = cOCTVC1_NET_RX_PKT_FILTER_ENUM_NONE;
			RtpSessionActivateMemberCmd.ulLocalUdpPortRtp	= pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + octid*SGW_IP_CH_NUM*4;
			RtpSessionActivateMemberCmd.ulLocalUdpPortRtcp	= pB->pChInfo[nBCh].RtpMemberInfo.usRtcpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.ulLocalUdpPortT38	= pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + NUM_OF_ADDED_FAX_PORT + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.ulLocalCnameLength                             = strlen(szOctRtcpCname);
			strncpy((char *)RtpSessionActivateMemberCmd.achLocalCname, szOctRtcpCname, cOCTVC1_NET_MAX_CNAME_LENGTH);
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.ulIpVersion      = cOCTDEV_IP_VERSION_ENUM_4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.IpAddress.aulIpAddress[0]  = pB->pChInfo[nBCh].RtpMemberInfo.ulHostIPAddr;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort = pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.ulIpVersion     = cOCTDEV_IP_VERSION_ENUM_4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.IpAddress.aulIpAddress[0] = pB->pChInfo[nBCh].RtpMemberInfo.ulHostIPAddr;
			RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp.ulUdpPort = pB->pChInfo[nBCh].RtpMemberInfo.usRtcpPort + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.ulIpVersion  	   = cOCTDEV_IP_VERSION_ENUM_4;
			RtpSessionActivateMemberCmd.RemoteUdpAddressT38.IpAddress.aulIpAddress[0]  = pB->pChInfo[nBCh].RtpMemberInfo.ulHostIPAddr;
			RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort = pB->pChInfo[nBCh].RtpMemberInfo.usRtpPort + NUM_OF_ADDED_FAX_PORT + octid*SGW_IP_CH_NUM * 4;
			RtpSessionActivateMemberCmd.ulRemoteCnameLength                            = strlen(szHostRtcpCname);
			strncpy((char *)RtpSessionActivateMemberCmd.achRemoteCname,szHostRtcpCname, cOCTVC1_NET_MAX_CNAME_LENGTH);
			if(VBD_MODE == g_AppCfg.lFaxMode)
				RtpSessionActivateMemberCmd.ulNumProfEntry                                 = 3;
			else
				RtpSessionActivateMemberCmd.ulNumProfEntry                                 = 2;
			
            RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulPktEncodingType             = ulEncodingCode;
			RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulRtpPayloadType = nOctPayload;//nRtpPayload;

			RtpSessionActivateMemberCmd.aRtpProfEntry[1].ulPktEncodingType             = cOCTVOCNET_PKT_D_TYPE_ENUM_TONE;
			RtpSessionActivateMemberCmd.aRtpProfEntry[1].ulRtpPayloadType              = /*101*/pB->nDtmfPayload;

			if(VBD_MODE == g_AppCfg.lFaxMode)
			{
				RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulPktEncodingType             = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW_VBD;
				if((g_AppCfg.lPassThroughPayload == -1) || (g_AppCfg.lPassThroughPayload == nRtpPayload) 
								   || (g_AppCfg.lPassThroughPayload == pB->nDtmfPayload))
				{
					RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulRtpPayloadType              = 102;
					debug_print(LOG_INFO,"In OCT: VBD Payload is a involid value %d, change to 102\n",g_AppCfg.lPassThroughPayload);
					
				}
				else
					RtpSessionActivateMemberCmd.aRtpProfEntry[2].ulRtpPayloadType              = g_AppCfg.lPassThroughPayload;
			}

			//mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);
			debug_print(LOG_ERR, "chid=%04d Active Rtp LocalRtpPort %d, RemoteRtpPort:%d; LocalRtpT38:%d, RemoteRtpT38:%d\n", \
					nBCh,RtpSessionActivateMemberCmd.ulLocalUdpPortRtp,RtpSessionActivateMemberCmd.RemoteUdpAddressRtp.ulUdpPort,\
					RtpSessionActivateMemberCmd.ulLocalUdpPortT38,RtpSessionActivateMemberCmd.RemoteUdpAddressT38.ulUdpPort);
			//将字节反转放到打印之后进行，防止sprintf时，由于数据太大会导致内存溢出
			mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &RtpSessionActivateMemberCmd;
			CmdExecuteParms.pRsp           = &RtpSessionActivateMemberRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionActivateMemberRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{            
				OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_FAIL,NULL);
				debug_print(LOG_INFO, "Error: cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID failed,chid=%04d, rc = 0x%08x\n",nBCh, ulResult);
	            
#ifdef DEBUG
				printf("%u:%u Error:ch %d cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID failed, termhandle[1]= 0x%08x, rtphandle[1]= 0x%08x, rc = 0x%08x at line %d\n(%s)\n",
					tv.tv_sec,tv.tv_usec,nBCh,pB->pChInfo[nBCh].hVocTerm.aulHandle[1],pB->pChInfo[nBCh].hRtpSession.aulHandle[1],ulResult,__LINE__,octvc1_rc2string(ulResult));
#endif
				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	            
				CloseRtpSession(nBCh);
				return;
			}
			
			/*
			* Swap the command response.
			*/
			mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP_SWAP(&RtpSessionActivateMemberRsp);
			
			/*
			* Save the ID of the activated RTP member.
			*/
			pB->pChInfo[nBCh].ulRtpMemberId = RtpSessionActivateMemberRsp.ulLocalMemberId;
#ifdef DEBUG
			printf("%u:%u ch %d do activate rtpmember,success,rtpmemberid = 0x%08x\n",tv.tv_sec,tv.tv_usec,nBCh,pB->pChInfo[nBCh].ulRtpMemberId);
#endif
//			pB->pChInfo[nBCh].RtpMemberInfo.bActive = TRUE;

			//t38_attribute[nBCh].ulFaxMaxRate = 0;
			//t38_attribute[nBCh].ulOperState = 0;
			t38_attribute[nBCh].ulFaxVersion = 0xff;
			t38_attribute[nBCh].ulFaxMaxRate = 0xff;
			t38_attribute[nBCh].ulFaxRateManagement = 0xff;
			t38_attribute[nBCh].ulFaxEccType = 0xff;
			t38_attribute[nBCh].ulPortDiffer = 0xff;
		}
		OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,IP_BOARD_ID,nBCh,sizeof(int),&OCT_SUCCESS,NULL);
#endif
		return;
//	}
//	OCTSendMsgToSys(OCTCMD_ACTIVE_RTP_SESSION_CB,0,nBCh,sizeof(int),&OCT_FAIL,NULL);
}

void SysToOctCmd_ConnectTerms(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh1, pCh2, pCh;
	POCT_BRDINFO pB1, pB2;  
	OCT_ASSERT(pItem->Head.wDataLen == sizeof(DWORD) * 2);
	int nCh1 = pItem->Msg.dwN[0];
	int nCh2 = pItem->Msg.dwN[1];


	int nChArr[2];
	nChArr[0] = nCh1;
	nChArr[1] = nCh2;

	debug_print(LOG_ERR, "In OCT: chid=%04d and chid=%04d connect terms\n", nChArr[0], nChArr[1]);

	OCT_ASSERT( (nCh1 >= 0) && (nCh2 >= 0) );
	
	int nBId1,nBId2;
	nBId1 = Ch2BId(&nCh1);
	nBId2 = Ch2BId(&nCh2);

	pB1 = pBoardInfo[nBId1];
	pB2 = pBoardInfo[nBId2];
	pCh1 = &pB1->pChInfo[ nCh1 ];
	pCh2 = &pB2->pChInfo[ nCh2 ];

	pCh1->nSilenceDuration = 0;
	pCh2->nSilenceDuration = 0;
	pCh1->bSendDetectedEnergyCmd = FALSE;
	pCh2->bSendDetectedEnergyCmd = FALSE;
		
	OCT_ASSERT( (nBId1 >= 0) && (nBId2 >= 0) );
#ifndef FAST_OCT
	//connect term 不需要检查，肯定是在语音状态。现在term都是重建的！
	if(cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE != OctTermInfo(pCh1))        
		OctModifyTermState(pCh1,cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE);    
	if(cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE != OctTermInfo(pCh2))        
		OctModifyTermState(pCh2,cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE);  
#endif
	
	if(OCTConnectTerms(nBId1,nCh1,nBId2,nCh2) == 0)
	{
		debug_print(LOG_ERR, "In OCT: chid=%04d and chid=%04d connect terms success\n", nChArr[0], nChArr[1]);

		OCTSendMsgToSys(OCTCMD_CONNECT_TERMS_CB,nBId1,OCT_SUCCESS,sizeof(nChArr),nChArr,NULL);
		pCh1->nConnectCh = nChArr[1];
		pCh2->nConnectCh = nChArr[0];
		pCh1->nConnectBCh = nCh2;
		pCh2->nConnectBCh = nCh1;
		pCh1->nConnectBId = nBId2;
		pCh2->nConnectBId = nBId1;

		//printf("In OCT: Board %d ch %d connect Board %d ch %d\n",pCh1->nBId,pCh1->wBCh,pCh1->nConnectBId,pCh1->nConnectBCh);
		//printf("In OCT: Board %d ch %d connect Board %d ch %d\n",pCh2->nBId,pCh2->wBCh,pCh2->nConnectBId,pCh2->nConnectBCh);
#if 0  //这里会误进入传真状态，注释掉！
		pCh = nBId1>nBId2 ? pCh1 : pCh2;
		if(pCh->bDetectFaxTone == TRUE)
		{
			debug_print(LOG_INFO, "In OCT: Board %d ch %d detected fax tone and change term to fax when talkwith!\n", nBId1, pCh->wBCh);
			
			
			ChangeToFaxState(pCh);
			pCh->bDetectFaxTone = FALSE;
		}
#endif
		return;
	}
	debug_print(LOG_ERR, "In OCT: chid=%04d and chid=%04d connect terms fail\n", nChArr[0], nChArr[1]);
	OCTSendMsgToSys(OCTCMD_CONNECT_TERMS_CB,nBId1,OCT_FAIL,sizeof(nChArr),nChArr,NULL);

}

void SysToOctCmd_DisconnectTerms(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh1, pCh2;
	POCT_BRDINFO pB1, pB2;  
	OCT_ASSERT(pItem->Head.wDataLen == sizeof(DWORD) * 2);
	int nCh1 = pItem->Msg.dwN[0];
	int nCh2 = pItem->Msg.dwN[1];

	int nChArr[2];
	nChArr[0] = nCh1;
	nChArr[1] = nCh2;

	debug_print(LOG_ERR, "In OCT: chid=%04d and chid=%04d disconnect terms\n", nChArr[0], nChArr[1]);

	OCT_ASSERT((nCh1 >= 0) && (nCh2 >= 0));
	
	int nBId1, nBId2;
	nBId1 = Ch2BId(&nCh1);
	nBId2 = Ch2BId(&nCh2);

	pB1 = pBoardInfo[nBId1];
	pB2 = pBoardInfo[nBId2];
	pCh1 = &pB1->pChInfo[ nCh1 ];
	pCh2 = &pB2->pChInfo[ nCh2 ];

	if((pCh1->nConnectCh != nChArr[1]) || (pCh2->nConnectCh != nChArr[0]))
	{		
		//debug_print(LOG_ERR, "Error: chid=%04d(chid=%04d) and chid=%04d(chid=%04d) DisconnectTerms failed at line %d\n", nChArr[0], pCh1->nConnectCh, nChArr[1], pCh2->nConnectCh, __LINE__);
		OCTSendMsgToSys(OCTCMD_DISCONNECT_TERMS_CB,nBId1,OCT_FAIL,sizeof(nChArr),nChArr,NULL);
		return;
	}

	OCT_ASSERT(nBId1 >= 0);
	
	if(OCTDisconnectTerms(nBId1,nCh1,nBId2,nCh2) == 0)
	{
		debug_print(LOG_ERR, "In OCT: chid=%04d and chid=%04d disconnect terms success\n", nChArr[0], nChArr[1]);
		OCTSendMsgToSys(OCTCMD_DISCONNECT_TERMS_CB,nBId1,OCT_SUCCESS,sizeof(nChArr),nChArr,NULL);
		pCh1->nConnectBCh = -1;
		pCh2->nConnectBCh = -1;
		pCh1->nConnectCh = -1;
		pCh2->nConnectCh = -1;
		pCh1->bDetectFaxTone = FALSE;
		pCh2->bDetectFaxTone = FALSE;
#ifndef FAST_OCT
		OctModifyTermState(pCh1, cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE);    //VOICE
		OctModifyTermState(pCh2, cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE);    //VOICE
#endif
		return;
	}
	debug_print(LOG_ERR, "In OCT: chid=%04d and chid=%04d disconnect terms fail\n", nChArr[0], nChArr[1]);
	OCTSendMsgToSys(OCTCMD_DISCONNECT_TERMS_CB,nBId1,OCT_FAIL,sizeof(nChArr),nChArr,NULL);
}

int SysToOctCmd_StartCapture(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int nBId = pB->nBId;
	int nCh  = pItem->Head.wPara;
	int nTimeOut = pItem->Msg.dwN[0]*1000;
	OCT_ASSERT( (nBId >= 0 ) &&  (nBId < OCT_BOARD_NUM) );

	
	debug_print(LOG_INFO,"In OCT: %d-%d capture start  TimeOut is %ds...\n",nBId,nCh,pItem->Msg.dwN[0]);
	
	/*************************************************************************\
     * Start the recording of the tap buffer.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD   VocTermTapStartCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_RSP   VocTermTapStartRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecute;
        tOCT_UINT32                                ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD_DEF(&VocTermTapStartCmd);
        VocTermTapStartCmd.hTerm            = pB->pChInfo[nCh].hVocTerm;
        VocTermTapStartCmd.ulTapDataMask    = (cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_INPUT |
                                               cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_OUTPUT |
                                               cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_BEFORE_EC |
                                               cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_OUTPUT|
						   cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_BEFORE_EC|
					       cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_BEFORE_DETECTION |
					       cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_ENCODED |
					       cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_ENCODED |
					       cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_T38
						   );
	//VocTermTapStartCmd.ulTapCtxMask	    = cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_FSK_DETECTOR;
	//VocTermTapStartCmd.ulTapCtxMask	    = cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TONE_DETECTOR;
        VocTermTapStartCmd.ulDurationMs     = nTimeOut;
        VocTermTapStartCmd.ulWrapEnableFlag = cOCT_FALSE;
        mOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD_SWAP(&VocTermTapStartCmd);
	
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &VocTermTapStartCmd;
        CmdExecute.pRsp           = &VocTermTapStartRsp;
        CmdExecute.ulMaxRspLength = sizeof(VocTermTapStartRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nCh].octid].PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
			OCTSendMsgToSys(OCTCMD_STARTCAPTURE_CB,nBId,nCh,sizeof(int),&OCT_FAIL,NULL);
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
            goto ErrorHandling;
        }
    }
	OCTSendMsgToSys(OCTCMD_STARTCAPTURE_CB,nBId,nCh,sizeof(int),&OCT_SUCCESS,NULL) ;
	pB->pChInfo[nCh].bCaptureFlag = 1;
ErrorHandling:
    return -1;
}

int SysToOctCmd_StopCapture(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int nBId = pB->nBId;
	int nCh  = pItem->Head.wPara;
	OCT_ASSERT( (nBId >= 0 ) &&  (nBId < OCT_BOARD_NUM) );

	if(!pB->pChInfo[nCh].bCaptureFlag)
		return;
	char szFileName[256]={0};
	debug_print(LOG_INFO,"In OCT: %d-%d capture stop...\n",nBId,nCh);
	
	
    /*************************************************************************\
     * Stop the recording of the tap buffer.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD VocTermTapStopCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_RSP VocTermTapStopRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecute;
        tOCT_UINT32                             ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_DEF(&VocTermTapStopCmd);
        VocTermTapStopCmd.hTerm = pB->pChInfo[nCh].hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_SWAP(&VocTermTapStopCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &VocTermTapStopCmd;
        CmdExecute.pRsp           = &VocTermTapStopRsp;
        CmdExecute.ulMaxRspLength = sizeof(VocTermTapStopRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nCh].octid].PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CID failed, rc = 0x%08x\n", ulResult);
	    
            debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));
	    
		OCTSendMsgToSys(OCTCMD_STOPCAPTURE_CB,nBId,nCh,sizeof(int),&OCT_FAIL,NULL) ;
            goto ErrorHandling;
        }
    }


//	if ( ulRc != cOCTVC1_RC_OK )
//	{
//		OCTSendMsgToSys(OCTCMD_STOPCAPTURE_CB,nBId,nTempCh,sizeof(int),&OCT_FAIL,NULL) ;
//		printf("StopTapBuffer fail at line %d\n",__LINE__);
//	}
	
	sprintf(szFileName, "tap-%d-%d.bin",nBId,nCh);
	//ReadTapBuffer( szFileName,  pBoardInfo[nBId]->pChInfo[nCh].hVocTerm);
	//pfTapData = fopen(f_pszTapFileName, "wb");
	pB->pChInfo[nCh].pfTapData = fopen(szFileName, "wb");
	pB->pChInfo[nCh].bHaveTapData = TRUE;
	return 0;
ErrorHandling:
	pB->pChInfo[nCh].bCaptureFlag = FALSE;
    return -1;
}

//IP通道发过来的修改T38属性命令。 如果参数都是0xff表示用原来的！
void SysToOctCmd_ModifyT38Attribute(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	int nBCh = pItem->Head.wPara;
	PBCH_INFO pCh = &pB->pChInfo[ nBCh ];
	int i;
	debug_print(LOG_INFO,"In OCT: ch %d ModifyT38Attribute\n FaxVersion:%d\n FaxMaxRate:%d\n FaxRateManagement:%d\n FaxEccType:%d\n",\
				 nBCh, pItem->Msg.wN[T38_VERSION],pItem->Msg.wN[T38_MAX_RATE],\
				 pItem->Msg.wN[T38_RATE_MANAGEMENT],pItem->Msg.wN[T38_UDP_EC]);	
	

	if (pItem->Msg.wN[T38_VERSION] != 0xff
		&& pItem->Msg.wN[T38_RATE_MANAGEMENT] != 0xff
		&& pItem->Msg.wN[T38_UDP_EC] != 0xff
		&& pItem->Msg.wN[T38_MAX_RATE] != 0xff
		)	//任何一个属性不是0xff，表示需要修改属性，或者保存属性
	{
		//modify T38 attribute
		if (pCh->nConnectBCh != -1)
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD	TermModifyMcCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_RSP    	TermModifyMcRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecute;
			tOCT_UINT32                                ulResult;

			mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD_DEF(&TermModifyMcCmd);
			TermModifyMcCmd.hTerm = pCh->hVocTerm;
			TermModifyMcCmd.ulMcProfileModifiedFlag = cOCT_TRUE;
			/*传真参数有修改的话就用修改的，没有则用原来的*/
			if (pItem->Msg.wN[T38_VERSION] != 0xff)
				TermModifyMcCmd.McProfile.ulFaxVersion = pItem->Msg.wN[T38_VERSION];
			if (pItem->Msg.wN[T38_RATE_MANAGEMENT] != 0xff)
				TermModifyMcCmd.McProfile.ulFaxRateManagement = pItem->Msg.wN[T38_RATE_MANAGEMENT];
			if (pItem->Msg.wN[T38_UDP_EC] != 0xff)
				TermModifyMcCmd.McProfile.ulFaxEccType = pItem->Msg.wN[T38_UDP_EC];
			if (pItem->Msg.wN[T38_MAX_RATE] != 0xff)
				TermModifyMcCmd.McProfile.ulFaxMaxRate = pItem->Msg.wN[T38_MAX_RATE];
			mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD_SWAP(&TermModifyMcCmd);

			/*
			 * Execute the command.
			 */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
			CmdExecute.pCmd = &TermModifyMcCmd;;
			CmdExecute.pRsp = &TermModifyMcRsp;
			CmdExecute.ulMaxRspLength = sizeof(TermModifyMcRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecute);
			if (cOCTVC1_RC_OK != ulResult)
			{
				debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CID failed, rc = 0x%08x\n", ulResult);

				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

			}
			debug_print(LOG_INFO, "In OCT: ch %d Modify T38 Attribute\n", nBCh);
		}
		else if (pCh->nConnectBCh == -1)
		{
			/*
			 * 有可能invite消息里直接带传真，此时还没通话，
			 * 就先把信息保存起来,在通话创建session时用
			 */
			//t38_attribute[nBCh].ulFaxMaxRate = pItem->Msg.wN[T38_MAX_RATE];
			//t38_attribute[nBCh].ulOperState =  cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_FAX_RELAY;
			t38_attribute[nBCh].ulFaxVersion = pItem->Msg.wN[T38_VERSION];
			t38_attribute[nBCh].ulFaxMaxRate = pItem->Msg.wN[T38_MAX_RATE];
			t38_attribute[nBCh].ulFaxRateManagement = pItem->Msg.wN[T38_RATE_MANAGEMENT];
			t38_attribute[nBCh].ulFaxEccType = pItem->Msg.wN[T38_UDP_EC];
			debug_print(LOG_INFO, "In OCT: ch %d save FaxMaxRate: %d\n", nBCh, t38_attribute[nBCh].ulFaxMaxRate);
		}
	}

	//IP通道有绑定数字通道，那么需要切换到传真模式。
    if(1/*pCh->nConnectBCh != -1*/)
    {
	/*接收到对方发来的Reinvite消息，切换到传真模式*/
		ChangeToFaxState(pCh);
    }

}

void SysToOctCmd_START_PLAY_LIST(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	unsigned short listlen = 0;
	unsigned char playlist[256] = {0}; 
	int i;
	int nPlayListLen = (pItem->Head.wDataLen)>sizeof(playlist)?sizeof(playlist):(pItem->Head.wDataLen);
	if(nPlayListLen  <= 0)
		return;
	listlen =  nPlayListLen-1;
	for(i=0; i<listlen; i++)
	{
		playlist[i] = pItem->Msg.ucN[i];
	}

#if 0
	if (listlen == 1 && pItem->Msg.ucN[i] == 1)
	{
		pCh->PlayOutInfo.BufferId = play_buffer[playlist[0]]->handle;
		pCh->PlayOutInfo.PlayType = FILE_BUF;
		int ret = OctStartPlay(pCh);
		return;
	}
#endif

	if (OctModifyPlayList(pCh, listlen, playlist) < 0) 
	{
		return; 
	}

	pCh->PlayOutInfo.PlayType = FILE_BUF;
	if(OctStartPlaylist(pCh) == 0)
	{
		debug_print(LOG_INFO,"In OCT: played successful\n");
	}
	else
	{
		debug_print(LOG_INFO,"In OCT: played failed\n");
	}
	return;
}

void SysToOctCmd_STOP_PLAY(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	OctStopPlay(pCh);
}

int SysToOctCmd_LOAD_MEM(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	char szlog[1024] = "";
	unsigned int format, oct_format;
	unsigned int bufsize;
	int index;
	unsigned char *buf = (unsigned char *)pItem->Msg.dwN[0];
	if(NULL == buf)
		return -1;
	
	format = pItem->Msg.dwN[1];
	bufsize = pItem->Msg.dwN[2];
	index = pItem->Msg.dwN[3];
	sprintf(szlog, "In OCT: load memory buffer addr:%p, len:%d, format:%d, index:%d\n",buf,bufsize,format,index);
	debug_print(LOG_INFO, szlog);
	if(bufsize <= 0)
	{
		sprintf(szlog, "In OCT: alloc buffer size is %d, error!\n",bufsize);
		debug_print(LOG_ERR, szlog);
		return -1;
	}
	
	if((oct_format = format_translate(format)) == 0)
	{
		sprintf(szlog, "In OCT: oct is not support playing format %d, error!\n",format);
		debug_print(LOG_ERR, szlog);
		return -1;
	}

	if(OctAllocBuf(0, index, oct_format, bufsize))
	{
		sprintf(szlog, "In OCT: malloc buffer %d failed", index);
		debug_print(LOG_ERR, szlog);
		return -1;
	}
	
	if (OctWriteBuf(0, index, buf))
	{
		printf("write buffer error!\n");
		return -1;
	}
	
	OctCreatePlayList(0);

	if (oct_num == 2)
	{
		if (OctAllocBuf(1, index, oct_format, bufsize))
		{
			sprintf(szlog, "In OCT: malloc buffer %d failed", index);
			debug_print(LOG_ERR, szlog);
			return -1;
		}
		if (OctWriteBuf(1, index, buf))
		{
			printf("write buffer error!\n");
			return -1;
		}

		OctCreatePlayList(1);

	}

	return 0;
}

int SysToOctCmd_FREE_INDEX_DATA(POCT_BRDINFO pB,PFIFOMSGITEM pItem)
{
	PBCH_INFO pCh = &pB->pChInfo[ pItem->Head.wPara ];
	int index = pItem->Msg.dwN[0];
	OctFreeBuf(0, index);
	if (oct_num == 2)
	{
		OctFreeBuf(1, index);
	}

	return 1;
}

int OctGetFaxStat(PBCH_INFO pCh)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD     TermFaxStatCmd; 
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_RSP     TermFaxStatRsp;	
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
        tOCT_UINT32                                ulResult;
		
	tOCTVC1_CURSOR_HANDLE_GET CursorHandleGet;
	CursorHandleGet.hObject  = pCh->hVocTerm;	
	CursorHandleGet.ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;	
        
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD_DEF(&TermFaxStatCmd);
    TermFaxStatCmd.ObjectGet = CursorHandleGet;
    TermFaxStatCmd.ulResetStatsFlag = cOCT_TRUE;	
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD_SWAP(&TermFaxStatCmd);

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermFaxStatCmd;
    CmdExecuteParms.pRsp           = &TermFaxStatRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermFaxStatRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pCh->octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
        debug_print(LOG_INFO, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATS_CID failed, rc = 0x%08x\n", ulResult);

        debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

        goto ErrorHandling;
    }
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_RSP_SWAP(&TermFaxStatRsp);
	printf("Board %d ch %d ulConnectionState is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulConnectionState);
	printf("Board %d ch %d ulCurrentPagesCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulCurrentPagesCnt);
	printf("Board %d ch %d ulTrainDownsCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulTrainDownsCnt);
	printf("Board %d ch %d ulCrcErrorsCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulCrcErrorsCnt);
	printf("Board %d ch %d ulUnrecoveredPacketsCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulUnrecoveredPacketsCnt);
	printf("Board %d ch %d ulJitterBufferOverflowsCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulJitterBufferOverflowsCnt);
	printf("Board %d ch %d ulModemOverflowsCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulModemOverflowsCnt);
	printf("Board %d ch %d ulRxT38PktTooBigCnt is %d\n",pCh->nBId,pCh->wBCh,TermFaxStatRsp.ulRxT38PktTooBigCnt);
	
	return 0;
ErrorHandling:	
	return -1;
}


BOOL Close_RtpSession(tOCTVC1_HANDLE hRtpSession,int octid)
{
	tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
	tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
	tOCT_UINT32                           ulResult;
	struct timeval tv;
	/*
	 * Prepare command data.
	 */
	mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
	RtpSessionCloseCmd.hRtpSession = hRtpSession;
	mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);

	/*
	 * Execute the command.
	 */
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &RtpSessionCloseCmd;
	CmdExecuteParms.pRsp           = &RtpSessionCloseRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{            
		gettimeofday(&tv,NULL);
		debug_print(LOG_INFO,"%u:%u Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side B),rtphandle[1] = 0x%08x,rc = 0x%08x at line %d\n(%s)\n",
			tv.tv_sec,tv.tv_usec,hRtpSession.aulHandle[1],ulResult,__LINE__,octvc1_rc2string(ulResult));
		
		return FALSE;
	}
	return TRUE;
}

void CleanResidual_RtpSession(int octid)
{
	tOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD        InfoCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_RSP        InfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecute;
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                ulIdx = 0;
	POCT_BRDINFO pB = pBoardInfo[IP_BOARD_ID];
	PBCH_INFO pCh;
	int i = 0;
	static int nCleanRtpsessionCount = 0;
       
    /*************************************************************************\
     * Init the first command to retrieve the first rtp session
    \*************************************************************************/
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD_DEF( &InfoCmd );
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD_SWAP( &InfoCmd );

    do
    {
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &InfoCmd;
        CmdExecute.pRsp           = &InfoRsp;
        CmdExecute.ulMaxRspLength = sizeof(InfoRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO,"Error: cOCTVC1_NET_MSG_RTP_SESSION_INFO_CID failed, rc = 0x%08x\n", ulResult);
			
            debug_print(LOG_INFO,"(%s)\n\n", octvc1_rc2string(ulResult));
			
            break;
        }
        else
        {
            mOCTVC1_NET_MSG_RTP_SESSION_INFO_RSP_SWAP( &InfoRsp );


			//find rtp session from ip chinfo,if not find,close it
			for (i = 0;i < SGW_IP_CH_NUM; ++i)
			{
				if(cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hRtpSession.aulHandle[0])
				{
					if (pB->pChInfo[i].hRtpSession.aulHandle[1] == InfoRsp.ObjectGet.hObject.aulHandle[1] && pB->pChInfo[i].octid == octid)
					{
						break;
					}
				}
			}
			if (i == SGW_IP_CH_NUM)
			{
				if (g_hRtpSessionRecorder.aulHandle[1] == InfoRsp.ObjectGet.hObject.aulHandle[1] && g_RecorderOctid == octid)
				{
					//do not close recorder rtp session
				}
				else
				{
					printf("rtphandle[1] = 0x%08x is not in ip chinfo\n", InfoRsp.ObjectGet.hObject.aulHandle[1]);
					if (Close_RtpSession(InfoRsp.ObjectGet.hObject, octid))
					{
						nCleanRtpsessionCount++;
					}
				}
			}
            
            /* Printing the rtp session info
             */
			//printf("Idx %u => hTerm ={0x%08x:0x%08x:0x%08x}\n", ulIdx, InfoRsp.ObjectGet.hObject.aulHandle[0], InfoRsp.ObjectGet.hObject.aulHandle[1], InfoRsp.ObjectGet.hObject.aulHandle[2]);
#ifdef DEBUG
            if (ulIdx < 5)
            {
				printf("Idx %u => hRtphandle[1] = 0x%08x\n", ulIdx, InfoRsp.ObjectGet.hObject.aulHandle[1]);
            }
#endif
			ulIdx++;

            mOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD_DEF( &InfoCmd );
            memcpy( &InfoCmd.ObjectGet, &InfoRsp.ObjectGet, sizeof(InfoRsp.ObjectGet));

            mOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD_SWAP( &InfoCmd );
        }

    }while ( InfoRsp.ObjectGet.ulGetMode != cOCTVC1_OBJECT_CURSOR_ENUM_DONE );
#ifdef DEBUG
	printf("total rtp session %d,clean rtpsession count %d\nwe use rtpsession:\n",ulIdx,nCleanRtpsessionCount);
	int j = 0;
	for (i = 0;i < SGW_IP_CH_NUM; ++i)
	{
		if(cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hRtpSession.aulHandle[0])
		{
			if (j < 5)
			{
				pCh = &pB->pChInfo[i];
				printf("%d ch %d(connectch %d) rtphandle[1] = 0x%08x\n",j,i,pCh->nConnectCh,pB->pChInfo[i].hRtpSession.aulHandle[1]);
			}
			else
			{
				break;
			}
			j++;
		}
	}
	printf("--------------------------\n");
#endif
	return;
}

BOOL Close_Term(tOCTVC1_HANDLE hVocTerm,int octid)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
	tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
	tOCT_UINT32                          ulResult;
	struct timeval tv;

	/*
	 * Prepare command data.
	 */
	mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
	TermCloseCmd.hTerm = hVocTerm;
	mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

	/*
	 * Execute the command.
	 */
	mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
	CmdExecuteParms.pCmd           = &TermCloseCmd;
	CmdExecuteParms.pRsp           = &TermCloseRsp;
	CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
	ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
	if (cOCTVC1_RC_OK != ulResult)
	{            
		gettimeofday(&tv,NULL);
		debug_print(LOG_INFO,"%u:%u Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side B),termhandle[1] = 0x%08x,rc = 0x%08x at line %d\n(%s)\n",
			tv.tv_sec,tv.tv_usec,hVocTerm.aulHandle[1],ulResult,__LINE__,octvc1_rc2string(ulResult));
		
		return FALSE;
	}
	return TRUE;
}

void CleanResidual_Term(int octid)
{
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD        InfoCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP        InfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecute;
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                ulIdx = 0;
	tOCT_UINT32                                ulIdx1 = 0;
	POCT_BRDINFO pB = pBoardInfo[IP_BOARD_ID];
#if defined(SBC_500)||defined(SBC_1000)||defined(SBC60)	//SBO没有TDM term残留概念
#else
	POCT_BRDINFO pBTDM = pBoardInfo[TDM_BOARD_ID];
#endif
	PBCH_INFO pCh;
	int i = 0;
	static int nCleanTermCount = 0;
       
    /*************************************************************************\
     * Init the first command to retrieve the first VSPMP termination
    \*************************************************************************/
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF( &InfoCmd );
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_SWAP( &InfoCmd );

    do
    {
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &InfoCmd;
        CmdExecute.pRsp           = &InfoRsp;
        CmdExecute.ulMaxRspLength = sizeof(InfoRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            debug_print(LOG_INFO,"Error: cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CID failed, rc = 0x%08x\n", ulResult);
			
            debug_print(LOG_INFO,"(%s)\n\n", octvc1_rc2string(ulResult));
			
            break;
        }
        else
        {
            mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP_SWAP( &InfoRsp );

            /* Store the termination info in the array.
             */
            if ( InfoRsp.ulRxTsstId == 0xFFFFFFFF )	//ip term
            {
                //find term from ip chinfo,if not find,close it
				for (i = 0;i < SGW_IP_CH_NUM; ++i)
				{
					if(cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hVocTerm.aulHandle[0])
					{
						if (pB->pChInfo[i].hVocTerm.aulHandle[1] == InfoRsp.ObjectGet.hObject.aulHandle[1] && pB->pChInfo[i].octid == octid)
						{
							break;
						}
					}
				}
				if (i == SGW_IP_CH_NUM)
				{
					if (g_hVocTermRecorder.aulHandle[1] == InfoRsp.ObjectGet.hObject.aulHandle[1] && g_RecorderOctid == octid)
					{
						//do not close recorder term
					}
					else
					{
						printf("termhandle[1] = 0x%08x is not in ip chinfo\n",InfoRsp.ObjectGet.hObject.aulHandle[1]);
						if(Close_Term(InfoRsp.ObjectGet.hObject,octid))
						{
							nCleanTermCount++;
						}
					}
				}
#ifdef DEBUG
				if (ulIdx1 < 5)
				{
					printf("Idx %u => hTermhandle[1] = 0x%08x\n", ulIdx1, InfoRsp.ObjectGet.hObject.aulHandle[1]);
				}
				ulIdx1++;
#endif
            }
			else  //TDM term也有可能有残留了！
			{
#if defined(SBC_500)||defined(SBC_1000)||defined(SBC60)	//SBO没有TDM term残留概念
#else
				//find term from tdm chinfo,if not find,close it
				for (i = 0; i < SGW_TDM_CH_NUM; ++i)
				{
					if (cOCTVC1_HANDLE_INVALID != pBTDM->pChInfo[i].hVocTerm.aulHandle[0])
					{
						if (pBTDM->pChInfo[i].hVocTerm.aulHandle[1] == InfoRsp.ObjectGet.hObject.aulHandle[1] && pBTDM->pChInfo[i].octid == octid)
						{
							//printf("handle %x octid %d\n", pBTDM->pChInfo[i].hVocTerm.aulHandle[1], pBTDM->pChInfo[i].octid);
							break;
						}
					}
				}
				if (i == SGW_TDM_CH_NUM)
				{
					printf("termhandle[1] = 0x%08x is not in tdm chinfo\n", InfoRsp.ObjectGet.hObject.aulHandle[1]);
					if (Close_Term(InfoRsp.ObjectGet.hObject, octid))
					{
						nCleanTermCount++;
					}
				}
#endif
			}
            
            /* Printing the termination info
             */
			//printf("Idx %u => hTerm ={0x%08x:0x%08x:0x%08x}, ulTdmFlag=%d\n", ulIdx, InfoRsp.ObjectGet.hObject.aulHandle[0], InfoRsp.ObjectGet.hObject.aulHandle[1], InfoRsp.ObjectGet.hObject.aulHandle[2],InfoRsp.ulRxTsstId);

            ulIdx++;

            mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF( &InfoCmd );
            memcpy( &InfoCmd.ObjectGet, &InfoRsp.ObjectGet, sizeof(InfoRsp.ObjectGet));

            mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_SWAP( &InfoCmd );
        }

    }while ( InfoRsp.ObjectGet.ulGetMode != cOCTVC1_OBJECT_CURSOR_ENUM_DONE );
#ifdef DEBUG
	printf("total term %d,clean term count %d\nwe use term:\n",ulIdx,nCleanTermCount);
	int j = 0;
	for (i = 0;i < SGW_IP_CH_NUM; ++i)
	{
		if(cOCTVC1_HANDLE_INVALID != pB->pChInfo[i].hVocTerm.aulHandle[0])
		{
			if (j < 5)
			{
				pCh = &pB->pChInfo[i];
				printf("%d ch %d(connectch %d) termhandle[1] = 0x%08x\n",j,i,pCh->nConnectCh,pB->pChInfo[i].hVocTerm.aulHandle[1]);
			}
			else
			{
				break;
			}
			j++;
		}
	}
	printf("--------------------------\n");
#endif
	return;
}

void CleanResidual(int octid)
{
#ifdef DEBUG
	printf("++++++++++++++++++++++++++++++++++\n");
#endif
	CleanResidual_RtpSession(octid);
	CleanResidual_Term(octid);
}


//+++START+++added by ym for MN-1113 改进OCT看门狗 2014/12/30
//计算icmp包的校验和
unsigned short cal_chksum(unsigned short *addr, int len)
{
	int nleft=len; 
	int sum = 0;
	unsigned short *w=addr;  
	unsigned short answer=0;  
	while(nleft > 1)  
	{  
		sum += *w++;  
		nleft -= 2;  
	}  
          
	if( nleft == 1)  
	{         
		*(unsigned char *)(&answer) = *(unsigned char *)w;  
		sum += answer;  
	}  
          
	sum = (sum >> 16) + (sum & 0xffff);  
	sum += (sum >> 16);  
	answer = ~sum;  

}
//ping 功能实现
int ping(char *ips, int timeout)
{
	struct timeval *tval;          
	int maxfds = 0;    
	fd_set readfds;    
          
	struct sockaddr_in addr;    
	struct sockaddr_in from;    
	//设定Ip信息     
	bzero(&addr,sizeof(addr));    
	addr.sin_family = AF_INET;    
	addr.sin_addr.s_addr = inet_addr(ips);    
	int sockfd;    
	//取得socket     
	sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);    
	if (sockfd < 0)    
	{  
		debug_print(LOG_ERR,"In OCT: ping %s fail create socket error\n",ips);
		return PING_ERROR;
	}
          
	struct timeval timeo;    
	// 设定TimeOut时间     
	timeo.tv_sec = 0;    
	timeo.tv_usec = timeout;
	if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeo, sizeof(timeo)) == -1)    
	{    
		debug_print(LOG_ERR,"In OCT: ping %s fail setsockopt error\n",ips);
		return PING_ERROR;    
	}    
	char sendpacket[PACKET_SIZE];    
	char recvpacket[PACKET_SIZE];    
	//设定Ping包     
	memset(sendpacket, 0, sizeof(sendpacket));

	pid_t pid;    
	// 取得PID，作为Ping的Sequence ID     
	pid=getpid();    
          
	struct ip *iph;    
	struct icmp *icmp;    
          
	icmp=(struct icmp*)sendpacket;    
	icmp->icmp_type=ICMP_ECHO;  //回显请求   
	icmp->icmp_code=0;    
	icmp->icmp_cksum=0;    
	icmp->icmp_seq=0;    
	icmp->icmp_id=pid;   
	tval= (struct timeval *)icmp->icmp_data;    
	gettimeofday(tval,NULL);    
	icmp->icmp_cksum=cal_chksum((unsigned short *)icmp,sizeof(struct icmp));  //校验   
          
	int n;    
	// 发包     
	n = sendto(sockfd, (char *)&sendpacket, sizeof(struct icmp), 0, (struct sockaddr *)&addr, sizeof(addr));    
	if (n < 1)    
	{    
		//printf("ip:%s,sendto error\n",ips);    
		if (errno == EAGAIN)
		{//网络繁忙
			debug_print(LOG_INFO,"In OCT: ping %s send packet busy\n",ips);
			return PING_BUSY;
		}
		debug_print(LOG_ERR,"In OCT: ping %s fail send packet error errno = %d\n",ips,errno);
		return PING_ERROR;    
	}    
	//由于可能接收到其他Ping的应答消息，所以这里要用循环     
	while(1)    
	{    
		//设定TimeOut时间，这次才是真正起作用的     
		FD_ZERO(&readfds);    
		FD_SET(sockfd, &readfds);    
		maxfds = sockfd + 1;    
		n = select(maxfds, &readfds, NULL, NULL, &timeo);    
		if (n <= 0)    
		{    
			debug_print(LOG_ERR,"In OCT: ping %s fail recv time out error\n",ips);   
			close(sockfd);    
			return PING_ERROR;    
		}    
              
		//接收    
		memset(recvpacket, 0, sizeof(recvpacket));    
		int fromlen = sizeof(from);    
		n = recvfrom(sockfd, recvpacket, sizeof(recvpacket), 0, (struct sockaddr *)&from, (socklen_t *)&fromlen);    
		if (n < 1) 
		{     
			if (errno == EAGAIN)
			{//网络繁忙
				close(sockfd);
			    debug_print(LOG_INFO,"In OCT: ping %s recv busy\n",ips);
				return PING_BUSY;
			}
			else
			{
			    debug_print(LOG_ERR,"In OCT: ping %s fail recv error errno = %d\n",ips,errno);
				close(sockfd);
				return PING_ERROR;
			} 
		} 
		//直接跳出循环，只处理OCT 死掉ping不通的情况
        break;     
           
		char *from_ip = (char *)inet_ntoa(from.sin_addr);    
		// 判断是否是自己Ping的回复     
		if (strcmp(from_ip,ips) != 0)    
		{    
			debug_print(LOG_ERR,"In OCT: ping %s fail recv ip %s is wrong\n",ips,from_ip);
			return PING_ERROR;
		}    
              
		iph = (struct ip *)recvpacket;    
		icmp=(struct icmp *)(recvpacket + (iph->ip_hl<<2)); 
		// 判断Ping回复包的状态     
		if (icmp->icmp_type == ICMP_ECHOREPLY && icmp->icmp_id == pid)   //ICMP_ECHOREPLY回显应答   
		{// 正常就退出循环     
			break;    
		}    
		else    
		{// 否则继续等
			break;
			//continue;    
		}    
	} 
	close(sockfd);
	return PING_SUCCESS;
}

int CheckOctAlive()
{
	int nRt = 0;
	system("ping 169.254.0.3 -c 2 -s 56 -W 3 -I 169.254.0.2 > pingOct1.txt");
	if (CheckPingRecvCount("pingOct1.txt") == 0)
	{
		nRt = OCT_1_DEAD;
	}
	if (oct_num == 2)
	{
		system("ping 169.254.0.4 -c 2 -s 56 -W 3 -I 169.254.0.2 > pingOct2.txt");
		if (CheckPingRecvCount("pingOct2.txt") == 0)
		{
			if (nRt > 0)
			{
				nRt = OCT_ALL_DEAD;
			}
			else
			{
				nRt = OCT_2_DEAD;
			}
		}
	}
	return nRt;
}
int ping_oct()
{
	int nRt = 0;
	int nErrCount = 0;

	//检测第一片OCT
	if (PING_ERROR == ping("169.254.0.3",5*1000))
	{
		nRt = OCT_1_DEAD;
	}

	if (oct_num == 2)
	{
		//检测第二片OCT
		if (PING_ERROR == ping("169.254.0.4",5*1000))//超时3s
		{
			if (nRt > 0)
			{
				nRt = OCT_ALL_DEAD;
			}
			else
			{
				nRt = OCT_2_DEAD;
			}
		}
	}
	return nRt;
}

//判断网关网络是否正常
int CheckPingRecvCount(char * filename)
{
	int fd = open(filename, O_RDONLY | O_EXCL);  
	if (-1 == fd)  
	{  
		printf("Oct:%s not exists!\n",filename);  
		return 0;  
	}
	char buf[1024*2];  
	lseek(fd, 0, SEEK_SET);  
	int nBytes = read(fd, buf, sizeof(buf)-1);  
	if (-1 == nBytes)  
	{  
		perror("read error");  
		close(fd);  
		return 0;  
	}  
	buf[nBytes] = '\0';  

	char* pDev = strstr(buf, "transmitted");  
	if (NULL == pDev)  
	{  
		printf("Oct:don't recv ping reply %s\n",filename);
		close(fd);
		return 0;  
	}
	pDev = pDev + 13;
	char *p = (char*)malloc(40);
	int value;
	sscanf(pDev,"%d %s",&value,p);
	free(p);
	close(fd);
	return value;
}
//+++END+++added by ym for MN-1113 改进OCT看门狗 2014/12/30


void CheckReadTapBuffer()
{
	//检查所有IP通道，是否有通道需要读取tap buffer
	int nCh = 0;
	POCT_BRDINFO pB = pBoardInfo[IP_BOARD_ID];
	char szRenameCmd[256] = { 0 };
	if (OCT_BOARD_NUM > g_nInitBoard)
	{
		return;
	}
	if (pB->pChInfo != NULL)
	{
		for (nCh = 0; nCh < SGW_IP_CH_NUM; nCh++)
		{
			if (pB->pChInfo[nCh].bHaveTapData && pB->pChInfo[nCh].pfTapData != NULL)
			{
				{
					tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD VocTermTapReadCmd;
					tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP VocTermTapReadRsp;
					tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecute;
					tOCT_UINT32                             ulResult;
					int										nReadTime = 5;
					BOOL									bEnd = FALSE;
					do
					{
						mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_DEF(&VocTermTapReadCmd);
						//VocTermTapReadCmd.hTerm            = *f_hVocTerm;
						VocTermTapReadCmd.hTerm = pB->pChInfo[nCh].hVocTerm;
						VocTermTapReadCmd.ulReadByteOffset = ftell(pB->pChInfo[nCh].pfTapData);
						VocTermTapReadCmd.ulTapBufferReleaseFlag = cOCT_TRUE;
						mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_SWAP(&VocTermTapReadCmd);

						/*
						* Execute the command.
						*/
						mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
						CmdExecute.pCmd = &VocTermTapReadCmd;
						CmdExecute.pRsp = &VocTermTapReadRsp;
						CmdExecute.ulMaxRspLength = sizeof(VocTermTapReadRsp);
						ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nCh].octid].PktApiInfo.pPktApiSess, &CmdExecute);
						if (cOCTVC1_RC_OK != ulResult)
						{
							debug_print(LOG_ERR, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CID failed, rc = 0x%08x\n", ulResult);
							debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
							bEnd = TRUE;
							break;
						}

						mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP_SWAP(&VocTermTapReadRsp);

						if (0 != VocTermTapReadRsp.ulNumBytesRead)
						{
							fwrite(VocTermTapReadRsp.abyReadData, 1, VocTermTapReadRsp.ulNumBytesRead, pB->pChInfo[nCh].pfTapData);
						}

						nReadTime--;
						if(VocTermTapReadRsp.ulEofFlag) bEnd = TRUE;

					} while (!VocTermTapReadRsp.ulEofFlag && nReadTime > 0);

					if (bEnd)
					{
						fclose(pB->pChInfo[nCh].pfTapData);
						pB->pChInfo[nCh].pfTapData = NULL;
						pB->pChInfo[nCh].bHaveTapData = FALSE;
						pB->pChInfo[nCh].bCaptureFlag = FALSE;
						OCTSendMsgToSys(OCTCMD_STOPCAPTURE_CB, IP_BOARD_ID, nCh, sizeof(int), &OCT_SUCCESS, NULL);
						sprintf(szRenameCmd, "touch tap-%d-%d.binfinish", IP_BOARD_ID, nCh);
						system(szRenameCmd);
					}

				}
			}
		}
	}

#if defined(SBC_500) || (SBC_1000)||defined(SBC60)
#else
	//检查所有TDM通道，是否有通道需要读取tap buffer
	nCh = 0;
	pB = pBoardInfo[TDM_BOARD_ID];
	if (pB->pChInfo != NULL)
	{
		for (nCh = 0; nCh < SGW_TDM_CH_NUM; nCh++)
		{
			if (pB->pChInfo[nCh].pfTapData != NULL)
			{
				{
					tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD VocTermTapReadCmd;
					tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP VocTermTapReadRsp;
					tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecute;
					tOCT_UINT32                             ulResult;
					int										nReadTime = 5;
					BOOL									bEnd = FALSE;
					do
					{
						mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_DEF(&VocTermTapReadCmd);
						//VocTermTapReadCmd.hTerm            = *f_hVocTerm;
						VocTermTapReadCmd.hTerm = pB->pChInfo[nCh].hVocTerm;
						VocTermTapReadCmd.ulReadByteOffset = ftell(pB->pChInfo[nCh].pfTapData);
						VocTermTapReadCmd.ulTapBufferReleaseFlag = cOCT_TRUE;
						mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_SWAP(&VocTermTapReadCmd);

						/*
						* Execute the command.
						*/
						mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
						CmdExecute.pCmd = &VocTermTapReadCmd;
						CmdExecute.pRsp = &VocTermTapReadRsp;
						CmdExecute.ulMaxRspLength = sizeof(VocTermTapReadRsp);
						ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[pB->pChInfo[nCh].octid].PktApiInfo.pPktApiSess, &CmdExecute);
						if (cOCTVC1_RC_OK != ulResult)
						{
							debug_print(LOG_ERR, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CID failed, rc = 0x%08x\n", ulResult);
							debug_print(LOG_ERR, "(%s)\n\n", octvc1_rc2string(ulResult));
							bEnd = TRUE;
							break;
						}

						mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP_SWAP(&VocTermTapReadRsp);

						if (0 != VocTermTapReadRsp.ulNumBytesRead)
						{
							fwrite(VocTermTapReadRsp.abyReadData, 1, VocTermTapReadRsp.ulNumBytesRead, pB->pChInfo[nCh].pfTapData);
						}

						nReadTime--;
						if (VocTermTapReadRsp.ulEofFlag) bEnd = TRUE;

					} while (!VocTermTapReadRsp.ulEofFlag && nReadTime > 0);

					if (bEnd)
					{
						fclose(pB->pChInfo[nCh].pfTapData);
						pB->pChInfo[nCh].pfTapData = NULL;
						pB->pChInfo[nCh].bHaveTapData = FALSE;
						pB->pChInfo[nCh].bCaptureFlag = FALSE;
						OCTSendMsgToSys(OCTCMD_STOPCAPTURE_CB, TDM_BOARD_ID, nCh, sizeof(int), &OCT_SUCCESS, NULL);
						sprintf(szRenameCmd, "touch tap-%d-%d.binfinish", TDM_BOARD_ID, nCh);
						system(szRenameCmd);
					}
				}
			}
		}
	}
#endif
}


void Init_ISR_DllToSysCmdRoutine(POCT_BRDINFO pB)
{
    UCHAR uc;
	
    for (uc = 0; uc < SYSCMD_NULL; uc++)
    {
        switch (uc)
        {
		case SYSCMD_INTERRUPT:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_INTERRUPT;
			break;
		case SYSCMD_SENDTONE:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_SENDTONE;
			break;
		case SYSCMD_STOPSENDTONE:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STOPSENDTONE;
			break;
		case SYSCMD_START_DETECTEDR2:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STARTDETECTEDR2;
			break;
		case SYSCMD_STOP_DETECTEDR2:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STOPDETECTEDR2;
			break;
		case SYSCMD_SET_TA_PARA:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_SET_TA_PARA;
			break;
		case SYSCMD_START_TA:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_START_TA;
			break;
		case SYSCMD_STOP_TA:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STOP_TA;
			break;
		case SYSCMD_INITIP:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_InitIPSide;
			break;
		case SYSCMD_INITTDM:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_InitTDMSide;
			break;
		case SYSCMD_RESETIP:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_ResetIPSide;
			break;
		case SYSCMD_RESETTDM:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_ResetTDMSide;
			break;
		case SYSCMD_CLOSEOCT:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_CloseOCT;
			break;
		case SYSCMD_CONNECT_TERMS:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_ConnectTerms;
			break;
		case SYSCMD_DISCONNECT_TERMS:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_DisconnectTerms;
			break;
		case SYSCMD_ACTIVE_RTP_SESSION:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_ActiveRtpMember;
			break;
		case SYSCMD_DEACTIVE_RTP_SESSION:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_DeActiveRtpMember;
			break;
		case SYSCMD_STARTCAPTURE:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_StartCapture;
			break;
		case SYSCMD_STOPCAPTURE:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_StopCapture;
			break;
		case SYSCMD_START_RCVFSK:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_START_RCVFSK;
			break;
		case SYSCMD_STOP_RCVFSK:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STOP_RCVFSK;
			break;
		case SYSCMD_SENDFSK:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_SENDFSK;
			break;
		case SYSCMD_STOP_SENDFSK:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STOP_SENDFSK;
			break;
		case SYSCMD_START_DETECT_VOICE:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_START_DETECT_VOICE;
			break;
		case SYSCMD_OPEN_EC:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_OPEN_EC;
			break;
		case SYSCMD_CLOSE_EC:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_CLOSE_EC;
			break;
		case SYSCMD_OPEN_CapPacket:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_OPEN_CapPacket;
			break;
		case SYSCMD_CLOSE_CapPacket:	
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_CLOSE_CapPacket;
			break;
		case SYSCMD_SET_OCT_SYSLOGLEVEL:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_SetSyslogLevel;
			break;
		case SYSCMD_MODIFY_T38_ATTRIBUTE:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_ModifyT38Attribute;
			break;
		case SYSCMD_START_PLAY_LIST:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_START_PLAY_LIST;
			break;
		case SYSCMD_STOP_PLAY:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_STOP_PLAY;
			break;
		case SYSCMD_LOAD_DATA:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_LOAD_MEM;
			break;
		case SYSCMD_FREE_INDEX_DATA:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_FREE_INDEX_DATA;
			break;
		case SYSCMD_STARTRECORDER:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_StartRecorder;
			break;
		case SYSCMD_STOPRECORDER:
			pB->pSysToOctCmdRoutine[uc] = (PSYSTOOCT_CMD_ROUTINE)SysToOctCmd_StopRecorder;
			break;
		default:
			break;
		}
    }
}

static int isOctClosed;
void ISR_SysToOctCommandHandler(POCT_BRDINFO pBInfo)
{
    PFIFOMSGITEM pItem;
    POCT_BRDINFO  pB = pBInfo;
    PFIFOQUEUE  pQ = pB->pQ_SysToOct;
    PSYSTOOCT_CMD_ROUTINE pfn;
	int octresult=0;
	int octresult2 = 0;
	int octpingresult = 0;
	FIFOMSGITEM Item;
	static int nCleanResidualCount = 0;


    while (!isOctClosed && (pItem = FIFO_TryPopMsg(pQ)) != NULL) 
    {
        if (pItem->Head.ucCommand >= SYSCMD_NULL)
        {
            FIFO_RmvCurMsg(pQ); 
            continue;
        }

		if(pItem->Head.ucCommand == SYSCMD_INTERRUPT)
		{
			CheckReadTapBuffer();

			pB->dwRunCount++;
			//+++ start add by ym for OS-7304 增加静音检测 for ss1 2015/11/03 
			if (g_AppCfg.lSilenceDetectFlag && pB->nBId == TDM_BOARD_ID && pB->dwRunCount % 60 == 0)
			{//500 ms检测一次 
				DetectedVoiceEnergy(0, pB);
			}
			//+++ end dd by ym for OS-7304 增加静音检测 for ss1 2015/11/03

			//大约5秒钟检测一次所有rtp的丢包率
			if (pB->nBId == IP_BOARD_ID && pB->dwRunCount % 625 == 0)
			{
				memset(g_au64RtpLostFraction,0,sizeof(g_au64RtpLostFraction));
				GetRtpLostFraction(0);
				if (oct_num == 2)
				{
					GetRtpLostFraction(1);
				}
				OCTSendMsgToSys(OCTCMD_GET_RTP_LOSTPACKET_CB,IP_BOARD_ID,0,sizeof(g_au64RtpLostFraction),g_au64RtpLostFraction,NULL);
			}

			if(pB->dwRunCount % 500 == 0)
			{
				octresult=OCTGetEthStats(0);
				octresult2 = 0;
				if (oct_num == 2)
				{
					octresult2 = OCTGetEthStats(1);
				}
			//+++START+++added by ym for MN-1113 改进OCT看门狗 2014/12/30
				octpingresult = 0;
			//	octpingresult = ping_oct();//CheckOctAlive();//ping_oct();
				//告诉sys我还活着
				if (pB->pQ_OctToSys)
				{
					Item.Head.ucCommand = OCTCMD_INTERRUPT;
					Item.Head.wDataLen = 2;
					Item.Msg.ucN[0] = octresult;
					Item.Msg.ucN[1] = octresult2;
					pthread_mutex_lock(&cri_mutex);
						
					FIFO_AppendMsg(pB->pQ_OctToSys,
						sizeof(FIFOMSGHEAD) + Item.Head.wDataLen,
						(unsigned char *) & Item);
						
					pthread_mutex_unlock(&cri_mutex);
				}
				//+++END+++added by ym for MN-1113 改进OCT看门狗 2014/12/30	
				debug_print(LOG_INFO, "OCT Dll is running oct result1 is %d result2 is %d\n", octresult, octresult2);
				
				//printf("OCT Dll is running\n");
			}

			if (pB->dwRunCount % 37500 == 0)	//5 min clean one oct
			{
				if ((pB->dwRunCount / 37500) % 2 == 0)
				{
					debug_print(LOG_INFO, "OCT begin clean residual 0\n");
					CleanResidual(0);
					debug_print(LOG_INFO, "OCT end clean residual 0\n");
				}
				else
				{
					if (oct_num == 2)
					{
						debug_print(LOG_INFO, "OCT begin clean residual 1\n");
						CleanResidual(1);
						debug_print(LOG_INFO, "OCT end clean residual 1\n");
					}
				}
			}

		}


		if(pItem->Head.ucCommand == SYSCMD_CLOSEOCT){
			isOctClosed = 1;
		}

        if (pfn = pB->pSysToOctCmdRoutine[pItem->Head.ucCommand])
        {
            pfn(pB, pItem);
        }

		if(!isOctClosed)
		{
			FIFO_RmvCurMsg(pQ);
		}

    }

}

pthread_t thread; 
pthread_t thread1; 
pthread_t thread2;

pthread_t threadapi;
pthread_t threadapi2;



void ExitDll(void)
{
	int nBId;
	void* result;
	void* result1;
	void* result2;

	//	pthread_cancel(thread);
	isOctClosed = 1;
	pthread_join(thread, &result);
	pthread_join(thread1, &result1);
	if (oct_num == 2)
	{
		pthread_join(thread2, &result2);
	}
	pthread_join(threadapi, &result1);
	if (oct_num == 2)
	{
		pthread_join(threadapi2, &result2);
	}


	OCTCloseApplication(0);
	if (oct_num == 2)
	{
		OCTCloseApplication(1);
	}
	for(nBId = 0; nBId < OCT_BOARD_NUM; nBId++)
	{
		free(pBoardInfo[nBId]);
		pBoardInfo[nBId] = NULL;
	}
	pthread_mutex_destroy(&cri_mutex);
	debug_print(LOG_INFO,"In OCT: ===>DLL exit!!!\n");
	
}
void *thread_start(void *arg)
{
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);
	while(!isOctClosed)
	{
#if defined(SBC_500) || defined(SBC_1000)||defined(SBC60)
		//no tdm
#else
		if(g_bTdmCreated == TRUE)             //base on the TDM terminations is created!
#endif
		{
#ifdef P8309_LINUX
			while(OctWaitEvent(/*cOCTVC1_PKT_API_TIMEOUT_FOREVER*/100,0) == 0);
#else
			while (OctWaitEvent(/*cOCTVC1_PKT_API_TIMEOUT_FOREVER*/10, 0) == 0);
#endif
			usleep(10000);
		}
	}
	
	debug_print(LOG_INFO,"In OCT: ===>thread exit!!!\n");
	
}

void *thread_start2(void *arg)
{
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);
	while (!isOctClosed)
	{
#if defined(SBC_500) || defined(SBC_1000)||defined(SBC60)
		//no tdm
#else
		if (g_bTdmCreated == TRUE)             //base on the TDM terminations is created!
#endif
		{
			while (OctWaitEvent(/*cOCTVC1_PKT_API_TIMEOUT_FOREVER*/10, 1) == 0);
			usleep(10000);
		}
	}

	debug_print(LOG_INFO, "In OCT: ===>thread exit!!!\n");

}

void *thread_startapi(void *arg)
{
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);
	while (!isOctClosed)
	{
#if defined(SBC_500) || defined(SBC_1000)||defined(SBC60)
		//no tdm
#else
		if (g_bTdmCreated == TRUE)             //base on the TDM terminations is created!
#endif
		{
#ifdef P8309_LINUX
			while (OctWaitApiRsp(/*cOCTVC1_PKT_API_TIMEOUT_FOREVER*/100, 0) == 0);
#else
			while (OctWaitApiRsp(/*cOCTVC1_PKT_API_TIMEOUT_FOREVER*/10, 0) == 0);
#endif
			usleep(10000);
		}
	}

	debug_print(LOG_INFO, "In OCT: ===>thread exit api!!!\n");

}

void *thread_startapi2(void *arg)
{
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);
	while (!isOctClosed)
	{
#if defined(SBC_500) || defined(SBC_1000)||defined(SBC60)
		//no tdm
#else
		if (g_bTdmCreated == TRUE)             //base on the TDM terminations is created!
#endif
		{
			while (OctWaitApiRsp(/*cOCTVC1_PKT_API_TIMEOUT_FOREVER*/10, 1) == 0);
			usleep(10000);
		}
	}

	debug_print(LOG_INFO, "In OCT: ===>thread exit api2!!!\n");

}

void* thread_start_handle_msg(void *arg)
{
	int i;
	static int k;
	POCT_BRDINFO pB;
	FIFOMSGITEM  Item;
	int octresult=0;
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);
	while(!isOctClosed)
	{
		for(i=0; i<OCT_BOARD_NUM; i++)
		{
			ISR_SysToOctCommandHandler(pBoardInfo[i]);
		}
		usleep(8000);
	}
	
	debug_print(LOG_INFO,"In OCT: ===>thread_start_handle_msg exit!!!\n");
	
}

void Init_BoardInfo()
{
	int nBId;
	for(nBId = 0; nBId < OCT_BOARD_NUM; nBId++)
	{
		pBoardInfo[nBId] = (POCT_BRDINFO)malloc(sizeof(OCT_BRDINFO));
		memset(pBoardInfo[nBId], 0, sizeof(OCT_BRDINFO));
		if(pBoardInfo[nBId] == NULL)
		{
			debug_print(LOG_INFO,"malloc pBoardInfo failed!!\n");
			
			return;
		}
		
		//GetMmapAddr(nBId);
		
		pBoardInfo[nBId]->pQ_SysToOct = mmap_addr[nBId].pQ_SysToOct; 

		pBoardInfo[nBId]->pQ_OctToSys = mmap_addr[nBId].pQ_OctToSys;
		
		pBoardInfo[nBId]->nBId = nBId;
		
		Init_ISR_DllToSysCmdRoutine(pBoardInfo[nBId]);
	}
}

void DllMain(void) __attribute__((constructor));
void DllExit(void) __attribute__((destructor));



int GetOctNumAndMac()
{
	char cmd[640] = { 0 };
	char mac1[640] = { 0 };
	char mac2[640] = { 0 };
	char temp[640] = { 0 };
	int  tempmac[6]={ 0 };
	int nSize = 0;
	int i = 0, j = 0;
	struct stat buf1, buf2;
	FILE * fp = NULL;
	
	

	//删除保存MAC的临时文件
	sprintf(cmd, "rm /tftpboot/tempMac.tmp");
	system(cmd);
	//将Mac地址保存在文件当中
#if defined(SMG3064_MO) || defined(SBO2000_MO)
	int LineLen = 35;
	int macoffset=23;
	strcpy(cmd, "ls /mnt/flash/boot_status* > /tftpboot/tempMac.tmp");
#else
	int LineLen = 34;
	int macoffset = 22;
	strcpy(cmd, "ls /tftpboot/boot_status* > /tftpboot/tempMac.tmp");
#endif
	system(cmd);

	//删除mac文件
	//strcpy(cmd,"rm boot_status*");
	//system(cmd);

	fp = fopen("/tftpboot/tempMac.tmp", "r");
	if (fp == NULL)
	{
		return 0;
	}
	fseek(fp, 0, SEEK_END);
	nSize = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (nSize == 0)
	{
		fclose(fp);
		return 0;
	}
	if (nSize / LineLen < 2)
	{
		fgets(temp, 40, fp);
		strncpy(mac1, temp, LineLen);
		fclose(fp);

		printf(mac1 + macoffset);
		printf("\n");
		sscanf(mac1 + macoffset, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[0][0]=tempmac[0];
		byOctMac[0][1]=tempmac[1];
		byOctMac[0][2]=tempmac[2];
		byOctMac[0][3]=tempmac[3];
		byOctMac[0][4]=tempmac[4];
		byOctMac[0][5]=tempmac[5];


		printf("OCT MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[0][0], byOctMac[0][1], byOctMac[0][2], byOctMac[0][3], byOctMac[0][4], byOctMac[0][5]);

		return 1;
	}
	fgets(temp, 40, fp);
	strncpy(mac1, temp, LineLen);
	fgets(temp, 40, fp);
	strncpy(mac2, temp, LineLen);
	fclose(fp);
	stat(mac1, &buf1);
	stat(mac2, &buf2);

	if (buf1.st_mtime > buf2.st_mtime)
	{
		printf(mac2 + macoffset);
		printf("\n");
		printf(mac1 + macoffset);
		printf("\n");

		sscanf(mac2 + macoffset, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[0][0]=tempmac[0];
		byOctMac[0][1]=tempmac[1];
		byOctMac[0][2]=tempmac[2];
		byOctMac[0][3]=tempmac[3];
		byOctMac[0][4]=tempmac[4];
		byOctMac[0][5]=tempmac[5];

		printf("OCT0 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[0][0], byOctMac[0][1], byOctMac[0][2], byOctMac[0][3], byOctMac[0][4], byOctMac[0][5]);


		sscanf(mac1 + macoffset, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[1][0]=tempmac[0];
		byOctMac[1][1]=tempmac[1];
		byOctMac[1][2]=tempmac[2];
		byOctMac[1][3]=tempmac[3];
		byOctMac[1][4]=tempmac[4];
		byOctMac[1][5]=tempmac[5];

		printf("OCT1 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[1][0], byOctMac[1][1], byOctMac[1][2], byOctMac[1][3], byOctMac[1][4], byOctMac[1][5]);

	}
	else
	{
		printf(mac1 + macoffset);
		printf("\n");
		printf(mac2 + macoffset);
		printf("\n");

		sscanf(mac1 + macoffset, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[0][0]=tempmac[0];
		byOctMac[0][1]=tempmac[1];
		byOctMac[0][2]=tempmac[2];
		byOctMac[0][3]=tempmac[3];
		byOctMac[0][4]=tempmac[4];
		byOctMac[0][5]=tempmac[5];

		printf("OCT0 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[0][0], byOctMac[0][1], byOctMac[0][2], byOctMac[0][3], byOctMac[0][4], byOctMac[0][5]);

		sscanf(mac2 + macoffset, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[1][0]=tempmac[0];
		byOctMac[1][1]=tempmac[1];
		byOctMac[1][2]=tempmac[2];
		byOctMac[1][3]=tempmac[3];
		byOctMac[1][4]=tempmac[4];
		byOctMac[1][5]=tempmac[5];

		printf("OCT1 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[1][0], byOctMac[1][1], byOctMac[1][2], byOctMac[1][3], byOctMac[1][4], byOctMac[1][5]);

	}
	return nSize / LineLen;
}

typedef struct _SYSTEMTIME
{
	WORD wYear;
	WORD wMonth;
	WORD wDayOfWeek;
	WORD wDay;
	WORD wHour;
	WORD wMinute;
	WORD wSecond;
	WORD wMilliseconds;
} SYSTEMTIME, *PSYSTEMTIME, *LPSYSTEMTIME;

VOID GetLocalTime(
	LPSYSTEMTIME lpSystemTime)
{
	LPSYSTEMTIME st = lpSystemTime;
	//time_t t;
	//time(&t);

	struct tm *ptm;
	//ptm = localtime(&t);//masked by yy for SC-5160
	struct timeval valtime;
	struct tm  result;
	gettimeofday(&valtime, NULL);
	ptm = localtime_r(&valtime.tv_sec, &result);//add by yy for SC-5160 save thread

	st->wYear = (WORD)ptm->tm_year + 1900;
	st->wMonth = (WORD)ptm->tm_mon + 1;
	st->wDayOfWeek = (WORD)ptm->tm_wday;
	st->wDay = (WORD)ptm->tm_mday;
	st->wHour = (WORD)ptm->tm_hour;
	st->wMinute = (WORD)ptm->tm_min;
	st->wSecond = (WORD)ptm->tm_sec;
	//st->wMilliseconds = 0;//masked by yy for SC-5160
	st->wMilliseconds = (WORD)(valtime.tv_usec / 1000);//added by yy for SC-5160

	// asctime(st);
}

int WriteToFile1(char *filename, char* info, int flag)
{
	FILE* pFile = NULL;
	if (flag)
		pFile = fopen(filename, "a+");
	else
		pFile = fopen(filename, "w+");
	if (pFile == NULL)
	{
		//CbSipLogEx(ERR, "WriteToFile1 %s failed to %s", info, filename);
		return -1;
	}
	DWORD dwLength = 0;
	fseek(pFile, 0, SEEK_END);
	dwLength = ftell(pFile);
	if (dwLength > 2 * 1024 * 1204)	//如果数据大于2m，则文件数据清除，从头开始写
	{
		fclose(pFile);
		pFile = fopen(filename, "w+");
		if (pFile == NULL)
		{
			//CbSipLogEx(ERR, "WriteToFile1 %s failed to %s", info, filename);
			return -1;
		}
		fseek(pFile, 0, SEEK_SET);
	}
	char szWriteInfo[8192] = { 0 };

	SYSTEMTIME systime;
	GetLocalTime(&systime);
	sprintf(szWriteInfo, "%d-%.2d-%.2d %.2d:%.2d:%.2d\t", systime.wYear, systime.wMonth, systime.wDay, systime.wHour, systime.wMinute, systime.wSecond);
	strcat(szWriteInfo, info);
	strcat(szWriteInfo, "\r\n");
	fwrite(szWriteInfo, strlen(szWriteInfo), 1, pFile);
	fclose(pFile);

	return 0;
}


void DllMain(void)
{

	printf("ttttttttttttttttttttttttttttttttttttttttttttttttttttttttttttt\n");

	oct_num = GetOctNumAndMac();
	printf("oct num = %d\n", oct_num);

	if (oct_num == 0) //at least have 1 oct
	{
		char szWarning[256] = { 0 };
		sprintf(szWarning, "WARNING:no oct found,please check!");
		WriteToFile1("ErrorData", szWarning, 0);
		WriteToFile1("warning.log", szWarning, 1);
	}

	if (oct_num == 1)
	{
#if (defined(SBC_500) || defined(SBC_1000)) && !defined(SR120)
		char szWarning[256] = { 0 };
		sprintf(szWarning, "WARNING:SBO need two oct,but only one found,please check!");
		WriteToFile1("ErrorData", szWarning, 0);
		WriteToFile1("warning.log", szWarning, 1);
#endif
	}



	g_AppCfg.lDebugLevel = LOG_INFO;
	Init_BoardInfo();

	if ((0 != OCTInitApplication(0)) ||
		(0 != SetMainModuleEvent(0)) ||
		(0 != StartMonitorPhy(0)))
	{
		g_bOctExist = FALSE;
		debug_print(LOG_INFO, "In OCT: OCTInitApplication failed\n");
		
	}

	if (oct_num == 2)
	{
		if ((0 != OCTInitApplication(1)) ||
			(0 != SetMainModuleEvent(1)) ||
			(0 != StartMonitorPhy(1)))
		{
			g_bOctExist = FALSE;
			debug_print(LOG_INFO, "In OCT: OCTInitApplication failed2\n");
			
		}
	}

#if (defined(SBC_500) || defined(SBC_1000)) && !defined(SR120)
	if (oct_num != 2)
	{
		g_bOctExist = FALSE;
		printf("sbo need two oct!\n");
	}
#endif
	//	Init_BoardInfo();	

	if (!g_bOctExist)
	{
		OCTSendMsgToSys(OCTCMD_RESETOCT, 0, 0, 0, NULL, NULL);
		sleep(10);
		OCTSendMsgToSys(OCTCMD_RESETOCT, 0, 1, 0, NULL, NULL);
		g_bOctExist = TRUE;
		debug_print(LOG_INFO, "************ reset voip ****************\n");
		
		sleep(25);

		oct_num = GetOctNumAndMac();
		printf("get oct num = %d\n", oct_num);

		if (OCTInitApplication(0) != 0)
		{
			g_bOctExist = FALSE;
			debug_print(LOG_INFO, "In OCT: OCTInitApplication failed again\n");
			
		}
		if (oct_num == 2)
		{
			if (OCTInitApplication(1) != 0)
			{
				g_bOctExist = FALSE;
				debug_print(LOG_INFO, "In OCT: OCTInitApplication failed again2\n");
				
			}
		}

#if (defined(SBC_500) || defined(SBC_1000)) && !defined(SR120)
		if (oct_num != 2)
		{
			g_bOctExist = FALSE;
			printf("sbo need two oct!\n");
		}
#endif

	}

 	pthread_mutexattr_t  attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);//For compatiable with windows. one thread can load multtime.
    pthread_mutex_init(&cri_mutex,&attr);
    pthread_mutexattr_destroy(&attr);

	if(pthread_create(&thread,NULL,thread_start,NULL))     //这里相当于开中断
	{
		debug_print(LOG_INFO,"In OCT: create pthead failed!\n");
		
	}
	if (oct_num == 2)
	{
		if (pthread_create(&thread2, NULL, thread_start2, NULL))     //这里相当于开中断
		{
			debug_print(LOG_INFO, "In OCT: create pthead failed2!\n");
			
		}
	}

	if (pthread_create(&threadapi, NULL, thread_startapi, NULL))     //这里相当于开中断
	{
		debug_print(LOG_INFO, "In OCT: create api pthead failed!\n");

	}
	if (oct_num == 2)
	{
		if (pthread_create(&threadapi2, NULL, thread_startapi2, NULL))     //这里相当于开中断
		{
			debug_print(LOG_INFO, "In OCT: create api pthead failed2!\n");

		}
	}


	if(pthread_create(&thread1,NULL,thread_start_handle_msg,NULL))     //这里相当于开中断
	{
		debug_print(LOG_INFO,"In OCT: create pthead1 failed!\n");
		
	}

	pthread_detach(thread);
	pthread_detach(thread1);
	if (oct_num == 2)
	{
		pthread_detach(thread2);
	}
	pthread_detach(threadapi);
	if (oct_num == 2)
	{
		pthread_detach(threadapi2);
	}

	return;
}

void DllExit(void)
{
	ExitDll();
}

void GetRtpLostFraction(int octid)
{
	//get all rtp lost fraction in one time
	/*************************************************************************\
	* get rtp session stats member local cmd.
	\*************************************************************************/
	{
		tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD RTPSessionMemberLocalCmd;
		tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_RSP RTPSessionMemberLocalRsp;
		tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
		tOCT_UINT32                                        ulResult;
		u64 u64sendpktcnt = 0;
		u64  u64TalkCount = 0;
		u64  u64CumulativeLostCnt = 0;
		u64  u64AverageFractionLost = 0;

		/*
		* Prepare command data.
		*/
		mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD_DEF(&RTPSessionMemberLocalCmd);
		mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD_SWAP(&RTPSessionMemberLocalCmd);

		do
		{
			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &RTPSessionMemberLocalCmd;
			CmdExecuteParms.pRsp = &RTPSessionMemberLocalRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(RTPSessionMemberLocalRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[octid].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				debug_print(LOG_INFO, "Error: tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD failed, rc = 0x%08x\n", ulResult);

				debug_print(LOG_INFO, "(%s)\n\n", octvc1_rc2string(ulResult));

				goto ErrorHandling;
			}
			else
			{
				/*
				* Swap the command response.
				*/
				mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_RSP_SWAP(&RTPSessionMemberLocalRsp);

				//process the rsp
				u64sendpktcnt = RTPSessionMemberLocalRsp.SenderStats.aulSentPktCnt[0];
				u64sendpktcnt = u64sendpktcnt << 32;
				u64sendpktcnt  |= RTPSessionMemberLocalRsp.SenderStats.aulSentPktCnt[1];
				if(RTPSessionMemberLocalRsp.ReceiverStats.ulAverageFractionLost > 0xFF || RTPSessionMemberLocalRsp.ReceiverStats.ulCumulativeLostCnt > u64sendpktcnt)
				{
					u64AverageFractionLost = 0;
					u64CumulativeLostCnt = 0;
				}
				else
				{
					u64AverageFractionLost = RTPSessionMemberLocalRsp.ReceiverStats.ulAverageFractionLost;
					u64CumulativeLostCnt = RTPSessionMemberLocalRsp.ReceiverStats.ulCumulativeLostCnt;
				}
				u64TalkCount++;

				g_au64RtpLostFraction[0] += u64sendpktcnt;
				g_au64RtpLostFraction[1] = u64TalkCount;
				g_au64RtpLostFraction[2] += u64CumulativeLostCnt;
				g_au64RtpLostFraction[3] += u64AverageFractionLost;

				mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD_DEF(&RTPSessionMemberLocalCmd);

				memcpy(&RTPSessionMemberLocalCmd.SubObjectIdGet, &RTPSessionMemberLocalRsp.SubObjectIdGet, sizeof(RTPSessionMemberLocalRsp.SubObjectIdGet));	//point to next object

				mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD_SWAP(&RTPSessionMemberLocalCmd);
			}

		} while (RTPSessionMemberLocalRsp.SubObjectIdGet.ulGetMode != cOCTVC1_OBJECT_CURSOR_ENUM_DONE);

	}

	return 0;
ErrorHandling:
	return -1; 
}

