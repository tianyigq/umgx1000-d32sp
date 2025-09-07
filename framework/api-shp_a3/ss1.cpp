//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss1.cpp
//摘    要：1号信令功能实现
//



//*******************************************************************************
//修改记录：
// 1、 2002/03/28 增加消除接收信令抖动的滤波功能（上海灵讯）
// 2、 标记为“by cxg for 号码拦截,2002.08.28”：
//  对于号码拦截，当被叫刚送出A3p时主叫方发送了下一个被叫号码，
//  本状态就会收到E_SS1_RCVR2事件。合理的处理应该是将
//  A3p转换为A3信号，按照正常接续方式完成接续。因此，本状态不
//  做任何事情，而等到发生E_SS1_RCVR2STOP事件时才处理。
// 3、 标记为“by cxg,2002.08.30”:
//  (1)当被叫发送KB=2/3/4后就立即主动发送“空闲”信令不合适，修改为
//     等待主叫首先示闲
//  (2)为提高定时器精度，将原软件多媒体定时器改为根据板卡中断计数得到计时信息
// 4、 标记为“by cxg,2002.10.23”:
//  为提高定时器精度，将原根据“板卡中断计数”得到计时信息修改为从“高精度频率
//  计数器”得到：
//  (1) 原TO_STEP宏被Ss1ToStep函数替换
//
// 5.   标记：by wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//
// 6. 标记: by yxh for Ss1RcvCtrl 2003.07.10
//  修改SS1的收号方法，增加类似SS7的收号规则来收号

// 7.   标记: by cqb for SHCTI030902 2003.9.16
//      增加对于SS1,支持在“振铃”状态下直接调用SsmHangup函数
//*******************************************************************************
#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#endif

#define _SS1_CPP
#include "shssm.h"
#include "hwdll.h"
#include "ss1func.h"

#include "pcm.h" //add by wangjiang for cPCI 2003.4.23
#include "tup.h"	//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//add by JK Shi for LineSide-Protocol, 2004.12.14, begin
BOOL SS1CallProc_Org(PCH_INFO pCh, int nEvent);
BOOL SS1CallProc_LS(PCH_INFO pCh, int nEvent);
//add by JK Shi for LineSide-Protocol, 2004.12.14, end

//add by JK for 支持ASB, begin
BOOL SS1CallProc_ASB(PCH_INFO pCh, int nEvent);
//add by JK for 支持ASB, end

//add by JK for sc-3686 支持vps
BOOL SS1CallProc_VPS(PCH_INFO pCh, int nEvent);

//add by fangbo for OS-9275,2016-12-14
BOOL SS1CallProc_HotLine(PCH_INFO pCh, int nEvent);

//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
//modify by lgr for R2 write log 2007.11.22
void Ss1PrintLog(int ch , BYTE ucCAS, int FlagRX, BOOL bCas);
int nSs1OldDay = 0;

// add by JK Shi for 输出SS1日志文件
BOOL bSs1Output;
FILE *lpSs1LogFile = NULL;
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
void Ss1PrintMsg(int ch , BYTE ucCAS, int FlagRX,BOOL bCas);
extern DEBUG_OP DbgLog;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
extern void debug_print(int level, char *szlog);
void Ss1ToStep(PCH_INFO pCh, int nNewStep)
{
    PCALL_OP p = &pCh->CallOp;
    DWORD dw = p->wCallStep;

    //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    //char buffer[0x100];
    //sprintf(buffer, "CH %d goes STATE %d\n", pCh->nBCh, nNewStep);
    //OutputDebugString(buffer);
    //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04

    if (p->wCallStep != nNewStep)
    {
        dw <<= 16;
        p->dwTimeCnt = 0L;
        p->wCallStep = nNewStep;
        p->bToRingingDelayTime = FALSE;
        dw |= p->wCallStep;

		pCh->BargeInOp.bIsNoSound=FALSE;  
	    pCh->BargeInOp.dwNoSoundCnt=0L;

        if (NO_EVENT != nEventWorkMode)
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);


		//Add for E Card
		if (pCh->AdpFltrOp.bIsECard)
		{
			if (nNewStep == S_CALL_TALKING /*|| nNewStep == S_CALL_PICKUPED*/)	//进行回波操作//SS1摘机状态还未发送信令
			{
				if (pCh->AdpFltrOp.bAdaptiveFilterCfgValue	//配置项为开启回波
					&& (!pCh->AdpFltrOp.bTalkWithFax)		//此时没有与传真通道相连
					)
				{
					SetAdaptiveFilter(pCh,TRUE);		//开启回波，内部会管理回波的真实状态。
				}		
			}
			else if (nNewStep == S_CALL_STANDBY)	//空闲
			{
				if (pCh->AdpFltrOp.bAdaptiveFilterCfgValue)	//配置项为开启回波
				{
					SetAdaptiveFilter(pCh,FALSE);		//关闭回波，内部会管理回波的真实状态。
				}
			}
		}
		//End add for E Card
    }

    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    /*
    dw <<= 16;
    p->dwTimeCnt = 0L;
    p->wCallStep = nNewStep;
    p->bToRingingDelayTime = FALSE;//added by ouyang for ToRinging,2004.05.09

    dw |= p->wCallStep;
    if (NO_EVENT != nEventWorkMode)
     EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
    */
    //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ SS1 OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//+++begin+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10
void load_r2_parameter_set(SS1_CFG *mfcr2, int protocol)
{
    mfcr2->fwd_abcd_idle = 0x2 << 2 | mfcr2->btCasCD;
    mfcr2->fwd_abcd_seize = 0x00 << 2 | mfcr2->btCasCD;
    mfcr2->fwd_abcd_clear_fwd = 0x2 << 2 | mfcr2->btCasCD;

    mfcr2->back_abcd_idle = 0x2 << 2 | mfcr2->btCasCD;
    mfcr2->back_abcd_seize_ack = 0x3 << 2 | mfcr2->btCasCD;
    mfcr2->back_abcd_answer = 0x1 << 2 | mfcr2->btCasCD;
    mfcr2->back_abcd_clear_back = 0x3 << 2 | mfcr2->btCasCD;
    mfcr2->back_abcd_blocking = 0x3 << 2 | mfcr2->btCasCD;

    /* Group I signals. */
    mfcr2->group_i_end_of_DNIS = R2_SIGI_15;
    mfcr2->group_i_end_of_ANI = R2_SIGI_15;
    mfcr2->group_i_end_of_ANI_restricted = 0;

    /* Group II signals. */
    mfcr2->group_ii_xxx = R2_SIGII_1;

    /* Group A signals. */
    mfcr2->group_a_send_next_DNIS_digit = R2_SIGA_1;
    mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_2;
    mfcr2->group_a_switch_to_group_ii = R2_SIGA_3;
    mfcr2->group_a_network_congestion = R2_SIGA_4;
    mfcr2->group_a_send_calling_party_category = R2_SIGA_5;
    mfcr2->group_a_immediate_connect = R2_SIGA_6;
    mfcr2->group_a_send_DNIS_digit_n_minus_2 = R2_SIGA_7;
    mfcr2->group_a_send_DNIS_digit_n_minus_3 = R2_SIGA_8;
    mfcr2->group_a_repeat_all_DNIS_digits = 0;
    mfcr2->group_a_send_next_ANI_digit = R2_SIGA_5;
    mfcr2->group_a_unassigned_number = 0;

    /* Group B signals. */
    mfcr2->group_b_send_special_information_tone = R2_SIGB_2;
    mfcr2->group_b_line_busy = R2_SIGB_3;
    mfcr2->group_b_network_congestion = R2_SIGB_4;
    mfcr2->group_b_unassigned_number = R2_SIGB_5;
    mfcr2->group_b_line_free_charge = R2_SIGB_6;
    mfcr2->group_b_line_free_no_charge = R2_SIGB_7;
    mfcr2->group_b_line_out_of_order = R2_SIGB_8;

    /* Now make any specific modifications for the R2 variant in use */

    switch (protocol)
    {
    case MFCR2_PROT_ALGERIA:
        /* TODO: */
        break;
    case MFCR2_PROT_ARGENTINA:
        mfcr2->group_i_end_of_DNIS = 0;
        mfcr2->group_i_end_of_ANI_restricted = R2_SIGI_12;

        mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_9;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_10;

        /* There mey be metering pulses on bit A, demanding the timed detection
           of release. The line code that the outbound side sees during a metering
           pulse to be the same as the line code that signals the clear back
           condition. This line code must persist for at least 400 ms to be a
           valid clear back condition. */
        break;
    case MFCR2_PROT_BAHRAIN:
        /* As per ITU spec. */
        break;
    case MFCR2_PROT_BOLIVIA:
        mfcr2->group_a_send_DNIS_digit_n_minus_3 = 0;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_9;
        mfcr2->group_i_end_of_ANI_restricted = R2_SIGI_12;
        break;
    case MFCR2_PROT_BRAZIL:
        mfcr2->group_i_end_of_DNIS = 0;
        mfcr2->group_i_end_of_ANI_restricted = R2_SIGI_12;

        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_9;

        mfcr2->group_b_send_special_information_tone = R2_SIGB_6;
        mfcr2->group_b_unassigned_number = R2_SIGB_7;
        mfcr2->group_b_line_free_charge = R2_SIGB_1;
        mfcr2->group_b_line_free_no_charge = R2_SIGB_5;

        /* Some switches have a provision for a "reanswer" signal with
           which an inbound terminal equipment can automatically reject
           all collect calls. To do this, the equipment pulses a clear
           back line code, immediately after signaling the answer line
           code to connect a call. If this pulse is sent to the switch,
           and the call is a collect call, the switch clears the call
           back and then clears the line forward. */
        break;
    case MFCR2_PROT_CHILE:
        /* As per ITU spec., plus billing pulses on bit C */
        break;
    case MFCR2_PROT_CHINA:
    case MFCR2_PROT_THAILAND:
        /* China and Thailand set the CAS C bit, which most countries do not. */
        mfcr2->fwd_abcd_idle = 0x2 << 2 | mfcr2->btCasCD;
        mfcr2->fwd_abcd_seize = 0x0 << 2 | mfcr2->btCasCD;
        mfcr2->fwd_abcd_clear_fwd = 0x2 << 2 | mfcr2->btCasCD;

        mfcr2->back_abcd_idle = 0x2 << 2 | mfcr2->btCasCD;
        mfcr2->back_abcd_seize_ack = 0x3 << 2 | mfcr2->btCasCD;
        mfcr2->back_abcd_answer = 0x1 << 2 | mfcr2->btCasCD;
        mfcr2->back_abcd_clear_back = 0x3 << 2 | mfcr2->btCasCD;
        mfcr2->back_abcd_blocking = 0x3 << 2 | mfcr2->btCasCD;

        mfcr2->group_i_end_of_DNIS = 0;

        mfcr2->group_ii_xxx = R2_SIGII_3;

        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
		mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_previous_DNIS_digit = 0;
        mfcr2->group_a_send_DNIS_digit_n_minus_2 = 0;
        mfcr2->group_a_send_DNIS_digit_n_minus_3 = 0;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_1;
        mfcr2->group_a_unassigned_number = R2_SIGA_5;

        mfcr2->group_b_line_busy = R2_SIGB_2;
        mfcr2->group_b_line_free_charge = R2_SIGB_1;
        mfcr2->group_b_line_free_no_charge = R2_SIGB_6;
        break;
    case MFCR2_PROT_COLOMBIA_LAND:
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
        mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_1;
        break;
    case MFCR2_PROT_COLOMBIA_CELL:
        mfcr2->group_i_end_of_DNIS = 0;

        mfcr2->group_a_send_previous_DNIS_digit = 0;
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
        mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_DNIS_digit_n_minus_2 = 0;
        mfcr2->group_a_send_DNIS_digit_n_minus_3 = 0;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_1;
        break;
    case MFCR2_PROT_CZECH:
        /* The compelled timer T3 (inbound compelled whole-cycle timer) is set to 5s
           (the ITU value is 15s). For a slow compelled sequence, the inbound
           side will time out before the outbound side, initiating clearing of the
           connection. */
        break;
    case MFCR2_PROT_DEMO_CONGO:
        /* As per ITU spec. */
        break;
    case MFCR2_PROT_EGYPT:
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
		mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_1;
        /* TODO: */
        break;
    case MFCR2_PROT_GHANA:
        /* TODO: */
        break;
    case MFCR2_PROT_HONDURAS:
        /* As per ITU spec. */
        break;
    case MFCR2_PROT_INDIA:
        mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_9;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_4;
        break;
    case MFCR2_PROT_INDONESIA:
        mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_8;
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
        mfcr2->group_a_immediate_connect = R2_SIGA_5;
        mfcr2->group_a_send_DNIS_digit_n_minus_2 = R2_SIGA_9;
        mfcr2->group_a_send_DNIS_digit_n_minus_3 = 0;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        break;
    case MFCR2_PROT_IRAQ:
        /* As per ITU spec. */
        break;
    case MFCR2_PROT_KOREA:
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_9;
        break;
    case MFCR2_PROT_KUWAIT:
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
		mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_2;
        mfcr2->group_b_line_busy = R2_SIGB_2;
        mfcr2->group_b_line_free_charge = R2_SIGB_5;
        /* TODO: */
        break;
    case MFCR2_PROT_MALAYSIA:
        mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_8;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
        mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_DNIS_digit_n_minus_2 = R2_SIGA_9;
        mfcr2->group_a_send_DNIS_digit_n_minus_3 = 0;
        break;
    case MFCR2_PROT_MEXICO:
        mfcr2->group_i_end_of_DNIS = 0;

        mfcr2->group_ii_xxx = R2_SIGII_2;

        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
        mfcr2->group_a_immediate_connect = 0;

        /* This is really Mexico's odd Group C */
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_1;

        mfcr2->group_b_line_busy = R2_SIGB_2;
        mfcr2->group_b_line_free_no_charge = R2_SIGB_5;
        mfcr2->group_b_line_free_charge = R2_SIGB_1;

        /* There does not seem to be a code for unassigned number in Mexico,
           so treat it like busy. This requires that busy is tested before
           unassigned to work properly. */
        mfcr2->group_b_unassigned_number = R2_SIGB_2;

        /* Even though the tone to request DID digits is the same as the one to
           request ANI digits, if the request C-5 can make the outbound register
           stop sending ANI digits and send DID digits, then the inbound register
           can still be in control of ANI / DID requesting. */

        /* The time the inbound register has to accept or reject the call (by sending
           the group B tone) is 90s, which is longer than the normal compelled sequence
           timer. */
        break;
    case MFCR2_PROT_NIGERIA:
        break;
    case MFCR2_PROT_PANAMA:
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_9;
        break;
    case MFCR2_PROT_PHILIPINNES:
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_10;
        break;
    case MFCR2_PROT_ROMANIA:
        break;
    case MFCR2_PROT_SAUDI_ARABIA:
        mfcr2->group_a_send_calling_party_category = R2_SIGA_5;
        mfcr2->group_b_line_free_charge = R2_SIGB_1;
        break;
    case MFCR2_PROT_SINGAPORE:
        mfcr2->group_a_send_previous_DNIS_digit = R2_SIGA_8;
        mfcr2->group_a_send_calling_party_category = R2_SIGA_6;
        mfcr2->group_a_immediate_connect = 0;
        mfcr2->group_a_send_DNIS_digit_n_minus_2 = R2_SIGA_9;
        mfcr2->group_a_send_DNIS_digit_n_minus_3 = 0;
        mfcr2->group_a_repeat_all_DNIS_digits = R2_SIGA_2;
        break;
    case MFCR2_PROT_VENEZUELA:
        mfcr2->group_a_send_next_ANI_digit = R2_SIGA_9;
        break;
    case MFCR2_PROT_ITU:
        break;
    }
}

int protocol_variant(const char *variant)
{
    static char protocol[] =
    {
        "al,"
        "ar,"
        "bh,"
        "bo,"
        "br,"
        "cl,"
        "cn,"
        "co-land,"
        "co-cell,"
        "cz,"
        "cd,"
        "eg,"
        "gn,"
        //"hd" //masked by yxh for SC-186 客户需要进行R2的监控应用, 2007.10.29
        "hd," //added by yxh for SC-186 客户需要进行R2的监控应用, 2007.10.29
        "in,"
        "id,"
        "iq,"
        "itu,"
        "kr,"
        "kw,"
        "my,"
        "mx,"
        "ng,"
        "pa,"
        "ph,"
        "ro,"
        "sa,"
        "sg,"
        "th,"
        "ve,"
    };
    int i;
    int inlen;
    int len;
    char const *s;
    char const *t;

    inlen = strlen(variant);
    s = protocol;

    for (i = 1;  *s;  i++)
    {
        if ((t = strchr(s, ','))) len = t - s;
        else                      len = strlen(s);

        if (len == inlen  &&  strncmp(variant, s, len) == 0)
            return  i;

        s += len;

        if (*s == ',')
            s++;
    }

    return  -1;
}

//+++end+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10

BOOL SS1ReadConfig(LPSTR lpFile)
{
    WORD w; //added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10
    char strRead[50];
    LPCTSTR lpSec = "SS1Config";

	SS1Cfg.btCasCD = (BOOL) GetPrivateProfileInt(lpSec, "TxCas_CD", 0x3, lpFile);
    SS1Cfg.bMfcR2ToRxCallerIdBuf = (BOOL) GetPrivateProfileInt(lpSec, "MfcR2ToRxCallerIdBuf", 0, lpFile);

    SS1Cfg.dwMaxWaitMfcTime = (DWORD) GetPrivateProfileInt(lpSec, "MaxWaitMfcTime", 10, lpFile);
    SS1Cfg.dwMaxWaitMfcTime = SS1Cfg.dwMaxWaitMfcTime * 1000L / 8L;


	// 支持全球1号信令
	
    //+++begin+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10
    GetPrivateProfileString(lpSec, "mfcr2_Protocol", "cn", strRead, 40, lpFile);
    SS1Cfg.mfcr2_Protocol = protocol_variant(strRead);
	
    load_r2_parameter_set(&SS1Cfg, SS1Cfg.mfcr2_Protocol);
	
    if (MFCR2_PROT_CHINA != SS1Cfg.mfcr2_Protocol)
    {
        w = (WORD)GetPrivateProfileInt(lpSec, "tonesrepeatrequest", 0, lpFile);
		
        if (w)
        {
            SS1Cfg.group_a_send_previous_DNIS_digit = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_send_DNIS_digit_n_minus_2 = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_send_DNIS_digit_n_minus_3 = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_repeat_all_DNIS_digits = w & 0xf;
        }
		
        w = (WORD)GetPrivateProfileInt(lpSec, "tonesanswer", 0, lpFile);
		
        if (w)
        {
            SS1Cfg.group_b_line_free_charge = w & 0xf;
            w >>= 4;
            SS1Cfg.group_b_line_free_no_charge = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_immediate_connect = w & 0xf;
        }
		
        w = (WORD)GetPrivateProfileInt(lpSec, "tonesendofinfo", 0, lpFile);
		
        if (w)
        {
            SS1Cfg.group_i_end_of_DNIS = w & 0xf;
            w >>= 8;
            SS1Cfg.group_i_end_of_ANI = w & 0xf;
            w >>= 4;
            SS1Cfg.group_i_end_of_ANI_restricted = w & 0xf;
        }
		
        w = (WORD)GetPrivateProfileInt(lpSec, "tonesgroupA", 0, lpFile);
		
        if (w)
        {
            SS1Cfg.group_a_send_next_DNIS_digit = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_send_calling_party_category = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_send_next_ANI_digit = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_switch_to_group_ii = w & 0xf;
        }
		
        w = (WORD)GetPrivateProfileInt(lpSec, "tonesgroupB", 0, lpFile);
		
        if (w)
        {
            SS1Cfg.group_b_network_congestion = w & 0xf;
            w >>= 4;
            SS1Cfg.group_b_unassigned_number = w & 0xf;
            w >>= 4;
            SS1Cfg.group_b_line_busy = w & 0xf;
            w >>= 4;
            SS1Cfg.group_b_line_out_of_order = w & 0xf;
        }

        w = (WORD)GetPrivateProfileInt(lpSec, "tonesanswerA", 0, lpFile);
		
        if (w)
        {
            SS1Cfg.group_a_network_congestion = w & 0xf;
            w >>= 4;
            SS1Cfg.group_a_unassigned_number = w & 0xf;
            w >>= 4;
            SS1Cfg.group_b_send_special_information_tone = w & 0xf;
            w >>= 4;
            SS1Cfg.group_ii_xxx = w & 0xf;
        }
    }
	
    //+++end+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10


    //for automatic dial operation
    SS1Cfg.btSigKD = (BYTE) GetPrivateProfileInt(lpSec, "MfcKD", 3, lpFile);
    SS1Cfg.btSigKA = (BYTE) GetPrivateProfileInt(lpSec, "MfcKA", 1, lpFile);
    SS1Cfg.dwMaxWaitOccupyAckTime = (DWORD) GetPrivateProfileInt(lpSec, "MaxWaitOccupyAckTime", 60, lpFile);
    SS1Cfg.dwMaxWaitOccupyAckTime = SS1Cfg.dwMaxWaitOccupyAckTime * 1000L / 8L;
    SS1Cfg.dwMaxWaitKBTime = (DWORD) GetPrivateProfileInt(lpSec, "MaxWaitKBTime", 60, lpFile);
    SS1Cfg.dwMaxWaitKBTime = SS1Cfg.dwMaxWaitKBTime * 1000L / 8L;
    SS1Cfg.wSS1MaxWaitAutoDialAnswerTime = (BOOL) GetPrivateProfileInt(lpSec, "MaxWaitAutoDialAnswerTime", 90, lpFile);
    SS1Cfg.wSS1MaxWaitAutoDialAnswerTime = SS1Cfg.wSS1MaxWaitAutoDialAnswerTime * 1000L/ 8L;//modify by tlg for 2012.3.14

    
	

    //+++ end +++ added by yjl for SC-1565,2008.9.4

    //for automatic call-in operation
    SS1Cfg.dwMaxWaitKDTime = (DWORD) GetPrivateProfileInt(lpSec, "MaxWaitKDTime", 60, lpFile);

    SS1Cfg.dwMaxWaitKDTime = SS1Cfg.dwMaxWaitKDTime * 1000L / 8L;

	//数字网关的SS1默认关闭发送KB
    SS1Cfg.bAutoSendKB = (BOOL) GetPrivateProfileInt(lpSec, "AutoSendKB", 0, lpFile);

////////////////////////////////////add by liyun- start - KB//////////////////////////////////////
	switch(SS1Cfg.mfcr2_Protocol)
	{
	case MFCR2_PROT_ALGERIA:
    case MFCR2_PROT_ARGENTINA:
    case MFCR2_PROT_BAHRAIN:
    case MFCR2_PROT_BOLIVIA:
    case MFCR2_PROT_CHILE:
    case MFCR2_PROT_COLOMBIA_LAND:
    case MFCR2_PROT_COLOMBIA_CELL:
    case MFCR2_PROT_CZECH:
    case MFCR2_PROT_DEMO_CONGO:
    case MFCR2_PROT_EGYPT:
    case MFCR2_PROT_GHANA:
    case MFCR2_PROT_HONDURAS:
    case MFCR2_PROT_INDIA:
    case MFCR2_PROT_INDONESIA:
    case MFCR2_PROT_IRAQ:
    case MFCR2_PROT_KOREA:
    case MFCR2_PROT_MALAYSIA:
    case MFCR2_PROT_NIGERIA:
    case MFCR2_PROT_PANAMA:
    case MFCR2_PROT_PHILIPINNES:
    case MFCR2_PROT_ROMANIA:
    case MFCR2_PROT_SINGAPORE:
    case MFCR2_PROT_VENEZUELA:
    case MFCR2_PROT_ITU:
		SS1Cfg.btSigKB = (BYTE) GetPrivateProfileInt(lpSec, "MfcKB", 6, lpFile);
        break;

    case MFCR2_PROT_SAUDI_ARABIA:
    case MFCR2_PROT_MEXICO:
    case MFCR2_PROT_CHINA:
    case MFCR2_PROT_THAILAND:
    case MFCR2_PROT_BRAZIL:
		SS1Cfg.btSigKB = (BYTE) GetPrivateProfileInt(lpSec, "MfcKB", 1, lpFile);
        break;

	case MFCR2_PROT_KUWAIT:
		SS1Cfg.btSigKB = (BYTE) GetPrivateProfileInt(lpSec, "MfcKB", 5, lpFile);
        break;

	default:
		SS1Cfg.btSigKB = (BYTE) GetPrivateProfileInt(lpSec, "MfcKB", 1, lpFile);
        break;

    }


/////////////////////////////////////add by liyun- end/////////////////////////////////////

    SS1Cfg.dwMaxWaitSetKBTime = (DWORD) GetPrivateProfileInt(lpSec, "MaxWaitSetKBTime", 3, lpFile);

    SS1Cfg.dwMaxWaitSetKBTime = SS1Cfg.dwMaxWaitSetKBTime * 1000L / 8L;

    // 读取号码拦截功能的参数

    SS1Cfg.ucEnPhoNumHoldup  = (UCHAR) GetPrivateProfileInt(lpSec, "PhoNumHoldup", 0, lpFile); // by cxg for 号码拦截(北京永锋),2002.04.30

    if (SS1Cfg.ucEnPhoNumHoldup > 2)  // by xxb for 号码多位拦截 ,2003.2.26
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg,
                 "\"[%s] PhoNumHoldup=%x\"  parameter is out of range, must be 0 or 1 or 2!",
                 lpSec, SS1Cfg.ucEnPhoNumHoldup);
        return FALSE;
    }

    SS1Cfg.nA1ToA3pWaitTime = GetPrivateProfileInt(lpSec, "A1ToA3pWaitTime", 1000, lpFile) / 8L;

    SS1Cfg.nA3pTime         = GetPrivateProfileInt(lpSec, "A3pTime", 150, lpFile) / 8L;


    //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15
    GetPrivateProfileString(lpSec, "PcmSyncMask", "0x0206", strRead, 40, lpFile);
    sscanf(strRead, "%hx", &SS1Cfg.wPcmSyncMask);

    //add by wangjiang for 上海精伦 2002.7.22
    SS1Cfg.bIsBlockSS1In = (BOOL) GetPrivateProfileInt(lpSec, "IsBlockSS1In", 0, lpFile);


    // 读取第1版本的收号规则（已逐渐放弃）

    SS1Cfg.nMfcLenCtrlPos = (int) GetPrivateProfileInt(lpSec, "MfcLenCtrlPos", 1, lpFile);

    GetPrivateProfileString(lpSec, "MfcLengthTable", "8,8,8,8,8,8,8,8,8,8", strRead, 40, lpFile);
    int* p = &SS1Cfg.nMfcLengthTable[0];
    sscanf(strRead, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", p + 0, p + 1, p + 2, p + 3, p + 4, p + 5, p + 6, p + 7, p + 8, p + 9);

    GetPrivateProfileString(lpSec, "CallerIdEnTable", "0,0,0,0,0,0,0,0,0,0", strRead, 40, lpFile);
    p = &SS1Cfg.nCallerIdEnTable[0];
    sscanf(strRead, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", p + 0, p + 1, p + 2, p + 3, p + 4, p + 5, p + 6, p + 7, p + 8, p + 9);


    // 与Dialogic公司SS1通道对接

    SS1Cfg.nToRingingDelayTime = GetPrivateProfileInt(lpSec, "ToRingingDelayTime", 0, lpFile) / 8L; //added by ouyang for ToRinging,2004.05.09
    SS1Cfg.bRepeatPhoNumOn1stR2bwdIsA5 = (BOOL) GetPrivateProfileInt(lpSec, "RepeatPhoNumOn1stR2bwdIsA5", TRUE, lpFile);


    // 选择协议类型(R2还是Line side)
	SS1Cfg.nSs1HotLine = GetPrivateProfileInt(lpSec, "ss1HotLine", 0, lpFile);    //add by fangbo for OS-9275, 2016-12-19
	if (1 == SS1Cfg.nSs1HotLine)		
		SS1Cfg.nSs1ProtocolType = HOTLINE_PROTOCOLTYPE;	//add by fangbo for OS-9275, 2016-12-15
	else
    	SS1Cfg.nSs1ProtocolType = GetPrivateProfileInt(lpSec, "ProtocolType", 0, lpFile); // add by JK Shi for LineSide-Protocol, 2004.12.14, begin
	

    // 读取Line side协议的工作参数

   // SS1Cfg.nLS_WaitPickup = GetPrivateProfileInt(lpSec, "LSWaitPickup", 100, lpFile);//masked by xudong for sc-6301, 2012.05.08
	SS1Cfg.nLS_WaitPickup = GetPrivateProfileInt(lpSec, "LSWaitPickupTime", 96, lpFile);//added by xudong for sc-6301, 2012.05.08

    if (SS1Cfg.nLS_WaitPickup > 10000  || SS1Cfg.nLS_WaitPickup < 16)
        SS1Cfg.nLS_WaitPickup = 96;

    SS1Cfg.nLS_WaitPickup /= 8;  // 转换为板卡硬件中断的次数

    SS1Cfg.nSendIdleState = GetPrivateProfileInt(lpSec, "Ss1SendIdleState", 0, lpFile); // update by JK Shi for 杭州冠和

	//++start++	added by xxh for SC-5127. 2010.9.19
	SS1Cfg.nLS_RingTimeout = GetPrivateProfileInt(lpSec, "LSRingTimeout", 6000, lpFile);
	if ( SS1Cfg.nLS_RingTimeout > 20000  || SS1Cfg.nLS_RingTimeout < 1000 )
		SS1Cfg.nLS_RingTimeout = 6000 ;
	SS1Cfg.nLS_RingTimeout /= 8 ;
	//++end++	added by xxh for SC-5127. 2010.9.19
    // 输出SS1日志文件

    //bSs1Output = (BOOL) GetPrivateProfileInt(lpSec, "Ss1OutputLog", 0, lpFile); //add by JK Shi//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14


	//每4个bit是一个配置功能，从低位开始算,取值范围0,1,2,3 (低位由SS1Cfg.btCasCD决定)
	w = (WORD)GetPrivateProfileInt(lpSec, "LSTxCas", 0, lpFile);
	
	if (w)
	{
		SS1Cfg.ucLSIdle = w & 0xf;
		w >>= 4;
		SS1Cfg.ucLSPickup = w & 0xf;
		w >>= 4;
		SS1Cfg.ucLSFlashStart = w & 0xf;
		w >>= 4;
		SS1Cfg.ucLSFlashEnd = w & 0xf;
	}
	else
	{
		SS1Cfg.ucLSIdle=0xff;
		SS1Cfg.ucLSPickup=0xff;
		SS1Cfg.ucLSFlashStart=0xff;
		SS1Cfg.ucLSFlashEnd=0xff;
	}

	SS1Cfg.nRBSType		= GetPrivateProfileInt(lpSec, "RBSType", 0, lpFile);		//added by fw for SC-4588, 2010.4.21

    SS1Cfg.bSpySs1NoR2 = GetPrivateProfileInt(lpSec, "SpySs1NoR2", 0, lpFile); //add by pgy for OS-826

    return TRUE;
}

//++START++ Added by yxh for Ss1RcvCtrl, 2003.07.10
BOOL InitSs1(LPSTR lpstrCfgFile)
{
	
    char strRead[50], lpKey[50], szErrReason[200], tempRead[100];
    WORD w;
	int k;
    int     n1;
    int     n2;
    LPCTSTR lpSec = "SS1Config";

	GetPrivateProfileString(lpSec, "TxCallerId", "", tempRead, 100, lpstrCfgFile);  //modified by yjl for SC-1565,2008.9.4
    //+++start+++ added by yjl for SC-1565,2008.9.4
    w = strlen(tempRead);

    if (w >= TxCallerIdBUFSIZE)
    {
        wsprintf(szErrReason, "SS1 CalloutCallerId=%s\n\nlength=%d of caller-ID out of range!", tempRead, w);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    memset(SS1Cfg.szTxCallerId, 0, TxCallerIdBUFSIZE);

    int i;

    for (i = 0; i < w; i++)
    {
        SS1Cfg.szTxCallerId[i] = tempRead[i];
    }

	
	//格式CalloutCallerId[n] 优先于格式CalloutCallerId
	//modify by yy for SC-5855
	for (k = 0; k < nMaxPcm; k++)
    {
		wsprintf(lpKey, "TxCallerId[%d]",k);

		GetPrivateProfileString(lpSec, lpKey, "Unknown", strRead, 100, lpstrCfgFile);
		
		WORD w = strlen(strRead);
		
		if (w >= TxCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
		{
			wsprintf(szErrReason, "SS1 CalloutCallerId[%d]=%s\n\nlength=%d of caller-ID out of range!", k, strRead, w);
			strcat(szSsmErrMsg, szErrReason);
			return FALSE;
		}
		
		memset(SS1Cfg.szTxCallerIdPcm[k], 0, TxCallerIdBUFSIZE);
		
		//如果当前Pcm没有找到配置项CalloutCallerId[k] 则使用CalloutCallerId
		if (strcmp(strRead,"Unknown"))
		{
			for (WORD i = 0; i < w; i++)
			{
				SS1Cfg.szTxCallerIdPcm[k][i] = strRead[i];
			}
		}
		else
		{
			lstrcpy(SS1Cfg.szTxCallerIdPcm[k],SS1Cfg.szTxCallerId);
		}
		
	}
	//modify by yy for SC-5855
    // 读取第2版本的收号规则（已逐渐放弃）

	//数字网关SS1默认采用固定长度收号规则
    SS1Cfg.ucDefaultRcvPhoNumLen = (UCHAR) GetPrivateProfileInt(lpSec, "DefaultRcvPhoNumLen", 1, lpstrCfgFile);

    if (SS1Cfg.ucDefaultRcvPhoNumLen > 40)
    {
        wsprintf(szErrReason, "DefaultRcvPhoNumLen=%d\n\nValue of DefaultRcvPhoNumLen out of range!", SS1Cfg.ucDefaultRcvPhoNumLen);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    if (SS1Cfg.ucDefaultRcvPhoNumLen) // 采用定长收号方式
    {
		//数字网关默认开启SS1的接收主叫号码
        SS1Cfg.bNeedCallerId = (BOOL) GetPrivateProfileInt(lpSec, "DefaultRcvCallerID", 1, lpstrCfgFile);
    }
    else if (SS1Cfg.wMaxRule = (WORD)GetPrivateProfileInt(lpSec, "MaxPhoNumRule", 0, lpstrCfgFile))
    {
        if ((SS1Cfg.pRule = (PSS1_RULE)GlobalAlloc(GPTR, SS1Cfg.wMaxRule * sizeof(SS1_RULE))) == NULL)
        {
            strcpy(szSsmErrMsg, "Init Failure: not enough memory for SS1 phone number rule list!");
            return FALSE;
        }

        SS1Cfg.ucMaxPrefixLen = 0;

        for (w = 0; w < SS1Cfg.wMaxRule; w++)
        {
            PCHAR pC;
            PSS1_RULE p = SS1Cfg.pRule + w;
            sprintf(lpKey, "Rule[%d]", w);

            GetPrivateProfileString(lpSec, lpKey, "", strRead, 40, lpstrCfgFile);
            pC = strRead;

            if (strlen(strRead) == 0)
            {
                SS1Cfg.pRule = (PSS1_RULE) GlobalFree((HGLOBAL)SS1Cfg.pRule);
                wsprintf(szErrReason, "%s=\n\n%s must be specified!", lpKey, lpKey);
                strcat(szSsmErrMsg, szErrReason);
                return FALSE;
            }
            else if (strRead[0] != '"' || strstr(&strRead[1], "\"") == NULL)
            {
                SS1Cfg.pRule = (PSS1_RULE) GlobalFree((HGLOBAL)SS1Cfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix-format error!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
                return FALSE;
            }

            pC = strRead + 1;

            p->ucPrefixLen = 0;
            memset(p->szPrefix, 0, SS1_MAX_PREFIX);

            while (*pC != '"' && p->ucPrefixLen < SS1_MAX_PREFIX)
            {
                if (*pC < 0x30 || *pC > 0x39)
                {
                    SS1Cfg.pRule = (PSS1_RULE) GlobalFree((HGLOBAL)SS1Cfg.pRule);
                    wsprintf(szErrReason, "%s=%s\n\nprefix must be number 0..9!", lpKey, strRead);
                    strcat(szSsmErrMsg, szErrReason);
                    return FALSE;
                }

                p->szPrefix[p->ucPrefixLen++] = *pC;

                pC++;
            }

            pC += 2;

            if (p->ucPrefixLen == 0)
            {
                SS1Cfg.pRule = (PSS1_RULE) GlobalFree((HGLOBAL)SS1Cfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix can not be empty!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
                return FALSE;
            }

            sscanf(pC, "%d,%d", &n1, &n2);

            p->ucMaxPhoNum = (UCHAR) n1;
            p->bNeedCallerId = (BOOL) n2;

            if (p->ucMaxPhoNum < p->ucPrefixLen)
            {
                SS1Cfg.pRule = (PSS1_RULE) GlobalFree((HGLOBAL)SS1Cfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nMaxPhoNum must be greater or equal to length of prefix!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
                return FALSE;
            }

            if (p->ucPrefixLen > SS1Cfg.ucMaxPrefixLen)
                SS1Cfg.ucMaxPrefixLen = p->ucPrefixLen;
        }
    }

    return TRUE;
}

BOOL CloseSs1(void)
{
    if (SS1Cfg.pRule) // appended by xxb,for 可能GlobalFree非法内存句柄,2003.07.31
        SS1Cfg.pRule = (PSS1_RULE) GlobalFree((HGLOBAL)SS1Cfg.pRule);
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
    if (lpSs1LogFile) // add by JK Shi for 输出SS1日志文件
    {
        fclose(lpSs1LogFile);
        lpSs1LogFile = NULL;
    }
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return TRUE;
}

//RETURN:
// PREFIX_NOT_FOUND: prefix not found
// PREFIX_NOT_EXIST: prefix not exist, error occured
// other:    index of prefix in the prefix-list
WORD CheckPrefix(PCH_INFO pCh)
{
    WORD  i;

    UCHAR  j;
    PSS1_RULE pR;
    PCALL_OP pCall = &(pCh->CallOp);
    int   nNoMatch; // added by xxb,for 收号规则改进, 2004.07.03

    for (i = 0, nNoMatch = 0; i < SS1Cfg.wMaxRule; i++)
    {
        pR = SS1Cfg.pRule + i;

        if (NULL == SS1Cfg.pRule) return PREFIX_NOT_EXIST;

        for (j = 0; j < pR->ucPrefixLen && j < pCall->nRxPhoNumPos; j++) if (pR->szPrefix[j] != pCall->pcRxPhoNumBuf[j]) break;

        if (j == pR->ucPrefixLen) return i;

        if (j != pCall->nRxPhoNumPos) nNoMatch++;
    }

    if (nNoMatch == SS1Cfg.wMaxRule)
    {
        return PREFIX_NOT_EXIST;
    }

    return PREFIX_NOT_FOUND;
}

//++END++ Added by yxh for Ss1RcvCtrl, 2003.07.10

void SS1BasicProcInit(int nBId)
{
    int   ch;
    PSS1_OP  p;
    PCH_INFO pCh;

    for (ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        pCh = &Board[nBId].pCh[ch];
        p = &pCh->Ss1Op;

        p->bEnHwOpSS1 = HwQueryOp(nBId, ch, HW_QUERY_OpSS1);

        if (p->bEnHwOpSS1)
        {
            p->btRxCAS = 0x88;

            p->bEnRxR2 = FALSE;
            p->btRxR2 = 0;
            p->nRxR2Mode = R2_MODE_FORWARD;
            SetRxR2Mode(pCh, p->nRxR2Mode, p->bEnRxR2);

            p->nTxR2Mode = R2_MODE_BACKWARD;
            p->btTxR2 = 0;
            StopSendR2(pCh);

            p->nSendMfcStep = S_SENDMFC_IDLE;
        }
    }
}

void SS1InitCallProc(PCH_INFO pCh, BOOL bFirstTime) //add by wangjiang for cPCI 2003.4.23
{
    PHW_DLL fpHw = &HwDll[pCh->nBId];
    PCALL_OP p = &pCh->CallOp;
    PSS1_OP  pSS1 = &pCh->Ss1Op;
    //modify by lgr for sc-477空闲时接收DTMF
    EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);
    ClearRxDtmfBuf(pCh);

    p->nTxCallerIdPos = 0;

    if (bFirstTime) //add by wangjiang for cPCI 2003.4.23
    {    //add by wangjiang for cPCI 2003.4.23
        p->ucRcvPhoNumHoldup = SS1Cfg.ucEnPhoNumHoldup; //appended by cxg for looptest, 2002.08.27
        p->bAutoSendKB = SS1Cfg.bAutoSendKB;


        p->nTxCallerIdLen = 0;

        for (int k = 0; k < (int)strlen(SS1Cfg.szTxCallerIdPcm[pAppCh[pCh->nAppCh].nLogicPcm]); k++)
        {
            switch (SS1Cfg.szTxCallerIdPcm[pAppCh[pCh->nAppCh].nLogicPcm][k])
            {
            case '1': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 1; break;
            case '2': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 2; break;
            case '3': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 3; break;
            case '4': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 4; break;
            case '5': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 5; break;
            case '6': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 6; break;
            case '7': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 7; break;
            case '8': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 8; break;
            case '9': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 9; break;
            case '0': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 10; break;
            }
        }

        switch (p->nAutoCallType = fpHw->HwGetPcmChCallType(pCh->nBId, pCh->nBCh))
        {
        case SS1_AUTOCALL_DISABLE:
        case SS1_AUTOCALL_IN:
            p->btSigKD = 0;
            p->btSigKA = 0;
            p->btSigKB = SS1Cfg.btSigKB;
            break;
        case SS1_AUTOCALL_OUT:
            p->btSigKD = SS1Cfg.btSigKD;
            p->btSigKA = SS1Cfg.btSigKA;
            p->btSigKB = 0;
            break;
        }
    }

    p->nBlockingReason = BLOCKBY_NULL;

    p->wAutoDialFailReason = ATDL_NULL;

    if (SS1Cfg.wPcmSyncMask == 0)   //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15
        p->wCallStep = S_CALL_SS1WaitIdleCAS; //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15
    else          //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15
        p->wCallStep = S_CALL_UNAVAILABLE;  //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15

    // add by JK Shi for 输出SS1日志文件
    //masked by lgr for ss1日志文件
// if (bSs1Output)
//  lpSs1LogFile=fopen("Ss1Output.log", "aw");

    //add by JK for 1#信令接续中支持发送cas信号, begin
    pCh->nSS1SendCASFlag = 0;

    //add by JK for 1#信令接续中支持发送cas信号, end

}



// *START*  appended by cxg for event-driving mode, 2002.04.29
void Ss1OnClear(PCH_INFO pCh)
{
    PCALL_OP p = &pCh->CallOp;

    SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE);   //停止接收前向R2

    if (pCh->bEnOpTA)
    {
        ClearToneAnalyzeResult(pCh);
        CloseToneAnalyze(pCh, NULL);
    }

    pCh->bEnAMDHandler = FALSE; //Add by pgy for SC-190 Close AMD Handler,2008/08/27

    if (Cfg.bAutoClearCallerIdBufOnHangup)
    {
        ClearCallerId(pCh);
        ClearCallerIdEx(pCh);
    }

    TxDtmfHandler(pCh, E_APP_STOPTXDTMF);

    if (pCh->TxDtmfOp.ucSetRxDtmfOff)
    {
        pCh->TxDtmfOp.ucSetRxDtmfOff = 0;
    }

    CancelWaitDtmf(pCh);

    //begin modify by lgr for sc-477空闲时接收DTMF

    if (!pCh->ucAlwaysRxDtmf)
        EnableRxDtmf(pCh, FALSE); //通话结束，关闭DTMF字符接收器

    //end modify by lgr for sc-477空闲时接收DTMF
    ClearRxDtmfBuf(pCh);

    if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, FALSE);

    p->wAutoDialFailReason = ATDL_NULL;
}

void SS1_OnSysCmd(PCH_INFO pCh, UCHAR ucCmd, PUCHAR pucData)
{
    PSS1_OP  pSs1Op  = &pCh->Ss1Op;
    PCALL_OP pCallOp = &pCh->CallOp;

    switch (ucCmd)
    {
    case SYS_SS1_ENDOFSENDR2: //SS1消息
        SS1CallProc(pCh, E_SS1_ENDOFSENDR2);
        break;

    case SYS_SS1_R2FOUND:
		//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		/*
        //begin added by lgr for R2 write log 2007.11.22
        if (bSs1Output)
            Ss1PrintLog(pCh->nAppCh , pucData[0], 1, 0) ;
        //end added by lgr for R2 write log 2007.11.22
		*/
		//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		if(DbgLog.nSs1LogEnable)
			Ss1PrintMsg(pCh->nAppCh , pucData[0], 1,0);
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        pSs1Op->btRxR2 = pucData[0];

        if (NO_EVENT != nEventWorkMode) //added by xxb,for 事件驱动,2004.05.14
        {
            EventFilter(E_RCV_R2, pCh->nAppCh, pSs1Op->btRxR2);
        }

        if (pCallOp->nAutoCallType != SS1_AUTOCALL_DISABLE)
        {
            SS1CallProc(pCh, E_SS1_RCVR2);
            SS1_SendMFCHandler(pCh, E_SS1_RCVR2);
        }

        // 将收到的R2接续信息存入RxCallerIdExBuf缓冲区
        if (SS1Cfg.bMfcR2ToRxCallerIdBuf && pCallOp->nRxCallerIdLenEx < RxCallerIdExBUFSIZE)
        {
            pCallOp->szRxCallerIdExBuf[pCallOp->nRxCallerIdLenEx++] = pSs1Op->btRxR2;

            if (NO_EVENT != nEventWorkMode)
                EventFilter(E_CHG_CIDExBuf, pCh->nAppCh, pCallOp->nRxCallerIdLenEx);
        }

        break;

    case SYS_SS1_R2DISAPPEAR:
        pSs1Op->btRxR2 = 0;
        //begin added by lgr for 070108-new-上海梁江－要求SS1信令在4730驱动提供R2消失时事件返回 2007.6.7

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_RCV_R2, pCh->nAppCh, pSs1Op->btRxR2);
        }

        //end added by lgr for 070108-new-上海梁江－要求SS1信令在4730驱动提供R2消失时事件返回 2007.6.7
        if (pCallOp->nAutoCallType != SS1_AUTOCALL_DISABLE)
        {
            SS1CallProc(pCh, E_SS1_RCVR2STOP);
            SS1_SendMFCHandler(pCh, E_SS1_RCVR2STOP);
        }

        // 将收到的R2接续信息存入RxCallerIdExBuf缓冲区
        if (SS1Cfg.bMfcR2ToRxCallerIdBuf && pCallOp->nRxCallerIdLenEx < RxCallerIdExBUFSIZE)
        {
            pCallOp->szRxCallerIdExBuf[pCallOp->nRxCallerIdLenEx++] = pSs1Op->btRxR2;

            if (NO_EVENT != nEventWorkMode)
                EventFilter(E_CHG_CIDExBuf, pCh->nAppCh, pCallOp->nRxCallerIdLenEx);
        }

        break;

        // CAS信令值高4位比特为0，低4位比特包含ABCD信令，与ABCD信令对应关系为：
        //  bit3 bit2 bit1 bit0
        //  A  B  C  D
    case SYS_SS1_CAS:
        pSs1Op->btRxCAS = pucData[0];
		//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		/*
        //// add by JK Shi for 输出SS1日志文件
        if (bSs1Output)
            Ss1PrintLog(pCh->nAppCh, pucData[0], 1, 1) ;
		*/
		 //+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		 if(DbgLog.nSs1LogEnable)
			Ss1PrintMsg(pCh->nAppCh,pucData[0],1,1) ;
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

        if (pCallOp->nAutoCallType != SS1_AUTOCALL_DISABLE)
        {
            if (SS1Cfg.nSs1ProtocolType != 2)
            {

                switch ((pSs1Op->btRxCAS >> 2)&0x03)
                {
                case 0: SS1CallProc(pCh, E_SS1_CAS00); break;
                case 1: SS1CallProc(pCh, E_SS1_CAS01); break;
                case 2: SS1CallProc(pCh, E_SS1_CAS10); break;
                case 3: SS1CallProc(pCh, E_SS1_CAS11); break;
                }

            }
            else   //add by JK for 支持ASB, begin
            {
                switch (pSs1Op->btRxCAS)
                {
                case 0: SS1CallProc(pCh, E_ASB_CAS0); break;
                case 1: SS1CallProc(pCh, E_ASB_CAS1); break;
                case 2: SS1CallProc(pCh, E_ASB_CAS2); break;
                case 3: SS1CallProc(pCh, E_ASB_CAS3); break;

                case 4: SS1CallProc(pCh, E_ASB_CAS4); break;
                case 5: SS1CallProc(pCh, E_ASB_CAS5); break;
                case 6: SS1CallProc(pCh, E_ASB_CAS6); break;
                case 7: SS1CallProc(pCh, E_ASB_CAS7); break;

                case 8: SS1CallProc(pCh, E_ASB_CAS8); break;
                case 9: SS1CallProc(pCh, E_ASB_CAS9); break;
                case 10: SS1CallProc(pCh, E_ASB_CASa); break;
                case 11: SS1CallProc(pCh, E_ASB_CASb); break;

                case 12: SS1CallProc(pCh, E_ASB_CASc); break;
                case 13: SS1CallProc(pCh, E_ASB_CASd); break;
                case 14: SS1CallProc(pCh, E_ASB_CASe); break;
                case 15: SS1CallProc(pCh, E_ASB_CASf); break;

                }
            }    //add by JK for 支持ASB, end
        }

        if (NO_EVENT != nEventWorkMode) //added by xxb,for 事件驱动,2004.05.14
        {
            EventFilter(E_RCV_CAS, pCh->nAppCh, pSs1Op->btRxCAS);
        }

        break;
    }
}


//NOTE:
// This function is executed every Cfg.nSysIntTime
void SS1_SendMFCHandler(PCH_INFO pCh, int nEvent)
{
    PSS1_OP  pSs1Op  = &pCh->Ss1Op;
    PCALL_OP pCallOp = &pCh->CallOp;

    switch (nEvent)
    {
    case E_SS1_STARTSENDMFC:

        if (pSs1Op->nSendMfcStep == S_SENDMFC_IDLE)
        {
            pSs1Op->dwTmtCnt = 0;
            pSs1Op->nSendMfcStep = S_SENDMFC_WAIT_BWD_A;
        }

        break;

    case E_SS1_STOPSENDMFC:

        if (pSs1Op->nSendMfcStep != S_SENDMFC_IDLE)
        {
            StopSendR2(pCh);
            pSs1Op->nSendMfcStep = S_SENDMFC_IDLE;
        }

        break;

    case E_SS1_RCVR2:

        if (pSs1Op->nSendMfcStep == S_SENDMFC_WAIT_BWD_A)
        {
            StopSendR2(pCh);
            pSs1Op->btSendMfcResult = pSs1Op->btRxR2;
            pSs1Op->dwTmtCnt = 0;
            pSs1Op->nSendMfcStep = S_SENDMFC_WAIT_BWD_A_STOP;
        }

        break;

    case E_SS1_RCVR2STOP:

        if (pSs1Op->nSendMfcStep == S_SENDMFC_WAIT_BWD_A_STOP)
        {
            pSs1Op->nSendMfcStep = S_SENDMFC_IDLE;
            SS1CallProc(pCh, E_SS1_MFC4DONE); //完成MFC字符发送，通知呼叫接续模块
        }

        break;

    case E_TIMER_8MS:

        switch (pSs1Op->nSendMfcStep)
        {
        case S_SENDMFC_WAIT_BWD_A:

            if (++pSs1Op->dwTmtCnt > (pSs1Op->bIsSendingKD ? SS1Cfg.dwMaxWaitKBTime : SS1Cfg.dwMaxWaitMfcTime))    //appended by cxg,2002.10.23
            {
                StopSendR2(pCh);

                SS1CallProc(pCh, E_SS1_NOBWD); // 等待后向信号超时：通知接续模块
                pSs1Op->nSendMfcStep = S_SENDMFC_IDLE;
            }

            break;

        case S_SENDMFC_WAIT_BWD_A_STOP:

            if (++pSs1Op->dwTmtCnt > SS1Cfg.dwMaxWaitMfcTime)     //appended by cxg,2002.10.23
            {
                SS1CallProc(pCh, E_SS1_NOBWDSTOP); // 等待后向信号停发超时：通知接续模块
                pSs1Op->nSendMfcStep = S_SENDMFC_IDLE;
            }

            break;
        }

        break;
    }
}


#ifdef SHP_A3_TRACE
//void DVShowSS1ChCallProcError(PCH_INFO pCh, int nEvent)
#define DVShowSS1ChCallProcError(pCh, nEvent) \
    { \
        wsprintf(szDVStr, \
                 "<SSM@SS1CallProc> ERROR on Ch=%d: rcv E=%s when S=%s", \
                 pCh->nAppCh, \
                 EvntToS(nEvent, szDVStr0), \
                 ChStateToS((int)pCh->CallOp.wCallStep, szDVStr1)); \
        OutputDbgviewMsg(pCh->nAppCh, szDVStr); \
    } //modified by xxh for write api to log, 2006.12.14
#else
#define DVShowSS1ChCallProcError(pCh, nEvent) {}
#endif

#ifdef SHP_A3_TRACE
//void DVShowSS1ChCallProc(PCH_INFO pCh, int nEvent, int nPara)
#define DVShowSS1ChCallProc(pCh, nEvent, nPara) \
    { \
        wsprintf(szDVStr, \
                 "<SSM@SS1CallProc> on Ch=%d: rcv E=%s when S=%s, Para=%d", \
                 pCh->nAppCh, \
                 EvntToS((nEvent), szDVStr0), \
                 ChStateToS((int)(pCh)->CallOp.wCallStep, szDVStr1), \
                 (nPara)); \
        OutputDbgviewMsg(pCh->nAppCh, szDVStr); \
    } //modified by xxh for write api to log, 2006.12.14
#else
#define DVShowSS1ChCallProc(pCh, nEvent, nPara) {}
#endif

//***************************************************************************
//本模块处理下列事件：
// E_APP_PICKUP,    // 应用程序：    摘机命令

// E_TIMER_8MS,     // 定时器：      8毫秒事件
//NOTE:
// 1. This function must be executed every Cfg.nSysIntTime ms
//***************************************************************************
BOOL SS1CallProc(PCH_INFO pCh, int nEvent)
{
    BOOL  bResult;

	//SC-2630 监控卡屏蔽接续过程
	if (Board[pCh->nBId].bRunAsSpy)
	{
		return TRUE;
	}
	//SC-2630 监控卡屏蔽接续过程

    switch (SS1Cfg.nSs1ProtocolType)
    {
    case  0:      //执行原来的SS1处理模块
        bResult = SS1CallProc_Org(pCh, nEvent);
        break;
    case 1:       //执行LineSide-Protocol处理模块
	case 3:		  //执行LineSide-OPS-FX 处理模块 //added by gaoliang for SC-3208 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
        bResult = SS1CallProc_LS(pCh, nEvent);
        break;

        //add by JK for 支持ASB, begin
    case 2:       //执行ASB处理模块
        bResult = SS1CallProc_ASB(pCh, nEvent);
        break;
        //add by JK for 支持ASB, end

	//add by JK for sc-3686 支持vps
	case 4:	
		bResult = SS1CallProc_VPS(pCh, nEvent);
		break;
		
	//add by fangbo for OS-9275, 2016-12-14
	case HOTLINE_PROTOCOLTYPE:
		bResult = SS1CallProc_HotLine(pCh, nEvent);
		break;

    default :      //执行原来的SS1处理模块
        bResult = SS1CallProc_Org(pCh, nEvent);
        break;
    };

    return bResult;
}


//begin added by lgr for sc-533 support lineside flash
BOOL Ss1Flash(PCH_INFO pCh, int nTime)
{
    BOOL  bResult;

//    if (SS1Cfg.nSs1ProtocolType != 1 
//		&& SS1Cfg.nSs1ProtocolType != 3)//added by gaoliang for SC-3208 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21

	if ( SS1Cfg.nSs1ProtocolType == 0 ||
		 SS1Cfg.nSs1ProtocolType == 2 )
    {
        return FALSE;
    }

    SS1Cfg.nFlashTime = nTime / 8;

    EnterCriticalSection(&csThreadLock);
    bResult = SS1CallProc(pCh, E_APP_FLASH);
    LeaveCriticalSection(&csThreadLock);
    return bResult;
}

//end added by lgr for sc-533 support lineside flash

BOOL Ss1Pickup(PCH_INFO pCh)
{
    BOOL  bResult;

    EnterCriticalSection(&csThreadLock);
    bResult = SS1CallProc(pCh, E_APP_PICKUP);
    LeaveCriticalSection(&csThreadLock);
    return bResult;
}

BOOL SS1Hangup(PCH_INFO pCh)
{
    BOOL  bResult;

    EnterCriticalSection(&csThreadLock);
    bResult = SS1CallProc(pCh, E_APP_HANGUP);
    LeaveCriticalSection(&csThreadLock);

    //add by JK for 1#信令接续中支持发送cas信号, begin
    pCh->nSS1SendCASFlag = 0;
    //add by JK for 1#信令接续中支持发送cas信号, end

    return bResult;
}


//PARAMETERS:
// bEnAutoCall： 自动接续使能标志。=TRUE：允许；=FALSE：禁止
// nDirection:  通道中继方向。=0：入中继；=1：出中继; =2：入中继/出中继
int SS1SetAutoCallDirection(PCH_INFO pCh, BOOL bEnAutoCall, int nDirection)
{
    PCALL_OP p = &pCh->CallOp;
    int   nReturn = 0;

    if (nDirection < 0 || nDirection > 1)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter \"direction=%d\"! ch=%d", nDirection, pCh->nAppCh);
        return -1;
    }
    else if ((p->nAutoCallType == nDirection + 1) && bEnAutoCall)
        return 0;

    EnterCriticalSection(&csThreadLock);

    if (!bEnAutoCall)         p->nAutoCallType = SS1_AUTOCALL_DISABLE;
    else if (nDirection == 0) p->nAutoCallType = SS1_AUTOCALL_IN;
    else if (nDirection == 1) p->nAutoCallType = SS1_AUTOCALL_OUT;

    switch (p->nAutoCallType) // added by xxh for 修改一号信令方向的Bug, 2004.2.23
    {
    case SS1_AUTOCALL_DISABLE:
    case SS1_AUTOCALL_IN:
        p->btSigKD = 0;
        p->btSigKA = 0;
        p->btSigKB = SS1Cfg.btSigKB;
        break;
    case SS1_AUTOCALL_OUT:
        p->btSigKD = SS1Cfg.btSigKD;
        p->btSigKA = SS1Cfg.btSigKA;
        p->btSigKB = 0;
        break;
    }

    LeaveCriticalSection(&csThreadLock);

    return 0;
}


BOOL BlockSs1Ch(int nBId) //add by wangjiang for cPCI 2003.4.23
{
    PBOARD_INFO pB;
    PCH_INFO pCh;
    PCALL_OP p;
    int   i, ch;
    BOOL  bFirstTime; //add by wangjiang for cPCI 2003.4.23

    bFirstTime = (nBId == -1) ? TRUE : FALSE; //add by wangjiang for cPCI 2003.4.23

    EnterCriticalSection(&csThreadLock);

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        pB = &Board[i];

        if (bFirstTime && (pB->nState != BS_USABLE)) //add by wangjiang for cPCI 2003.4.23---begin
            continue;

        if (!bFirstTime && (i != nBId))
            continue;

        for (ch = 0; ch < pB->nMaxBoardCh; ch++)
        {
            pCh = &pB->pCh[ch];
            p   = &pCh->CallOp;

            if (pCh->nHwChType != SS1_CH) continue;

            StopSendR2(pCh);

            switch (p->nAutoCallType)
            {
            case SS1_AUTOCALL_IN:

                if (SS1Cfg.bIsBlockSS1In)  //add by wangjiang 2002.7.22
                    SendCAS(pCh, SS1Cfg.back_abcd_blocking);

                break;

            case SS1_AUTOCALL_OUT:
                SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);

                break;

            case SS1_AUTOCALL_DISABLE:
                break;
            }
        }
    }

    LeaveCriticalSection(&csThreadLock);

    return TRUE;
}

int SS1SearchIdleCallOutCh(WORD wPcm)
{
    PCH_INFO pCh;
    PCALL_OP p;
    int  i, ch,nResult = -1;
	int nPcm = wPcm;

	EnterCriticalSection(&csThreadLock);
	if (Board[1].nState != BS_USABLE)
	{
		LeaveCriticalSection(&csThreadLock);
		return -1;
	}
	if (!ValidatePcmNo(nPcm))
	{
		LeaveCriticalSection(&csThreadLock);
		return -1;
	}

	for (i = 0; i < 32; i++)
    {
       // pCh = &Board[i].pCh[ch];
		ch = PcmInfo[nPcm].nBCh[i];
		pCh = &Board[1].pCh[ch];
        p = &pCh->CallOp;
		if (pCh->nHwChType != SS1_CH) continue;
		if (!ValidateAppCh(pCh->nAppCh)) continue;//modified by jyp for sc-1192, 返回-1,2008-8-4
		/*  add by gb 问题单号：OS-6848  SS1 双向呼叫*/
		if (/*p->nAutoCallType == SS1_AUTOCALL_OUT && */ p->wCallStep == S_CALL_STANDBY)
		{
			SS1CallProc(pCh, E_APP_CHRESERVE);
			LeaveCriticalSection(&csThreadLock);
			return pCh->nAppCh;
		}
    }

    LeaveCriticalSection(&csThreadLock);


    return -1;
}

int SS1SearchIdleCallOutChInRange(int nchFrom,int nchTo)
{
	PCH_INFO pCh;
    PCALL_OP p;
    int  i, ch, nResult = -1;

	nchFrom -= Board[0].nMaxBoardCh;
	nchTo -= Board[0].nMaxBoardCh;
	//参数检查
	if (nchFrom <0 || nchTo < 0 || nchFrom > nchTo)
	{
		return -1;
	}

	if (nchTo > Board[1].nMaxBoardCh)
	{
		nchTo = Board[1].nMaxBoardCh;
	}

	
    EnterCriticalSection(&csThreadLock);

	if (Board[1].nState != BS_USABLE) 
	{
		LeaveCriticalSection(&csThreadLock);
		return -1;//数字网关直接从board=1开始查找;
	}

    for (ch = nchFrom; ch <= nchTo; ch++)
    {
        pCh = &Board[1].pCh[ch];
		p = &pCh->CallOp;
		if (pCh->nHwChType != SS1_CH) continue;
		if (!ValidateAppCh(pCh->nAppCh)) continue;//modified by jyp for sc-1192, 返回-1,2008-8-4
		/*  add by gb 问题单号：OS-6848  SS1 双向呼叫*/
		if (/*p->nAutoCallType == SS1_AUTOCALL_OUT && */ p->wCallStep == S_CALL_STANDBY)
        {
           SS1CallProc(pCh, E_APP_CHRESERVE);
           LeaveCriticalSection(&csThreadLock);
           return pCh->nAppCh;
        }
    }
    LeaveCriticalSection(&csThreadLock);
    return -1;
}


BOOL Ss1QueryOpAutoDial(PCH_INFO pCh)
{
    if (pCh->CallOp.nAutoCallType != SS1_AUTOCALL_OUT)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return FALSE;
    }

    return TRUE;
}


int SS1AutoDial(PCH_INFO pCh, LPCSTR szPhoNum)
{
    BOOL  bResult;
    int   i;
    int   nPhoNumLen = strlen(szPhoNum);
    PCALL_OP p = &pCh->CallOp;

    EnterCriticalSection(&csThreadLock);

    //检查及转换被叫号码
    p->nTxPhoNumLen = 0;

    for (i = 0; i < nPhoNumLen; i++)
    {
        switch (szPhoNum[i])
        {
        case '1': p->szAutoDialBuf[p->nTxPhoNumLen++] = 1; break;
        case '2': p->szAutoDialBuf[p->nTxPhoNumLen++] = 2; break;
        case '3': p->szAutoDialBuf[p->nTxPhoNumLen++] = 3; break;
        case '4': p->szAutoDialBuf[p->nTxPhoNumLen++] = 4; break;
        case '5': p->szAutoDialBuf[p->nTxPhoNumLen++] = 5; break;
        case '6': p->szAutoDialBuf[p->nTxPhoNumLen++] = 6; break;
        case '7': p->szAutoDialBuf[p->nTxPhoNumLen++] = 7; break;
        case '8': p->szAutoDialBuf[p->nTxPhoNumLen++] = 8; break;
        case '9': p->szAutoDialBuf[p->nTxPhoNumLen++] = 9; break;
        case '0': p->szAutoDialBuf[p->nTxPhoNumLen++] = 10; break;
        case 'B': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xb; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'C': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xc; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'D': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xd; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'E': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xe; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'F': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xf; break; //add by wangjiang 2003.7.18 for 北京办事处
        }
    }

    if (p->nTxPhoNumLen == 0)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameters: PhoNumLen=%d", nPhoNumLen);
        LeaveCriticalSection(&csThreadLock);
        return -1;
    }

    bResult = SS1CallProc(pCh, E_APP_AUTODIAL);

    LeaveCriticalSection(&csThreadLock);
    return bResult ? 0 : -1;
}
// +++start+++ added by yy for SC-5215, 2010.08.24
int SS1SetMaxWaitAutoDialAnswerTime(PCH_INFO pCh, int nSeconds)
{
	PCALL_OP p = &pCh->CallOp;
	p->nMaxWaitAutoDialAnswerTime = nSeconds * 1000 / Cfg.nSysIntTime;
	return 0;
}

BOOL SS1SetKB(PCH_INFO pCh, BYTE btSigKB)
{
    BOOL  bResult;

    if (btSigKB < 1 || btSigKB > 9)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"KB=%hu\"", btSigKB);
        return FALSE;
    }

    EnterCriticalSection(&csThreadLock);

    pCh->CallOp.btSigKB = btSigKB;
    bResult = SS1CallProc(pCh, E_APP_SETKB);

    LeaveCriticalSection(&csThreadLock);
    return bResult;
}

BOOL SS1AppendPhoNum(PCH_INFO pCh, LPCSTR szPhoNum)
{
    BOOL  bResult;
    int   i;
    int   nPhoNumLen = strlen(szPhoNum);
    PCALL_OP p = &pCh->CallOp;

    EnterCriticalSection(&csThreadLock);

    for (i = 0; i < nPhoNumLen; i++)
    {
        if (p->nTxPhoNumLen == AutoDialBUFSIZE)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Invalid parameters: PhoNumLen=%d", nPhoNumLen);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

            //appended by cxg,2002.08.14
#endif
            LeaveCriticalSection(&csThreadLock);

            return FALSE;
        }

        switch (szPhoNum[i])
        {
        case '1': p->szAutoDialBuf[p->nTxPhoNumLen++] = 1; break;
        case '2': p->szAutoDialBuf[p->nTxPhoNumLen++] = 2; break;
        case '3': p->szAutoDialBuf[p->nTxPhoNumLen++] = 3; break;
        case '4': p->szAutoDialBuf[p->nTxPhoNumLen++] = 4; break;
        case '5': p->szAutoDialBuf[p->nTxPhoNumLen++] = 5; break;
        case '6': p->szAutoDialBuf[p->nTxPhoNumLen++] = 6; break;
        case '7': p->szAutoDialBuf[p->nTxPhoNumLen++] = 7; break;
        case '8': p->szAutoDialBuf[p->nTxPhoNumLen++] = 8; break;
        case '9': p->szAutoDialBuf[p->nTxPhoNumLen++] = 9; break;
        case '0': p->szAutoDialBuf[p->nTxPhoNumLen++] = 10; break;
        case 'B': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xb; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'C': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xc; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'D': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xd; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'E': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xe; break; //add by wangjiang 2003.7.18 for 北京办事处
        case 'F': p->szAutoDialBuf[p->nTxPhoNumLen++] = 0xf; break; //add by wangjiang 2003.7.18 for 北京办事处
        }
    }

    bResult = SS1CallProc(pCh, E_APP_APPENDPHONUM);

    LeaveCriticalSection(&csThreadLock);
#ifdef SHP_A3_TRACE

    if (!bResult && Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

    //appended by cxg,2002.08.14
#endif
    return bResult;
}

BOOL SS1TxDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen)
{
    PCALL_OP p = &pCh->CallOp;

    switch (p->nAutoCallType)
    {
    case SS1_AUTOCALL_IN:
    case SS1_AUTOCALL_OUT:

        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
        case S_CALL_PENDING:
            break;

        default:
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "operation not open! \"ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return FALSE;
        }

        break;

    case SS1_AUTOCALL_DISABLE:
    default:
        break;
    }

    for (int k = 0; k < nLen; k++)
    {
        if (pszDtmf[k] >= '0' && pszDtmf[k] <= '9') // 0-9
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else if (pszDtmf[k] >= 'A' && pszDtmf[k] <= 'D') // A-D
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else if (pszDtmf[k] >= 'a' && pszDtmf[k] <= 'd') // a-d
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else if (pszDtmf[k] == '*' || pszDtmf[k] == '#')
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else
            WriteTxDtmfBufChar(pCh, ',');
    }

    return TRUE;
}


int SS1SetTxCallerId(PCH_INFO pCh, LPCSTR pszTxCallerId)
{
    PCALL_OP p = &pCh->CallOp;
    int k, nResult = strlen(pszTxCallerId);

    p->nTxCallerIdLen = 0;

    for (k = 0; k < nResult; k++)
    {
        switch (pszTxCallerId[k])
        {
        case '1': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 1; break;
        case '2': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 2; break;
        case '3': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 3; break;
        case '4': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 4; break;
        case '5': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 5; break;
        case '6': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 6; break;
        case '7': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 7; break;
        case '8': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 8; break;
        case '9': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 9; break;
        case '0': p->szTxCallerIdBuf[p->nTxCallerIdLen++] = 10; break;
        }
    }

    //+++start+++ added by yjl for SC-1565,2008.9.4
    if (p->nTxCallerIdLen > TxCallerIdBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: length of caller-ID out of range! Cicindex=%u", pCh->wCicIndex);
        return -1;
    }

    //+++ end +++ added by yjl for SC-1565,2008.9.4

    return p->nTxCallerIdLen;
}

int SS1GetTxCallerId(PCH_INFO pCh, LPSTR pszTxCallerId)
{
    PCALL_OP p = &pCh->CallOp;
    int k;

    for (k = 0; k < p->nTxCallerIdLen; k++)
        pszTxCallerId[k] = (p->szTxCallerIdBuf[k] >= 10) ? 0x30 : 0x30 + p->szTxCallerIdBuf[k];

    pszTxCallerId[k] = '\0';

    return p->nTxCallerIdLen;
}





//PARAMETERS:
// pnDirection: 返回通道中继方向。=0：入中继；=1：出中继; =2：入中继/出中继
//RETURN:
// -1： 调用失败
// 0:  禁止自动接续。
// 1：  允许自动接续
int SS1GetAutoCallDirection(PCH_INFO pCh, int* pnDirection)
{
    PCALL_OP p = &pCh->CallOp;

    int nBId = pCh->nBId;  // add by Jk Shi for SpyMode 2003.10.9, CH State is identify(SSxSpy)

    if (Board[nBId].bRunAsSpy) // add by Jk Shi for SpyMode 2003.10.9, CH State is identify(SSxSpy)
    {
        *pnDirection = 3;
        return 0;
    }

    switch (p->nAutoCallType)
    {
    case SS1_AUTOCALL_DISABLE:
        *pnDirection = -1;//added by xxb, 2004.02.06
        return 0;
    case SS1_AUTOCALL_IN:
        *pnDirection = 0;
        return 1;
    case SS1_AUTOCALL_OUT:
        *pnDirection = 1;
        return 1;
    }

    return 0;
}


BOOL QueryOpSS1(PCH_INFO pCh, BOOL bShowErrMsg)
{
    PSS1_OP p = &pCh->Ss1Op;

    if (!p->bEnHwOpSS1 && bShowErrMsg)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    }

    return p->bEnHwOpSS1;
}

BOOL QueryOpSS1BasicFunc(PCH_INFO pCh)
{
    PSS1_OP p = &pCh->Ss1Op;

    int nDirection, nResult;

    if ((nResult = SS1GetAutoCallDirection(pCh, &nDirection)) == 0) return TRUE;

    //add by JK for 1#信令接续中支持发送cas信号, begin
    if (pCh->nSS1SendCASFlag ==  1)  return TRUE;

    //add by JK for 1#信令接续中支持发送cas信号, end

    wErrorCode = C_ERROR_OP_UNOPENED;

    wsprintf(szSsmErrMsg, "Basic SS1 Function unopen! \"Ch=%d\"", pCh->nAppCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return FALSE;
}

void StartSendFwdMfc(PCH_INFO pCh, BYTE btMfc, BOOL bIsSendingKD)
{
    PSS1_OP p = &pCh->Ss1Op;

    SendR2(pCh, R2_MODE_FORWARD, btMfc, 0xffffffff);
    p->bIsSendingKD = bIsSendingKD;
    SS1_SendMFCHandler(pCh, E_SS1_STARTSENDMFC);
}

void StopSendFwdMfc(PCH_INFO pCh)
{
    SS1_SendMFCHandler(pCh, E_SS1_STOPSENDMFC);
}

//RETURN:
// MFC_WORKING: sending
// MFC_TIMEOUT1: time out occured when waiting for the backward A signal
// MFC_TIMEOUT2: time out occured when waiting for stop of the backward A signal
// 1~15:   backward R2 signal(A or KB)
BYTE ChkSendFwdMfc(PCH_INFO pCh)
{
    PSS1_OP p = &pCh->Ss1Op;

    if (p->nSendMfcStep == S_SENDMFC_IDLE)
        return p->btSendMfcResult;

    return MFC_WORKING;
}


//****************************************************************************
//输入参数：btCas： CAS信令值，高4位比特为0，低4位比特包含ABCD信令，与ABCD信令对应关系为：
//     bit3 bit2 bit1 bit0
//     A  B  C  D
//****************************************************************************
void SendCAS(PCH_INFO pCh, BYTE btCas)
{
    PSS1_OP p = &pCh->Ss1Op;
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
    // add by JK Shi for 输出SS1日志文件
    if (bSs1Output)
        Ss1PrintLog(pCh->nAppCh , btCas, 0, 1) ;
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if(DbgLog.nSs1LogEnable)
		Ss1PrintMsg(pCh->nAppCh , btCas, 0,1) ;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    p->btTxCAS = btCas;

    HwSendMsgToSys(DLLCMD_SENDCAS,
                   pCh->nBId,
                   pCh->nBCh,
                   sizeof(UCHAR),
                   &btCas,
                   NULL);
}

//****************************************************************************
//函数返回：CAS信令值，高4位比特为0，低4位比特包含ABCD信令，与ABCD信令对应关系为：
//   bit3 bit2 bit1 bit0
//   A  B  C  D
//****************************************************************************
BYTE GetCAS(PCH_INFO pCh)
{
    PSS1_OP p = &pCh->Ss1Op;

    return p->btRxCAS;
}

//****************************************************************************
//输入参数：
// nMode： 接收R2信号的模式
//    0=R2_MODE_BACKWARD： 接收后向R2信号
//    1=R2_MODE_FORWARD：  接收前向R2信号
// bEnable：是否允许接收R2信号
//    =TRUE：允许
//    =FALSE：不允许
//功能描述：设置接收R2信号的模式
//****************************************************************************
BOOL SetRxR2Mode(PCH_INFO pCh, int nMode, BOOL bEnable)
{
    UCHAR ucData[2];
    PSS1_OP p = &pCh->Ss1Op;

    p->nRxR2Mode = nMode;
    p->bEnRxR2 = bEnable;

    ucData[0] = (UCHAR) nMode;
    ucData[1] = (UCHAR) bEnable;
    return HwSendMsgToSys(DLLCMD_SETRXR2MODE,
                          pCh->nBId,
                          pCh->nBCh,
                          2,
                          ucData,
                          NULL);
}

//****************************************************************************
//函数返回：R2信号值。
//   0：  线路上没有R2信号；
//   1~15： 收到的R2信号，前向R2信号范围为1~15，后向R2信号范围为1~6
//****************************************************************************
BYTE GetR2(PCH_INFO pCh)
{
    PSS1_OP p = &pCh->Ss1Op;

    //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    //if (p->btRxR2 != 0)
    //{
    // char xx[0x100];
    // sprintf(xx, "CH%d GET_R2 %d\n", pCh->nBCh, p->btRxR2);
    // OutputDebugString(xx);
    //}
    //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30

    return p->btRxR2;
}

//****************************************************************************
//输入参数：
// nMode： 发送R2信号的模式
//    0=R2_MODE_BACKWARD： 发送后向R2信号
//    1=R2_MODE_FORWARD：  发送前向R2信号
// btR2： R2信号编码，前向R2信号取值范围为1~15，后向R2信号取值范围为1~6,0表示
//   停止发送。
// dwKeepTime: 信号保持时间(8ms的次数)。当SYS发送R2信号超过本参数
//    指定时间时自动停止
//功能描述： 启动发送R2信号的操作。
//****************************************************************************
BOOL SendR2(PCH_INFO pCh, int nMode, BYTE btR2, DWORD dwKeepTime)
{
    FIFOMSGITEM  Item;
    PSS1_OP   p = &pCh->Ss1Op;
    PBOARD_INFO pB = &Board[pCh->nBId];

    p->nTxR2Mode = nMode;
    p->btTxR2 = btR2;

    //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    //char xx[0x100];
    //sprintf(xx, "CH%d PUT_R2 %d\n", pCh->nBCh, p->btTxR2);
    //OutputDebugString(xx);
    //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
    //begin added by lgr for R2 write log 2007.11.22
    if (bSs1Output)
        Ss1PrintLog(pCh->nAppCh , btR2, 0, 0) ;
    //end added by lgr for R2 write log 2007.11.22
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if(DbgLog.nSs1LogEnable)
		Ss1PrintMsg(pCh->nAppCh , btR2, 0,0) ;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    Item.Head.wDataLen = sizeof(UCHAR) * 2 + sizeof(DWORD);

    Item.Msg.UC2DW1.uc1 = (UCHAR) nMode;

    Item.Msg.UC2DW1.uc2 = (UCHAR) btR2;

    Item.Msg.UC2DW1.dw  = dwKeepTime;

    return HwSendMsgToSys(DLLCMD_SENDR2,
                          pCh->nBId,
                          pCh->nBCh,
                          Item.Head.wDataLen,
                          Item.Msg.ucN,
                          NULL);
}


//add by wangjiang for cPCI 2003.4.23---begin
void SS1OnStartBoard(int nBId)
{
    int k, ucTs, nEvent;
    WORD w;

    for (k = 0; k < nMaxPcm; k++)
    {
        PPCM_INFO p = &PcmInfo[k];

        if (p->nBId != nBId) continue;


        if (p->nSSx == SSX_SS1)
        {
            w = p->wPcmLinkStatus & SS1Cfg.wPcmSyncMask;

            if (w == 0)
            {
#ifdef _DEBUG
				char s[50];
                wsprintf(s, "<SS1OnStartBoard@Shp_A3>: %d#PCM synchronized", k); //add by wangjiang for 不再输出中文错误信息 2003.9.1
                OutputDebugString(s);
#endif
                nEvent = E_PCM_SYNCOK;

                for (ucTs = 0; ucTs < 32; ucTs++)
                {
                    if (p->nBCh[ucTs] >= 0)
                        SS1CallProc(&(Board[p->nBId].pCh[p->nBCh[ucTs]]), nEvent);
                }
            }
        }
    }
}



//****************************************************************************
//功能描述： 停止发送R2信号的操作。
//****************************************************************************
void StopSendR2(PCH_INFO pCh)
{
    PSS1_OP p = &pCh->Ss1Op;

    p->btTxR2 = 0;
    int bResult = HwSendMsgToSys(DLLCMD_STOPSENDR2,
                                 pCh->nBId,
                                 pCh->nBCh,
                                 0,
                                 NULL,
                                 NULL);
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ SS1 API FUNCTION@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//RETURN:
// -1:  error occured
// 0:  SS1 operatoin is not supported by this channel
// 1:  SS1 operatoin is supported by this channel
int WINAPI SsmQueryOpSS1(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpSS1(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpSS1(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpSS1!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpSS1 = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//****************************************************************************
//输入参数：
// btCas： 发送CAS信令值，高4位比特为0，低4位比特包含ABCD信令：
//    bit3 bit2 bit1 bit0
//    A  B  C  D
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI SsmSendCAS(int ch, BYTE btCas)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSendCAS(%d,%d): ", ch, (int)btCas);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    if (!QueryOpSS1BasicFunc(pCh)) return -1;

    EnterCriticalSection(&csThreadLock);

    SendCAS(pCh, btCas);

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//****************************************************************************
//输入参数：
// btCas： 发送CAS信令值，高4位比特为0，低4位比特包含ABCD信令：
//    bit3 bit2 bit1 bit0
//    A  B  C  D
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI SsmGetSendingCAS(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetSendingCAS(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, FALSE)) return -1;

    int nResult = (int) pCh->Ss1Op.btTxCAS;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetSendingCAS!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetSendingCAS = nResult;
        wsprintf(szDbgApi0, "return=0x%02x", pCh->Ss1Op.btTxCAS);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}

//****************************************************************************
//RETURN:
// -1:  error occured
//  >=0: CAS信令值，高4位比特为0，低4位比特包含ABCD信令：
//   bit3 bit2 bit1 bit0
//   A  B  C  D
//****************************************************************************
int WINAPI SsmGetCAS(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCAS(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    int nResult = (int) GetCAS(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetCAS!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetCAS = nResult;
        wsprintf(szDbgApi0, "return=0x%02x", (BYTE)nResult);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}

//****************************************************************************
//输入参数：
// nMode： 接收R2信号的模式
//   0=R2_MODE_BACKWARD： 接收后向R2信号
//   1=R2_MODE_FORWARD：  接收前向R2信号
// bEnable：是否允许接收R2信号
//    =TRUE：允许
//    =FALSE：不允许
//功能描述：设置接收R2信号的模式
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetRxR2Mode(int ch, int nMode, BOOL bEnable)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRxR2Mode(%d,%d,%d): ", ch, nMode, (int)bEnable);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    if (!QueryOpSS1BasicFunc(pCh)) return -1;

    if (nMode != R2_MODE_BACKWARD && nMode != R2_MODE_FORWARD)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"RcvR2Mode=%d\"", nMode);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    BOOL bResult = SetRxR2Mode(pCh, nMode, bEnable);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return bResult ? 0 : -1;
}

//****************************************************************************
//函数返回：
// -1:  error occured
// 0：  线路上没有R2信号；
// 1~15： 收到的R2信号，前向R2信号范围为1~15，后向R2信号范围为1~6
//****************************************************************************
int WINAPI SsmGetR2(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetR2(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    int nResult = (int) GetR2(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetR2!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetR2 = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//****************************************************************************
//输入参数：
// nMode： 发送R2信号的模式
//    0=R2_MODE_BACKWARD： 发送后向R2信号
//    1=R2_MODE_FORWARD：  发送前向R2信号
// btR2： R2信号编码，前向R2信号取值范围为1~15，后向R2信号取值范围为1~6。
//功能描述：
// 启动发送R2信号的操作。
//函数返回：
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI SsmSendR2(int ch, int nMode, BYTE ucR2)
{
    BOOL bResult;

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSendR2(%d,%d,%d): ", ch,nMode,(int)ucR2);//modified by tlg for Q5314-10 

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    if (!QueryOpSS1BasicFunc(pCh)) return -1;

    if ((nMode == R2_MODE_FORWARD  && ucR2 >= 1 && ucR2 <= 15) ||
            (nMode == R2_MODE_BACKWARD && ucR2 >= 1 && ucR2 <= 6))
    {
        EnterCriticalSection(&csThreadLock);
        bResult = SendR2(pCh, nMode, ucR2, 0xffffffff);
        LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
            else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        }

#endif
        return bResult ? 0 : -1;
    }
    else
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }
}

//****************************************************************************
//输入参数：
// nMode： 发送R2信号的模式
//    0=R2_MODE_BACKWARD： 发送后向R2信号
//    1=R2_MODE_FORWARD：  发送前向R2信号
// ucR2: R2信号编码，前向R2信号取值范围为1~15，后向R2信号取值范围为1~6
// dwKeepTime:  R2信号保持时间
//功能描述：
// 启动发送R2信号的操作。
//函数返回：
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
//begin added by lgr for 070314-new-上海梁江－新增SsmSendR2Ex(ch,ms)函数，达到精确控制发送R2脉冲信号 2007.6.7
int WINAPI SsmSendR2Ex(int ch, int nMode, BYTE ucR2, DWORD dwKeepTime)
{
    BOOL bResult;

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSendR2Ex(%d,%d,%d,%d): ", ch, nMode, (int)ucR2,dwKeepTime);//modified by tlg for Q5314-10

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    if (!QueryOpSS1BasicFunc(pCh)) return -1;

    if ((nMode == R2_MODE_FORWARD  && ucR2 >= 1 && ucR2 <= 15) ||
            (nMode == R2_MODE_BACKWARD && ucR2 >= 1 && ucR2 <= 6))
    {
        DWORD dwKeepTimes = dwKeepTime / 8;  //保持次数＝保持时间除以8毫秒
        EnterCriticalSection(&csThreadLock);
        bResult = SendR2(pCh, nMode, ucR2, dwKeepTimes);
        LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            if (bResult) DVApiShowOK(ch);
            else        DVApiShowError(ch);
        }

#endif
        return bResult ? 0 : -1;
    }
    else
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
}

//end added by lgr for 070314-new-上海梁江－新增SsmSendR2Ex(ch,ms)函数，达到精确控制发送R2脉冲信号 2007.6.7


int WINAPI SsmGetSendingR2(int ch, int* pnMode, BYTE* pbtR2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetSendingR2(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, FALSE)) return -1;

    *pnMode = pCh->Ss1Op.nTxR2Mode;

    *pbtR2 = pCh->Ss1Op.btTxR2;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        DWORD dwResult = (((WORD) * pnMode) << 8) | (*pbtR2);

        if (pCh->dwSsmGetSendingR2 != dwResult)
        {
            pCh->dwSsmGetSendingR2 = dwResult;
            wsprintf(szDbgApi0, "return=OK:  Mode=%d, SendingR2=%d", *pnMode, *pbtR2);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }
    }

#endif
    return 0;
}

//****************************************************************************
//功能描述： 停止发送R2信号的操作。
//函数返回：
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopSendR2(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopSendR2(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    if (!QueryOpSS1BasicFunc(pCh)) return -1;

    EnterCriticalSection(&csThreadLock);

    StopSendR2(pCh);

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//add by JK Shi for LineSide-Protocol, 2004.12.14, begin
BOOL SS1CallProc_Org(PCH_INFO pCh, int nEvent)
{
    PCALL_OP p = &pCh->CallOp;
    PSS1_OP  pSS1;
    BYTE  btAnsCas;
    BOOL  bResult;
    WORD  wRuleIdx;   //Added by yxh for Ss1RcvCtrl, 2003.07.10
    BOOL  bNeedRcvCallerId; //Added by yxh for Ss1RcvCtrl, 2003.07.10

    switch (nEvent)
    {
    case E_TIMER_8MS:    // 定时器：      8毫秒事件
        p->dwTimeCnt++; //added by xxb,for channel talking SsmGetChSatateKeepTime always 0,2004.05.12

        switch (p->wCallStep)
        {
        case S_CALL_WAIT_REMOTE_PICKUP:
// +++start+++ added by yy for SC-5215, 2010.08.24
			if (p->nMaxWaitAutoDialAnswerTime > 0)
			{
				if (p->dwTimeCnt > p->nMaxWaitAutoDialAnswerTime)
				{
					SetAutoDialResult(pCh, DIAL_NOANSWER);
					p->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;
					p->nPendingReason = SS1OUT_NOANSWER;
					Ss1ToStep(pCh, S_CALL_PENDING);
				}
			} 
			else
			{
				if (p->dwTimeCnt > SS1Cfg.wSS1MaxWaitAutoDialAnswerTime)
				{
					SetAutoDialResult(pCh, DIAL_NOANSWER);
					p->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;
					p->nPendingReason = SS1OUT_NOANSWER;
					Ss1ToStep(pCh, S_CALL_PENDING);
				}
			}

            break;

        case S_CALL_PENDING:

            switch (p->nPendingReason)
            {
            case PEND_WaitBckStpMsg: //等候应用程序设置后向KB信号

                if (p->dwTimeCnt > SS1Cfg.dwMaxWaitSetKBTime)
                {
                    p->btSigKB = 4;  //应用程序响应超时，驱动程序自动发送KB=4（机键拥塞或被叫忙）
                    SendR2(pCh, R2_MODE_BACKWARD, p->btSigKB, 0xffffffff);  // 发后向KB
                    Ss1ToStep(pCh, S_CALL_Ss1InWaitKDStop);
                }

                break;
            }

            break;

        case S_CALL_RINGING:

            if (p->dwTimeCnt > 7500L)
            {
                SendCAS(pCh, SS1Cfg.back_abcd_idle);  //后向挂机
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            }

            break;

        case S_CALL_Ss1InWaitPhoNum:

            if (p->dwTimeCnt > SS1Cfg.dwMaxWaitMfcTime)
            {
                SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE); //停止接收前向R2
                SendCAS(pCh, SS1Cfg.back_abcd_idle);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            }

            break;

        case S_CALL_Ss1InWaitFwdStop:  //入中继：等候对方停发

            if (p->dwTimeCnt > SS1Cfg.dwMaxWaitMfcTime)
            {
                StopSendR2(pCh);   //本方停发
                SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE); //停止接收前向R2
                SendCAS(pCh, SS1Cfg.back_abcd_idle);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            }

            break;

        case S_CALL_Ss1InWaitCallerID:    //入中继：接收主叫号码

            if (p->dwTimeCnt > SS1Cfg.dwMaxWaitMfcTime) // 收到主叫挂机信号或超时
            {
                SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE); //停止接收前向R2
                SendCAS(pCh, SS1Cfg.back_abcd_idle);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            }

            break;

        case S_CALL_SS1PhoNumHoldup:    //入中继：

            if (p->dwTimeCnt > (DWORD)SS1Cfg.nA1ToA3pWaitTime)
            {
                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, (DWORD)SS1Cfg.nA3pTime); // 发送A3p信号
                Ss1ToStep(pCh, S_CALL_Ss1InWaitStopSendA3p);
            }

            break;

        case S_CALL_Ss1InWaitKD:    //入中继：接收KD信号

            if (p->dwTimeCnt > SS1Cfg.dwMaxWaitKDTime)
            {
                SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE); //停止接收前向R2
                SendCAS(pCh, SS1Cfg.back_abcd_idle);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            }

            break;

        case S_CALL_Ss1InWaitKDStop:  //入中继：等待主叫方停发KD信号

            //if (p->bToRingingDelayTime)  // added by ouyang for ToRinging,2004.05.09
            {
                p->dwTimeCnt ++;
                if (++p->wDelayTimeCnt > 125) //1s //SS1Cfg.nToRingingDelayTime)
				{
                    Ss1ToStep(pCh, S_CALL_RINGING);
					p->wDelayTimeCnt = 0;
				}
            }
            //else if (p->dwTimeCnt > SS1Cfg.dwMaxWaitMfcTime) // 超时
            //{
            //    StopSendR2(pCh);   //本方停发
            //   SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE); //停止接收前向R2
            //  SendCAS(pCh, SS1Cfg.back_abcd_idle);
            //  Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            //

            break;

        case S_CALL_Ss1OutWaitBwdAck:

            if (p->dwTimeCnt > SS1Cfg.dwMaxWaitOccupyAckTime)
            {
                p->wAutoDialFailReason = ATDL_SS1WaitOccupyAckTimeout; // 失败原因：等待占用应答信号超时
                SetAutoDialResult(pCh, DIAL_NO_DIALTONE);
                p->nPendingReason = SS1OUT_NOBWDACK;
                Ss1ToStep(pCh, S_CALL_PENDING);
            }

            break;

        case S_CALL_SS1WaitIdleCAS:

            if (((pCh->Ss1Op.btRxCAS >> 2)&0x03) == CAS_BWD_IDLE) //added by lgr for 070416-bug-巴西－ss1信令，呼叫测试中发现无法进入空闲 2007.6.7   // 收到后向示闲信号
//   if (pCh->Ss1Op.btRxCAS == SS1Cfg.back_abcd_idle)    //masked by lgr for 070416-bug-巴西－ss1信令，呼叫测试中发现无法进入空闲 2007.6.7   // 收到后向示闲信号
            {
                SendCAS(pCh, SS1Cfg.back_abcd_idle);
                Ss1OnClear(pCh);
                Ss1ToStep(pCh, S_CALL_STANDBY);
            }

            break;
        }// end of switch(p->wCallStep)

        break; // end of case E_TIMER_8MS

    case E_PCM_SYNCOK:   // 事件处理模块：PCM链路同步建立
        if (p->wCallStep != S_CALL_UNAVAILABLE) DVShowSS1ChCallProcError(pCh, nEvent);

        SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);

        Ss1OnClear(pCh);

        Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);

        break;

    case E_PCM_SYNCLOS:   // 事件处理模块：PCM链路同步丢失
        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:     //“空闲”状态
        case S_CALL_LOCKED:      // “呼出锁定”状态
        case S_CALL_RINGING:     //“振铃”状态
        case S_CALL_Ss1InWaitPhoNum:   // “等待接收被叫号码”状态   （No.1信令呼入）
        case S_CALL_Ss1InWaitFwdStop:   // “等待前向停发”状态    （No.1信令呼入）
        case S_CALL_Ss1InWaitCallerID:   // “等待接收CALLERID号码”状态  （No.1信令呼入）
        case S_CALL_Ss1InWaitKD      :   // “等待接收KD信号”状态   （No.1信令呼入）
        case S_CALL_Ss1InWaitKDStop  :   // “等待KD信号停发”状态   （No.1信令呼入）
        case S_CALL_SS1WaitIdleCAS   :   // “等待对端示闲”状态    （No.1信令）
        case S_CALL_SS1PhoNumHoldup  :   // “冗余号码拦截”状态    （No.1信令）
        case S_CALL_Ss1InWaitStopSendA3p:  // “等待停发A3p信号”状态   （No.1信令）
        case S_CALL_UNAVAILABLE:    // “通道不可用”状态

            if (p->wCallStep == S_CALL_UNAVAILABLE) DVShowSS1ChCallProcError(pCh, nEvent);

            Ss1ToStep(pCh, S_CALL_UNAVAILABLE);

            break;

        case S_CALL_PICKUPED:     //“摘机”状态
        case S_CALL_TALKING:     //“通话”状态
        case S_CALL_PENDING:     // “挂起”状态
        case S_CALL_WAIT_REMOTE_PICKUP:   // “等待被叫摘机”状态
        case S_CALL_Ss1OutWaitBwdAck       : // “等待后向占用证实信令”状态  （No.1信令呼出）
        case S_CALL_Ss1OutTxPhoNum         : // “发送被叫号码”状态    （No.1信令呼出）
        case S_CALL_Ss1OutWaitAppendPhoNum : // “等待应用程序追加电话号码”状态 （No.1信令呼出）
        case S_CALL_Ss1OutTxCallerID       : // “发送主叫号码”状态    （No.1信令呼出）
        case S_CALL_Ss1OutWaitKB           : // “等待接收KB信号”状态   （No.1信令呼出）
        case S_CALL_Ss1OutDetectA3p        : // “检测A3p信号(脉冲)”状态  （No.1信令呼出）
            p->wAutoDialFailReason = ATDL_PcmSyncLos;

            SetAutoDialResult(pCh, DIAL_FAILURE);

            p->nPendingReason = PEND_PcmSyncLos;

            Ss1ToStep(pCh, S_CALL_PENDING);

            break;
        }

        break;

    case E_SS1_ENDOFSENDR2:  // SYS层完成脉冲形式R2信号的发送

        if (p->wCallStep == S_CALL_Ss1InWaitStopSendA3p)
            Ss1ToStep(pCh, S_CALL_Ss1InWaitKD);

        break;

    case E_APP_CHRESERVE:   // 应用程序：    呼出保留命令
        Ss1ToStep(pCh, S_CALL_LOCKED);

        break;

    case E_APP_PICKUP:    // 应用程序：    摘机命令
        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:
        case S_CALL_LOCKED:

            if (p->nAutoCallType == SS1_AUTOCALL_OUT) // 出中继通道
            {
                Ss1ToStep(pCh, S_CALL_PICKUPED);
                bResult = TRUE;
				//+++START+++masked by gaoliang for SC-3696 60C/板卡在通道摘机状态下面收取不到DTMF信号2009/10/19
				/*
				//begin added by lgr for sc-477空闲时接收DTMF
                if (pCh->ucAlwaysRxDtmf)
                {
                    TxDtmfHandler(pCh, E_APP_STOPTXDTMF);
                    CancelWaitDtmf(pCh);
                    EnableRxDtmf(pCh, FALSE);

                    if (pCh->TxDtmfOp.ucSetRxDtmfOff)
                        pCh->TxDtmfOp.ucSetRxDtmfOff = 0;
                }
                //end added by lgr for sc-477空闲时接收DTMF
				*/
				//+++END+++masked by gaoliang for SC-3696 60C/板卡在通道摘机状态下面收取不到DTMF信号2009/10/19

                break;
            }
            else bResult = FALSE;

            break;

        case S_CALL_RINGING:
            SendCAS(pCh, SS1Cfg.back_abcd_answer); //发送被叫摘机信令

            EnableRxDtmf(pCh, TRUE);       //话路接通，可以接收DTMF字符

            if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);

            if (pCh->bEnOpTA)
            {
                ClearToneAnalyzeResult(pCh);
                StartToneAnalyze(pCh, NULL);
            }

            //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
            if (pCh->bEnOpTA && !pCh->bEnAMDHandler)
            {
                pCh->bEnAMDHandler = TRUE;
                ClearAMDResult(pCh);
                StartAMD(pCh);
            }

            //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
            Ss1ToStep(pCh, S_CALL_TALKING);

            bResult = TRUE;

            break;
        }

        if (!bResult)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Operation not supported or disabled! ch=%d", pCh->nAppCh);
            return FALSE;
        }

        break;

    case E_APP_HANGUP:    // 应用程序：    挂机命令
        btAnsCas = 0xff;

        switch (p->wCallStep)
        {
        case S_CALL_LOCKED:
        case S_CALL_PICKUPED:
            SetAutoDialResult(pCh, DIAL_STANDBY);
            Ss1ToStep(pCh, S_CALL_STANDBY);
            return TRUE;

        case S_CALL_RINGING:      // added by cqb for SHCTI030902
            SetAutoDialResult(pCh, DIAL_STANDBY);
            StopSendFwdMfc(pCh);
            SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            return TRUE;

        case S_CALL_WAIT_REMOTE_PICKUP:
        case S_CALL_Ss1OutWaitBwdAck:
        case S_CALL_Ss1OutTxPhoNum:   //自动呼出：发送被叫号码
        case S_CALL_Ss1OutTxCallerID:  //自动呼出：发送一位被叫号码
        case S_CALL_Ss1OutWaitKB:   //自动呼出：等待KB信号
        case S_CALL_Ss1OutWaitAppendPhoNum: //自动呼出：等候应用程序追加新的被叫号码
        case S_CALL_Ss1OutDetectA3p:  //自动呼出：发送一位被叫号码
            SetAutoDialResult(pCh, DIAL_STANDBY);
            StopSendFwdMfc(pCh);
            SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            return TRUE;

        case S_CALL_TALKING: // 通话时本端先挂机
            SetAutoDialResult(pCh, DIAL_STANDBY);

            if (p->nAutoCallType == SS1_AUTOCALL_IN) SendCAS(pCh, SS1Cfg.back_abcd_clear_back);
            else                                    SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);

            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);

            return TRUE;

        case S_CALL_PENDING:
            SetAutoDialResult(pCh, DIAL_STANDBY);

            switch (p->nPendingReason)
            {
            case PEND_PcmSyncLos:
                StopSendFwdMfc(pCh);
                Ss1ToStep(pCh, S_CALL_UNAVAILABLE);
                break;

            case PEND_RemoteHangupOnTalking:   // 自动呼入进入通话后检测到主叫用户先挂机
                SendCAS(pCh, SS1Cfg.back_abcd_clear_back);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
                break;

            case SS1OUT_TALKING_REMOTE_HANGUPED:
            case SS1OUT_NOANSWER:      // 自动呼出：等待被叫用户摘机超时
            case SS1OUT_NOBWDACK:      // 自动呼出：等待占用应答信号超时
            case SS1OUT_DIALING_BWD_HANGUP:    // 自动呼出：收到后向拆线信号
            case SS1OUT_BWD_A4:       // 自动呼出：机键拥塞
            case SS1OUT_BWD_A5:       // 自动呼出：空号
            case SS1OUT_TIMEOUT_BWD_A:     // 自动呼出：等候接收后向A组信号超时
            case SS1OUT_TIMEOUT_BWD_A_STOP:    // 自动呼出：等候后向A组信号停发超时
            case SS1OUT_UNDEFINED_BWD_A:    // 自动呼出：收到未定义的后向A组信号
            case SS1OUT_TIMEOUT_CALLERID_BWD_A1:  // 自动呼出：发送CALLERID时等候接收后向A组信号超时
            case SS1OUT_TIMEOUT_CALLERID_BWD_A1_STOP: // 自动呼出：发送CALLERID时等候后向A组信号停发超时
            case SS1OUT_UNDEFINED_CALLERID_BWD_A:  // 自动呼出：发送CALLERID时收到未定义的后向A组信号
            case SS1OUT_TIMEOUT_BWD_KB:     // 自动呼出：接收后向KB信号超时
            case SS1OUT_TIMEOUT_BWD_KB_STOP:   // 自动呼出：等候被叫方停发后向KB信号超时
            case SS1OUT_BWD_KB2:      // 自动呼出：用户“市忙”
            case SS1OUT_BWD_KB3:      // 自动呼出：用户”长忙“
            case SS1OUT_BWD_KB4:      // 自动呼出：机键拥塞
            case SS1OUT_BWD_KB5:      // 自动呼出：被叫用户为空号
            case SS1OUT_UNDEFINED_BWD_KB:    // 自动呼出：收到未定义的KB信号
			case SS1OUT_BWD_KB6:
			case SS1OUT_BWD_KB7:
			case SS1OUT_BWD_KB8:
                StopSendFwdMfc(pCh);
                SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
                break;

            default:
                DVShowSS1ChCallProcError(pCh, nEvent);
				StopSendFwdMfc(pCh);
				SendCAS(pCh, SS1Cfg.fwd_abcd_clear_fwd);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
                break;
            }

            return TRUE;
        }

        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "Operation not supported or disabled! ch=%d", pCh->nAppCh);
        DVShowSS1ChCallProcError(pCh, nEvent);
        return FALSE;

    case E_APP_AUTODIAL:    // 应用程序：    自动拨号命令

		if (p->wCallStep == S_CALL_LOCKED) //ss1需要先摘机
		{
			Ss1ToStep(pCh, S_CALL_PICKUPED);
		}
        switch (p->wCallStep)
        {
        case S_CALL_PICKUPED:
			//+++START+++added by gaoliang for SC-3696 60C/板卡在通道摘机状态下面收取不到DTMF信号2009/10/19
            if (pCh->ucAlwaysRxDtmf)
            {
                TxDtmfHandler(pCh, E_APP_STOPTXDTMF);
                CancelWaitDtmf(pCh);
                EnableRxDtmf(pCh, FALSE);

                if (pCh->TxDtmfOp.ucSetRxDtmfOff)
                    pCh->TxDtmfOp.ucSetRxDtmfOff = 0;
            }
			//+++END+++added by gaoliang for SC-3696 60C/板卡在通道摘机状态下面收取不到DTMF信号2009/10/19
            SendCAS(pCh, SS1Cfg.fwd_abcd_seize);
            SetAutoDialResult(pCh, DIAL_DIALING);
            Ss1ToStep(pCh, S_CALL_Ss1OutWaitBwdAck);
            break;

        default:
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Operation is disabled on ch=%d", pCh->nAppCh);
            return FALSE;
        }

        break;


    case E_APP_APPENDPHONUM:   // 应用程序：    设置追加被叫号码

        if (p->wCallStep == S_CALL_Ss1OutWaitAppendPhoNum)
        {
            StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送一位被叫号码
            Ss1ToStep(pCh, S_CALL_Ss1OutTxPhoNum);
        }

        return TRUE;

    case E_APP_SETKB:   // 应用程序：    设置后向应答信号(被叫用户状态)命令

        if (p->wCallStep == S_CALL_PENDING && p->nPendingReason == PEND_WaitBckStpMsg)
        {
            SendR2(pCh, R2_MODE_BACKWARD, p->btSigKB, 0xffffffff);  // 发后向KB
            Ss1ToStep(pCh, S_CALL_Ss1InWaitKDStop);
        }

        break;


    case E_SS1_RCVR2:   // 事件处理模块：收到R2信号
        pSS1 = &pCh->Ss1Op;

        switch (p->wCallStep)
        {
        case S_CALL_Ss1InWaitPhoNum:
            //++START++ Added by yxh for Ss1RcvCtrl, 2003.07.10
            p->pcRxPhoNumBuf[p->nRxPhoNumPos++] = (pSS1->btRxR2 >= 10) ? 0x30 : 0x30 + pSS1->btRxR2;

            if (NO_EVENT != nEventWorkMode)
                EventFilter(E_CHG_RxPhoNumBuf, pCh->nAppCh, p->nRxPhoNumPos);

            if ((SS1Cfg.wMaxRule == 0) && (SS1Cfg.ucDefaultRcvPhoNumLen == 0))
            {
                if (p->nRxPhoNumPos < SS1Cfg.nMfcLenCtrlPos) //收号长度没有到达长度控制位
                {
                    SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                    pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
                }
                else if (p->nRxPhoNumPos == SS1Cfg.nMfcLenCtrlPos) //收号长度已经到达长度控制位
                {
                    int idx = (pSS1->btRxR2 >= 10) ? 0 : pSS1->btRxR2;
                    p->nMaxRxPhoNumLen = SS1Cfg.nMfcLengthTable[idx]; //取得收号长度

                    if (SS1Cfg.nCallerIdEnTable[idx])    // 收主叫号码
                    {
                        SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_calling_party_category, 0xffffffff);
                        pSS1->nNextMFCStat = S_CALL_Ss1InWaitCallerID;
                    }
                    else if (p->nRxPhoNumPos >= p->nMaxRxPhoNumLen) // 不收主叫号码,被叫号码已收齐 //appended by cxg,2002.08.23
                    {
                        if (p->ucRcvPhoNumHoldup)
                        {
                            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                            pSS1->nNextMFCStat = S_CALL_SS1PhoNumHoldup;
                        }
                        else
                        {
                            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
                            pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
                        }
                    }
                    else           // 不收主叫号码,被叫号码未收齐
                    {
                        SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                        pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
                    }
                }
                else if (p->nRxPhoNumPos >= p->nMaxRxPhoNumLen) //到达收号长度
                {
                    if (p->ucRcvPhoNumHoldup) //appended by cxg for looptest, 2002.08.27
                    {
                        SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                        pSS1->nNextMFCStat = S_CALL_SS1PhoNumHoldup;
                    }
                    else
                    {
                        SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
                        pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
                    }
                }
                else              //尚未到达收号长度
                {
                    SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                    pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
                }
                Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);
            }
            else
            {
                if (SS1Cfg.ucDefaultRcvPhoNumLen > 0)        //按照定长方式收号
                {
                	p->nPendingReason = PEND_WaitBckStpMsg; //通道迁移到Suspend状态，将控制权交给应用程序，由应用程序决定要回什么(0X1继续接受，0X3接受完毕)
					if (NO_EVENT != nEventWorkMode)
					{
						EventFilter(E_CHG_ChState, pCh->nAppCh, S_CALL_PENDING);
					}
                    /*p->nMaxRxPhoNumLen  = SS1Cfg.ucDefaultRcvPhoNumLen;
                    bNeedRcvCallerId  = SS1Cfg.bNeedCallerId;

                    if (p->nRxPhoNumPos < p->nMaxRxPhoNumLen)      //未到达收号长度
                    {
                        SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                        pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
                    }
                    else
                    {
                        if (bNeedRcvCallerId && (p->nRxCallerIdPos == 0))  //到达收号长度，收主叫号码
                        {
                            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_calling_party_category, 0xffffffff);
                            pSS1->nNextMFCStat = S_CALL_Ss1InWaitCallerID;
                        }
                        else               //到达收号长度，不收主叫号码
                        {
                            if (p->ucRcvPhoNumHoldup)        //号码拦截
                            {
                                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                                pSS1->nNextMFCStat = S_CALL_SS1PhoNumHoldup;
                            }
                            else              //不进行号码拦截，收KD
                            {
                                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
                                pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
                            }
                        }
                    }*/
                }
                else                 //按照规则收号
                {
                    if ((wRuleIdx = CheckPrefix(pCh)) == PREFIX_NOT_FOUND)  //规则没有找到，继续收被叫号码
                    {
                        SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                        pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
                    }
                    else if (wRuleIdx == PREFIX_NOT_EXIST)       //规则不存在，被叫号码是空号
                    {
                        if (SS1Cfg.group_a_unassigned_number)
                            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_unassigned_number, 0xffffffff);

                        pSS1->nNextMFCStat = S_CALL_SS1WaitIdleCAS;
                    }
                    else                //规则存在
                    {
                        PSS1_RULE pRule = SS1Cfg.pRule + wRuleIdx;
                        p->nMaxRxPhoNumLen = pRule->ucMaxPhoNum;
                        bNeedRcvCallerId   = pRule->bNeedCallerId;

                        if (bNeedRcvCallerId && (p->nRxCallerIdPos == 0))  //到达收号长度，收主叫号码 //added by yxh for 修正一号信令接续收号规则BUG, 2003.12.17
                        {
                            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_calling_party_category, 0xffffffff);
                            pSS1->nNextMFCStat = S_CALL_Ss1InWaitCallerID;
                        }
                        else if (p->nRxPhoNumPos >= p->nMaxRxPhoNumLen)    //不收主叫号码，到达收号长度
                        {
                            if (p->ucRcvPhoNumHoldup)        //号码拦截
                            {
                                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                                pSS1->nNextMFCStat = S_CALL_SS1PhoNumHoldup;
                            }
                            else              //不进行号码拦截，等待KD
                            {
                                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
                                pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
                            }
                        }
                        else               //尚未到达收号长度
                        {
                            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                            pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
                        }
                    }
                    Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);
                }
            }

            //Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);

            break;
            //++END++   Added by yxh for Ss1RcvCtrl, 2003.07.10

        case S_CALL_Ss1InWaitCallerID:    //入中继：接收主叫号码

            if (pSS1->btRxR2 != SS1Cfg.group_i_end_of_ANI        // MFC_FWD_ENDCALLERID
                    && pSS1->btRxR2 != SS1Cfg.group_i_end_of_ANI_restricted)      // 主叫号码没有收完
            {
                if (p->nRxCallerIdPos == 0)
                {
                    p->nRxCallerIdPos++;
                    p->btSigKA = pSS1->btRxR2; // 保存主叫类别KA信号
                }
                else p->szRxCallerIdBuf[p->nRxCallerIdLen++] = (pSS1->btRxR2 >= 10) ? 0x30 : 0x30 + pSS1->btRxR2; //保存主叫号码。

                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_ANI_digit, 0xffffffff);

                pSS1->nNextMFCStat = S_CALL_Ss1InWaitCallerID;
            }
            /*else if (p->nRxPhoNumPos >= p->nMaxRxPhoNumLen) // 收到主叫号码结束符: 被叫号码已收齐
            {
                if (p->ucRcvPhoNumHoldup)
                {
                    SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                    pSS1->nNextMFCStat = S_CALL_SS1PhoNumHoldup;
                }
                else
                {
                    SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
                    pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
                }
            }*/
            else              // 收到主叫号码结束符: 被叫号码尚未收齐
            {
                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
            }

            Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);

            break;

        case S_CALL_Ss1InWaitKD:    //入中继：接收KD信号
            p->btSigKD = pSS1->btRxR2; //保存收到的KD信号

            if (p->bAutoSendKB)
            {
                p->btSigKB = SS1Cfg.btSigKB;
                SendR2(pCh, R2_MODE_BACKWARD, p->btSigKB, 0xffffffff);  // 发后向KB
                Ss1ToStep(pCh, S_CALL_Ss1InWaitKDStop);
            }
            else
            {
                p->nPendingReason = PEND_WaitBckStpMsg;
                Ss1ToStep(pCh, S_CALL_PENDING);
            }

            break;

        case S_CALL_SS1PhoNumHoldup:
            p->pcRxPhoNumBuf[p->nRxPhoNumPos++] = (pSS1->btRxR2 >= 10) ? 0x30 : 0x30 + pSS1->btRxR2;

            if (NO_EVENT != nEventWorkMode)
                EventFilter(E_CHG_RxPhoNumBuf, pCh->nAppCh, p->nRxPhoNumPos);

            if (1 == p->ucRcvPhoNumHoldup)  // Added by xxb for 号码多位拦截 ,2003.2.26
            {
                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
                pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
                Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);
            }
            else if (2 == p->ucRcvPhoNumHoldup)
            {
                SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
                pSS1->nNextMFCStat = S_CALL_SS1PhoNumHoldup;
                Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);
            }

            break;

        case S_CALL_Ss1InWaitStopSendA3p:
            p->pcRxPhoNumBuf[p->nRxPhoNumPos++] = (pSS1->btRxR2 >= 10) ? 0x30 : 0x30 + pSS1->btRxR2;

            if (NO_EVENT != nEventWorkMode)
                EventFilter(E_CHG_RxPhoNumBuf, pCh->nAppCh, p->nRxPhoNumPos);

            pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;

            Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);

            break;

        case S_CALL_Ss1OutWaitAppendPhoNum: //等候应用程序追加新的号码
            if (pSS1->btRxR2 == SS1Cfg.group_a_network_congestion)
            {
                p->nPendingReason = SS1OUT_BWD_A4; // 失败原因：机键拥塞
                SetAutoDialResult(pCh, DIAL_BUSYTONE);
                p->wAutoDialFailReason = ATDL_SS1RcvA4;
                Ss1ToStep(pCh, S_CALL_PENDING);
            }
            else if (pSS1->btRxR2 == SS1Cfg.group_a_switch_to_group_ii) // 收到A3信号：对A3信号进行计数以判别是否A3p信号
            {
                Ss1ToStep(pCh, S_CALL_Ss1OutDetectA3p);
            }

            break;

            // 下述状态处理收到R2信号的代码在ChkSendFwdMfc中实现，故无须打印出错信息
        case S_CALL_Ss1OutTxPhoNum:  //“发送被叫号码”状态
        case S_CALL_Ss1OutTxCallerID: //“发送主叫号码”状态
        case S_CALL_Ss1OutWaitKB:    //自动呼出：等待KB信号
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);
            break;
        }

        break;

    case E_SS1_RCVR2STOP:  // 事件处理模块：收到R2停发信号
        pSS1 = &pCh->Ss1Op;

        switch (p->wCallStep)
        {
        case S_CALL_Ss1InWaitFwdStop: //入中继：等候对方停发
            StopSendR2(pCh);   //本方停发
            Ss1ToStep(pCh, pSS1->nNextMFCStat);
            break;

        case S_CALL_Ss1InWaitKDStop:  //入中继：等待主叫方停发KD信号

            if (p->bToRingingDelayTime) // added by ouyang for ToRinging,2004.05.09
            {
                DVShowSS1ChCallProcError(pCh, nEvent);
            }
            else
            {
                StopSendR2(pCh);         //本方停发KB信号
                SetRxR2Mode(pCh, R2_MODE_FORWARD, FALSE);   //停止接收前向R2

                if (SS1Cfg.group_b_unassigned_number == p->btSigKB) //空号
                {
                    p->nPendingReason = SS1IN_BWD_KB5;
                    Ss1ToStep(pCh, S_CALL_PENDING);
                }
                else if (SS1Cfg.group_b_line_free_charge == p->btSigKB ||  //被叫空闲
                         SS1Cfg.group_b_line_free_no_charge == p->btSigKB)  //被叫空闲
                {
                    if (SS1Cfg.nToRingingDelayTime != 0) // added by ouyang for ToRinging,2004.05.09
                    {
                        p->bToRingingDelayTime = TRUE;
                        p->wDelayTimeCnt = 0;
                        break;
                    }

                    Ss1ToStep(pCh, S_CALL_RINGING);
                }
                else Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);  //接续失败
            }

            break;

        case S_CALL_Ss1OutDetectA3p:    //自动呼出：等待A3p信号停止
            StartSendFwdMfc(pCh, p->btSigKD, TRUE);  //发送KD信号（发端业务性质信号）
            Ss1ToStep(pCh, S_CALL_Ss1OutWaitKB);
            break;

            // 下述状态处理收到R2信号的代码在ChkSendFwdMfc中实现，故无须打印出错信息
        case S_CALL_Ss1OutTxPhoNum  : //“发送被叫号码”状态
        case S_CALL_Ss1OutTxCallerID: //“发送主叫号码”状态
        case S_CALL_Ss1OutWaitKB:    //自动呼出：等待KB信号
            break;

            // 当被叫方检测到主叫方停发KD信号、自己停发KB信号后立即进入振铃状态，而应用程序立即摘机，
            // 就可能导致主叫方在通话状态收到E_SS1_RCVR2STOP事件。这不是错误。
        case S_CALL_TALKING:
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);
            break;
        }

        break;

    case E_SS1_CAS00:   // 事件处理模块：检测到CAS信令变化为00

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:

            if (p->nAutoCallType == SS1_AUTOCALL_IN)
            {

                //begin added by lgr for sc-477空闲时接收DTMF
                if (pCh->ucAlwaysRxDtmf)
                {
                    TxDtmfHandler(pCh, E_APP_STOPTXDTMF);
                    CancelWaitDtmf(pCh);
                    EnableRxDtmf(pCh, FALSE);

                    if (pCh->TxDtmfOp.ucSetRxDtmfOff)
                        pCh->TxDtmfOp.ucSetRxDtmfOff = 0;
                }
                //end added by lgr for sc-477空闲时接收DTMF
                p->btSigKD = 0;

                p->nRxPhoNumPos = 0;

                p->nRxCallerIdPos = 0;

                p->nRxCallerIdLen = 0;

                memset(p->pcRxPhoNumBuf, 0, RxPhoNumBUFSIZE);

                memset(p->szRxCallerIdBuf, 0, RxCallerIdBUFSIZE);

                SendCAS(pCh, SS1Cfg.back_abcd_seize_ack);

                SetRxR2Mode(pCh, R2_MODE_FORWARD, TRUE); //设置接收前向R2

                Ss1ToStep(pCh, S_CALL_Ss1InWaitPhoNum);
            }

            break;

        case S_CALL_Ss1OutTxPhoNum        : //“发送被叫号码”状态
        case S_CALL_Ss1OutWaitAppendPhoNum: //“等待应用程序追加电话号码”状态
        case S_CALL_Ss1OutTxCallerID      : //“发送主叫号码”状态
        case S_CALL_Ss1OutWaitKB          : //“等待接收KB信号”状态
        case S_CALL_Ss1OutDetectA3p       : //“检测A3p信号(脉冲)”状态
            p->nPendingReason = SS1OUT_DIALING_BWD_HANGUP; // 失败原因：收到后向拆线信号
            SetAutoDialResult(pCh, DIAL_FAILURE);
            p->wAutoDialFailReason = ATDL_SS1RcvCAS_HANGUP;
            Ss1ToStep(pCh, S_CALL_PENDING);
            break;

        case S_CALL_UNAVAILABLE:
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);
            break;
        }

        break;

    case E_SS1_CAS01:   // 事件处理模块：检测到CAS信令变化为01

        switch (p->wCallStep)
        {
        case S_CALL_WAIT_REMOTE_PICKUP:
        case S_CALL_Ss1OutWaitKB:      //“等待接收KB信号”状态

            if (p->wCallStep == S_CALL_Ss1OutWaitKB)
            {
                StopSendFwdMfc(pCh);
                SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器
            }

            EnableRxDtmf(pCh, TRUE);     //话路接通，可以接收DTMF字符

            if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);

            if (pCh->bEnOpTA)
            {
                ClearToneAnalyzeResult(pCh);
                StartToneAnalyze(pCh, NULL);
            }

            //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
            if (pCh->bEnOpTA && !pCh->bEnAMDHandler)
            {
                pCh->bEnAMDHandler = TRUE;
                ClearAMDResult(pCh);
                StartAMD(pCh);
            }

            //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
            SetAutoDialResult(pCh, DIAL_VOICE);

            Ss1ToStep(pCh, S_CALL_TALKING);

            break;

        case S_CALL_Ss1OutTxPhoNum        : //“发送被叫号码”状态
        case S_CALL_Ss1OutWaitAppendPhoNum: //“等待应用程序追加电话号码”状态
        case S_CALL_Ss1OutTxCallerID      : //“发送主叫号码”状态
        case S_CALL_Ss1OutDetectA3p       : //“检测A3p信号(脉冲)”状态
            p->nPendingReason = SS1OUT_DIALING_BWD_HANGUP; // 失败原因：收到后向拆线信号

            SetAutoDialResult(pCh, DIAL_FAILURE);

            p->wAutoDialFailReason = ATDL_SS1RcvCAS_HANGUP;

            Ss1ToStep(pCh, S_CALL_PENDING);

            break;

        case S_CALL_UNAVAILABLE:
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);

            break;
        }

        break;

    case E_SS1_CAS10:   // 事件处理模块：检测到CAS信令变化为10

        switch (p->wCallStep)
        {
        case S_CALL_Ss1OutTxPhoNum        : //“发送被叫号码”状态
        case S_CALL_Ss1OutWaitAppendPhoNum: //“等待应用程序追加电话号码”状态
        case S_CALL_Ss1OutTxCallerID      : //“发送主叫号码”状态
        case S_CALL_Ss1OutWaitKB          : //“等待接收KB信号”状态
        case S_CALL_Ss1OutDetectA3p       : //“检测A3p信号(脉冲)”状态
        case S_CALL_WAIT_REMOTE_PICKUP:
            p->nPendingReason = SS1OUT_DIALING_BWD_HANGUP; // 失败原因：收到后向拆线信号
            SetAutoDialResult(pCh, DIAL_FAILURE);
            p->wAutoDialFailReason = ATDL_SS1RcvCAS_HANGUP;
            Ss1ToStep(pCh, S_CALL_PENDING);
            break;

        case S_CALL_TALKING:
            //masked by cxq for 后向CAS为0xb时主叫通道状态挂起, 2007.03.20
//   if(p->nAutoCallType == SS1_AUTOCALL_IN) // 自动呼入：通话时检测到CAS=10表示主叫先挂机
        {
            StopRecAndPlayOnRemoteHangup(pCh); //appended by xxb for 恒生,01.09,2002
            p->nPendingReason = PEND_RemoteHangupOnTalking;
            Ss1ToStep(pCh, S_CALL_PENDING);
        }

        break;

        case S_CALL_PENDING:

            switch (p->nPendingReason)
            {
            case SS1IN_BWD_KB5: // 入中继：收到KD回KB=5后挂起时检测到CAS=10
                SendCAS(pCh, SS1Cfg.back_abcd_idle);
                Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
                break;
            }

            break;

        case S_CALL_Ss1InWaitPhoNum:
        case S_CALL_Ss1InWaitCallerID:  //入中继：接收主叫号码
        case S_CALL_Ss1InWaitKD:   //入中继：接收KD信号
        case S_CALL_SS1PhoNumHoldup:
        case S_CALL_RINGING:
        case S_CALL_SS1WaitIdleCAS:
            SendCAS(pCh, SS1Cfg.back_abcd_idle);
            Ss1OnClear(pCh);
            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_Ss1InWaitFwdStop:
        case S_CALL_Ss1InWaitKDStop:
        case S_CALL_Ss1InWaitStopSendA3p:
            StopSendR2(pCh);   //本方停发
            SendCAS(pCh, SS1Cfg.back_abcd_idle);
            Ss1OnClear(pCh);
            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_UNAVAILABLE:
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);

            SendCAS(pCh, SS1Cfg.back_abcd_idle);
            Ss1OnClear(pCh);
            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;
        }

        break;

    case E_SS1_CAS11:   // 事件处理模块：检测到CAS信令变化为11

        switch (p->wCallStep)
        {
            //出中继通道: 11表示对端(被叫)先挂机
        case S_CALL_TALKING:

            if (p->nAutoCallType == SS1_AUTOCALL_OUT)
            {
                p->nPendingReason = SS1OUT_TALKING_REMOTE_HANGUPED;
                Ss1ToStep(pCh, S_CALL_PENDING);

                StopRecAndPlayOnRemoteHangup(pCh); //added by xxb for 恒生,01.09,2002
            }

            break;

            //出中继通道: 11表示对端(被叫)占用确认
        case S_CALL_Ss1OutWaitBwdAck:
            SetRxR2Mode(pCh, R2_MODE_BACKWARD, TRUE); //设置接收后向R2并开启接收器
            p->nTxPhoNumPos = 0;
            StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送第1个被叫号码
            Ss1ToStep(pCh, S_CALL_Ss1OutTxPhoNum);
            break;

            // 自动呼出通话建立后，如果本端先于对端挂机，则本端可能会先收到11再收到10，
            // 因此在S_CALL_SS1WaitIdleCAS状态收到的CAS11将被忽略
        case S_CALL_SS1WaitIdleCAS:
            break;

        case S_CALL_UNAVAILABLE:
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);
            break;
        }

        break;

    case E_SS1_MFC4DONE:  // 事件处理模块：发送一个MFC字符的4拍过程结束
        pSS1 = &pCh->Ss1Op;

        switch (p->wCallStep)
        {
        case S_CALL_Ss1OutTxPhoNum:    //自动呼出：发送被叫号码

            if (SS1Cfg.group_a_send_next_DNIS_digit == pSS1->btSendMfcResult) // 收到A1：发下一位
            {
                if (p->nTxPhoNumPos == p->nTxPhoNumLen) //电话号码长度不足,等待应用程序追加号码
                    Ss1ToStep(pCh, S_CALL_Ss1OutWaitAppendPhoNum);
                else StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送一位被叫号码
            }
            else if (SS1Cfg.group_a_repeat_all_DNIS_digits == pSS1->btSendMfcResult) // 收到A2：由第1位发起
            {
                p->nTxPhoNumPos = 0;
                StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送第1个被叫号码
            }
            else if (SS1Cfg.group_a_send_DNIS_digit_n_minus_2 == pSS1->btSendMfcResult && p->nTxPhoNumPos > 1)
            {
                p->nTxPhoNumPos -= 2;
                StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送前2个被叫号码
            }
            else if (SS1Cfg.group_a_send_DNIS_digit_n_minus_3 == pSS1->btSendMfcResult && p->nTxPhoNumPos > 2)
            {
                p->nTxPhoNumPos -= 3;
                StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送前3个被叫号码
            }
            else if (SS1Cfg.group_a_send_previous_DNIS_digit == pSS1->btSendMfcResult && p->nTxPhoNumPos > 0)
            {
                p->nTxPhoNumPos--;
                StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送前一被叫号码
            }
            else if (SS1Cfg.group_a_switch_to_group_ii == pSS1->btSendMfcResult) // 收到A3：转至B信号
            {
                StartSendFwdMfc(pCh, p->btSigKD, TRUE);     //发送KD信号（发端业务性质信号）
                Ss1ToStep(pCh, S_CALL_Ss1OutWaitKB);
            }
            else if (SS1Cfg.group_a_send_calling_party_category == pSS1->btSendMfcResult) // 收到A6：发KA 和主叫号码
            {
                StartSendFwdMfc(pCh, p->btSigKA, FALSE);     //发送主叫类别:KA信号
                p->nTxCallerIdPos = 0;
                Ss1ToStep(pCh, S_CALL_Ss1OutTxCallerID);
            }
            else if (SS1Cfg.group_a_network_congestion == pSS1->btSendMfcResult) // 收到A4：机键拥塞(接续尚未到达被叫之前遇到空号)
            {
                SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器
                p->nPendingReason = SS1OUT_BWD_A4;
                SetAutoDialResult(pCh, DIAL_BUSYTONE);
                p->wAutoDialFailReason = ATDL_SS1RcvA4;
                Ss1ToStep(pCh, S_CALL_PENDING);
            }
            else if (SS1Cfg.group_a_unassigned_number == pSS1->btSendMfcResult) // 收到A5：空号(收到A5的局应接通话路，由发现空号的局送空号信息)
            {
                if (SS1Cfg.bRepeatPhoNumOn1stR2bwdIsA5 && p->nTxPhoNumPos == 1) //兼容DIALOGIC的SS1信令
                {
                    p->nTxPhoNumPos = 0;
                    StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送第1个被叫号码
                }
                else
                {
                    SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器
                    p->nPendingReason = SS1OUT_BWD_A5;
                    SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
                    p->wAutoDialFailReason = ATDL_SS1RcvA5;
                    Ss1ToStep(pCh, S_CALL_PENDING);
                }
            }
            else
            {
                p->nPendingReason = SS1OUT_UNDEFINED_BWD_A;  // 失败原因：收到未定义的后向A组信号
                p->wAutoDialFailReason = ATDL_SS1RcvUndefinedAx;
                SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器
                SetAutoDialResult(pCh, DIAL_FAILURE);
                Ss1ToStep(pCh, S_CALL_PENDING);
            }

            break;

        case S_CALL_Ss1OutTxCallerID:    //自动呼出：发送一位被叫号码

            if (SS1Cfg.group_a_send_next_ANI_digit == pSS1->btSendMfcResult) // 收到 发下一位ANI.
            {
                if (p->nTxCallerIdPos == p->nTxCallerIdLen)
                {
                    StartSendFwdMfc(pCh, SS1Cfg.group_i_end_of_ANI, FALSE);    //发送 结束发送主叫信号.
                    Ss1ToStep(pCh, S_CALL_Ss1OutTxPhoNum);
                }
                else StartSendFwdMfc(pCh, (BYTE)p->szTxCallerIdBuf[p->nTxCallerIdPos++], FALSE); //发送主叫号码
            }
			else if (SS1Cfg.group_a_send_next_DNIS_digit == pSS1->btSendMfcResult) // 收到 发下一位DNIS.
            {
				if (p->nTxPhoNumPos == p->nTxPhoNumLen) //电话号码长度不足,等待应用程序追加号码
                    Ss1ToStep(pCh, S_CALL_Ss1OutWaitAppendPhoNum);
                else 
				{
					StartSendFwdMfc(pCh, (BYTE)p->szAutoDialBuf[p->nTxPhoNumPos++], FALSE); //发送一位被叫号码
					Ss1ToStep(pCh, S_CALL_Ss1OutTxPhoNum);   
				}
           }
            else
            {
                p->nPendingReason = SS1OUT_UNDEFINED_CALLERID_BWD_A;  // 失败原因：发送主叫号码时收到未定义的后向A组信号
                p->wAutoDialFailReason = ATDL_SS1RcvUndefinedAxOnTxCallerId;
                SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器
                SetAutoDialResult(pCh, DIAL_FAILURE);
                Ss1ToStep(pCh, S_CALL_PENDING);
            }

            break;

        case S_CALL_Ss1OutWaitKB:    //自动呼出：等待KB信号
            SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器
            p->btSigKB = pSS1->btSendMfcResult;

            if (SS1Cfg.mfcr2_Protocol == MFCR2_PROT_CHINA) //added by xxb, for 050513-new-销售部-支持巴西SS1
            {
                if (p->btSigKD == 3 || p->btSigKD == 4) //市话接续
                {
                    switch (p->btSigKB)
                    {
                    case MFC_BKWD_KB1:       // 被叫用户空闲互不控制复原
                    case MFC_BKWD_KB6:       // 被叫用户空闲主叫控制复原
                        SetAutoDialResult(pCh, DIAL_ECHOTONE);
						/**********start by tlg for DS-3750********/
						if (pCh->bEnOpTA && !pCh->bEnTAHandler)
						{
							if (!pCh->ucAlwaysRxDtmf) 
							{
								EnableRxDtmf(pCh, TRUE);
							}	
							ClearToneAnalyzeResult(pCh);
							StartToneAnalyze(pCh,NULL);
							if(!pCh->bEnAMDHandler) 
							{
								pCh->bEnAMDHandler=TRUE;
								ClearAMDResult(pCh);
								StartAMD(pCh);
							}
						}
						/********end by tlg for DS-3750**********/
                        Ss1ToStep(pCh, S_CALL_WAIT_REMOTE_PICKUP);
                        break;
                    case MFC_BKWD_KB4:      // 用户忙或机键拥塞
                        p->nPendingReason = SS1OUT_BWD_KB4;
                        SetAutoDialResult(pCh, DIAL_BUSYTONE);
                        p->wAutoDialFailReason = ATDL_SS1RcvKB4;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    case MFC_BKWD_KB5:      // 被叫用户为空号
                        p->nPendingReason = SS1OUT_BWD_KB5;
                        SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
                        p->wAutoDialFailReason = ATDL_SS1RcvKB5;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    default:    // 未定义的KB值
                        p->nPendingReason = SS1OUT_UNDEFINED_BWD_KB;
                        SetAutoDialResult(pCh, DIAL_FAILURE);
                        p->wAutoDialFailReason = ATDL_SS1RcvUndefinedKB;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    }
                }
                else // KD=1/2/6: 长话接续
                {
                    switch (p->btSigKB)
                    {
                    case MFC_BKWD_KB1:       // 被叫用户空闲互不控制复原
                        SetAutoDialResult(pCh, DIAL_ECHOTONE);
						/**********start by tlg for DS-3750********/
						if (pCh->bEnOpTA && !pCh->bEnTAHandler)
						{
							if (!pCh->ucAlwaysRxDtmf) 
							{
								EnableRxDtmf(pCh, TRUE);
							}	
							ClearToneAnalyzeResult(pCh);
							StartToneAnalyze(pCh,NULL);
							if(!pCh->bEnAMDHandler) 
							{
								pCh->bEnAMDHandler=TRUE;
								ClearAMDResult(pCh);
								StartAMD(pCh);
							}
						}
						/********end by tlg for DS-3750**********/
                        Ss1ToStep(pCh, S_CALL_WAIT_REMOTE_PICKUP);
                        break;
                    case MFC_BKWD_KB2: // 用户“市忙”
                        SetAutoDialResult(pCh, DIAL_BUSYTONE);
                        p->nPendingReason = SS1OUT_BWD_KB2;
                        p->wAutoDialFailReason = ATDL_SS1RcvKB2;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    case MFC_BKWD_KB3: // 用户”长忙“
                        SetAutoDialResult(pCh, DIAL_BUSYTONE);
                        p->nPendingReason = SS1OUT_BWD_KB3;
                        p->wAutoDialFailReason = ATDL_SS1RcvKB3;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    case MFC_BKWD_KB4: // 机键拥塞
                        SetAutoDialResult(pCh, DIAL_BUSYTONE);
                        p->nPendingReason = SS1OUT_BWD_KB4;
                        p->wAutoDialFailReason = ATDL_SS1RcvKB4;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    case MFC_BKWD_KB5: // 被叫用户为空号
                        SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
                        p->nPendingReason = SS1OUT_BWD_KB5;
                        p->wAutoDialFailReason = ATDL_SS1RcvKB5;
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    default:           //收到未定义的KB信号
                        p->nPendingReason = SS1OUT_UNDEFINED_BWD_KB;
                        p->wAutoDialFailReason = ATDL_SS1RcvUndefinedKB;
                        SetAutoDialResult(pCh, DIAL_FAILURE);
                        Ss1ToStep(pCh, S_CALL_PENDING);
                        break;
                    }
                }
            }
            else if(SS1Cfg.mfcr2_Protocol == MFCR2_PROT_BRAZIL)
            	{
            	     switch(p->btSigKB)
            	     {
            	       case 1:
			case 5:
				SetAutoDialResult(pCh, DIAL_ECHOTONE);
						/**********start by tlg for DS-3750********/
						if (pCh->bEnOpTA && !pCh->bEnTAHandler)
						{
							if (!pCh->ucAlwaysRxDtmf) 
							{
								EnableRxDtmf(pCh, TRUE);
							}	
							ClearToneAnalyzeResult(pCh);
							StartToneAnalyze(pCh,NULL);
							if(!pCh->bEnAMDHandler) 
							{
								pCh->bEnAMDHandler=TRUE;
								ClearAMDResult(pCh);
								StartAMD(pCh);
							}
						}
						/********end by tlg for DS-3750**********/
                           Ss1ToStep(pCh, S_CALL_WAIT_REMOTE_PICKUP);	   	
				break;
            	     	case 2:
				p->nPendingReason = SS1OUT_BWD_KB2;
                    	SetAutoDialResult(pCh, DIAL_BUSYTONE);
                    	p->wAutoDialFailReason = ATDL_SS1RcvKB2;
                    	Ss1ToStep(pCh, S_CALL_PENDING);			
				break;
			case 3:
				p->nPendingReason = SS1OUT_BWD_KB3;
                    	SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
                    	p->wAutoDialFailReason = ATDL_SS1RcvKB3;
                    	Ss1ToStep(pCh, S_CALL_PENDING);
				break;
			case 4:
				p->nPendingReason = SS1OUT_BWD_KB4;
                    	SetAutoDialResult(pCh, DIAL_BUSYTONE);
                    	p->wAutoDialFailReason = ATDL_SS1RcvKB4;
                    	Ss1ToStep(pCh, S_CALL_PENDING);
				break;
				/*
			case 5:
				p->nPendingReason = SS1OUT_BWD_KB5;
                    	SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
                    	p->wAutoDialFailReason = ATDL_SS1RcvKB5;
                    	Ss1ToStep(pCh, S_CALL_PENDING);				
				break;*/
			case 6:
				p->nPendingReason = SS1OUT_BWD_KB6;
                    	SetAutoDialResult(pCh, DIAL_BUSYTONE);
                    	p->wAutoDialFailReason = ATDL_SS1RcvKB6;
                    	Ss1ToStep(pCh, S_CALL_PENDING);
				break;
			case 7:
				p->nPendingReason = SS1OUT_BWD_KB7;
                    	SetAutoDialResult(pCh, DIAL_BUSYTONE);
                    	p->wAutoDialFailReason = ATDL_SS1RcvKB7;
                    	Ss1ToStep(pCh, S_CALL_PENDING);
				break;
			default:
				p->nPendingReason = SS1OUT_UNDEFINED_BWD_KB;
                    	SetAutoDialResult(pCh, DIAL_FAILURE);
                   		p->wAutoDialFailReason = ATDL_SS1RcvUndefinedKB;
                    	Ss1ToStep(pCh, S_CALL_PENDING);
				break;		
            	     }				 
            	}
		else
            {
                if (SS1Cfg.group_b_line_free_charge == p->btSigKB ||
                        SS1Cfg.group_b_line_free_no_charge == p->btSigKB)
                {
                    SetAutoDialResult(pCh, DIAL_ECHOTONE);
					/**********start by tlg for DS-3750********/
						if (pCh->bEnOpTA && !pCh->bEnTAHandler)
						{
							if (!pCh->ucAlwaysRxDtmf) 
							{
								EnableRxDtmf(pCh, TRUE);
							}	
							ClearToneAnalyzeResult(pCh);
							StartToneAnalyze(pCh,NULL);
							if(!pCh->bEnAMDHandler) 
							{
								pCh->bEnAMDHandler=TRUE;
								ClearAMDResult(pCh);
								StartAMD(pCh);
							}
						}
						/********end by tlg for DS-3750**********/
                    Ss1ToStep(pCh, S_CALL_WAIT_REMOTE_PICKUP);
                }
                else if (SS1Cfg.group_b_line_busy == p->btSigKB ||  // 用户忙或机键拥塞
                         SS1Cfg.group_b_network_congestion == p->btSigKB)
                {
                    p->nPendingReason = SS1OUT_BWD_KB4;
                    SetAutoDialResult(pCh, DIAL_BUSYTONE);
                    p->wAutoDialFailReason = ATDL_SS1RcvKB4;
                    Ss1ToStep(pCh, S_CALL_PENDING);
                }
                else if (SS1Cfg.group_b_unassigned_number == p->btSigKB) // 被叫用户为空号
                {
                    p->nPendingReason = SS1OUT_BWD_KB5;
                    SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
                    p->wAutoDialFailReason = ATDL_SS1RcvKB5;
                    Ss1ToStep(pCh, S_CALL_PENDING);
                }
                else             // 未定义的KB值
                {
                    p->nPendingReason = SS1OUT_UNDEFINED_BWD_KB;
                    SetAutoDialResult(pCh, DIAL_FAILURE);
                    p->wAutoDialFailReason = ATDL_SS1RcvUndefinedKB;
                    Ss1ToStep(pCh, S_CALL_PENDING);
                }
            }

            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);
            break;
        }

        break;

    case E_SS1_NOBWD:   // 事件处理模块：发送一个MFC字符后等待后向应答信号超时
    case E_SS1_NOBWDSTOP:  // 事件处理模块：发送一个MFC字符后等待后向应答信号停发超时

        switch (p->wCallStep)
        {
        case S_CALL_Ss1OutTxPhoNum:  //自动呼出：发送被叫号码
        case S_CALL_Ss1OutTxCallerID: //自动呼出：发送一位被叫号码
        case S_CALL_Ss1OutWaitKB:  //自动呼出：等待KB信号
            SetRxR2Mode(pCh, R2_MODE_BACKWARD, FALSE); //关闭R2接收器

            switch (p->wCallStep)
            {
            case S_CALL_Ss1OutTxPhoNum:

                if (nEvent == E_SS1_NOBWD)
                {
                    p->wAutoDialFailReason = ATDL_SS1WaitAxTimeout;
                    p->nPendingReason = SS1OUT_TIMEOUT_BWD_A;  // 失败原因：等候接收后向A组信号超时
                }
                else
                {
                    p->nPendingReason = SS1OUT_TIMEOUT_BWD_A_STOP;  // 失败原因：等候后向A组信号停发超时
                    p->wAutoDialFailReason = ATDL_SS1WaitAxStopTimeout;
                }

                break;

            case S_CALL_Ss1OutTxCallerID:

                if (nEvent == E_SS1_NOBWD)
                {
                    p->wAutoDialFailReason = ATDL_SS1WaitAxTimeoutOnTxCallerId;
                    p->nPendingReason = SS1OUT_TIMEOUT_CALLERID_BWD_A1;   // 失败原因：等候接收后向A组信号超时
                }
                else
                {
                    p->nPendingReason = SS1OUT_TIMEOUT_CALLERID_BWD_A1_STOP; // 失败原因：等候接收后向A组信号超时
                    p->wAutoDialFailReason = ATDL_SS1WaitAxStopTimeoutOnTxCallerId;
                }

                break;

            case S_CALL_Ss1OutWaitKB:

                if (nEvent == E_SS1_NOBWD)
                {
                    p->wAutoDialFailReason = ATDL_SS1WaitKBTimeout;
                    p->nPendingReason = SS1OUT_TIMEOUT_BWD_KB;
                }
                else
                {
                    p->nPendingReason = SS1OUT_TIMEOUT_BWD_KB_STOP;
                    p->wAutoDialFailReason = ATDL_SS1WaitKBStopTimeout;
                }

                break;
            }

            SetAutoDialResult(pCh, DIAL_FAILURE);

            Ss1ToStep(pCh, S_CALL_PENDING);
            break;

        default:
            DVShowSS1ChCallProcError(pCh, nEvent);
            break;
        }// end of switch(p->wCallStep)

        break;

    default:
        DVShowSS1ChCallProcError(pCh, nEvent);

        break;
    }

    return TRUE;
}

BOOL SS1CallProc_LS(PCH_INFO pCh, int nEvent)
{
    PCALL_OP p = &pCh->CallOp;
    BOOL  bShowError = FALSE;
    int i = 0;
    //char  szLSDbg[500]; //masked by xxh for lineside dbginfo, 2006.11.10

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
      //  wsprintf(szDbgApi, "LineSide DbgInfo: Evt=%d  ch=%d  sts=%d", nEvent, pCh->nAppCh, p->wCallStep);
        //OutputDebugString(szDbgApi);     //masked by xxh for write api to log, 2006.12.14
      //  OutputDbgviewMsg(pCh->nAppCh, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif

    switch (nEvent)
    {
    case E_PCM_SYNCOK:     // 事件处理模块:PCM链路同步建立
        Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
		if (SS1Cfg.ucLSIdle != 0xff)
		{
			SendCAS(pCh, (SS1Cfg.ucLSIdle << 2) | SS1Cfg.btCasCD);
		}
		else
		{
			SendCAS(pCh, (LS_CAS_IDLE << 2) | SS1Cfg.btCasCD);
		}
		p->nPendingReason = 0;	//clear pending reason,when sync build! DS-14298
        break;

    case E_PCM_SYNCLOS:     // 事件处理模块:PCM链路同步丢失

        switch (p->wCallStep)
        {
        case S_CALL_UNAVAILABLE:    // “通道不可用”状态
            break;

        case S_CALL_STANDBY:     //“空闲”状态
        case S_CALL_RINGING:     //“振铃”状态
        case S_CALL_SS1WaitIdleCAS   :   // “等待对端示闲”状态
            Ss1ToStep(pCh, S_CALL_UNAVAILABLE);
            break;

        case S_CALL_PICKUPED:     //“摘机”状态
        case S_CALL_TALKING:     //“通话”状态
            //Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);//masked by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
            p->nPendingReason = PEND_PcmSyncLos;
            Ss1ToStep(pCh, S_CALL_PENDING);
			//+++END+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
            break;

            //default:  //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=PCM_LOS OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
        } //end of E_PCM_SYNCLOS:p->wCallStep

        break;

        //added by lgr for sc533 lineside支持闪断
    case E_APP_FLASH:
        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
//   if (p->nAutoCallType == SS1_AUTOCALL_IN)
//   {
            //SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);   //01 //masked by gaoliang for SC-3208 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
			//+++START+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21


			if (SS1Cfg.ucLSFlashStart != 0xff)
			{
				SendCAS(pCh, (SS1Cfg.ucLSFlashStart << 2) | SS1Cfg.btCasCD);
			}
			else
			{
				if (SS1Cfg.nSs1ProtocolType == 1)
				{
					SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);
				} 
				else
				{
					SendCAS(pCh, (LS_CAS_PICKUPEx << 2) | SS1Cfg.btCasCD);
				}
			}
			//+++END+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
            Ss1ToStep(pCh, S_CALL_SS1WaitFlashEnd);
//   }
        default:
            break;
        }

        break;

        //added by lgr for sc533 lineside支持闪断

    case E_APP_PICKUP:       // 应用程序:    摘机命令

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:

            if (p->nAutoCallType == SS1_AUTOCALL_OUT)  //呼出
            {
                p->dwTimeCnt = 0;
                Ss1ToStep(pCh, S_CALL_PICKUPED);   //“摘机”状态
//begin added by lgr for 070510-bug-北京信普飞科－SHD-30A-CT_PCI_SS1,4730版本，板卡对接lineside,接收不到DTMF 2007.6.7
                EnableRxDtmf(pCh, TRUE);       //话路接通，可以接收DTMF字符

                if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);

                if (pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(pCh);
                    StartToneAnalyze(pCh, NULL);
                }

//end added by lgr for 070510-bug-北京信普飞科－SHD-30A-CT_PCI_SS1,4730版本，板卡对接lineside,接收不到DTMF 2007.6.7
            }
            else bShowError = TRUE;

            break ;

        case S_CALL_RINGING:
            if (p->nAutoCallType == SS1_AUTOCALL_IN)
            {
                Ss1ToStep(pCh, S_CALL_TALKING);  //“通话”状态
                EnableRxDtmf(pCh, TRUE);   //话路接通，可以接收DTMF字符
//begin added by lgr for 070510-bug-北京信普飞科－SHD-30A-CT_PCI_SS1,4730版本，板卡对接lineside,接收不到DTMF 2007.6.7

                if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);

                if (pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(pCh);
                    StartToneAnalyze(pCh, NULL);
                }

//end added by lgr for 070510-bug-北京信普飞科－SHD-30A-CT_PCI_SS1,4730版本，板卡对接lineside,接收不到DTMF 2007.6.7
                //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                if (pCh->bEnOpTA && !pCh->bEnAMDHandler)
                {
                    pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(pCh);
                    StartAMD(pCh);
                }

                //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
            }
            else bShowError = TRUE;

            break;

            //default : //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=PICKUP OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
        } //end of E_APP_PICKUP:p->wCallStep

        //SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);    //发送11xx; 重要//masked by gaoliang for SC-3208 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
		//+++START+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21

		if (SS1Cfg.ucLSPickup != 0xff)
		{
			SendCAS(pCh, (SS1Cfg.ucLSPickup << 2) | SS1Cfg.btCasCD);
		}
		else
		{
			if (SS1Cfg.nSs1ProtocolType == 1)
			{
				SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);
			} 
			else
			{
				SendCAS(pCh, (LS_CAS_PICKUPEx << 2) | SS1Cfg.btCasCD);
			}
		}
		//+++END+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21

        if (bShowError)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Operation not supported or disabled! ch=%d", pCh->nAppCh);
            return FALSE;
        }

        break;

    case E_APP_HANGUP:       // 应用程序:    挂机命令

        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
        case S_CALL_PICKUPED:
        case S_CALL_RINGING:
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            break;

        case S_CALL_STANDBY:
            break;

        case S_CALL_SS1WaitIdleCAS:
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			Ss1ToStep(pCh, S_CALL_STANDBY);
			break;
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
        case S_CALL_PENDING:    //add by JK Shi for 福建华呼-使用北电交换机lineside
			//+++START+++masked by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			/*
//begin added by lgr for 070510-bug-北京信普飞科－SHD-30A-CT_PCI_SS1,4730版本，板卡对接lineside,接收不到DTMF 2007.6.7

            if (p->wCallStep == S_CALL_PENDING)
                Ss1OnClear(pCh);

//end added by lgr for 070510-bug-北京信普飞科－SHD-30A-CT_PCI_SS1,4730版本，板卡对接lineside,接收不到DTMF 2007.6.7
            Ss1ToStep(pCh, S_CALL_STANDBY);

            break;
			*/
			//+++END+++masked by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			switch (p->nPendingReason)
            {
            case PEND_PcmSyncLos:
				Ss1OnClear(pCh);
                Ss1ToStep(pCh, S_CALL_UNAVAILABLE);
                break;
			default:
				Ss1OnClear(pCh);
                Ss1ToStep(pCh, S_CALL_STANDBY);
				break;
			}
			//+++END+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
            //default :  //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=HANGUP OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
        } //end of E_APP_HANGUP:p->wCallStep

        SendCAS(pCh, (LS_CAS_HANGUP << 2) | SS1Cfg.btCasCD);    //发送01xx; 重要

        break;

    case E_SS1_CAS01:     // 事件处理模块: 检测到CAS信令变化为01
        switch (p->wCallStep)
        {
        case S_CALL_RINGING:
            //added by lgr for sc533 lineside支持闪断
        case S_CALL_TALKING:
        case S_CALL_SS1WaitFlashEnd:
        case S_CALL_FlashEnd:
            //added by lgr for sc533 lineside支持闪断
            break;

        case S_CALL_STANDBY:
        case S_CALL_SS1WaitIdleCAS:
			if (SS1Cfg.ucLSIdle != 0xff)
			{
				SendCAS(pCh, (SS1Cfg.ucLSIdle << 2) | SS1Cfg.btCasCD);
			}
			else
			{
				SendCAS(pCh, (LS_CAS_IDLE << 2) | SS1Cfg.btCasCD);
			}

            if (p->wCallStep == S_CALL_SS1WaitIdleCAS)
                Ss1ToStep(pCh, S_CALL_STANDBY);

            break;

        case S_CALL_PICKUPED:  //状态和所发消息不变
            break;

            //default : //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=CAS01 OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
        }  //end of E_SS1_CAS01:p->wCallStep

        break;

    case E_SS1_CAS00:     // 事件处理模块: 检测到CAS信令变化为00
        switch (p->wCallStep)
        {
        case S_CALL_RINGING:
			p->dwTimeCnt = 0L ;				//reset counter //added by xxh for SC-5127
            break;

        case S_CALL_STANDBY:

            if (p->nAutoCallType == SS1_AUTOCALL_IN)
                Ss1ToStep(pCh, S_CALL_RINGING);  //“振铃”状态，所发消息不变

            break;

        default : //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=CAS00 OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
            SendCAS(pCh, (LS_CAS_HANGUP << 2) | SS1Cfg.btCasCD);  //通道占用时挂掉后着
        }  //end of E_SS1_CAS00:p->wCallStep

        break;

    case E_SS1_CAS10:   // 事件处理模块: 检测到CAS信令变化为10
        //wsprintf(szLSDbg,"LineSide DbgInfo: Evt=CAS10 OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
        //OutputDebugString(szLSDbg);  //masked by xxh for lineside dbginfo, 2006.11.10
        break;

    case E_SS1_CAS11:   // 事件处理模块: 检测到CAS信令变化为11
        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
            Ss1ToStep(pCh, S_CALL_PENDING);  //add by JK Shi for 福建华呼-使用北电交换机lineside
            break;

        case S_CALL_PICKUPED:
        case S_CALL_RINGING:
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS); //状态和所发消息不变
            break;

        case S_CALL_STANDBY:
        case S_CALL_SS1WaitIdleCAS:
			if (SS1Cfg.ucLSIdle != 0xff)
			{
				SendCAS(pCh, (SS1Cfg.ucLSIdle << 2) | SS1Cfg.btCasCD);
			}
			else
			{
				SendCAS(pCh, (LS_CAS_IDLE << 2) | SS1Cfg.btCasCD);
			}

            if (p->wCallStep == S_CALL_SS1WaitIdleCAS)
                Ss1ToStep(pCh, S_CALL_STANDBY);

            break;

            //default :  //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=CAS11 OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
        } //end of E_SS1_CAS11:p->wCallStep

        break;

    case E_TIMER_8MS:
        switch (p->wCallStep)
        {
        case S_CALL_SS1WaitIdleCAS:

            switch (SS1Cfg.nSendIdleState)  //update by JK Shi for 杭州冠和, 根据实际测试修正此出bug
            {
            case 0: SendCAS(pCh, (LS_CAS_NULL<<2) | SS1Cfg.btCasCD); break;
            case 1: SendCAS(pCh, (LS_CAS_IDLE<<2) | SS1Cfg.btCasCD); break;
            }

            Ss1OnClear(pCh);

            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_PICKUPED:

            if (++p->dwTimeCnt == (DWORD)SS1Cfg.nLS_WaitPickup) //modified by xxh for add(DWORD) for warning, 2006.10.19
                Ss1ToStep(pCh, S_CALL_TALKING);

            break;

            //added by lgr for sc533 lineside支持闪断
        case S_CALL_SS1WaitFlashEnd:
            if (++p->dwTimeCnt > SS1Cfg.nFlashTime) //(DWORD)SS1Cfg.nLS_Flash)  //0.7s  700/8 = 88
            {
                Ss1ToStep(pCh, S_CALL_FlashEnd);
                //SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);//masked by gaoliang for SC-3208 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
				//+++START+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21

				if (SS1Cfg.ucLSFlashEnd != 0xff)
				{
					SendCAS(pCh, (SS1Cfg.ucLSFlashEnd << 2) | SS1Cfg.btCasCD);
				}
				else
				{
					if (SS1Cfg.nSs1ProtocolType == 1)
					{
						SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);
					} 
					else
					{
						SendCAS(pCh, (LS_CAS_PICKUPEx << 2) | SS1Cfg.btCasCD);
					}
				}
				//+++END+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
            }

            break;

        case S_CALL_FlashEnd:

            if (++p->dwTimeCnt > 125) // (DWORD)SS1Cfg.nLS_Flash)  //1s  1000/8=625
                //Ss1ToStep(pCh,S_CALL_SS1WaitIdleCAS);
                Ss1ToStep(pCh, S_CALL_TALKING);

            break;

            //added by lgr for sc533 lineside支持闪断

            //default :  //masked by xxh for lineside dbginfo, 2006.11.10
            // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=<%d> OTHER  ch=%d  sts=%d", nEvent, pCh->nAppCh, p->wCallStep);
            // OutputDebugString(szLSDbg);
		//++start++	added by xxh for SC-5127
		case S_CALL_RINGING:				
			if ( ++p->dwTimeCnt > SS1Cfg.nLS_RingTimeout )
				Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS );
		//++end++	added by xxh for SC-5127
        }

        break;

        //default :  //masked by xxh for lineside dbginfo, 2006.11.10
        // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=%d  ch=%d  sts=%d", nEvent, pCh->nAppCh, p->wCallStep);
        // OutputDebugString(szLSDbg);
    }

    return TRUE;
}

//add by JK for 支持ASB, begin
BOOL SS1CallProc_ASB(PCH_INFO pCh, int nEvent)
{
    PCALL_OP p = &pCh->CallOp;
    BOOL  bShowError = FALSE;
    int i = 0;

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
       // wsprintf(szDbgApi, "ASB DbgInfo: Evt=%d  ch=%d  sts=%d", nEvent, pCh->nAppCh, p->wCallStep);
      //  OutputDbgviewMsg(pCh->nAppCh, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif

    switch (nEvent)
    {
    case E_PCM_SYNCOK:     // 事件处理模块:PCM链路同步建立
        Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
        SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_IDLE);
        break;

    case E_PCM_SYNCLOS:     // 事件处理模块:PCM链路同步丢失

        switch (p->wCallStep)
        {
        case S_CALL_UNAVAILABLE:    // “通道不可用”状态
            break;

        case S_CALL_STANDBY:     //“空闲”状态
        case S_CALL_RINGING:     //“振铃”状态
        case S_CALL_SS1WaitIdleCAS   :   // “等待对端示闲”状态
            Ss1ToStep(pCh, S_CALL_UNAVAILABLE);
            break;

        case S_CALL_PICKUPED:     //“摘机”状态
        case S_CALL_TALKING:     //“通话”状态
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            break;

        } //end of E_PCM_SYNCLOS:p->wCallStep

        break;

    case E_APP_PICKUP:       // 应用程序:    摘机命令
        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:

            if (p->nAutoCallType == SS1_AUTOCALL_OUT)  //呼出
            {
                p->dwTimeCnt = 0;
                Ss1ToStep(pCh, S_CALL_PICKUPED);   //“摘机”状态
                EnableRxDtmf(pCh, TRUE);       //话路接通，可以接收DTMF字符

                if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);

                if (pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(pCh);
                    StartToneAnalyze(pCh, NULL);
                }
            }
            else bShowError = TRUE;

            break ;

        case S_CALL_RINGING:
            if (p->nAutoCallType == SS1_AUTOCALL_IN)
            {
                Ss1ToStep(pCh, S_CALL_TALKING);  //“通话”状态
                EnableRxDtmf(pCh, TRUE);   //话路接通，可以接收DTMF字符

                if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);

                if (pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(pCh);
                    StartToneAnalyze(pCh, NULL);
                }
            }
            else bShowError = TRUE;

            break;

        } //end of E_APP_PICKUP:p->wCallStep

        SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_PICKUP);     //发送11xx; 重要

        if (bShowError)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Operation not supported or disabled! ch=%d", pCh->nAppCh);
            return FALSE;
        }

        break;

    case E_APP_HANGUP:       // 应用程序:    挂机命令

        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
        case S_CALL_PICKUPED:
        case S_CALL_RINGING:
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            break;

        case S_CALL_STANDBY:
            break;

        case S_CALL_SS1WaitIdleCAS:
        case S_CALL_PENDING:

            if (p->wCallStep == S_CALL_PENDING)
                Ss1OnClear(pCh);

            Ss1ToStep(pCh, S_CALL_STANDBY);

            break;

        } //end of E_APP_HANGUP:p->wCallStep

        SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_HANGUP);

        break;

    case E_ASB_CAS1:     // 事件处理模块: 检测到CAS信令变化为01
        switch (p->wCallStep)
        {
        case S_CALL_RINGING:
        case S_CALL_TALKING:
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_HANGUP);
            break;


        case S_CALL_STANDBY:
        case S_CALL_SS1WaitIdleCAS:
            //case S_CALL_TALKING:
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_HANGUP);

            if (p->wCallStep == S_CALL_SS1WaitIdleCAS)
                Ss1ToStep(pCh, S_CALL_STANDBY);

            break;

        case S_CALL_PICKUPED:  //状态和所发消息不变

            break;

        }  //end of E_SS1_CAS01:p->wCallStep

        break;

    case E_ASB_CAS2:     // 事件处理模块: 检测到CAS信令变化为00
        switch (p->wCallStep)
        {
            //case S_CALL_RINGING:
            //! Ss1ToStep(pCh, S_CALL_TALKING);
            //SendCAS(pCh, ( SS1Cfg.btCasCD <<2 )| ASB_CAS_PICKUP);
            //break;

        case S_CALL_STANDBY:

            if (p->nAutoCallType == SS1_AUTOCALL_IN)
            {
                Ss1ToStep(pCh, S_CALL_RINGING);  //“振铃”状态，所发消息不变
                SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_IDLE);
            }

            break;

        case S_CALL_TALKING:
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_PICKUP);
            break;

        default : //masked by xxh for lineside dbginfo, 2006.11.10
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_PICKUP);  //通道占用时挂掉后着
        }  //end of E_SS1_CAS00:p->wCallStep

        break;

        //case E_SS1_CAS10:   // 事件处理模块: 检测到CAS信令变化为10
        // wsprintf(szLSDbg,"LineSide DbgInfo: Evt=CAS10 OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
        // OutputDebugString(szLSDbg);  //masked by xxh for lineside dbginfo, 2006.11.10
        // break;

    case E_ASB_CAS3:   // 事件处理模块: 检测到CAS信令变化为11
    case E_ASB_CAS4:   // 事件处理模块: 检测到CAS信令变化为11
        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_PICKUP);
            break;

            //case S_CALL_PICKUPED:
        case S_CALL_RINGING:
            //Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS); //状态和所发消息不变
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_PICKUP);
            break;

        case S_CALL_STANDBY:
            //case S_CALL_SS1WaitIdleCAS:
            Ss1ToStep(pCh, S_CALL_RINGING);
            SendCAS(pCh, (SS1Cfg.btCasCD << 2) | ASB_CAS_PICKUP);
            //if(p->wCallStep == S_CALL_SS1WaitIdleCAS)
            // Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        } //end of E_SS1_CAS11:p->wCallStep

        break;

    case E_TIMER_8MS:
        switch (p->wCallStep)
        {
        case S_CALL_SS1WaitIdleCAS:

            switch (SS1Cfg.nSendIdleState)
            {
            case 0: SendCAS(pCh, (LS_CAS_NULL<<2) | SS1Cfg.btCasCD); break;
            case 1: SendCAS(pCh, (LS_CAS_IDLE<<2) | SS1Cfg.btCasCD); break;
            case 2: SendCAS(pCh, (SS1Cfg.btCasCD<<2) | ASB_CAS_IDLE); break;
            }

            Ss1OnClear(pCh);

            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_PICKUPED:

            if (++p->dwTimeCnt == (DWORD)SS1Cfg.nLS_WaitPickup)
                Ss1ToStep(pCh, S_CALL_TALKING);

            break;

        }

        break;

    }

    return TRUE;
}

//add by JK for 支持ASB, end




//add by JK for sc-3686 支持vps

//#####################################
BOOL SS1CallProc_VPS(PCH_INFO pCh, int nEvent)
{
	PCALL_OP	p = &pCh->CallOp;
	BOOL		bShowError=FALSE;
	int i=0;

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //wsprintf(szDbgApi, "VPS DbgInfo: Evt=%d  ch=%d  sts=%d", nEvent, pCh->nAppCh, p->wCallStep);
       // OutputDbgviewMsg(pCh->nAppCh, szDbgApi); 
    }

#endif

	switch(nEvent)
	{
	case E_PCM_SYNCOK:
		Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);		
		SendCAS(pCh, ( VPS_CAS_IDLE <<2 ) | SS1Cfg.btCasCD);		
		break;

	case E_PCM_SYNCLOS:
		switch(p->wCallStep)
		{
		case S_CALL_UNAVAILABLE:
			break;

		case S_CALL_STANDBY:
		case S_CALL_RINGING:
		case S_CALL_SS1WaitIdleCAS   :
			Ss1ToStep(pCh, S_CALL_UNAVAILABLE);	
			break;

		case S_CALL_PICKUPED:
		case S_CALL_TALKING:
			Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);			
			break;

		}
		break;


	case E_APP_FLASH:
		switch(p->wCallStep)
		{
		case S_CALL_TALKING:
//			if (p->nAutoCallType == SS1_AUTOCALL_IN)
//			{
			SendCAS(pCh, ( VPS_CAS_IDLE << 2 )| SS1Cfg.btCasCD);		//01
			Ss1ToStep(pCh, S_CALL_SS1WaitFlashEnd);
//			}
		default:
			break;
		}
		break;

	case E_APP_PICKUP:
		switch(p->wCallStep)
		{
		case S_CALL_STANDBY:
			if (p->nAutoCallType == SS1_AUTOCALL_OUT)
			{
				p->dwTimeCnt = 0;
				Ss1ToStep(pCh, S_CALL_PICKUPED);
				EnableRxDtmf(pCh, TRUE);
				if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);
				if(pCh->bEnOpTA)
				{
					ClearToneAnalyzeResult(pCh);
					StartToneAnalyze(pCh,NULL);
				}
			}
			else bShowError = TRUE;
			break ;

		case S_CALL_RINGING:
			if (p->nAutoCallType == SS1_AUTOCALL_IN)
			{
				Ss1ToStep(pCh, S_CALL_TALKING);
				EnableRxDtmf(pCh, TRUE);
				if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);
				if(pCh->bEnOpTA)
				{
					ClearToneAnalyzeResult(pCh);
					StartToneAnalyze(pCh,NULL);
				}


				if(pCh->bEnOpTA && !pCh->bEnAMDHandler) 
				{
					pCh->bEnAMDHandler=TRUE;
					ClearAMDResult(pCh);
					StartAMD(pCh);
				}

			}
			else bShowError = TRUE;
			break;

		}

		SendCAS(pCh, 0x0f );

		if(bShowError)
		{
			wErrorCode = C_ERROR_OP_UNOPENED;
			wsprintf(szSsmErrMsg,"Operation not supported or disabled! ch=%d",pCh->nAppCh);
			return FALSE;
		}
		break;

	case E_APP_HANGUP:
		switch(p->wCallStep)
		{
		case S_CALL_TALKING:
		case S_CALL_PICKUPED:
		case S_CALL_RINGING:
			Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
			break;

		case S_CALL_STANDBY:
			break;

		case S_CALL_SS1WaitIdleCAS:
		case S_CALL_PENDING:

			if(p->wCallStep == S_CALL_PENDING)
				Ss1OnClear(pCh);

			Ss1ToStep(pCh, S_CALL_STANDBY);
			break;

		} 

		SendCAS(pCh, ( VPS_CAS_HANGUP << 2 )| SS1Cfg.btCasCD);
		break;

	case E_SS1_CAS00:
		switch(p->wCallStep)
		{
//		case S_CALL_RINGING:			
//			break;

		case S_CALL_STANDBY:
			if (p->nAutoCallType == SS1_AUTOCALL_IN)
			{
				Ss1ToStep(pCh, S_CALL_RINGING);
//				SendCAS(pCh, ( VPS_CAS_PICKUP << 2 )| SS1Cfg.btCasCD);
			}
			break;

		default :
			break;
//			SendCAS(pCh, ( VPS_CAS_PICKUP <<2 )| SS1Cfg.btCasCD);
		}
		break;


	case E_SS1_CAS01:
		switch(p->wCallStep)
		{

		case S_CALL_TALKING:
		case S_CALL_SS1WaitFlashEnd:
		case S_CALL_FlashEnd:
//			SendCAS(pCh,  0x0d );

				break;

		case S_CALL_STANDBY:
		case S_CALL_SS1WaitIdleCAS:			
			SendCAS(pCh, ( VPS_CAS_IDLE <<2 )| SS1Cfg.btCasCD);
			if(p->wCallStep == S_CALL_SS1WaitIdleCAS)
				Ss1ToStep(pCh, S_CALL_STANDBY);
			break;

		case S_CALL_PICKUPED:
			break;

		}
		break;


	case E_SS1_CAS10:
		break;

	case E_SS1_CAS11:
		switch(p->wCallStep)
		{
		case S_CALL_TALKING:
//			if (p->nAutoCallType == SS1_AUTOCALL_IN)
			{
				Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
//					SendCAS(pCh, ( VPS_CAS_PICKUP << 2 )| SS1Cfg.btCasCD);
			}
		}
		break;

	case E_TIMER_8MS:
		switch(p->wCallStep)
		{
		case S_CALL_SS1WaitIdleCAS:
			SendCAS(pCh, ( VPS_CAS_IDLE<<2) | SS1Cfg.btCasCD); 

			Ss1OnClear(pCh);
			Ss1ToStep(pCh, S_CALL_STANDBY);
			break;

		case S_CALL_PICKUPED:
			if(++p->dwTimeCnt == (DWORD)SS1Cfg.nLS_WaitPickup)
				Ss1ToStep(pCh, S_CALL_TALKING);
			break;


		case S_CALL_SS1WaitFlashEnd:
			if(++p->dwTimeCnt > SS1Cfg.nFlashTime)
			{
				Ss1ToStep(pCh,S_CALL_FlashEnd);			
				SendCAS(pCh, 0x0f );
			}
			break;

		case S_CALL_FlashEnd:
			if(++p->dwTimeCnt > 1250)
				Ss1ToStep(pCh,S_CALL_TALKING);
			break;


		}
		break;

	}

	return TRUE;
}

//#####################################

//add by fangbo for OS-9572, 2016-12-14
BOOL SS1CallProc_HotLine(PCH_INFO pCh, int nEvent)
{
    PCALL_OP p = &pCh->CallOp;
    BOOL  bShowError = FALSE;
    int i = 0;

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
      //  wsprintf(szDbgApi, "LineSide DbgInfo: Evt=%d  ch=%d  sts=%d", nEvent, pCh->nAppCh, p->wCallStep);
        //OutputDebugString(szDbgApi);     //masked by xxh for write api to log, 2006.12.14
      //  OutputDbgviewMsg(pCh->nAppCh, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif

    switch (nEvent)
    {
    case E_PCM_SYNCOK:     // 事件处理模块:PCM链路同步建立
        Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
		if (SS1Cfg.ucLSIdle != 0xff)
		{
			SendCAS(pCh, (SS1Cfg.ucLSIdle << 2) | SS1Cfg.btCasCD);
		}
		else
		{
			SendCAS(pCh, (LS_CAS_IDLE << 2) | SS1Cfg.btCasCD);
		}
		p->nPendingReason = 0;	//clear pending reason,when sync build! DS-14298
        break;
		
	case E_APP_SETKB:   // 应用程序：    设置后向应答信号(被叫用户状态)命令

        if (p->wCallStep == S_CALL_PENDING && p->nPendingReason == PEND_WaitBckStpMsg)
        {
            Ss1ToStep(pCh, S_CALL_RINGING);
        }

        break;

    case E_PCM_SYNCLOS:     // 事件处理模块:PCM链路同步丢失

        switch (p->wCallStep)
        {
        case S_CALL_UNAVAILABLE:    // “通道不可用”状态
            break;

        case S_CALL_STANDBY:     //“空闲”状态
        case S_CALL_RINGING:     //“振铃”状态
        case S_CALL_SS1WaitIdleCAS   :   // “等待对端示闲”状态
            Ss1ToStep(pCh, S_CALL_UNAVAILABLE);
            break;

        case S_CALL_PICKUPED:     //“摘机”状态
        case S_CALL_TALKING:     //“通话”状态
            //Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);//masked by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
            p->nPendingReason = PEND_PcmSyncLos;
            Ss1ToStep(pCh, S_CALL_PENDING);
			//+++END+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
            break;

        } //end of E_PCM_SYNCLOS:p->wCallStep

        break;

        //added by lgr for sc533 lineside支持闪断
    case E_APP_FLASH:
        switch (p->wCallStep)
        {
        case S_CALL_TALKING:

			if (SS1Cfg.ucLSFlashStart != 0xff)
			{
				SendCAS(pCh, (SS1Cfg.ucLSFlashStart << 2) | SS1Cfg.btCasCD);
			}
			else
			{
				if (SS1Cfg.nSs1ProtocolType == 1)
				{
					SendCAS(pCh, (LS_CAS_PICKUP << 2) | SS1Cfg.btCasCD);
				} 
				else
				{
					SendCAS(pCh, (LS_CAS_PICKUPEx << 2) | SS1Cfg.btCasCD);
				}
			}
			//+++END+++added by gaoliang for SC-3208 for 客户提供的协议需要我方在摘机的时候发cas的AB 11 2009/07/21
            Ss1ToStep(pCh, S_CALL_SS1WaitFlashEnd);

        default:
            break;
        }

        break;

        //added by lgr for sc533 lineside支持闪断

    case E_APP_PICKUP:       // 应用程序:    摘机命令
        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:
            if (p->nAutoCallType == SS1_AUTOCALL_OUT)  //呼出
            {
                p->dwTimeCnt = 0;
                Ss1ToStep(pCh, S_CALL_PICKUPED);   //“摘机”状态
            }
            else bShowError = TRUE;

            break ;

        case S_CALL_RINGING:
            if (p->nAutoCallType == SS1_AUTOCALL_IN)
            {
                Ss1ToStep(pCh, S_CALL_TALKING);  //“通话”状态
                EnableRxDtmf(pCh, TRUE);   //话路接通，可以接收DTMF字符
            }
            else bShowError = TRUE;

            break;

        } //end of E_APP_PICKUP:p->wCallStep

        if (bShowError)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Operation not supported or disabled! ch=%d", pCh->nAppCh);
            return FALSE;
        }

        break;

    case E_APP_HANGUP:       // 应用程序:    挂机命令
        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
        case S_CALL_PICKUPED:
        case S_CALL_RINGING:
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
			SendCAS(pCh, 0x5);
            break;

        case S_CALL_STANDBY:
            break;

        case S_CALL_SS1WaitIdleCAS:
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			Ss1ToStep(pCh, S_CALL_STANDBY);
			break;
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
        case S_CALL_PENDING:    //add by JK Shi for 福建华呼-使用北电交换机lineside
			//+++START+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20
			switch (p->nPendingReason)
            {
            case PEND_PcmSyncLos:
				Ss1OnClear(pCh);
                Ss1ToStep(pCh, S_CALL_UNAVAILABLE);
                break;
			default:
				Ss1OnClear(pCh);
                Ss1ToStep(pCh, S_CALL_STANDBY);
				break;
			}
			//+++END+++added by gaoliang for SC-3268 for 需要：通话时断线，通道进入挂起状态/2009/07/20

        } //end of E_APP_HANGUP:p->wCallStep

        //SendCAS(pCh, (LS_CAS_HANGUP << 2) | SS1Cfg.btCasCD);    //发送01xx; 重要

        break;
		
	case E_APP_CHRESERVE:   // 应用程序：    呼出保留命令
		
		switch (p->wCallStep)
		{
		case S_CALL_STANDBY:
			Ss1ToStep(pCh, S_CALL_TALKING);
			SendCAS(pCh, 0xf);

		default:
			break;
		}
        
        break;

	case E_SS1_CAS00:     // 事件处理模块: 检测到CAS信令变化为00
        switch (p->wCallStep)
        {
        case S_CALL_RINGING:
			p->dwTimeCnt = 0L ;				//reset counter //added by xxh for SC-5127
            break;

        case S_CALL_STANDBY:

            if (p->nAutoCallType == SS1_AUTOCALL_IN)
                Ss1ToStep(pCh, S_CALL_RINGING);  //“振铃”状态，所发消息不变

            break;

        default : //masked by xxh for lineside dbginfo, 2006.11.10
            //SendCAS(pCh, (LS_CAS_HANGUP << 2) | SS1Cfg.btCasCD);  //通道占用时挂掉后着
            break;
        }  //end of E_SS1_CAS00:p->wCallStep

        break;

    case E_SS1_CAS01:     // 事件处理模块: 检测到CAS信令变化为01
        switch (p->wCallStep)
        {
        case S_CALL_RINGING:
            //added by lgr for sc533 lineside支持闪断
        case S_CALL_TALKING:
        case S_CALL_SS1WaitFlashEnd:
        case S_CALL_FlashEnd:
            
            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_STANDBY:
        case S_CALL_SS1WaitIdleCAS:
            if (p->wCallStep == S_CALL_SS1WaitIdleCAS)
                Ss1ToStep(pCh, S_CALL_STANDBY);

            break;

        case S_CALL_PICKUPED:  //状态和所发消息不变
            break;

        }  //end of E_SS1_CAS01:p->wCallStep

        break;

    case E_SS1_CAS10:   // 事件处理模块: 检测到CAS信令变化为10
        //wsprintf(szLSDbg,"LineSide DbgInfo: Evt=CAS10 OTHER  ch=%d  sts=%d", pCh->nAppCh, p->wCallStep);
        //OutputDebugString(szLSDbg);  //masked by xxh for lineside dbginfo, 2006.11.10
        break;

    case E_SS1_CAS11:   // 事件处理模块: 检测到CAS信令变化为11
        switch (p->wCallStep)
        {
        case S_CALL_TALKING:
            Ss1ToStep(pCh, S_CALL_PENDING);  //add by JK Shi for 福建华呼-使用北电交换机lineside
            break;

        case S_CALL_PICKUPED:
        case S_CALL_RINGING:
            Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS); //状态和所发消息不变
            break;

        case S_CALL_STANDBY:
        case S_CALL_SS1WaitIdleCAS:

            if (p->wCallStep == S_CALL_SS1WaitIdleCAS)
                Ss1ToStep(pCh, S_CALL_STANDBY);
			else
			{
				p->nPendingReason = PEND_WaitBckStpMsg;
				Ss1ToStep(pCh, S_CALL_PENDING);
			}

            break;

        } //end of E_SS1_CAS11:p->wCallStep

        break;

    case E_TIMER_8MS:
        switch (p->wCallStep)
        {
        case S_CALL_SS1WaitIdleCAS:

            Ss1OnClear(pCh);

            Ss1ToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_PICKUPED:

            if (++p->dwTimeCnt == (DWORD)SS1Cfg.nLS_WaitPickup) //modified by xxh for add(DWORD) for warning, 2006.10.19
                Ss1ToStep(pCh, S_CALL_TALKING);

            break;
		case S_CALL_PENDING:
			switch (p->nPendingReason)
            {
            case PEND_WaitBckStpMsg: //等候应用程序设置后向KB信号
				//Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS);
                break;
            }
			break;

            //added by lgr for sc533 lineside支持闪断
        case S_CALL_SS1WaitFlashEnd:
            if (++p->dwTimeCnt > SS1Cfg.nFlashTime) //(DWORD)SS1Cfg.nLS_Flash)  //0.7s  700/8 = 88
            {
                Ss1ToStep(pCh, S_CALL_FlashEnd);
            }

            break;
			
		case S_CALL_Ss1OutWaitBwdAck:
            if (p->dwTimeCnt > SS1Cfg.dwMaxWaitOccupyAckTime)
            {
                p->wAutoDialFailReason = ATDL_SS1WaitOccupyAckTimeout; // 失败原因：等待占用应答信号超时
                SetAutoDialResult(pCh, DIAL_NO_DIALTONE);
                p->nPendingReason = SS1OUT_NOBWDACK;
                Ss1ToStep(pCh, S_CALL_PENDING);
            }

            break;

        case S_CALL_FlashEnd:

            if (++p->dwTimeCnt > 125) // (DWORD)SS1Cfg.nLS_Flash)  //1s  1000/8=625
                Ss1ToStep(pCh, S_CALL_TALKING);

            break;

            //added by lgr for sc533 lineside支持闪断

		//++start++	added by xxh for SC-5127
		case S_CALL_RINGING:				
			if ( ++p->dwTimeCnt > SS1Cfg.nLS_RingTimeout )
				Ss1ToStep(pCh, S_CALL_SS1WaitIdleCAS );
		//++end++	added by xxh for SC-5127
        }

        break;

    }

    return TRUE;
}

//函数功能：接收和发送的ABCD位码和R2输出到日志文件或者DebugView
void Ss1PrintMsg(int ch , BYTE ucValue, int FlagRX, BOOL bCas)
{
char	mode[10];
	char	szSs1LogFileName[MAX_PATH];
	char	szInPutDbgInfo[1024];
	char	szFileForSeatch[MAX_PATH];
	char	szFileForSeatchTemp[MAX_PATH];
	HANDLE	hFileSearch;
	WIN32_FIND_DATA FileData;
	SYSTEMTIME		ttime,*t;
	t=&ttime;
    int nSS1FlushError = 0;

	if (ch == -1)	//error ch!
	{
		return;
	}
	strcpy(mode, FlagRX==1 ? "RX" : "TX");	
	
#ifdef OCT_LINUX
	struct tm* ptm;
	struct timeval valtime;
	gettimeofday(&valtime, NULL);
	ptm = localtime(&valtime.tv_sec);

	if(bCas)
	{//cas
		wsprintf(szInPutDbgInfo,"%04d-%02d-%02d  %02d:%02d:%02d.%03d chid=%04d %s CAS=0x%x\n",	
					 ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday, ptm->tm_hour, ptm->tm_min, ptm->tm_sec,valtime.tv_usec / 1000,
					 ch,mode, ucValue);
	}
	else
	{//r2
		wsprintf(szInPutDbgInfo,"%04d-%02d-%02d  %02d:%02d:%02d.%03d chid=%04d %s R2=0x%x\n",	
					 ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday, ptm->tm_hour, ptm->tm_min, ptm->tm_sec,valtime.tv_usec / 1000,
					 ch,mode, ucValue);
	}
	
	debug_print(LOG_INFO,szInPutDbgInfo);

/*	wsprintf(szInPutDbgInfo,"%04d-%02d-%02d  %02d:%02d:%02d.%03d",ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday, ptm->tm_hour, ptm->tm_min, ptm->tm_sec,valtime.tv_usec / 1000);
				

	if (DbgIsdnLog.nSyslogLevel >= 6)
	{
		if (pcDebug!=NULL)//输出调试信息
		{
			syslog(SYSLOG_INFO_LEVEL,pcDebug);
		} 
		else
		{
			//输出信息到日志文件或者DebugView
			if(DbgIsdnLog.nIsdnLogEnable==OUTPUT_TO_LOG)//写入日志文件
			{
				if (DbgIsdnLog.nISDNDecode)//解码后写入文件
				{
					DSS1DecodeL3(LinkerNum,ptr,Length,0,Rx);
				} 
				else//不解码直接写入文件
				{
					//获取输出的信息
					wsprintf(timebuf,"%04d-%02d-%02d  %02d:%02d:%02d.%03d",ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday, ptm->tm_hour, ptm->tm_min, ptm->tm_sec,valtime.tv_usec / 1000);
					if(Rx==1)
						wsprintf(RxOrTx,"%s","RX ");
					else
						wsprintf(RxOrTx,"%s","TX ");
					//判断用户侧还是网络侧
					if (nUserOrNet==0)
						wsprintf(szUserOrNet,"%s","User");
					else
						wsprintf(szUserOrNet,"%s","Net ");

					memset(bufTemp,0,1024);
					for(int i=0;i<Length;i++)
					{
							wsprintf(bufTemp+i*3," %02x ",(unsigned char )*(ptr+i));
					}
					wsprintf(bufTemp1,"isdnlog:%s [%d] [%s] [%s] %s\n",timebuf,LinkerNum,szUserOrNet,RxOrTx,bufTemp);
					syslog(SYSLOG_INFO_LEVEL,bufTemp1);
				}
			}
		}
	}*/

	
#else
	GetLocalTime(t);
	EnterCriticalSection(&DbgLog.csOpSs1LogFile);
	if (DbgLog.nSs1LogEnable==OUTPUT_TO_LOG&&t->wHour != DbgLog.nSs1LogOldHour
		||DbgLog.nSs1LogEnable==OUTPUT_TO_LOG&&DbgLog.nSs1LogOldHour==-1)//过了一个小时
	{
		
		if (++DbgLog.nSs1LogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nSs1LogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nSs1LogHourCnt=1;
			if (DbgLog.nSs1LogCreatMode==CREAT_LOG_FILE_BY_CH)
			{
				if (DbgLog.bIsGetChType==FALSE)
				{
					/****start added by tlg for Q5315-8 BUG26**2012.07.19***/
					int nBId;
					for(nBId = 0;nBId < Cfg.nTotalBoards;nBId++)
					{
						if(Board[nBId].nState !=BS_USABLE)
						{
							break;
						}
					}
					if( nBId == Cfg.nTotalBoards )
					{
						GetChTypeForLog();
					}
					/****end added by tlg for Q5315-8 BUG26**2012.07.19***/
				
					DbgLog.bIsGetChType=TRUE;
				}
				for (int i=0;i<Cfg.nMaxAppCh;i++)
				{
					if (DbgLog.nChTypeForLog[i]==SS1_CH_FOR_LOG)
					{
						if (DbgLog.lpSs1LogFileHandleList[i])
						{
							fclose(DbgLog.lpSs1LogFileHandleList[i]);
						}
					}
				}
			}
			else if (DbgLog.lpSs1LogFileHandle)
			{
				fclose(DbgLog.lpSs1LogFileHandle);
			}
			if (++DbgLog.nSs1LogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_SS1_LOG);
				DbgLog.nSs1LogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nSs1LogHourCnt=0;
				DbgLog.nSs1LogPeriodCnt=0;
				DbgLog.nSs1LogOldHour=-1;
				
			}
			else
			{
				if (DbgLog.nSs1LogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
				{
					if (DbgLog.nSs1LogCreatMode==CREAT_LOG_FILE_BY_CH)
					{
						for (int i=0;i<Cfg.nMaxAppCh;i++)
						{
							if(DbgLog.nChTypeForLog[i]==SS1_CH_FOR_LOG)
							DeleteFile(DbgLog.lpSs1LogByChFileList[i][(DbgLog.nSs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
						}
					}
					else
					DeleteFile(DbgLog.lpSs1LogFileList[(DbgLog.nSs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
				}
			
				strcpy(szFileForSeatch, DbgLog.szSetLogDirectory);
#ifdef OS_LINUX
				strcat(szFileForSeatch, "/ShCtiLog");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiLog");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);

#ifdef OS_LINUX
				strcat(szFileForSeatch, "/ShCtiSs1Log");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiSs1Log");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);

				if (DbgLog.nSs1LogCreatMode==CREAT_LOG_FILE_BY_CH)
				{
					strcpy(szFileForSeatchTemp,szFileForSeatch);
					for (int i=0;i<Cfg.nMaxAppCh;i++)
					{
						if (DbgLog.nChTypeForLog[i]==SS1_CH_FOR_LOG)
						{
#ifdef OS_LINUX
							sprintf(szSs1LogFileName,"/ShCtiSs1_Ch%04d_%04d%02d%02d%02d.log",i,t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
							sprintf(szSs1LogFileName,"\\ShCtiSs1_Ch%04d_%04d%02d%02d%02d.log",i,t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
							strcat(szFileForSeatch, szSs1LogFileName);
							if (DbgLog.nLogMaxKeep!=-1)
							{
								strcpy(DbgLog.lpSs1LogByChFileList[i][(DbgLog.nSs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
							}
							if (DbgLog.bLogOverWrite==TRUE)
							{
								DbgLog.lpSs1LogFileHandleList[i] = fopen(szFileForSeatch,"w");
							} 
							else
							{
								DbgLog.lpSs1LogFileHandleList[i] = fopen(szFileForSeatch,"aw");
							}
							strcpy(szFileForSeatch,szFileForSeatchTemp);
						}
					}
				}
				else
				{
#ifdef OS_LINUX
					sprintf(szSs1LogFileName,"/ShCtiSs1_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
					sprintf(szSs1LogFileName,"\\ShCtiSs1_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
					strcat(szFileForSeatch, szSs1LogFileName);
					if (DbgLog.nLogMaxKeep!=-1)
					{
						strcpy(DbgLog.lpSs1LogFileList[(DbgLog.nSs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
					}
					if (DbgLog.bLogOverWrite==TRUE)
					{
						DbgLog.lpSs1LogFileHandle = fopen(szFileForSeatch,"w");
					}
					else
					{
						DbgLog.lpSs1LogFileHandle = fopen(szFileForSeatch,"aw");
					}
				}
			}
		}
		DbgLog.nSs1LogOldHour=t->wHour;
	}
	LeaveCriticalSection(&DbgLog.csOpSs1LogFile);

	//输出信息到日志文件或者DebugView
	if(bCas)
	{
		if(DbgLog.nSs1LogEnable==OUTPUT_TO_LOG)//写入日志文件
		{
			EnterCriticalSection(&DbgLog.csOpSs1LogFile);
			if (DbgLog.nSs1LogCreatMode==CREAT_LOG_FILE_BY_CH
				&&DbgLog.lpSs1LogFileHandleList[ch])
			{
				fprintf(DbgLog.lpSs1LogFileHandleList[ch],"%s  [%02d:%02d:%02d:%03d]   ch=%d\tCAS=%x\n",	
					 mode, t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				nSS1FlushError=fflush(DbgLog.lpSs1LogFileHandleList[ch]);
			}
			else if(DbgLog.lpSs1LogFileHandle)//检查文件句柄
			{
				fprintf(DbgLog.lpSs1LogFileHandle,"%s  [%02d:%02d:%02d:%03d]   ch=%d\tCAS=%x\n",	
					 mode, t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				nSS1FlushError=fflush(DbgLog.lpSs1LogFileHandle);
			}
			LeaveCriticalSection(&DbgLog.csOpSs1LogFile);
		}
		else if(DbgLog.nSs1LogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
		{
				wsprintf(szInPutDbgInfo,"%s  [%02d:%02d:%02d:%03d]   ch=%d\tCAS=%x\n",	
					 mode, t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				OutputDebugString(szInPutDbgInfo);
		}
	}
	else
	{
		if(DbgLog.nSs1LogEnable==OUTPUT_TO_LOG)//写入日志文件
		{
			EnterCriticalSection(&DbgLog.csOpSs1LogFile);
			if (DbgLog.nSs1LogCreatMode==CREAT_LOG_FILE_BY_CH
				&&DbgLog.lpSs1LogFileHandleList[ch])
			{
				fprintf(DbgLog.lpSs1LogFileHandleList[ch],"%s  [%02d:%02d:%02d:%03d]   ch=%d\tR2=%x\n",
					   mode, t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				nSS1FlushError=fflush(DbgLog.lpSs1LogFileHandleList[ch]);
			}
			else if(DbgLog.lpSs1LogFileHandle)//检查文件句柄
			{
				fprintf(DbgLog.lpSs1LogFileHandle,"%s  [%02d:%02d:%02d:%03d]   ch=%d\tR2=%x\n",
					   mode, t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				nSS1FlushError=fflush(DbgLog.lpSs1LogFileHandle);
			}
			LeaveCriticalSection(&DbgLog.csOpSs1LogFile);
		}
		else if(DbgLog.nSs1LogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
		{
			wsprintf(szInPutDbgInfo,"%s  [%02d:%02d:%02d:%03d]   ch=%d\tR2=%x\n",
					   mode, t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
			OutputDebugString(szInPutDbgInfo);
		}
	}
		if(nSS1FlushError!=0)
			DbgLog.nSs1LogEnable=0;
#endif
}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//add by JK for 1#信令接续中支持发送cas信号, begin
int WINAPI SsmSetSendCASFlag(int ch, int nCASFlag)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetSendCASFlag(%d,%d): ", ch, (int)nCASFlag);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    pCh->nSS1SendCASFlag = nCASFlag;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

int WINAPI SsmGetSendCASFlag(int ch, int* pCASFlag)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetGendCASFlag(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSS1(pCh, TRUE)) return -1;

    if (pCh->nSS1SendCASFlag == 1)
        *pCASFlag = 1;
    else
        *pCASFlag = 0;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//add by JK for 1#信令接续中支持发送cas信号, end
