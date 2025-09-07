/*  SipExport.cpp  */

#include "SipExport.h"

//定义一个全局的对象保存当前SynSIP输出的函数指针
VOIP_SIP_DLL	gVoipSipDllExport; 

extern BOOL g_bOctExist;
 

BOOL LoadDllForSipStack(LPSTR errmsg)
{
 #ifdef WIN32
	lstrcpy(gVoipSipDllExport.szDllFile , "SynSip.dll");
 #elif defined(OS_LINUX)
    lstrcpy(gVoipSipDllExport.szDllFile , "libSynSip.so");
 #endif 
	gVoipSipDllExport.hDllInstance = LoadLibrary(gVoipSipDllExport.szDllFile);

	if(NULL == gVoipSipDllExport.hDllInstance)
	{
		wsprintf(errmsg, "Load SipStack dll Failed! %s", gVoipSipDllExport.szDllFile);
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackInit = (pfnSynSipStackInit)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackInit");
	if(NULL == gVoipSipDllExport.CbSynSipStackInit)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackInit()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/* +++ start +++ add by jince problem:OS-1902 */
	gVoipSipDllExport.CbSipCheckNetChanged = (pfnSynSipCheckNetChanged)GetProcAddress(gVoipSipDllExport.hDllInstance,"M537_CheckNetChanged");
	if (NULL == gVoipSipDllExport.CbSipCheckNetChanged)
	{
		wsprintf(errmsg,"Init error:\"CbSipCheckNetChanged()\" not found! DLL = %s!",gVoipSipDllExport.szDllFile);
		return FALSE;
	}
	/* +++ end +++ */

	gVoipSipDllExport.CbSynSipStackReadCfg = (pfnSynSipStackReadCfg)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackReadCfg");
	if(NULL == gVoipSipDllExport.CbSynSipStackReadCfg)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackReadCfg()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSetImsNetwork = (pfnSynSipSetImsNetwork)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSetImsNetwork");
	if(NULL == gVoipSipDllExport.CbSynSipSetImsNetwork)
	{
		wsprintf(errmsg, "Init error: \"SynSipSetImsNetwork()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSetDscpCtrl = (pfnSynSipSetDscpCtrl)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSetDscpCtrl");
	if (NULL == gVoipSipDllExport.CbSynSipSetDscpCtrl)
	{
		wsprintf(errmsg, "Init error: \"SynSipSetDscpCtrl()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackDestruct = (pfnSynSipStackDestruct)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackDestruct");
	if(NULL == gVoipSipDllExport.CbSynSipStackDestruct)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackDestruct()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipStackIsSupportPayload = (pfnSynSipStackIsSupportPayload)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackIsSupportPayload");
	if(NULL == gVoipSipDllExport.CbSynSipStackIsSupportPayload)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackIsSupportPayload()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSetTrunkAudioCodec = (pfnSynSipSetTrunkAudioCodec)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSetTrunkAudioCodec");
	if(NULL == gVoipSipDllExport.CbSynSipSetTrunkAudioCodec)
	{
		wsprintf(errmsg, "Init error: \"SynSipSetTrunkAudioCodec()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackGetVos11KeyCallback = (pfnCbSynSipStackGetVos11KeyCallback)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackGetVos11KeyCallback");
	if(NULL == gVoipSipDllExport.CbSynSipStackGetVos11KeyCallback)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackGetVos11KeyCallback()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipGetIPbyDomainName = (pfnSynSipGetIpbyDomainName)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipGetIPbyDomainName");
	if(NULL == gVoipSipDllExport.CbSynSipGetIPbyDomainName)
	{
		wsprintf(errmsg, "Init error: \"SynSipGetIPbyDomainName()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
	gVoipSipDllExport.CbSynSipGetTrunkInviteNum = (pfnSynSipGetTrunkInviteNum)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipGetTrunkInviteNum");
	if(NULL == gVoipSipDllExport.CbSynSipGetTrunkInviteNum)
	{
		wsprintf(errmsg, "Init error: \"SynSipGetTrunkInviteNum()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
	gVoipSipDllExport.CbSynSipStackUpdatePayload = (pfnSynSipStackUpdatePayload)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackUpdatePayload");
	if(NULL == gVoipSipDllExport.CbSynSipStackUpdatePayload)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackUpdatePayload()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipStackSetPara = (pfnSynSipStackSetPara)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackSetPara");
	if(NULL == gVoipSipDllExport.CbSynSipStackSetPara)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackSetPara()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCallLegTerminated = (pfnSynSipCallLegTerminated)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCallLegTerminated");
	if(NULL == gVoipSipDllExport.CbSynSipCallLegTerminated)
	{
		wsprintf(errmsg, "Init error: \"SynSipCallLegTerminated()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipStackAuthorizationMake = (pfnSynSipStackAuthorizationMake)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackAuthorizationMake");
	if(NULL == gVoipSipDllExport.CbSynSipStackAuthorizationMake)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackAuthorizationMake()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackRegisterMake = (pfnSynSipStackRegisterMake)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackRegisterMake");
	if(NULL == gVoipSipDllExport.CbSynSipStackRegisterMake)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackRegisterMake()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackSendAbrogateRegMake = (pfnSynSipStackSendAbrogateRegMake)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackSendAbrogateRegMake");
	if(NULL == gVoipSipDllExport.CbSynSipStackSendAbrogateRegMake)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackSendAbrogateRegMake()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackGetIDSInfo = (pfnSynSipStackGetIDSInfo)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackGetIDSInfo");
	if(NULL == gVoipSipDllExport.CbSynSipStackGetIDSInfo)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackGetIDSInfo()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackGetErrCount = (pfnSynSipStackGetErrCount)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackGetErrCount");
	if(NULL == gVoipSipDllExport.CbSynSipStackGetErrCount)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackGetErrCount()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipStackCleanErrCount = (pfnSynSipStackCleanErrCount)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackCleanErrCount");
	if(NULL == gVoipSipDllExport.CbSynSipStackCleanErrCount)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackCleanErrCount()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

    /* +++ start +++ add by jince problem:Q5315-32 问题35 */
	gVoipSipDllExport.CbSynSipStackReleaseRegObjByRID = (pfnSynSipStackReleaseRegObjByRID)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackReleaseRegObjByRID");
	if(NULL == gVoipSipDllExport.CbSynSipStackReleaseRegObjByRID)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackReleaseRegObjByRID()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/* +++ end +++ */
	gVoipSipDllExport.CbSynSipStackRegisterUpdate = (pfnSynSipStackRegisterUpdate)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackRegisterUpdate");
	if(NULL == gVoipSipDllExport.CbSynSipStackRegisterUpdate)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackRegisterUpdate()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	/* +++ start +++ add by jince problem:DS-46956  */
	gVoipSipDllExport.CbSynSipStackRegSendRegister = (pfnSynSipStackRegSendRegister)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackRegSendRegister");
	if(NULL == gVoipSipDllExport.CbSynSipStackRegSendRegister)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackRegSendRegister()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/* +++ end +++ 2016.6.24 */

	gVoipSipDllExport.CbSynSipStackProcessRetryAction = (pfnSynSipStackProcessRetryAction)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackProcessRetryAction");
	if(NULL == gVoipSipDllExport.CbSynSipStackProcessRetryAction)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackProcessRetryAction()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipStackProcessRetryActionEx = (pfnSynSipStackProcessRetryActionEx)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipStackProcessRetryActionEx");
	if(NULL == gVoipSipDllExport.CbSynSipStackProcessRetryActionEx)
	{
		wsprintf(errmsg, "Init error: \"SynSipStackProcessRetryActionEx()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}	
	//SIP Message Layer
	gVoipSipDllExport.CbSynSipMsgBuildInitialInvite = (pfnSynSipMsgBuildInitialInvite)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildInitialInvite");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildInitialInvite)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildInitialInvite()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetSupported = (pfnSynSipMsgSetSupported)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetSupported");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetSupported)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetSupported()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetAudioSDP = (pfnSynSipMsgSetAudioSDP)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetAudioSDP");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetAudioSDP)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetAudioSDP()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipMsgSetDefaultAudioSDP = (pfnSynSipMsgSetDefaultAudioSDP)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetDefaultAudioSDP");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetDefaultAudioSDP)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetDefaultAudioSDP()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetDefaultAudioSDPforSBO2000 = (pfnSynSipMsgSetDefaultAudioSDPforSBO2000)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetDefaultAudioSDPforSBO2000");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetDefaultAudioSDPforSBO2000)
	{
		wsprintf(errmsg, "Init error: \"CbSynSipMsgSetDefaultAudioSDPforSBO2000()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetServiceRoute = (pfnSynSipMsgSetServiceRoute)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetServiceRoute");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetServiceRoute)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetServiceRoute()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgFree = (pfnSynSipMsgFree)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgFree");
	if(NULL == gVoipSipDllExport.CbSynSipMsgFree)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgFree()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgLock = (pfnSynSipMsgLock)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgLock");
	if(NULL == gVoipSipDllExport.CbSynSipMsgLock)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgLock()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgUnLock = (pfnSynSipMsgUnLock)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgUnLock");
	if(NULL == gVoipSipDllExport.CbSynSipMsgUnLock)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgUnLock()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipMsgGetHeaderByName = (pfnSynSipMsgGetHeaderByName)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgGetHeaderByName");
	if(NULL == gVoipSipDllExport.CbSynSipMsgGetHeaderByName)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgGetHeaderByName()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	/*add by qiweiguang for sc-2325*/
	gVoipSipDllExport.CbSynSipMsgGetBodyByName = (pfnSynSipMsgGetBodyByName)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgGetBodyByName");
	if(NULL == gVoipSipDllExport.CbSynSipMsgGetBodyByName)
	{
		wsprintf(errmsg, "Init error: \"CbSynSipMsgGetBodyByName()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	/*add end*/

	gVoipSipDllExport.CbSynSipMsgSendInitialInvite = (pfnSynSipMsgSendInitialInvite)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendInitialInvite");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendInitialInvite)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendInitialInvite()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetCallParams = (pfnSynSipMsgSetCallParams)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetCallParams");
	if (NULL == gVoipSipDllExport.CbSynSipMsgSetCallParams)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetCallParams()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetCallAppHandle = (pfnSynSipMsgSetCallAppHandle)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetCallAppHandle");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetCallAppHandle)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetCallAppHandle()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgGetCallAppHandle = (pfnSynSipMsgGetCallAppHandle)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgGetCallAppHandle");
	if(NULL == gVoipSipDllExport.CbSynSipMsgGetCallAppHandle)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgGetCallAppHandle()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSendResp4Call = (pfnSynSipMsgSendResp4Call)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendResp4Call");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendResp4Call)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendResp4Call()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildResp4Call = (pfnSynSipMsgBuildResp4Call)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildResp4Call");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildResp4Call)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildResp4Call()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSetSessionExpires = (pfnSynSipSetSessionExpires)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSetSessionExpires");
	if(NULL == gVoipSipDllExport.CbSynSipSetSessionExpires)
	{
		wsprintf(errmsg, "Init error: \"SynSipSetSessionExpires()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgTerminatedCall = (pfnSynSipMsgTerminatedCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgTerminatedCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgTerminatedCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgTerminatedCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildPrackInCall = (pfnSynSipMsgBuildPrackInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildPrackInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildPrackInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildPrackInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSendPrackInCall = (pfnSynSipMsgSendPrackInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendPrackInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendPrackInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendPrackInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildAckInCall = (pfnSynSipMsgBuildAckInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildAckInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildAckInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildAckInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSendAckInCall = (pfnSynSipMsgSendAckInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendAckInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendAckInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendAckInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildNotifyInCall = (pfnSynSipMsgBuildNotifyInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildNotifyInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildNotifyInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildNotifyInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildInfoInCall = (pfnSynSipMsgBuildInfoInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildInfoInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildInfoInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildInfoInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildReferInCall = (pfnSynSipMsgBuildReferInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildReferInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildReferInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildReferInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipMsgSetContentType = (pfnSynSipMsgSetContentType)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetContentType");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetContentType)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetContentType()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetContact = (pfnSynSipMsgSetContact)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetContact");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetContact)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetContact()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipMsgDeleteContact = (pfnSynSipMsgDeleteContact)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgDeleteContact");
	if(NULL == gVoipSipDllExport.CbSynSipMsgDeleteContact)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgDeleteContact()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetMsgBody = (pfnSynSipMsgSetMsgBody)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetMsgBody");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetMsgBody)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetMsgBody()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSendRequestInCall = (pfnSynSipMsgSendRequestInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendRequestInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendRequestInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendRequestInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	/*add by qiweiguang for sc-2411*/
	gVoipSipDllExport.CbSynSipMsgBuildOptionsInCall = (pfnSynSipMsgBuildOptionsInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildOptionsInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildOptionsInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildOptionsInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		FreeLibrary(gVoipSipDllExport.hDllInstance);
		return FALSE;
	}
	/*add end*/

	gVoipSipDllExport.CbSynSipMsgSendOptionsAnswerInCall = (pfnSynSipMsgSendOptionsAnswerInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendOptionsAnswerInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendOptionsAnswerInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendOptionsAnswerInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgSetHeader = (pfnSynSipMsgSetHeader)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetHeader");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetHeader)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetHeader()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPBuildCallResp = (pfnSynSipSDPBuildCallResp)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPBuildCallResp");
	if(NULL == gVoipSipDllExport.CbSynSipSDPBuildCallResp)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPBuildCallResp()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPBuildCallRespSBO2000 = (pfnSynSipSDPBuildCallRespSBO2000)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPBuildCallRespSBO2000");
	if(NULL == gVoipSipDllExport.CbSynSipSDPBuildCallRespSBO2000)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPBuildCallRespSBO2000()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipSDPAnalyseAttr = (pfnSynSipSDPAnalyseAttr)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPAnalyseAttr");
	if(NULL == gVoipSipDllExport.CbSynSipSDPAnalyseAttr)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPAnalyseAttr()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPCompleteSdp = (pfnSynSipSDPCompleteSdp)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPCompleteSdp");
	if(NULL == gVoipSipDllExport.CbSynSipSDPCompleteSdp)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPCompleteSdp()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbSynSipSDPCompleteSdp_sbo2000update = (pfnSynSipSDPCompleteSdp_sbo2000update)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPCompleteSdp_sbo2000update");
	if(NULL == gVoipSipDllExport.CbSynSipSDPCompleteSdp_sbo2000update)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPCompleteSdp_sbo2000update()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbSynSipSDPCompleteOther = (pfnSynSipSDPCompleteOther)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPCompleteOther");
	if(NULL == gVoipSipDllExport.CbSynSipSDPCompleteOther)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPCompleteOther()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbSipSDPGetConnection = (pfnSipSDPGetConnection)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetConnection");
	if(NULL == gVoipSipDllExport.CbSipSDPGetConnection)
	{
		wsprintf(errmsg, "Init error: \"SipSDPGetConnection()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPFreeResource = (pfnSynSipSDPFreeResource)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPFreeResource");
	if(NULL == gVoipSipDllExport.CbSynSipSDPFreeResource)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPFreeResource()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPGetMediaInfo = (pfnSynSipSDPGetMediaInfo)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetMediaInfo");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetMediaInfo)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetMediaInfo()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPGetInfoFromMsg = (pfnSynSipSDPGetInfoFromMsg)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetInfoFromMsg");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetInfoFromMsg)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetInfoFromMsg()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
//+++start+++ added by dwf for DS-7229,2012.02.24
	gVoipSipDllExport.CbSynSipSDPGetOriginalInfoFromMsg = (pfnSynSipSDPGetaOriginalInfoFromMsg)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetOriginalInfoFromMsg");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetOriginalInfoFromMsg)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetOriginalInfoFromMsg()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
//+++ end +++ added by dwf for DS-7229,2012.02.24	
	gVoipSipDllExport.CbSynSipSDPGetRemoteInfoFromID = (pfnSynSipSDPGetRemoteInfoFromID)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetRemoteInfoFromID");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetRemoteInfoFromID)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetRemoteInfoFromID()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPGetLocalInfoFromID = (pfnSynSipSDPGetLocalInfoFromID)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetLocalInfoFromID");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetLocalInfoFromID)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetLocalInfoFromID()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPGetRemoteInfoFromTransID = (pfnSynSipSDPGetRemoteInfoFromID)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetRemoteInfoFromTransID");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetRemoteInfoFromID)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetRemoteInfoFromTransID()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipSDPGetLocalInfoFromTransID = (pfnSynSipSDPGetLocalInfoFromID)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetLocalInfoFromTransID");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetLocalInfoFromID)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetLocalInfoFromTransID()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPGetInfoFromMessage = (pfnSynSipSDPGetInfoFromMessage)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetInfoFromMessage");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetInfoFromMessage)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetInfoFromMessage()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	

	gVoipSipDllExport.CbSynSipCommonCheckUrl = (pfnSynSipCommonCheckUrl)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonCheckUrl");
	if(NULL == gVoipSipDllExport.CbSynSipCommonCheckUrl)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonCheckUrl()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonClrspace = (pfnSynSipCommonClrspace)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonClrspace");
	if(NULL == gVoipSipDllExport.CbSynSipCommonClrspace)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonClrspace()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipCommonStrcasecmp = (pfnSynSipCommonStrcasecmp)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonStrcasecmp");
	if(NULL == gVoipSipDllExport.CbSynSipCommonStrcasecmp)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonStrcasecmp()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonStrncasecmp = (pfnSynSipCommonStrncasecmp)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonStrncasecmp");
	if(NULL == gVoipSipDllExport.CbSynSipCommonStrncasecmp)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonStrncasecmp()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbSynSipCommonMutexInit = (pfnSynSipCommonMutexInit)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonMutexInit");
	if(NULL == gVoipSipDllExport.CbSynSipCommonMutexInit)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonMutexInit()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonMutexDestory = (pfnSynSipCommonMutexDestory)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonMutexDestory");
	if(NULL == gVoipSipDllExport.CbSynSipCommonMutexDestory)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonMutexDestory()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonMutexLock = (pfnSynSipCommonMutexLock)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonMutexLock");
	if(NULL == gVoipSipDllExport.CbSynSipCommonMutexLock)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonMutexLock()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonMutexUnLock = (pfnSynSipCommonMutexUnLock)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonMutexUnLock");
	if(NULL == gVoipSipDllExport.CbSynSipCommonMutexUnLock)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonMutexUnLock()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipCommonConverUrl = (pfnSynSipCommonConverUrl)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonConverUrl");
	if(NULL == gVoipSipDllExport.CbSynSipCommonConverUrl)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonConverUrl()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonConverSipURL = (pfnSynSipCommonConverSipURL)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonConverSipURL");
	if(NULL == gVoipSipDllExport.CbSynSipCommonConverSipURL)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonConverSipURL()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	/*add by qiweiguang for aj-142 20090112*/
	gVoipSipDllExport.CbSynSipCommonConverSipURLEx = (pfnSynSipCommonConverSipURLEx)GetProcAddress(gVoipSipDllExport.hDllInstance,"SynSipCommonConverSipURLEx");
	if(NULL == gVoipSipDllExport.CbSynSipCommonConverSipURLEx)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonConverSipURLEx()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/*add end 20090112*/

	/* +++ start +++ add by jince problem:DS-13429 */
	gVoipSipDllExport.CbSynSipMessageToStrA = (pfnSynSipMessageToStrA)GetProcAddress(gVoipSipDllExport.hDllInstance,"SynSipMessageToStrA");
	if (NULL == gVoipSipDllExport.CbSynSipMessageToStrA)
	{
		wsprintf(errmsg,"Init error:\"SynSipMessageToStrA\" not found! DLL=%s!",gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipMessageClone = (pfnSynSipMessageClone)GetProcAddress(gVoipSipDllExport.hDllInstance,"SynSipMessageClone");
	if (NULL == gVoipSipDllExport.CbSynSipMessageClone)
	{
		wsprintf(errmsg,"Init error:\"SynSipMessageCpy\" not found! DLL=%s!",gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipMessageFree = (pfnSynSipMessageFree)GetProcAddress(gVoipSipDllExport.hDllInstance,"SynSipMessageFree");
	if (NULL == gVoipSipDllExport.CbSynSipMessageFree)
	{
		wsprintf(errmsg,"Init error:\"SynSipMessageFree\" not found! DLL=%s!",gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
    /* +++ end +++ 2012.9.26 */
	gVoipSipDllExport.CbSynSipSDPSetConnect = (pfnSynSipSDPSetConnect)GetProcAddress(gVoipSipDllExport.hDllInstance,"SynSipSDPSetConnect");
	if (NULL == gVoipSipDllExport.CbSynSipSDPSetConnect)
	{
		wsprintf(errmsg,"Init error:\"CbSynSipSDPSetConnect\" not found! DLL=%s!",gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipSDPBuildHold = (pfnSynSipSDPBuildHold)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPBuildHold");
	if(NULL == gVoipSipDllExport.CbSynSipSDPBuildHold)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPBuildHold()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
    // add by jince for ipv6  2015.12.8
	gVoipSipDllExport.CbSynSipIsIPv6 = (pfnIsIPv6)GetProcAddress(gVoipSipDllExport.hDllInstance,"IPV6_IsIpv6");
	if (NULL == gVoipSipDllExport.CbSynSipIsIPv6)
	{
		wsprintf(errmsg,"Init error:\"CbSynSipIsIPv6\" not found! DLL=%s!",gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPSetConnect = (pfnSynSipSDPSetConnect)GetProcAddress(gVoipSipDllExport.hDllInstance,"SynSipSDPSetConnect");
	if (NULL == gVoipSipDllExport.CbSynSipSDPSetConnect)
	{
		wsprintf(errmsg,"Init error:\"CbSynSipSDPSetConnect\" not found! DLL=%s!",gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipSDPBuildHold = (pfnSynSipSDPBuildHold)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPBuildHold");
	if(NULL == gVoipSipDllExport.CbSynSipSDPBuildHold)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPBuildHold()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipMsgGetPosSubject = (pfnSynSipMsgGetPosSubject)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgGetPosSubject");
	if(NULL == gVoipSipDllExport.CbSynSipMsgGetPosSubject)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgGetPosSubject()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonFreeResource = (pfnSynSipCommonFreeResource)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonFreeResource");
	if(NULL == gVoipSipDllExport.CbSynSipCommonFreeResource)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonFreeResource()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipCommonGetLocalIP = (pfnSynSipCommonGetLocalIP)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonGetLocalIP");
	if(NULL == gVoipSipDllExport.CbSynSipCommonGetLocalIP)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonGetLocalIP()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonCodeToReason = (pfnSynSipCommonCodeToReason)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonCodeToReason");
	if(NULL == gVoipSipDllExport.CbSynSipCommonCodeToReason)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonCodeToReason()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipCommonUpdateUriScheme = (pfnSynSipCommonUpdateUriScheme)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonUpdateUriScheme");
	if(NULL == gVoipSipDllExport.CbSynSipCommonUpdateUriScheme)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonUpdateUriScheme()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonUpdateHostScheme = (pfnSynSipCommonUpdateHostScheme)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonUpdateHostScheme");
	if(NULL == gVoipSipDllExport.CbSynSipCommonUpdateHostScheme)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonUpdateHostScheme()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	

	gVoipSipDllExport.CbSynSipCommonListIsEol = (pfnSynSipCommonListIsEol)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonListIsEol");
	if(NULL == gVoipSipDllExport.CbSynSipCommonListIsEol)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonListIsEol()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonListGetElement = (pfnSynSipCommonListGetElement)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonListGetElement");
	if(NULL == gVoipSipDllExport.CbSynSipCommonListGetElement)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonListGetElement()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipPortListRemoveElement = (pfnSynSipPortListRemoveElement)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipPortListRemoveElement");
	if(NULL == gVoipSipDllExport.CbSynSipPortListRemoveElement)
	{
		wsprintf(errmsg, "Init error: \"SynSipPortListRemoveElement()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipPortListAddElement = (pfnSynSipPortListAddElement)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipPortListAddElement");
	if(NULL == gVoipSipDllExport.CbSynSipPortListAddElement)
	{
		wsprintf(errmsg, "Init error: \"SynSipPortListAddElement()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipPortThreadCreate = (pfnSynSipPortThreadCreate)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipPortThreadCreate");
	if(NULL == gVoipSipDllExport.CbSynSipPortThreadCreate)
	{
		wsprintf(errmsg, "Init error: \"SynSipPortThreadCreate()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipCommonThreadJoin = (pfnSynSipCommonThreadJoin)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipCommonThreadJoin");
	if(NULL == gVoipSipDllExport.CbSynSipCommonThreadJoin)
	{
		wsprintf(errmsg, "Init error: \"SynSipCommonThreadJoin()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbSynSipEventGetEvent = (pfnSynSipEventGetEvent)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipEventGetEvent");
	if(NULL == gVoipSipDllExport.CbSynSipEventGetEvent)
	{
		wsprintf(errmsg, "Init error: \"SynSipEventGetEvent()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipEventDestruct = (pfnSynSipEventDestruct)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipEventDestruct");
	if(NULL == gVoipSipDllExport.CbSynSipEventDestruct)
	{
		wsprintf(errmsg, "Init error: \"SynSipEventDestruct()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
#ifdef SIP_SINGLE_THREAD
	gVoipSipDllExport.CbSynSipRegProcessEvent = (pfnSynSipRegProcessEvent)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipRegProcessEvent");
	if(NULL == gVoipSipDllExport.CbSynSipRegProcessEvent)
	{
		wsprintf(errmsg, "Init error: \"SynSipRegProcessEvent()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipRegProcessLock = (pfnSynSipRegProcessLock)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipRegProcessLock");
	if(NULL == gVoipSipDllExport.CbSynSipRegProcessLock)
	{
		wsprintf(errmsg, "Init error: \"SynSipRegProcessLock()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
#endif
	gVoipSipDllExport.CbSynSipEventReportHangup = (pfnSynSipEventReportHangup)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipEventReportHangup");
	if(NULL == gVoipSipDllExport.CbSynSipEventReportHangup)
	{
		wsprintf(errmsg, "Init error: \"SynSipEventReportHangup()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipMsgBuildOptionsOutCall = (pfnSynSipMsgBuildOptionsOutCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildOptionsOutCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildOptionsOutCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildOptionsOutCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbSynSipMsgSendOptionsOutCall = (pfnSynSipMsgSendOptionsOutCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSendOptionsOutCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSendOptionsOutCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSendOptionsOutCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	//RTP Manager
	gVoipSipDllExport.CbrtpInitStack = (pfnrtpInitStack)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpInitStack");
	if(NULL == gVoipSipDllExport.CbrtpInitStack)
	{
		wsprintf(errmsg, "Init error: \"rtpInitStack()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpDestoryStack = (pfnrtpDestoryStack)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpDestoryStack");
	if(NULL == gVoipSipDllExport.CbrtpDestoryStack)
	{
		wsprintf(errmsg, "Init error: \"rtpDestoryStack()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbrtpInitScheduler = (pfnrtpInitScheduler)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpInitScheduler");
	if(NULL == gVoipSipDllExport.CbrtpInitScheduler)
	{
		wsprintf(errmsg, "Init error: \"rtpInitScheduler()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpDisplayGlobalStats = (pfnrtpDisplayGlobalStats)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpDisplayGlobalStats");
	if(NULL == gVoipSipDllExport.CbrtpDisplayGlobalStats)
	{
		wsprintf(errmsg, "Init error: \"rtpDisplayGlobalStats()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpNewSession = (pfnrtpNewSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpNewSession");
	if(NULL == gVoipSipDllExport.CbrtpNewSession)
	{
		wsprintf(errmsg, "Init error: \"rtpNewSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpDestorySession = (pfnrtpDestorySession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpDestorySession");
	if(NULL == gVoipSipDllExport.CbrtpDestorySession)
	{
		wsprintf(errmsg, "Init error: \"rtpDestorySession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSendWithTsForSession = (pfnrtpSendWithTsForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSendWithTsForSession");
	if(NULL == gVoipSipDllExport.CbrtpSendWithTsForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSendWithTsForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	// 为发送Noise的RTP包增加接口, at 2007.07.23
	gVoipSipDllExport.CbrtpSendWithPtForSession = (pfnrtpSendWithPtForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSendWithPtForSession");
	if(NULL == gVoipSipDllExport.CbrtpSendWithPtForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSendWithPtForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	

	gVoipSipDllExport.CbrtpRecvWithTsForSession = (pfnrtpRecvWithTsForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpRecvWithTsForSession");
	if(NULL == gVoipSipDllExport.CbrtpRecvWithTsForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpRecvWithTsForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	//+++start+++ added by xudong for DS-3685
	gVoipSipDllExport.CbrtpDataCheckTimeOut = (pfnrtpDataCheckTimeOut)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpDataCheckTimeOut");
	if(NULL == gVoipSipDllExport.CbrtpDataCheckTimeOut)
	{
		wsprintf(errmsg, "Init error: \"rtpDataCheckTimeOut()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	//+++ end +++ added by xudong for DS-3685
	gVoipSipDllExport.CbrtpSendDtmfForSession = (pfnrtpSendDtmfForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSendDtmfForSession");
	if(NULL == gVoipSipDllExport.CbrtpSendDtmfForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSendDtmfForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	
	gVoipSipDllExport.CbrtpEnableAdaptiveJitterForSession = (pfnrtpEnableAdaptiveJitterForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpEnableAdaptiveJitterForSession");
	if(NULL == gVoipSipDllExport.CbrtpEnableAdaptiveJitterForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpEnableAdaptiveJitterForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetProfileForSession = (pfnrtpSetProfileForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetProfileForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetProfileForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetProfileForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetBlockModeForSession = (pfnrtpSetBlockModeForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetBlockModeForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetBlockModeForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetBlockModeForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetSchedulerModeForSession = (pfnrtpSetSchedulerModeForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetSchedulerModeForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetSchedulerModeForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetSchedulerModeForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetPayloadForSession = (pfnrtpSetPayloadForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetPayloadForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetPayloadForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetPayloadForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetRemoteAddrForSession = (pfnrtpSetRemoteAddrForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetRemoteAddrForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetRemoteAddrForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetRemoteAddrForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetLocalAddrForSession = (pfnrtpSetLocalAddrForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetLocalAddrForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetLocalAddrForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetLocalAddrForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetJitterCompensationForSession = (pfnrtpSetJitterCompensationForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetJitterCompensationForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetJitterCompensationForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetJitterCompensationForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetProfileWithPayload = (pfnrtpSetProfileWithPayload)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetProfileWithPayload");
	if(NULL == gVoipSipDllExport.CbrtpSetProfileWithPayload)
	{
		wsprintf(errmsg, "Init error: \"rtpSetProfileWithPayload()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetTelEventPlNumber = (pfnrtpSetTelEventPlNumber)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetTelEventPlNumber");
	if(NULL == gVoipSipDllExport.CbrtpSetTelEventPlNumber)
	{
		wsprintf(errmsg, "Init error: \"rtpSetTelEventPlNumber()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSetSignalHandlerForSession = (pfnrtpSetSignalHandlerForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSetSignalHandlerForSession");
	if(NULL == gVoipSipDllExport.CbrtpSetSignalHandlerForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpSetSignalHandlerForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpDisconnSignalHandlerForSession = (pfnrtpDisconnSignalHandlerForSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpDisconnSignalHandlerForSession");
	if(NULL == gVoipSipDllExport.CbrtpDisconnSignalHandlerForSession)
	{
		wsprintf(errmsg, "Init error: \"rtpDisconnSignalHandlerForSession()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpPrepareCloseSocket = (pfnrtpPrepareCloseSocket)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpPrepareCloseSocket");
	if(NULL == gVoipSipDllExport.CbrtpPrepareCloseSocket)
	{
		wsprintf(errmsg, "Init error: \"rtpPrepareCloseSocket()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbrtpSessionReset = (pfnrtpSessionReset)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSessionReset");
	if(NULL == gVoipSipDllExport.CbrtpSessionReset)
	{
		wsprintf(errmsg, "Init error: \"rtpSessionReset()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	//++start++ add by zyq for SC-635 voice bad performance 2008.3.7
	gVoipSipDllExport.CbrtpSessionRcvReset = (pfnrtpSessionRcvReset)GetProcAddress(gVoipSipDllExport.hDllInstance, "rtpSessionRcvReset");
	if(NULL == gVoipSipDllExport.CbrtpSessionRcvReset)
	{
		wsprintf(errmsg, "Init error: \"rtpSessionRcvReset()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}	
	//++ end ++ add by zyq for SC-635 voice bad performance 2008.3.7
	
	gVoipSipDllExport.CbSipLog = (pfnSipLog)GetProcAddress(gVoipSipDllExport.hDllInstance, "SipLogEx");
	if(NULL == gVoipSipDllExport.CbSipLog)
	{
		wsprintf(errmsg, "Init error: \"SipLogEx()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbLoadM537DLL = (pfnLoadM537DLL)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_LoadM537DLL");
	if(NULL == gVoipSipDllExport.CbLoadM537DLL)
	{
		wsprintf(errmsg, "Init error: \"M537_LoadM537DLL()\" not found! DLL=%s!", "m537.dll");
		OnlyFreeDllForSipStack();
		return FALSE;
	}
/*add by qiweiguang*/
	gVoipSipDllExport.CbFreeM537DLL = (pfnFreeM537DLL)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_FreeM537DLL");
	if(NULL == gVoipSipDllExport.CbFreeM537DLL)
	{
		wsprintf(errmsg, "Init error: \"M537_FreeM537DLL()\" not found! DLL=%s!", "m537.dll");
		OnlyFreeDllForSipStack();
		return FALSE;
	}
/*add end*/
	gVoipSipDllExport.CbInitLinuxBoard = (pfnInitLinuxBoard)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_InitLinuxBoard");
	if(NULL == gVoipSipDllExport.CbInitLinuxBoard)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbUinitM537 = (pfnUinitM537)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_UinitM537");
	if(NULL == gVoipSipDllExport.CbUinitM537)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSIPGetRTPPort = (pfnSIPGetRTPPort)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_SIPGetRTPPort");
	if(NULL == gVoipSipDllExport.CbSIPGetRTPPort)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbM537RTPNewSession = (pfnRTPNewSession)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_RTPNewSession");
	if(NULL == gVoipSipDllExport.CbM537RTPNewSession)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbCheckRtpDataTimeOut = (pfnCheckRtpDataTimeOut)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_CheckRtpDataTimeOut");
	if(NULL == gVoipSipDllExport.CbCheckRtpDataTimeOut)
	{
		wsprintf(errmsg, "Init error: \"CheckRtpDataTimeOut()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbM537RTPSetPacketSize = (pfnRTPSetPacketSize)GetProcAddress(gVoipSipDllExport.hDllInstance,"M537_RTPSetPacketSize");
	if(NULL == gVoipSipDllExport.CbM537RTPSetPacketSize)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/* +++ start +++ add by jince problem:OS-1773 */
	gVoipSipDllExport.CbM537RTPSetSessionDscp = (pfnRTPSetSessionDscp)GetProcAddress(gVoipSipDllExport.hDllInstance,"M537_RTPSetSessionDscp");
	if(NULL == gVoipSipDllExport.CbM537RTPSetSessionDscp)
	{
		wsprintf(errmsg, "Init error: \"CbM537RTPSetSessionDscp()\" not found! DLL=%s!", "m537.dll");
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/* +++ end +++ */
	gVoipSipDllExport.CbRTPDestroySession = (pfnRTPDestroySession)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_RTPDestroySession");
	if(NULL == gVoipSipDllExport.CbRTPDestroySession)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbM537RTPSendDtmf = (pfnRTPSendDtmf)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_RTPSendDtmf");
	if(NULL == gVoipSipDllExport.CbM537RTPSendDtmf)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbM537SetBoardIP = (pfnSetBoardIP)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_SetBoardIP");
	if(NULL == gVoipSipDllExport.CbM537SetBoardIP)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSTUNGetPublicIP = (pfnSTUNGetPublicIP)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_STUNGetPublicIP");
	if(NULL == gVoipSipDllExport.CbSTUNGetPublicIP)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbRTPSetDtmfPayload= (pfnRTPSetDtmfPayload)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_RTPSetDtmfPayload");
	if(NULL == gVoipSipDllExport.CbRTPSetDtmfPayload)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbRTPSignalConnect = (pfnRTPSignalConnect)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_RTPSignalConnect");
	if(NULL == gVoipSipDllExport.CbRTPSignalConnect)
	{
		OnlyFreeDllForSipStack();
		return FALSE;
	}


	gVoipSipDllExport.CbSynSipSubscribeBuildInitialRequest = (pfnSynSipSubscribeBuildInitialRequest)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSubscribeBuildInitialRequest");
	if(NULL == gVoipSipDllExport.CbSynSipSubscribeBuildInitialRequest)
	{
		wsprintf(errmsg, "Init error: \"SynSipSubscribeBuildInitialRequest()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSubscribeSendInitialRequest = (pfnSynSipSubscribeSendInitialRequest)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSubscribeSendInitialRequest");
	if(NULL == gVoipSipDllExport.CbSynSipSubscribeSendInitialRequest)
	{
		wsprintf(errmsg, "Init error: \"SynSipSubscribeSendInitialRequest()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbstunNatType = (pfnstunNatType)GetProcAddress(gVoipSipDllExport.hDllInstance, "stunNatType");
	if(NULL == gVoipSipDllExport.CbstunNatType)
	{
		wsprintf(errmsg, "Init error: \"stunNatType()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbstunParseServerName = (pfnstunParseServerName)GetProcAddress(gVoipSipDllExport.hDllInstance, "stunParseServerName");
	if(NULL == gVoipSipDllExport.CbstunParseServerName)
	{
		wsprintf(errmsg, "Init error: \"stunParseServerName()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/* +++ start +++ add by jince problem :DS-9823 */
	gVoipSipDllExport.CbSynSipRcvRegisterSetCallBack = (pfnSynSipRcvRegisterSetCallBack)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipRcvRegisterSetCallBack");
	if(NULL == gVoipSipDllExport.CbSynSipRcvRegisterSetCallBack)
	{
		wsprintf(errmsg, "Init error: \"CbSynSipRcvRegisterSetCallBack()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	gVoipSipDllExport.CbSynSipRegisterToRemoteSetCallBack = (pfnSynSipRegisterToRemoteSetCallBack)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipRegisterToRemoteSetCallBack");
	if(NULL == gVoipSipDllExport.CbSynSipRegisterToRemoteSetCallBack)
	{
		wsprintf(errmsg, "Init error: \"CbSynSipRegisterToRemoteSetCallBack()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
#ifndef S905X_LINUX
	/* +++ end +++ */
	if(!g_bOctExist)
	{
	/*modify by qiweiguang*/
		if (!gVoipSipDllExport.CbLoadM537DLL())
		{
			wsprintf(errmsg, "Init error: LoadM537DLL failed!");
			FreeDllForSipStack();
			return FALSE;
		}
	/*modify end*/
		//+++start+++ added by dwf for DS-5187 ,2011.12.12	
		gVoipSipDllExport.CbIpGetBoardMacAddr = (pfnIpGetBoardMacAddr)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_IpGetBoardMacAddr");
		if(NULL == gVoipSipDllExport.CbIpGetBoardMacAddr)
		{
			wsprintf(errmsg, "Init error: \"IpGetBoardMacAddr()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
			OnlyFreeDllForSipStack();
			return FALSE;
		}
		//+++ end +++ added by dwf for DS-5187 ,2011.12.12

	

	//+++start+++ added by netwolf for BIP-46
	gVoipSipDllExport.CbMSHNBDbgCmd = (pfnMSHNBDbgCmd)GetProcAddress(gVoipSipDllExport.hDllInstance, "M537_SHNBDbgCmd");
	if(NULL == gVoipSipDllExport.CbMSHNBDbgCmd)
	{
		wsprintf(errmsg, "Init error: \"M537_SHNBDbgCmd()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}	
	//+++ end +++ added by netwolf for BIP-46	
	}
#endif
	gVoipSipDllExport.CbSynSipMsgSetDefaultImageSDP = (pfnSynSipMsgSetDefaultImageSDP)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgSetDefaultImageSDP");
	if(NULL == gVoipSipDllExport.CbSynSipMsgSetDefaultImageSDP)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgSetDefaultImageSDP()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipMsgBuildReInviteInCall = (pfnSynSipMsgBuildReInviteInCall)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipMsgBuildReInviteInCall");
	if(NULL == gVoipSipDllExport.CbSynSipMsgBuildReInviteInCall)
	{
		wsprintf(errmsg, "Init error: \"SynSipMsgBuildReInviteInCall()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipGetSipEvent = (pfnSynSipGetSipEvent)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipGetSipEvent");
	if (NULL == gVoipSipDllExport.CbSynSipGetSipEvent)
	{
		wsprintf(errmsg, "Init error: \"SynSipGetSipEvent()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipFreeSipEvent = (pfnSynSipFreeSipEvent)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipFreeSipEvent");
	if (NULL == gVoipSipDllExport.CbSynSipFreeSipEvent)
	{
		wsprintf(errmsg, "Init error: \"SynSipFreeSipEvent()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSendRawMsg = (pfnSynSipSendRawMsg)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSendRawMsg");
	if (NULL == gVoipSipDllExport.CbSynSipSendRawMsg)
	{
		wsprintf(errmsg, "Init error: \"SynSipSendRawMsg()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSipStackMessAddAuthenticationInformEx = (pfnSipStackMessAddAuthenticationInformEx)GetProcAddress(gVoipSipDllExport.hDllInstance, "SipStackMessAddAuthenticationInformEx");
	if (NULL == gVoipSipDllExport.CbSipStackMessAddAuthenticationInformEx)
	{
		wsprintf(errmsg, "Init error: \"SipStackMessAddAuthenticationInformEx()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipSDPGetImageMediaInfo = (pfnSynSipSDPGetMediaInfo)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipSDPGetImageMediaInfo");
	if(NULL == gVoipSipDllExport.CbSynSipSDPGetImageMediaInfo)
	{
		wsprintf(errmsg, "Init error: \"SynSipSDPGetImageMediaInfo()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	/*+++start added by ym for DS-43236 2016/01/05*/
	gVoipSipDllExport.CbSynSipLearnedAddrByRport = (pfnCbSynSipLearnedAddrByRport)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipLearnedAddrByRport");
	if (NULL == gVoipSipDllExport.CbSynSipLearnedAddrByRport)
	{
		wsprintf(errmsg, "Init error: \"SynSipLearnedAddrByRport()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipGetLearnedAddr = (pfnCbSynSipGetLearnedAddr)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipGetLearnedAddr");
	if (NULL == gVoipSipDllExport.CbSynSipGetLearnedAddr)
	{
		wsprintf(errmsg, "Init error: \"SynSipGetLearnedAddr()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipGetLearnedPort = (pfnCbSynSipGetLearnedPort)GetProcAddress(gVoipSipDllExport.hDllInstance, "SynSipGetLearnedPort");
	if (NULL == gVoipSipDllExport.CbSynSipGetLearnedPort)
	{
		wsprintf(errmsg, "Init error: \"SynSipGetLearnedPort()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}

	gVoipSipDllExport.CbSynSipGetIpbyhost = (pfnCbSynSipGetIpbyhost)GetProcAddress(gVoipSipDllExport.hDllInstance, "SipStackInternalFindAddrinfo");
	if (NULL == gVoipSipDllExport.CbSynSipGetIpbyhost)
	{
		wsprintf(errmsg, "Init error: \"SipStackInternalFindAddrinfo()\" not found! DLL=%s!", gVoipSipDllExport.szDllFile);
		OnlyFreeDllForSipStack();
		return FALSE;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/
	return TRUE;
}

/*modify by qiweiguang */
void FreeDllForSipStack()
{
	CbFreeM537DLL();

	if(NULL != gVoipSipDllExport.hDllInstance)
	{
		FreeLibrary(gVoipSipDllExport.hDllInstance);
		gVoipSipDllExport.hDllInstance = NULL;
	}

	
}
/*modify end*/

// add by jince for ipv6  2015.12.8
BOOL CbIsIPv6(LPCSTR pszIPV6Addr)
{
	return gVoipSipDllExport.CbSynSipIsIPv6(pszIPV6Addr);
}

/*add by qiweiguang 2009120*/
void OnlyFreeDllForSipStack()
{

	if(NULL != gVoipSipDllExport.hDllInstance)
	{
		FreeLibrary(gVoipSipDllExport.hDllInstance);
		gVoipSipDllExport.hDllInstance = NULL;
	}

	
}
/*add end*/
int  CbSynSipStackInit(IN CFG_SIP* pCfgSip)
{
	return gVoipSipDllExport.CbSynSipStackInit(pCfgSip);
}

/* +++ start +++ add by jince problem:OS-1902 */
int CbSipCheckNetChanged(IN int nBoardID,IN int *NetConnectFlag)
{
	return gVoipSipDllExport.CbSipCheckNetChanged(nBoardID,NetConnectFlag);
}
/* +++ end +++ */

int  CbSynSipStackReadCfg(IN int	nBoardId,IN CFG_SIP* pCfgSip)
{
	return gVoipSipDllExport.CbSynSipStackReadCfg(nBoardId, pCfgSip);
}

//设置Ims网络环境
int CbSynSipSetImsNetwork(IN BOOL bImsNetWork, IN int siptrunkIndex)
{
	return gVoipSipDllExport.CbSynSipSetImsNetwork(bImsNetWork, siptrunkIndex);
}

//设置Dscp
int  CbSynSipSetDscpCtrl(IN PDscpControl pDscpCtrl)
{
	return gVoipSipDllExport.CbSynSipSetDscpCtrl(pDscpCtrl);
}

//General:销毁SIP Stack 实例
void CbSynSipStackDestruct(void)
{
	gVoipSipDllExport.CbSynSipStackDestruct();
}


//General:查询当前是否支持pNum指定的Audio格式
int CbSynSipStackIsSupportPayload(IN int nBoardId, IN char* pNum, IN char* szRemoteHost)
{
	return gVoipSipDllExport.CbSynSipStackIsSupportPayload(nBoardId, pNum, szRemoteHost);
}

int CbSynSipSetTrunkAudioCodec(IN int nIndex, IN unsigned int nCodecCount, IN int *nAudioCodec, IN int *nCodecTime, IN char* szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int bSipEnableEncrypt, unsigned char *ucEncryptkey)
{
	return gVoipSipDllExport.CbSynSipSetTrunkAudioCodec(nIndex, nCodecCount, nAudioCodec, nCodecTime, szIP, szOutBoundIP, szRegister, szRealm, bSipEnableEncrypt, ucEncryptkey);
}

int CbSynSipStackGetVos11KeyCallback(void * pf)
{
	return gVoipSipDllExport.CbSynSipStackGetVos11KeyCallback(pf);
}

int CbSynSipGetIPbyDomainName(IN char * szDomainName, OUT char* szIP)
{
	return gVoipSipDllExport.CbSynSipGetIPbyDomainName(szDomainName, szIP);
}
//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
int CbSynSipGetTrunkInviteNum(IN char* szRemoteHost)
{
	return gVoipSipDllExport.CbSynSipGetTrunkInviteNum(szRemoteHost);
}
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
void CbSynSipStackUpdatePayload(IN int *pCodecLst, IN int *pCodecTime, IN int nNum)
{
	return gVoipSipDllExport.CbSynSipStackUpdatePayload(pCodecLst, pCodecTime, nNum);
}

void CbSynSipStackSetPara(IN char *pName, IN unsigned long nValue)
{
	return gVoipSipDllExport.CbSynSipStackSetPara(pName, nValue);
}

//获取sip畸形包统计信息
void* CbSynSipStackGetIDSInfo()
{
	return gVoipSipDllExport.CbSynSipStackGetIDSInfo();
}

int CbSynSipStackGetErrCount(int nType)
{
	return gVoipSipDllExport.CbSynSipStackGetErrCount(nType);
}

int CbSynSipStackCleanErrCount(int nType)
{
	return gVoipSipDllExport.CbSynSipStackCleanErrCount(nType);
}

//直接销毁Call对象，不发送任何SIP消息,
//函数的第2个参数用于指示是否要报告一个Call Release消息给应用层.
int	CbSynSipCallLegTerminated(IN ULONG dwCallID, IN BOOL bSendRelease)
{
	return gVoipSipDllExport.CbSynSipCallLegTerminated(dwCallID, bSendRelease);
}

//编译并发送一个新的Register消息
int CbSynSipStackRegisterMake(IN int nBId, IN LPCSTR pUserName, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char*	pFromUrl, IN LPCSTR pRegServerUrl, 
	IN char* pContactAddr, IN LPCSTR pRouterServerUrl, IN  int	nExpires, IN  int nExpiresoffset, OUT int* pRegId, IN int nSipTransportProtocol, IN LPCSTR pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort)
{
	return  gVoipSipDllExport.CbSynSipStackRegisterMake(nBId, pUserName, pAuthUserName, pPassword, pRealm,  pFromUrl, pRegServerUrl, 
		pContactAddr, pRouterServerUrl, nExpires, nExpiresoffset, pRegId, nSipTransportProtocol, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}

int CbSynSipStackSendAbrogateRegMake(IN int nBId, IN LPCSTR pUserName, IN LPCSTR pCallID, IN LPCSTR pFromTag, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char*	pFromUrl, IN LPCSTR pRegServerUrl, 
	IN char* pContactAddr, IN LPCSTR pRouterServerUrl, IN  int	nExpires, IN  int nExpiresoffset, OUT int* pRegId, IN int nSipTransportProtocol, IN LPCSTR pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort)
{
	return  gVoipSipDllExport.CbSynSipStackSendAbrogateRegMake(nBId, pUserName, pCallID, pFromTag,pAuthUserName, pPassword, pRealm,  pFromUrl, pRegServerUrl, 
		pContactAddr, pRouterServerUrl, nExpires, nExpiresoffset, pRegId, nSipTransportProtocol, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}
//编译一个新的Authorization消息
int CbSynSipStackAuthorizationMake(IN int nBId, IN LPCSTR pUserName, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char* pFromUrl, IN int nExpires)
{
	return  gVoipSipDllExport.CbSynSipStackAuthorizationMake(nBId, pUserName, pAuthUserName, pPassword, pRealm,  pFromUrl, nExpires);
}
/* +++ start +++ add by jince problem:Q5315-32 问题35 */
int CbSynSipStackReleaseRegObjByRID(IN int RID)
{
    return gVoipSipDllExport.CbSynSipStackReleaseRegObjByRID(RID);
}
/* +++ end +++ */
//编译一个新的INVITE消息
int CbSynSipStackRegisterUpdate(IN int nProtocolType, IN int nExpires, IN int nExpiresoffset, IN int nRegId)
{
	return gVoipSipDllExport.CbSynSipStackRegisterUpdate(nProtocolType, nExpires, nExpiresoffset, nRegId);
}

/* +++ start +++ add by jince problem:DS-46956  */
int CbSynSipStackRegSendRegister(IN int nRegId)
{
	return gVoipSipDllExport.CbSynSipStackRegSendRegister(nRegId);
}
/* +++ end +++ 2016.6.24 */

int	CbSynSipMsgBuildInitialInvite(IN int nCh,IN int nBid,IN const char* pToUrl,IN const char* pFromUrl,IN const char* pRouteAddr, IN const char* pNatAddress,
	IN const ULONG dwNatPort, IN const char* pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort, IN const int nSipTransportProtocol,  IN const int nSipSessionExpiresEnable, OUT SynFormatMessage** ppInviteMsg)
{
	return  gVoipSipDllExport.CbSynSipMsgBuildInitialInvite(nCh, nBid, pToUrl, pFromUrl, pRouteAddr, pNatAddress, dwNatPort, pLocalSipUsedEthIp, ulLocalSipUsedEthPort, nSipTransportProtocol, nSipSessionExpiresEnable, ppInviteMsg);
}

//在SIP消息的头域增加Support字段，pValue是该字段的值，SynSIP中该值为固定的"100rel"
int	CbSynSipMsgSetSupported(IN SynFormatMessage* pMsg, IN const char* pValue)
{
	return gVoipSipDllExport.CbSynSipMsgSetSupported(pMsg, pValue);
}

//设置SDP消息中缺省的Audio信息，本函数会以配置指定的格式来完成SDP包
int	CbSynSipMsgSetAudioSDP(IN SynFormatMessage*	pMsg, IN  SynSDPMessage* sdp)
{
	return gVoipSipDllExport.CbSynSipMsgSetAudioSDP(pMsg, sdp);
}

//设置SDP消息中缺省的Audio信息，本函数会以配置指定的格式来完成SDP包，
//最后的2个参数都是填写在SDP包中的本端IP地址信息.
int	CbSynSipMsgSetDefaultAudioSDP(IN int nBoardId,IN SynFormatMessage*	pMsg
	, IN const char* addr, IN ULONG port, BOOL bUseSrtpInOffer, int nSrtpCryptoSize
	, SalSrtpCryptoAlgo *srtpcrypto_generate
	, IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort)
{
	return gVoipSipDllExport.CbSynSipMsgSetDefaultAudioSDP(nBoardId, pMsg, addr, port, bUseSrtpInOffer, nSrtpCryptoSize, srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}

int	CbSynSipMsgSetDefaultAudioSDPforSBO2000(IN int nBoardId,IN SynFormatMessage*	pMsg, IN const char* addr,IN const char* sbofraddr, IN ULONG port)
{
	return gVoipSipDllExport.CbSynSipMsgSetDefaultAudioSDPforSBO2000(nBoardId, pMsg, addr, sbofraddr, port);
}

//General:设置消息的route字段，第2个参数是字段的值
int	CbSynSipMsgSetServiceRoute(IN SynFormatMessage*	pMsg, IN const char* pRouteList)
{
	return gVoipSipDllExport.CbSynSipMsgSetServiceRoute(pMsg, pRouteList);
}

//释放编译出的消息的数据
void	CbSynSipMsgFree(SynFormatMessage*	pMsg)
{
	gVoipSipDllExport.CbSynSipMsgFree(pMsg);
}


int CbSynSipMsgBuildOptionsOutCall(const char *to, const char *from, const char *route, const char *pLocalSipUsedEthIp, unsigned long ulLocalSipUsedEthPort, char *pName, char *pData, int nSipTransportProtocol, SynFormatMessage** ppMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildOptionsOutCall(to, from, route, pLocalSipUsedEthIp, ulLocalSipUsedEthPort, pName, pData, nSipTransportProtocol, ppMsg);
}


int CbSynSipMsgSendOptionsOutCall(SynFormatMessage* pMsg)
{
	return gVoipSipDllExport.CbSynSipMsgSendOptionsOutCall(pMsg);
}


//消息级锁，所有在发送和编译消息时都最好调用加锁解琐操作
int	CbSynSipMsgLock()
{
	return gVoipSipDllExport.CbSynSipMsgLock();
}

int	CbSynSipMsgUnLock()
{
	return gVoipSipDllExport.CbSynSipMsgUnLock();
}

//获得指定消息的头域数据化的值，充分利用本函数可以获得消息的所有头域
int	CbSynSipMsgGetHeaderByName(IN SynFormatMessage*	pMsg, IN const char* pName,IN ULONG	pos,IN SynFormatStrHeader**	dest)
{
	return gVoipSipDllExport.CbSynSipMsgGetHeaderByName(pMsg, pName, pos, dest);
}

//发送INVITE消息，第2个参数是获得的cid的值
int	CbSynSipMsgSendInitialInvite(IN SynFormatMessage* pMsg, OUT int* pdwCallID)
{
	return gVoipSipDllExport.CbSynSipMsgSendInitialInvite(pMsg, pdwCallID);
}


int	CbSynSipMsgSetCallParams(IN ULONG dwCallID, IN int nIPId, IN int nPortId)
{
	return gVoipSipDllExport.CbSynSipMsgSetCallParams(dwCallID, nIPId, nPortId);
}
//设置和获得Application Data的指针
int	CbSynSipMsgSetCallAppHandle(IN ULONG	dwCallID, IN void*	pAppData)
{
	return gVoipSipDllExport.CbSynSipMsgSetCallAppHandle(dwCallID, pAppData);
}

int	CbSynSipMsgGetCallAppHandle(IN ULONG	dwCallID, IN void**	pAppData)
{
	return gVoipSipDllExport.CbSynSipMsgGetCallAppHandle(dwCallID, pAppData);
}

//发送INVITE请求的响应，第3个参数指示了响应消息的具体内容，如果没有SDP内容，可以填写为NULL
int	CbSynSipMsgSendResp4Call(IN ULONG dwTransactionID, IN ULONG status, IN SynFormatMessage* pMsg)
{
	return gVoipSipDllExport.CbSynSipMsgSendResp4Call(dwTransactionID, status, pMsg);
}


// 编译一个INVITE请求的响应，一般的只针对有SDP内容的2XX响应
int	CbSynSipMsgBuildResp4Call(IN  ULONG	dwTransactionID, IN  ULONG	status, IN  char* pNatAddr,
							  IN  const ULONG dwNatPort, OUT SynFormatMessage**	ppInviteMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildResp4Call(dwTransactionID, status, pNatAddr, dwNatPort, ppInviteMsg);
}

//设置jc是否开启会话定时器
int	CbSynSipSetSessionExpires(IN ULONG dwCallID, IN int SipSessionExpires)
{
	return gVoipSipDllExport.CbSynSipSetSessionExpires(dwCallID, SipSessionExpires);
}

//在消息层上终止一个Call，该操作将判断当前Call的状态并决定发送何种终止Call的消息
int	CbSynSipMsgTerminatedCall(IN ULONG dwCallID, IN ULONG	dwDialogID)
{
	return gVoipSipDllExport.CbSynSipMsgTerminatedCall(dwCallID, dwDialogID);
}


//编译和发送一个在CallLeg内的PRACK消息
int	CbSynSipMsgBuildPrackInCall(IN int	dwTransID, IN SynFormatMessage** ppPrackMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildPrackInCall(dwTransID, ppPrackMsg);
}


int	CbSynSipMsgSendPrackInCall(IN int dwTransID, IN SynFormatMessage*	pPrackMsg)
{
	return gVoipSipDllExport.CbSynSipMsgSendPrackInCall(dwTransID, pPrackMsg);
}


//编译和发送INVITE的最终响应ACK
int	CbSynSipMsgBuildAckInCall(IN int dwDialogID,IN SynFormatMessage**	ppAckMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildAckInCall(dwDialogID, ppAckMsg);
}


int	CbSynSipMsgSendAckInCall(IN int dwDialogID, IN SynFormatMessage* pAckMsg)
{
	return gVoipSipDllExport.CbSynSipMsgSendAckInCall(dwDialogID, pAckMsg);
}


//编译一个CallLeg内部的NOTIFY消息
int	CbSynSipMsgBuildNotifyInCall(IN ULONG dwDialogID, IN int nSubscriptionStatus, OUT SynFormatMessage** ppMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildNotifyInCall(dwDialogID,nSubscriptionStatus,ppMsg);
}


//编译一个CallLeg内部的INFO消息，一般用于带外DTMF消息
int	CbSynSipMsgBuildInfoInCall(IN  ULONG	dwDialogID,OUT SynFormatMessage** ppMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildInfoInCall(dwDialogID, ppMsg);
}


//编译一个Call内的Refer消息
int CbSynSipMsgBuildReferInCall(IN ULONG dwDialogID,IN	const char* pReferTo, OUT	SynFormatMessage** ppMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildReferInCall(dwDialogID, pReferTo, ppMsg);
}

/*add by qiweiguang for sc-2411*/
//编译一个Call内的OPTIONS消息
int CbSynSipMsgBuildOptionsInCall(IN ULONG dwDialogID, OUT	SynFormatMessage** ppMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildOptionsInCall(dwDialogID, ppMsg);
}
/*add end*/

//定消息的Content-Type的值
int	CbSynSipMsgSetContentType(IN SynFormatMessage* pMsg, IN const char* pValue)
{
	return gVoipSipDllExport.CbSynSipMsgSetContentType(pMsg, pValue);
}


//指定消息的BODY的值，用于DTMF的带外发送，经过扩展可用于许多扩展应用
int	CbSynSipMsgSetMsgBody(IN SynFormatMessage*	pMsg,IN const char* pBuf, IN int	length)
{
	return gVoipSipDllExport.CbSynSipMsgSetMsgBody(pMsg, pBuf, length);
}


//使用本函数，用来发送所有位于CallLeg内的消息，第一个参数dwJID指示did
int	CbSynSipMsgSendRequestInCall(IN ULONG dwJID, IN SynFormatMessage* pMsg)
{
	return gVoipSipDllExport.CbSynSipMsgSendRequestInCall(dwJID, pMsg);
}


//对消息的指定头部的进行设置
int	CbSynSipMsgSendOptionsAnswerInCall(IN int dwTransID, IN ULONG status, IN SynFormatMessage* pMsg)
{
	return gVoipSipDllExport.CbSynSipMsgSendOptionsAnswerInCall(dwTransID, status, pMsg);
}


int	CbSynSipMsgSetHeader(IN SynFormatMessage* pMsg, IN const char* hName, IN const char*	hValue)
{
	return gVoipSipDllExport.CbSynSipMsgSetHeader(pMsg, hName, hValue);
}

/*add by qiweiguang sc-2325*/
//获取消息的BODY域
int	CbSynSipMsgGetBodyByName(IN SynFormatMessage*	pMsg, IN const char* pName,IN ULONG	pos,IN SynFormatStrBody**	dest)
{
	return gVoipSipDllExport.CbSynSipMsgGetBodyByName(pMsg, pName, pos, dest);
}
/*add end*/

//指定消息的Contact的值
int	CbSynSipMsgSetContact(IN SynFormatMessage* pMsg, IN char* pValue)
{
	return gVoipSipDllExport.CbSynSipMsgSetContact(pMsg, pValue);
}

//清除消息的Contact的值
int CbSynSipMsgDeleteContact(IN SynFormatMessage* msg)
{
	return gVoipSipDllExport.CbSynSipMsgDeleteContact(msg);
}

//呼叫请求的SDP协商，不同于SynSipMsgSetDefaultAudioSDP函数，本函数用于2XX响应消息的SDP协商
//最后一个参数是为LoopTest测试使用的，用于指定只使用一种指定的Audio格式.
int	CbSynSipSDPBuildCallResp(IN	int	nBoardId,IN	int dwCallID, IN char* pLocalUdpAddr,
	IN	int dwLocalRtpPort, INOUT	SynFormatMessage* pInviteMsg, IN	int	nSetAudioType, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate)
{
	return gVoipSipDllExport.CbSynSipSDPBuildCallResp(nBoardId, dwCallID, pLocalUdpAddr, dwLocalRtpPort, pInviteMsg, nSetAudioType, nSrtpCryptoSize, srtpcrypto_generate);
}

int	CbSynSipSDPBuildCallRespSBO2000(IN	int	nBoardId,IN	int dwCallID, IN char* sbofraddr, IN char* pLocalUdpAddr,  
	IN	int dwLocalRtpPort, INOUT	SynFormatMessage* pInviteMsg, IN	int	nSetAudioType, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate)
{
	return gVoipSipDllExport.CbSynSipSDPBuildCallRespSBO2000(nBoardId, dwCallID, sbofraddr, pLocalUdpAddr, dwLocalRtpPort, pInviteMsg, nSetAudioType, nSrtpCryptoSize,srtpcrypto_generate);
}

//获得SDP消息中媒体数据的发送和接收的方向
ESipMediaControlType	CbSynSipSDPAnalyseAttr(IN SynSDPMessage* sdp, IN SynSDPMedia* med)
{
	return gVoipSipDllExport.CbSynSipSDPAnalyseAttr(sdp, med);
}


//呼叫请求的SDP协商，用于构建ACK响应的SDP，和re-INVITE的2xx响应SDP;
//第2个参数sdp，指的是远端的SDP消息体，以此为基础构建本端SDP内容
int	CbSynSipSDPCompleteSdp(IN	int	nBoardId,IN ULONG	dwCallID, IN SynSDPMessage*	sdp, IN char* pLocalUDPAddr,
	IN ULONG	dwLocalRtpPort, INOUT SynFormatMessage*	pInviteMsg, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate)
{
	return gVoipSipDllExport.CbSynSipSDPCompleteSdp(nBoardId, dwCallID, sdp, pLocalUDPAddr, dwLocalRtpPort, pInviteMsg, nSrtpCryptoSize, srtpcrypto_generate);
}


int	CbSynSipSDPCompleteSdp_sbo2000update(IN int nBoardId,IN unsigned long dwCallID, IN SynSDPMessage* sdp,IN	char* pLocalUDPAddr,
						  IN char* sbofraddr,IN unsigned long dwLocalRtpPort,INOUT SynFormatMessage* pInviteMsg)
{
	return gVoipSipDllExport.CbSynSipSDPCompleteSdp_sbo2000update(nBoardId,dwCallID, sdp, pLocalUDPAddr, sbofraddr, dwLocalRtpPort, pInviteMsg);
}


int	CbSynSipSDPCompleteOther(IN int nSiptrunkId, IN int nBoardId, IN char* strremotesdp, OUT SynSDPMessage** premotesdp, OUT SynSDPMessage** plocalsdp, OUT char* strlocalsdp, IN	char* pLocalUDPAddr, IN unsigned long dwLocalRtpPort)
{
	return gVoipSipDllExport.CbSynSipSDPCompleteOther(nSiptrunkId, nBoardId, strremotesdp,premotesdp, plocalsdp,strlocalsdp, pLocalUDPAddr,dwLocalRtpPort);
}


//获得SDP消息体的数据化内容，充分利用本函数可获得整个SDP消息体
SynSDPConnection*	CbSipSDPGetConnection(IN SynSDPMessage* pSDP)
{
	return gVoipSipDllExport.CbSipSDPGetConnection(pSDP);
}


//释放SDP数据结构
void	CbSynSipSDPFreeResource(IN SynSDPMessage* sdp)
{
	gVoipSipDllExport.CbSynSipSDPFreeResource(sdp);
}


//获得SDP整体数据内容
SynSDPMedia*	CbSynSipSDPGetMediaInfo(IN SynSDPMessage* pSDP)
{
	return gVoipSipDllExport.CbSynSipSDPGetMediaInfo(pSDP);
}


//从指定的消息中获得SDP内容，本函数是SDP层与消息层的交汇
SynSDPMessage*	CbSynSipSDPGetInfoFromMsg(IN SynFormatMessage* pMsg)
{
	return gVoipSipDllExport.CbSynSipSDPGetInfoFromMsg(pMsg);
}

//+++start+++ added by dwf for DS-7229,2012.02.24
//从指定的消息中获得原始SDP内容，本函数是SDP层与消息层的交汇
osip_body_t*   CbSynSipSDPGetOriginalInfoFromMsg(IN SynFormatMessage* pMsg)
{
	return gVoipSipDllExport.CbSynSipSDPGetOriginalInfoFromMsg(pMsg);
}
//+++ end +++ added by dwf for DS-7229,2012.02.24

//获得会话的远端SDP数据，jid是did
SynSDPMessage*	CbSynSipSDPGetRemoteInfoFromID(IN int jid)
{
	return gVoipSipDllExport.CbSynSipSDPGetRemoteInfoFromID(jid);
}


//获得会话的本端SDP数据，jid是did
SynSDPMessage*	CbSynSipSDPGetLocalInfoFromID(IN int nDid, IN int bUseAck)
{
	return gVoipSipDllExport.CbSynSipSDPGetLocalInfoFromID(nDid, bUseAck);
}

SynSDPMessage*	CbSynSipSDPGetRemoteInfoFromTransID(IN int tid)
{
	return gVoipSipDllExport.CbSynSipSDPGetRemoteInfoFromTransID(tid);
}


//获得会话的本端SDP数据，jid是did
SynSDPMessage*	CbSynSipSDPGetLocalInfoFromTransID(IN int tid, IN int bUseAck)
{
	return gVoipSipDllExport.CbSynSipSDPGetLocalInfoFromTransID(tid, bUseAck);
}
// 获得SDP数据
SynSDPMessage*	CbSynSipSDPGetInfoFromMessage(IN SynFormatMessage* pMessage)
{
	return gVoipSipDllExport.CbSynSipSDPGetInfoFromMessage(pMessage);
}


//检查url是否符合SIP Uri规范
int	CbSynSipCommonCheckUrl(IN char* url)
{
	return gVoipSipDllExport.CbSynSipCommonCheckUrl(url);
}


//从word中删除开头和结尾处的所有空格
void	CbSynSipCommonClrspace(IN char* word)
{
	gVoipSipDllExport.CbSynSipCommonClrspace(word);
}


//比较2个串是否一致
int	CbSynSipCommonStrcasecmp(IN const char* s1, IN const char* s2)
{
	return gVoipSipDllExport.CbSynSipCommonStrcasecmp(s1, s2);
}


//比较2个串是否一致，指定字符个数
int	CbSynSipCommonStrncasecmp(IN const char* s1, IN const char* s2, IN size_t len)
{
	return gVoipSipDllExport.CbSynSipCommonStrncasecmp(s1,s2,len);
}


//拷贝指定长度的字符串，本函数并非从SynSIP中导出
char* CbSynSipCommonStrncpy(IN char* dest, IN const char* src, IN size_t length)
{
	if(NULL==dest || NULL==src)
	{
		return NULL;
	}
	
	strncpy(dest, src, length);
	
	dest[length] = '\0';
	
	return dest;
}



SynSipMutex* CbSynSipCommonMutexInit()
{
	return gVoipSipDllExport.CbSynSipCommonMutexInit();
}


void CbSynSipCommonMutexDestory(IN SynSipMutex* _mut)
{
	gVoipSipDllExport.CbSynSipCommonMutexDestory(_mut);
}


int	CbSynSipCommonMutexLock(IN SynSipMutex* _mut)
{
	return 0;
	//return gVoipSipDllExport.CbSynSipCommonMutexLock(_mut);
}

int	CbSynSipCommonMutexUnLock(IN SynSipMutex* _mut)
{
	return 0;
	//return gVoipSipDllExport.CbSynSipCommonMutexUnLock(_mut);
}


// 将指定的from/to/contact 头域数据转换成字符串
int	CbSynSipCommonConverUrl(IN const SynFormatFTHeader* header, OUT char** dest)
{
	return gVoipSipDllExport.CbSynSipCommonConverUrl(header, dest);
}


// 将指定的SIP Uri数据转换成字符串
int	CbSynSipCommonConverSipURL(IN const SynFormatSipURI* header, OUT char** dest)
{
	return gVoipSipDllExport.CbSynSipCommonConverSipURL(header, dest);
}

/* +++ start +++ add by jince problem:DS-13429 */
int CbSynSipMessageToStrA(IN SynFormatMessage *sip,IN LPSTR szType,OUT LPSTR dest,OUT int *message_lenth)
{
	return gVoipSipDllExport.CbSynSipMessageToStrA(sip,szType,dest,message_lenth);
}

int CbSynSipMessageClone(IN const osip_message_t * sip, OUT osip_message_t ** dest)
{
	return gVoipSipDllExport.CbSynSipMessageClone(sip,dest);
}

void CbSynSipMessageFree(IN SynFormatMessage *sip)
{
	gVoipSipDllExport.CbSynSipMessageFree(sip);
}
/* +++ end +++ 2012.9.26 */

/*add by qiweiguang for aj-142 20090112*/
// 将指定的SIP Uri数据转换成字符串
int	CbSynSipCommonConverSipURLEx(IN const SynFormatSipURI* header, OUT char** dest)
{
	return gVoipSipDllExport.CbSynSipCommonConverSipURLEx(header, dest);
}
/*add end*/

 //获得指定列表位置的Subject头域的数据
int	CbSynSipMsgGetPosSubject(IN const SynFormatMessage*	sip, IN int	pos, IN SynFormatStrHeader** dest)
{
	return gVoipSipDllExport.CbSynSipMsgGetPosSubject(sip, pos, dest);
}

int CbSynSipSDPSetConnect(IN SynSDPMessage *pSDP,IN char * c_addr)
{
	return gVoipSipDllExport.CbSynSipSDPSetConnect(pSDP,c_addr);
}

int	CbSynSipSDPBuildHold(IN int dwCallID,IN int bHold,IN SynSDPMessage* pSDP,INOUT SynFormatMessage*	pInviteMsg)
{
	return gVoipSipDllExport.CbSynSipSDPBuildHold(dwCallID, bHold, pSDP, pInviteMsg);
}

//free一个resource操作，仅针对malloc的释放
int	CbSynSipCommonFreeResource(IN void* resource)
{
	return gVoipSipDllExport.CbSynSipCommonFreeResource(resource);
}


//获得本端IP地址，函数会Guess本端的地址
int	CbSynSipCommonGetLocalIP(IN int family, INOUT char* address, IN int size)
{
	return gVoipSipDllExport.CbSynSipCommonGetLocalIP(family, address, size);
}


//将SIP响应代码转换成可读的字符串
const char*	CbSynSipCommonCodeToReason(IN int code)
{
	return gVoipSipDllExport.CbSynSipCommonCodeToReason(code);
}


//检查pUri的"sip:/sips:"头、"user@"部分，如果没有头部增加，如果没有user@部分则增加"unknown@"
int	CbSynSipCommonUpdateUriScheme(IN LPCSTR pUri, INOUT char* pszUpdateUri)
{
	return gVoipSipDllExport.CbSynSipCommonUpdateUriScheme(pUri, pszUpdateUri);
}


//检查pUri的"sip:/sips:"头、"host"部分
int	CbSynSipCommonUpdateHostScheme(IN LPCSTR pUri, IN char* pRegSrvAddr, INOUT char* pszUpdateUri)
{
	return gVoipSipDllExport.CbSynSipCommonUpdateHostScheme(pUri, pRegSrvAddr, pszUpdateUri);
}


//判断当前位置是否是List的结尾
int	CbSynSipCommonListIsEol(IN const SynSipList* li, IN int i)
{
	return gVoipSipDllExport.CbSynSipCommonListIsEol(li, i);
}


//获得List中指定位置的元素
void* CbSynSipCommonListGetElement(IN const SynSipList* li, IN int i)
{
	return gVoipSipDllExport.CbSynSipCommonListGetElement(li, i);
}


// 删除List中指定位置的元素
int	CbSynSipPortListRemoveElement(IN SynSipList* li, IN int i)
{
	return gVoipSipDllExport.CbSynSipPortListRemoveElement(li, i); 
}


//插入一个元素到指定位置的List中
int	CbSynSipPortListAddElement(IN SynSipList* li, IN void* el, IN int i)
{
	return gVoipSipDllExport.CbSynSipPortListAddElement(li, el, i);
}


SynSipThread*	CbSynSipPortThreadCreate(IN int	stacksize, IN void *(*func) (void *), IN void* arg)
{
	return gVoipSipDllExport.CbSynSipPortThreadCreate(stacksize, func, arg);
}

//Join等待一个工作线程的结束
int	CbSynSipCommonThreadJoin(IN SynSipThread* thread)
{
	return gVoipSipDllExport.CbSynSipCommonThreadJoin(thread);
}



//设置定时器的时间，在每次定时器溢出时读取一次事件
int CbSynSipEventGetEvent(IN  int dwSec, IN  int dwMilliSec,OUT SynSipEventHandle* phEvent)
{
	return gVoipSipDllExport.CbSynSipEventGetEvent(dwSec,dwMilliSec,phEvent);
}


//销毁一个事件事例，每次事件处理完成都应调用本函数,
//第2个参数isException指示是否要对事件中的消息数据结构进行释放.
void  CbSynSipEventDestruct(IN SynSipEventHandle hEvent, IN BOOL isException)
{
	gVoipSipDllExport.CbSynSipEventDestruct(hEvent, isException);
}
#ifdef SIP_SINGLE_THREAD
void  CbSynSipRegProcessEvent(IN MySipProcessEvent func)
{
	gVoipSipDllExport.CbSynSipRegProcessEvent(func);
}
void CbSynSipRegProcessLock(IN MySipProcessLock func)
{
	gVoipSipDllExport.CbSynSipRegProcessLock(func);
}
#endif
//向事件管道中抛出一个CallRelease事件，A3层在收到该事件后，应执行删除Call动作.
void  CbSynSipEventReportHangup(IN void* pAppData)
{
	gVoipSipDllExport.CbSynSipEventReportHangup(pAppData);
}


void  CbrtpInitStack()
{
	gVoipSipDllExport.CbrtpInitStack();
}


void  CbrtpDestoryStack()
{
	gVoipSipDllExport.CbrtpDestoryStack();
}


//是否起用RTP Stack自带的Scheduler调度线程
void  CbrtpInitScheduler()
{
	gVoipSipDllExport.CbrtpInitScheduler();
}


// 显示当前RTP统计信息
void  CbrtpDisplayGlobalStats()
{
	gVoipSipDllExport.CbrtpDisplayGlobalStats();
}


//创建一个新的Rtp Session
RtpSession*		CbrtpNewSession(int mode)
{
	return gVoipSipDllExport.CbrtpNewSession(mode);
}


//销毁一个Rtp Session
void CbrtpDestorySession(RtpSession*	pSession)
{
	gVoipSipDllExport.CbrtpDestorySession(pSession);
}


//通过时间戳模式，发送一个Rtp数据包
int CbrtpSendWithTsForSession(RtpSession* pSession, const char*	pSendBuffer, int dwSendBuffLen, unsigned int dwSendUserTimestamp)
{
	return gVoipSipDllExport.CbrtpSendWithTsForSession(pSession, pSendBuffer, dwSendBuffLen, dwSendUserTimestamp);
}


// 为发送Noise的RTP包增加接口
int CbrtpSendWithPtForSession(RtpSession* pSession, const char*	pSendBuffer, int dwSendBuffLen,
							  unsigned int dwSendUserTimestamp, int	nPt)
{
	return gVoipSipDllExport.CbrtpSendWithPtForSession(pSession, pSendBuffer, dwSendBuffLen, dwSendUserTimestamp, nPt);
}


//通过时间戳模式，接收一个Rtp数据包
int CbrtpRecvWithTsForSession(RtpSession* pSession, char* pRecvBuffer,
							  int dwRecvBuffLen,unsigned int dwRecvUserTimestamp, int* pUseSameTs)
{
	return gVoipSipDllExport.CbrtpRecvWithTsForSession(pSession, pRecvBuffer, dwRecvBuffLen, dwRecvUserTimestamp, pUseSameTs);
}

int CbrtpDataCheckTimeOut(RtpSession* pSession, int nAppCh, DWORD dwMaxInterval)
{
	return gVoipSipDllExport.CbrtpDataCheckTimeOut(pSession,nAppCh,dwMaxInterval);
}

//通过时间戳模式，发送一个Dtmf RFC2833的Rtp数据包
//参数tvPayload, 指示发送DTMF时应使用的Payload Number(为了符合远端的tv值)
int	CbrtpSendDtmfForSession(RtpSession* session, char dtmf, unsigned int userts, unsigned int stepts, int tvPayload)
{
	return gVoipSipDllExport.CbrtpSendDtmfForSession(session, dtmf, userts, stepts, tvPayload);
}

//是否起用动态的Jitter Buffer调整
void CbrtpEnableAdaptiveJitterForSession(RtpSession* session, bool_t val)
{
	gVoipSipDllExport.CbrtpEnableAdaptiveJitterForSession(session, val);
}


//指定RTP Profile的数据，第2个参数如果为NULL,则默认设置gSynwaydVoipProfile为Profile
void CbrtpSetProfileForSession(RtpSession* session, RtpProfile* profile)
{
	gVoipSipDllExport.CbrtpSetProfileForSession(session, profile);
}


//设置Session的工作模式
void CbrtpSetBlockModeForSession(RtpSession* session, int yesno)
{
	gVoipSipDllExport.CbrtpSetBlockModeForSession(session, yesno);
}


//设置Scheduler的工作模式
void CbrtpSetSchedulerModeForSession(RtpSession* session, int yesno)
{
	gVoipSipDllExport.CbrtpSetSchedulerModeForSession(session, yesno);
}


//设置Session使用的Audio Payload NUmber
int CbrtpSetPayloadForSession(RtpSession* session, int pt)
{
	return gVoipSipDllExport.CbrtpSetPayloadForSession(session, pt);
}


//设置Session的发送目的地
int CbrtpSetRemoteAddrForSession(RtpSession* session, const char* addr, int port)
{
	return gVoipSipDllExport.CbrtpSetRemoteAddrForSession(session, addr, port);
}


//设置Session使用的本端地址
int CbrtpSetLocalAddrForSession(RtpSession*	session, const char* addr, int port)
{
	return gVoipSipDllExport.CbrtpSetLocalAddrForSession(session, addr, port);
}


void CbrtpSetJitterCompensationForSession(RtpSession* session, int milisec)
{
	gVoipSipDllExport.CbrtpSetJitterCompensationForSession(session, milisec);
}

//设置Profile中index的Pt类型
void CbrtpSetProfileWithPayload(RtpProfile*	prof, int index, PayloadType* pt)
{
	gVoipSipDllExport.CbrtpSetProfileWithPayload(prof, index, pt);
}


//设置Session的信号
void CbrtpSetTelEventPlNumber(RtpProfile* prof, int index)
{
	gVoipSipDllExport.CbrtpSetTelEventPlNumber(prof, index);
}


int CbrtpSetSignalHandlerForSession(RtpSession*	session, const char* signal, RtpCallback cb, unsigned long	user_data)
{
	return gVoipSipDllExport.CbrtpSetSignalHandlerForSession(session, signal, cb, user_data);
}


// 取消Session的信号
int CbrtpDisconnSignalHandlerForSession(RtpSession*	session, const char* signal, RtpCallback cb)
{
	return gVoipSipDllExport.CbrtpDisconnSignalHandlerForSession(session,signal,cb);
}

//提前关闭RTP Stack使用的socket，这个函数将RTP销毁分为2个部分进行，保证RTP端口的快速起用
int CbrtpPrepareCloseSocket(RtpSession*	pSession)
{
	return gVoipSipDllExport.CbrtpPrepareCloseSocket(pSession);
}


// Reset一个Session，将复位定时器、TS等
void CbrtpSessionReset(RtpSession*	session)
{
	gVoipSipDllExport.CbrtpSessionReset(session);
}

//++start++ add by zyq for SC-635 voice bad performance 2008.3.7
void CbrtpSessionRcvReset(RtpSession*	session)
{
	gVoipSipDllExport.CbrtpSessionRcvReset(session);
}
//++ end ++ add by zyq for SC-635 voice bad performance 2008.3.7

//处理Call请求的401/407响应事件，自动发送一个带认证信息的INVITE消息到远端(重复3次)
int CbSynSipStackProcessRetryAction(IN SynSipEventHandle phEvent)
{
	return gVoipSipDllExport.CbSynSipStackProcessRetryAction(phEvent);
}
int CbSynSipStackProcessRetryActionEx(IN SynSipEventHandle phEvent,IN char* szRegUserName)
{
	return gVoipSipDllExport.CbSynSipStackProcessRetryActionEx(phEvent,szRegUserName);
}

int  CbM537InitLinuxBoard (int boardID, char *fileName)
{
	return gVoipSipDllExport.CbInitLinuxBoard(boardID, fileName);
}

void CbUinitM537 (void)
{
	gVoipSipDllExport.CbUinitM537();
}

/*add by qiweiguang 20090120*/

void CbFreeM537DLL(void)
{
	gVoipSipDllExport.CbFreeM537DLL();
}

/*add end*/
int  CbSIP240GetRTPPort(int boardID)
{
	return gVoipSipDllExport.CbSIPGetRTPPort(boardID);
}

int  CbM537RTPNewSession(int boardID, int appCh, int mode, char *localIP, int localPort, char *remoteIP, int remotePort, int recvPayload, int sendPayload,int rtpAutoDir)
{
	return gVoipSipDllExport.CbM537RTPNewSession(boardID, appCh, mode, localIP,localPort, remoteIP, remotePort, recvPayload, sendPayload,rtpAutoDir);
}

int	CbM537RTPSetPacketSize(int boardID,int appCh,RTPCodecSize sRtpCodecSize)
{
	return gVoipSipDllExport.CbM537RTPSetPacketSize(boardID,appCh,sRtpCodecSize);
}
/* +++ start +++ add by jince problem:OS-1773 */
int CbM537RTPSetSessionDscp(int boardID,int Dscp)
{
    return gVoipSipDllExport.CbM537RTPSetSessionDscp(boardID,Dscp);
}
/* +++ end +++ */

int CbM537CheckRtpDataTimeOut(int boardID, int appCh, DWORD dwMaxInterval)
{
	return gVoipSipDllExport.CbCheckRtpDataTimeOut(boardID, appCh, dwMaxInterval);
}
void CbM537RTPDestroySession(int boardID, int appCh)
{
	gVoipSipDllExport.CbRTPDestroySession(boardID,appCh);
	return;
}

int  CbM537RTPSendDtmf(int boardID, int appCh, char *szDTMF)
{
	return gVoipSipDllExport.CbM537RTPSendDtmf(boardID, appCh, szDTMF);
}
int  CbM537SetBoardIP(int boardID, char *szIP, char *szNetmask, char *szGateway, char *szDNS,int nStartPort)
{
	return gVoipSipDllExport.CbM537SetBoardIP(boardID, szIP, szNetmask,szGateway,szDNS,nStartPort);
}
int CbM537RTPSetDtmfPayload(int boardID,int ProtocolType, int boardCh, int DtmfPayload)
{
	return gVoipSipDllExport.CbRTPSetDtmfPayload(boardID,ProtocolType,boardCh, DtmfPayload);
}

struct _tagStunReturnAddr CbM537STUNGetPublicIP(int boardID,UINT32 LocalPort,int StunServerPort, char *StunServerAddr,int flag)
{
 	return gVoipSipDllExport.CbSTUNGetPublicIP(boardID,LocalPort,StunServerPort,StunServerAddr,flag);
}

int  CbM537SetRecvDtmfCallBack(char *signalName, RTPCallback cb)
{
	return gVoipSipDllExport.CbRTPSignalConnect(signalName, cb);
}


int  CbSynSipSubscribeBuildInitialRequest(int nBid, osip_message_t ** sub, const char *to,
										 const char *from, const char *route, const char *event, int expires, 
										 IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort)
{
	return gVoipSipDllExport.CbSynSipSubscribeBuildInitialRequest(nBid, sub, to, from, route, event, expires, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}

int  CbSynSipSubscribeSendInitialRequest(osip_message_t* subscribe)
{
	return gVoipSipDllExport.CbSynSipSubscribeSendInitialRequest(subscribe);
}

NatType  CbstunNatType(StunAddress4 *dest, 
				   bool verbose, 
				   bool* preservePort, 
				   bool* hairpin , 
				   WORD port,
				   StunAddress4* sAddr,int flag)
{
	return gVoipSipDllExport.CbstunNatType(dest,verbose,preservePort,hairpin,port,sAddr,flag);
}

int  CbstunParseServerName( char* name, StunAddress4 *addr)
{
	return gVoipSipDllExport.CbstunParseServerName(name,addr);
}
//+++start+++ added by dwf for DS-5187 ,2011.12.12	
int  CbIpGetBoardMacAddr(int boardID, PUCHAR pucBoardMacAddr)
{
	return 0;
	return gVoipSipDllExport.CbIpGetBoardMacAddr(boardID, pucBoardMacAddr);
}
//+++ end +++ added by dwf for DS-5187 ,2011.12.12

/* +++ start +++ add by jince problem:DS-9823 */
int CbSynSipRcvRegisterSetCallBack(RCVREGISTER RcvRegisterCallBackA, int nSupportSipAgent)
{
	return gVoipSipDllExport.CbSynSipRcvRegisterSetCallBack(RcvRegisterCallBackA, nSupportSipAgent);
}
int CbSynSipRegisterToRemoteSetCallBack(REGISTERTOREMOTE RcvRegisterCallBackA)
{
	return gVoipSipDllExport.CbSynSipRegisterToRemoteSetCallBack(RcvRegisterCallBackA);
}
/* +++ end +++ */

//+++start+++ added by netwolf for BIP-46
int CbMSHNBDbgCmd(int nBoardId,SHNBDbgCmd* pShnBCmd)
{
	return 0;
	return gVoipSipDllExport.CbMSHNBDbgCmd(nBoardId,pShnBCmd);
}
//+++ end +++ added by netwolf for BIP-46


int	CbSynSipMsgSetDefaultImageSDP(IN int nBoardId,IN SynFormatMessage*	pMsg,
								  IN const char* addr, IN ULONG port)
{
	return gVoipSipDllExport.CbSynSipMsgSetDefaultImageSDP(nBoardId, pMsg, addr, port);
}

int	CbSynSipMsgBuildReInviteInCall(IN unsigned long dwDialogID, OUT   SynFormatMessage** ppMsg)
{
	return gVoipSipDllExport.CbSynSipMsgBuildReInviteInCall(dwDialogID, ppMsg);
}

int	CbSynSipGetSipEvent(OUT   osip_event_t** ppSipEvent)
{
	return gVoipSipDllExport.CbSynSipGetSipEvent(ppSipEvent);
}

void	CbSynSipFreeSipEvent(IN   osip_event_t* pSipEvent,int nNeedProcess)
{
	gVoipSipDllExport.CbSynSipFreeSipEvent(pSipEvent, nNeedProcess);
}

int	CbSynSipSendRawMsg(osip_message_t* sip, char*	host, int port, const char* pLocalSipUsedEthIp, unsigned long ulLocalSipUsedEthPort)
{
	gVoipSipDllExport.CbSynSipSendRawMsg(sip, host, port, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}

int	CbSipStackMessAddAuthenticationInformEx(osip_message_t* req, osip_message_t* last_response, char* szRegUserName)
{
	gVoipSipDllExport.CbSipStackMessAddAuthenticationInformEx(req, last_response, szRegUserName);
}

SynSDPMedia*	CbSynSipSDPGetImageMediaInfo(IN SynSDPMessage* pSDP)
{
	return gVoipSipDllExport.CbSynSipSDPGetImageMediaInfo(pSDP);
}

int CbSynSipLearnedAddrByRport(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort)
{
	return gVoipSipDllExport.CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}
void CbSynSipGetLearnedAddr(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort, OUT char * addr, IN int size)
{
	return gVoipSipDllExport.CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, addr, size);
}
int	CbSynSipGetLearnedPort(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort)
{
	return gVoipSipDllExport.CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
}
int CbSynSipGetIpbyhost(char *host, char *ip)
{
	return gVoipSipDllExport.CbSynSipGetIpbyhost(host, ip);
}
