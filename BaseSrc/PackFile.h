/* $Id: PackFile.h 2012-04-06 13:36 netwolf$ */
/* 文件打包头文件
/* 
/* 
*/
#ifndef __CPACKFILF_H__
#define __CPACKFILF_H__

#pragma once

#include "CmmHeader.h"
#include <vector>

#define MAX_FILE_COUNT 1024
#define MAX_PATH_LEN    256

typedef struct PACKFILEITEM
{
	char path[MAX_PATH_LEN];//文件名全路径
	long offset; //在打包文件中的偏移量
	long size;  //文件大小  
#ifdef PPC_LINUX_0
	mode_t mode; //文件的属性
#endif
	char BasePath[MAX_PATH_LEN];//文件基础路径，保存时，这部分需要去掉
}*PPACKFILEITEM;

typedef struct PACKFILELIST
{
	PACKFILEITEM FileInfo;
	PACKFILELIST *next; 
}*PPACKFILELIST;

typedef struct PACKFILEHEADINFO
{
	char Tag[64];
	int  nFileCount;
}*PPACKFILEHEADINFO;


class CPackFile  
{
public:
	//default constructor
	CPackFile();	
	CPackFile(char* Tag);
	//default destructor
	virtual ~CPackFile();

	/******************************************************************************
	 *	EmptyFileList
	 * ----------------------------------------------------------------------------
	 *	General:		清空打包列表。
	 *
	 *	reutrn:			无
	 *****************************************************************************/
	void EmptyFileList();

	/******************************************************************************
	 *	AddFileList
	 * ----------------------------------------------------------------------------
	 *	General:		遍历需要打包的文件夹，并将文件加入列表。
	 *
	 *	srcFileName:	需要打包的文件夹或文件
	 *
	 *	reutrn:			TRUE 成功，FALSE 失败
	 *****************************************************************************/
	BOOL AddFileList(LPCSTR srcFileName);

	/******************************************************************************
	 *	PackFiles
	 * ----------------------------------------------------------------------------
	 *	General:		对文件进行打包，首先要调用AddFileList。
	 *
	 *	packFileName:	需要生成的打包文件的路径、名称
	 *
	 *	reutrn:			TRUE 成功，FALSE 失败
	 *****************************************************************************/
	BOOL PackFiles(LPCSTR packFileName);

	/******************************************************************************
	 *	ExtractFile
	 * ----------------------------------------------------------------------------
	 *	General:		对文件进行解包。
	 *
	 *	packFileName:	PackFiles生成的打包文件
	 *
	 *	targetPath:		需要解包的路径，最后不能有'\'
	 * 
	 *	reutrn:			TRUE 成功，FALSE 失败
	 *****************************************************************************/
	BOOL ExtractFile(LPCSTR packFileName,LPCSTR targetPath);

private:
	PACKFILEHEADINFO  m_packHead;
	PACKFILELIST     *m_pSrcFileList;

	vector<char *> m_vFileName;
	//char m_fdFileName[MAX_FILE_COUNT][MAX_PATH_LEN];
    //int  m_fdFileCount;
	//遍历需要打包的文件
	void Search_Directory();
	//创建文件夹
	void mkpath(LPCSTR strTargetPath,LPCSTR strFilepath,char* fullpath);

	int m_ProgressPercent;
};

#endif
