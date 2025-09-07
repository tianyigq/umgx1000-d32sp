/*rwcfg.h*/
#include "analy.h"
#include "compat.unix.h"
#include "typedef.h"
#ifndef RW_CFG_H
#define RW_CFG_H


#define MAX_PORFILE 50

#define MAX_LINE_LENGTH  8192


struct cfgline
{
    int  nType;
    char *pcName;
    char *pcValue;
    char *pcComment;

    struct cfgline *next;
};

typedef struct cfgline linenode;
typedef linenode *linelink;

typedef struct profilePath{
	char path[MAX_PATH];
	linelink lpFileName;
	BOOL bHasLink;
}PROFILE_PATH;

//extern PROFILE_PATH ProPath[MAX_PORFILE];

linelink fInitCfg(const char *filename);
void fFormatCfg(char *filename);
void fCloseCfg(linelink head);
void fWriteCfg(const char *filename, linelink head);

char *getKey(linelink head, char *secName, char *keyName);
int addKey(const char *secName, const char *keyName, const char *keyValue, const linelink head);
//int modifyKey(const linelink head,const char *secName,const char *keyName,const char *newValue);
int getKeyint(char *secName, char *keyName, int i, linelink head);
char *getKeystring(char * secName, char * keyName, char *str, linelink head);
int modifyKey(const char *secName, const char *keyName, const char *newValue, const linelink head);
BOOL WjWritePrivateProfileString(
    const char *lpAppName,  // pointer to section name
    const char *lpKeyName,  // pointer to key name
    const char *lpString,   // pointer to string to add
    linelink lpFileName  // pointer to initialization filename
);
BOOL WritePrivateProfileStringB(char *lpAppName,    // pointer to section name
                                    char *lpKeyName,  // pointer to key name
                                    char *lpString,   // pointer to string to add
                                    linelink lpFileName  // pointer to initialization filename
                                   );

//将配置项的内容从配置文件的链表中读出，如果不存在该链表则建立
DWORD GetPrivateProfileString(
    LPCTSTR lpAppName, LPCTSTR lpKeyName,
    LPCTSTR lpDefault, LPTSTR lpReturnedString,
    DWORD nSize, LPCTSTR lpFileName);

UINT GetPrivateProfileInt(LPCTSTR lpAppName, LPCTSTR lpKeyName,
                          INT nDefault, LPCTSTR lpFileName);


int GetPrivateProfileIntMap(LPCTSTR lpAppName, void *tmpMap,
                          INT nDefault, LPCTSTR lpFileName);


//将配置项的内容写入配置文件的链表中，如果不存在该链表则建立
BOOL WritePrivateProfileString(
    LPCTSTR lpAppName,
    LPCTSTR lpKeyName,
    LPCTSTR lpString,
    LPCTSTR lpFileName);

void fWriteCfgA(const char *filename); //将配置文件的链表写入文件中
void fCloseCfgA(const char *filename); //释放filename配置文件的链表
void fCloseCfgAll(); //释放所有配置文件的链表
void fzeroCfg(); //初始化保存配置文件内容的链表头

#endif
