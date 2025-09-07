//文件名称：DigitalTelRecFunc.h
//摘    要：数字电话录音相关函数声明
//

#ifdef _DTRC_CPP
#define DTRC_CPP
#else
#define DTRC_CPP extern
#endif

//+++START+++ added by yxh for DST, 2006.6.15
DTRC_CPP int DTRCGetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr);
DTRC_CPP char* DTRCGetLCDStrA(PCH_INFO pCh);
DTRC_CPP int DTRCGetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr);
DTRC_CPP void DTRCClearDKeyStr(PCH_INFO pCh);
//+++ END +++ added by yxh for DST, 2006.6.15

DTRC_CPP void DTRCBasicProcInit(int nBId);
//DTRC_CPP void DTRCInitCallProc(PCH_INFO pCh, BOOL bFisrtTime); //masked by yxh for DST, 2006.6.15
//DTRC_CPP void DTRC_OnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem);	//masked by wangfeng for os-545, 2011.12.07
DTRC_CPP void DTRC_OnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem, BOOL bCasLogDebug);	//added by wangfeng for os-545, 2011.12.07

//--------------------------------Alcatel-----------------------------------------START
DTRC_CPP void AlctelCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void AlctelGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Alcatel-------------------------------------------END

//+++START+++ added by yxh for Siemens, 2005.02.02
//---------------------------------Siemens----------------------------------------START
DTRC_CPP void SiemensCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void SiemensGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------Siemens--------------------------------------------END
//+++ END +++ added by yxh for Siemens, 2005.02.02

//+++START+++ added by yxh for Meridian, 2005.02.02
//---------------------------------Meridian----------------------------------------START
DTRC_CPP void MeridianCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void MeridianGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------Meridian--------------------------------------------END
//+++ END +++ added by yxh for Meridian, 2005.02.02

//+++START+++ added by yxh for TADICOM, 2005.03.28
//---------------------------------TADICOM----------------------------------------START
DTRC_CPP void TadicomCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void TadicomGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------TADICOM--------------------------------------------END
//+++ END +++ added by yxh for TADICOM, 2005.03.28

//+++START+++ added by yxh for AVAYA, 2005.04.14
//---------------------------------AVAYA----------------------------------------START
DTRC_CPP void AvayaCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void AvayaGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------AVAYA--------------------------------------------END
//+++ END +++ added by yxh for AVAYA, 2005.04.14

//+++START+++ added by yxh for Panasonic, 2005.07.07
//---------------------------------AVAYA----------------------------------------START
DTRC_CPP void PanasonicCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void PanasonicGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//---------------------------------AVAYA--------------------------------------------END
//+++ END +++ added by yxh for Panasonic, 2005.07.07

//+++START+++ added by yxh for Siemens AC, 2005.02.02
//---------------------------------Siemens AC----------------------------------------START
DTRC_CPP void SiemensACCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void SiemensACGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------Siemens AC--------------------------------------------END
//+++ END +++ added by yxh for Siemens AC, 2005.02.02

//+++START+++ added by yxh for Siemens ACWIN, 2005.02.02
//---------------------------------Siemens ACWIN----------------------------------------START
DTRC_CPP void SiemensACWINCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void SiemensACWINGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------Siemens ACWIN--------------------------------------------END
//+++ END +++ added by yxh for Siemens ACWIN, 2005.02.02

//+++START+++ added by yxh for Meridian 2250, 2005.08.03
//---------------------------------Meridian2250----------------------------------------START
DTRC_CPP void Meridian2250CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Meridian2250GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------Meridian2250--------------------------------------------END
//+++ END +++ added by yxh for Meridian 2250, 2005.08.03

//+++START+++ added by yxh for DTRC Improve, 2005.08.31
DTRC_CPP void DTRCCallProc(PCH_INFO pCh, int nEvent, WORD wLen, PUCHAR pucData);
//--------------------------------Ericsson----------------------------------------START
DTRC_CPP void EricssonCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Ericsson4222CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void EricssonGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Ericsson------------------------------------------END
//+++ END +++ added by yxh for DTRC Improve, 2005.08.31

//+++START+++ added by yxh for Meridian2616, 2005.09.02
//---------------------------------Meridian2616----------------------------------------START
DTRC_CPP void Meridian2616CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Meridian2616GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//-------------------------------Meridian2616--------------------------------------------END
//+++ END +++ added by yxh for Meridian2616, 2005.09.02

//+++START+++ added by yxh for NEC, 2005.09.06
//--------------------------------NEC----------------------------------------START
DTRC_CPP void NecCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//DTRC_CPP void NecGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData); //masked by lgj for 24DST Release, 2007.01.15
DTRC_CPP void NecGetLCDInfo(PPHONE_LCD pPhoneLcd, WORD wLcdLen, PUCHAR pucLCDData);
DTRC_CPP void CombLCDInfo(PCH_INFO pCh, int nLineCount);
//--------------------------------NEC------------------------------------------END
//+++ END +++ added by yxh for NEC, 2005.09.06

//+++START+++ added by yxh for EON, 2005.09.06
//--------------------------------EON----------------------------------------START
DTRC_CPP void EonCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void EonGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------EON------------------------------------------END
//+++ END +++ added by yxh for EON, 2005.09.06

//+++START+++ added by yxh for HARRIS, 2005.10.18
//--------------------------------HARRIS----------------------------------------START
DTRC_CPP void HarrisCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void HarrisGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------HARRIS------------------------------------------END
//+++ END +++ added by yxh for HARRIS, 2005.10.18

//+++START+++ added by yxh for TOSHIBA, 2005.11.01
//--------------------------------TOSHIBA----------------------------------------START
DTRC_CPP void ToshibaCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void ToshibaGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------TOSHIBA------------------------------------------END
//+++ END +++ added by yxh for TOSHIBA, 2005.11.01

//+++START+++ added by yxh for NEC DTP-32D-IU, 2005.11.08
//--------------------------------NEC DTP-32D-IU----------------------------------------START
DTRC_CPP void NecDTP32DIUCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void NecDTP32DIUGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------NEC DTP-32D-IU------------------------------------------END
//+++ END +++ added by yxh for NEC DTP-32D-IU, 2005.11.08

//+++START+++ added by yxh for Ericsson MD150+4223/4224, 2005.11.23
//--------------------------------Ericsson MD150+4223/4224----------------------------------------START
DTRC_CPP void EricssonMD150L4223CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void EricssonMD150L4223GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
DTRC_CPP void EricssonMD150L4224CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void EricssonMD150L4224GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Ericsson MD150+4223/4224------------------------------------------END
//+++ END +++ added by yxh for Ericsson MD150+4223/4224, 2005.11.23

//+++START+++ added by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24
//--------------------------------Panasonic KXTDA100+KXT7665----------------------------------------START
DTRC_CPP void Panasonic7665CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Panasonic7665GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Panasonic KXTDA100+KXT7665----------------------------------------END
//+++END+++  added by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24

//+++START+++ added by lgj for Alcatel OXE+4029 new,2006.03.17
//--------------------------------Alcatel OXE+4029----------------------------------------START
DTRC_CPP void Alctel4029CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//--------------------------------Alcatel OXE+4029----------------------------------------END
//+++END+++  added by lgj for Alcatel OXE+4029 new,2006.03.17

//+++START+++ added by lgj for Alcatel 4400+4059 new,2006.03.21
//--------------------------------Alcatel 4400+4059----------------------------------------START
DTRC_CPP void Alctel4059CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//--------------------------------Alcatel 4400+4059----------------------------------------END
//+++END+++  added by lgj for Alcatel 4400+4059 new,2006.03.21

//+++START+++ added by lgj for Philips 两线, 2006.03.15
//--------------------------------Philips 两线----------------------------------------START
DTRC_CPP void PhilipsD325CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//--------------------------------Philips 两线------------------------------------------END
//+++END+++  added by lgj for Philips 两线, 2006.03.15

//+++START+++ added by yxh for Alcatel4300, 2005.12.27
//--------------------------------ALCATEL4300----------------------------------------START
DTRC_CPP void Alcatel4300CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Alcatel4300GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------ALCATEL4300------------------------------------------END
//+++ END +++ added by yxh for Alcatel4300, 2005.12.27

//+++START+++ added by lgj for Philips 四线, 2006.04.10
//--------------------------------Philips 四线----------------------------------------START
DTRC_CPP void PhilipsD330CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//--------------------------------Philips 四线------------------------------------------END
//+++ END +++ added by lgj for Philips 四线, 2006.04.10

//+++start+++ masked by xudong for sc-6280, 2011.05.25
/*
//+++start+++ added by lgj for NEC Aspila EX, 2006.04.29
//--------------------------------NEC IP1WW-12TXH----------------------------------------START
DTRC_CPP void NecIP1WW12TXHCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void NecIP1WW12TXHGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------NEC IP1WW-12TXH------------------------------------------END
//+++ end +++ added by lgj for NEC Aspila EX, 2006.04.29
*/
//+++ end +++ added by xudong for sc-6280, 2011.05.25

//+++START+++ added by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29
//--------------------------------TOSHIBA CTX670+DKT-3020----------------------------------------START
DTRC_CPP void ToshibaCTX670CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void ToshibaCTX670GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------TOSHIBA CTX670+DKT-3020------------------------------------------END
//+++ END +++ added by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29

//+++start+++ added by lgj for Alcatel 4400+4049 new,2006.05.11
//--------------------------------Alcatel 4400+4049----------------------------------------START
DTRC_CPP void Alcatel4049CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//--------------------------------Alcatel 4400+4049----------------------------------------END
//+++ end +++ added by lgj for Alcatel 4400+4049 new,2006.05.11

//+++START+++ added by lgj for HARRIS2B, 2006.05.12
//--------------------------------HARRIS2B----------------------------------------START
DTRC_CPP void Harris2BCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//--------------------------------HARRIS2B------------------------------------------END
//+++ END +++ added by lgj for HARRIS2B, 2006.05.12

//+++START+++ added by lgj for HARRIS H-2020, 2006.06.29
//--------------------------------HARRIS----------------------------------------START
DTRC_CPP void HarrisOptic1CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void HarrisOptic1GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------HARRIS------------------------------------------END
//+++ END +++ added by lgj for HARRIS H-2020, 2006.06.29

//+++START+++ added by lgj for Alcatel OXE+4011 new,2006.06.29
//--------------------------------Alcatel OXE+4011----------------------------------------START
DTRC_CPP void Alcatel4011CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Alcatel4011GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Alcatel OXE+4011----------------------------------------END
//+++END+++  added by lgj for Alcatel OXE+4011 new,2006.06.29

//+++START+++ added by lgj for Panasonic KXTDA100+KXT7433 new,2006.06.29
//--------------------------------Panasonic KXTDA100+KXT7433----------------------------------------START
DTRC_CPP void Panasonic7433CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void Panasonic7433GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Panasonic KXTDA100+KXT7433----------------------------------------END
//+++END+++  added by lgj for Panasonic KXTDA100+KXT7433 new,2006.06.29

//+++START+++ added by lgj for Iswtsu, 2006.06.29
DTRC_CPP void IwatsuCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void IwatsuGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//+++ END +++ added by lgj for Iswtsu, 2006.06.29

//+++START+++ added by lgj for Tecom,2006.06.29
//--------------------------------TECOM----------------------------------------START
DTRC_CPP void TecomCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void TecomGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------TECOM------------------------------------------END
//+++ END +++ added by lgj for Tecom,2006.06.29

//+++start+++ added by lgj for MD110+4224, 2006.09.22
//--------------------------------Ericsson MD110+4224----------------------------------------START
DTRC_CPP void EricssonMD110P4224CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void EricssonMD110P4224GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Ericsson MD110+4224------------------------------------------END
//+++ end +++ added by lgj for MD110+4224, 2006.09.22

//+++start+++ added by lgj for ISDN,2006.11.06
//--------------------------------ISDN----------------------------------------START
DTRC_CPP void IsdnCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void IsdnGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------ISDN------------------------------------------END
//+++ end +++ added by lgj for ISDN,2006.11.06

//+++start+++ added by lgj for Samsung,2006.11.06
//--------------------------------Samsung----------------------------------------START
DTRC_CPP void SamSungCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void SamSungGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------Samsung------------------------------------------END
//+++ end +++ added by lgj for Samsung,2006.11.06

//+++start+++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
DTRC_CPP void MeridianACDGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//+++ end +++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06

//+++start+++ added by lgj for MD110+4223解析显示消息BUG, 2006.11.06
DTRC_CPP void Ericsson4223GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//+++ end +++ added by lgj for MD110+4223解析显示消息BUG, 2006.11.06

//+++start+++ added by lgj for NorStar,2006.11.06
//--------------------------------NorStar----------------------------------------START
DTRC_CPP void NorStarCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void NorStarGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//--------------------------------NorStar------------------------------------------END
//+++ end +++ added by lgj for NorStar,2006.11.06

//+++start+++ added by lgj for Merdian C11+2216, 2006.11.17
//-----------------------------Merdian C11+2216----------------------------------START
DTRC_CPP void MeridianC11CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
//-----------------------------Merdian C11+2216----------------------------------END
//+++ end +++ added by lgj for Merdian C11+2216, 2006.11.17

//+++start+++ added by lgj for MxOne, 2008.01.31
DTRC_CPP void EricssonMxOneCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP void EricssonMxOneGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
//+++ end +++ added by lgj for MxOne, 2008.01.31
DTRC_CPP void SiemensACWIN5CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);
DTRC_CPP WORD SiemensACWIN5GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData);
DTRC_CPP void InterTelCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);