//修改记录：
// 1、 标记为by xxh for 增加指定页发送传真, 2003.4.15
//  在结构体FAX_OP增加一个变量，用于记录需要发送传真的页数

#include "tiff.h" //add by mjb 2002.11.11 support_tiff

//soft-fax mjb 2002.08.21
//#define MAXDELAY  6  //masked by xxh for 软传真支持4路, 2004.2.9
#define MAXDELAY  10  //added by xxh for 软传真支持4路, 2004.2.9

#pragma pack(1)


#pragma pack()

#ifdef COMFAX_CPP
#define COMFAX_FUN
#else
#define COMFAX_FUN extern
#endif

COMFAX_FUN BOOL ReadConfigFaxItem(LPSTR lpFile);
COMFAX_FUN int SetFaxMaxSpeedAndFaxType(int speed, int nFaxType); 
COMFAX_FUN int  Fax_Init();
COMFAX_FUN void  Fax_Close(void);
