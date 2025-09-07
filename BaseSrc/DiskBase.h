/* $Id: DiskBase.h 2012-02-15 18:30 netwolf$ */
/* 磁盘基础操作统一接口头文件
/* 
/* 
*/

#ifndef __DISKBASE_H__
#define __DISKBASE_H__
#include "CmmHeader.h"
//磁盘信息结构体
typedef struct _tagDiskInfo
{
	char szDiskIndex[20];	//磁盘索引，如A、B、C、D
	char szDiskType[20];	//磁盘类型名称
	int nDiskType;			//磁盘类型ID
	DWORD dwDiskTotalSpace;	//磁盘总空间，单位是MB
	DWORD dwDiskFreeSpace;	//磁盘空闲的空间，单位是MB
	char szFileSysType[20];	//文件系统类型的名称
	char szDiskName[128];	//磁盘名称
}DiskInfo,*PDiskInfo;
typedef struct _tagDiskFileTime
{
    DWORD dwLowDateTime; 
    DWORD dwHighDateTime; 
}DiskFileTime;
//文件信息结构体
typedef struct _tagFileInfo
{
	DWORD dwFileAttributes; 
	DiskFileTime ftCreationTime; 
    DiskFileTime ftLastAccessTime; 
   	DiskFileTime ftLastWriteTime; 
   	DWORD    nFileSizeHigh; 
    DWORD    nFileSizeLow; 
	DWORD    dwReserved0; 
	DWORD    dwReserved1; 
  	TCHAR    cFileName[ 256 ]; 
	TCHAR    cAlternateFileName[ 14 ]; 
	CHAR	szReserve[256];
}FileInfo,*PFileInfo;
#ifdef PPC_LINUX
//根据路径获取该路径所在盘的信息
int readOneDiskInfo(DiskInfo *diskInfo,const char *pathname);
#endif

/******************************************************************************
 *	DiskScan
 * ----------------------------------------------------------------------------
 *	General: 检查存储设备是否存在。
 *
 *	diskInfo: 存储设备名称
 *
 *	return:	 0：存在 -1：不存在
 *****************************************************************************/
int CheckDiskExist(char *szDiskName);

/******************************************************************************
 *	DiskScan
 * ----------------------------------------------------------------------------
 *	General: 扫描磁盘情况。
 *
 *	diskInfo: 磁盘信息
 *
 *	return:	 磁盘数量
 *****************************************************************************/
int DiskScan(_tagDiskInfo* diskInfo);

#ifndef PPC_LINUX
/******************************************************************************
 *	DiskGetType
 * ----------------------------------------------------------------------------
 *	General: 获取指定磁盘的文件系统信息。
 *
 *	diskInfo: diskInfo-> szDiskIndex需指定要查询的磁盘索引
 *
 *	return:	 0成功，否则失败
 *****************************************************************************/
int DiskGetType(_tagDiskInfo* diskInfo);

/******************************************************************************
 *	DiskGetSpace
 * ----------------------------------------------------------------------------
 *	General: 获取指定磁盘的空间信息。
 *
 *	diskInfo: diskInfo-> szDiskIndex需指定要查询的磁盘索引
 *
 *	return:	 0成功，否则失败
 *****************************************************************************/
int DiskGetSpace(_tagDiskInfo* diskInfo);
#endif

/******************************************************************************
 *	DiskGetAbsPath
 * ----------------------------------------------------------------------------
 *	General: 获取应用程序所在目录的绝对路径。
 *
 *	szPath: 绝对路径
 *
 *	return:	 0成功，否则失败
 *****************************************************************************/
int DiskGetAbsPath(char* szPath);

/******************************************************************************
 *	DiskGetFileInfo
 * ----------------------------------------------------------------------------
 *	General: 获取指定的文件信息。
 *
 *	szPath: 文件路径
 *
 *	fileinfo: 文件信息
 *
 *	return:	 0成功，否则失败
 *****************************************************************************/
//int DiskGetFileInfo(char* szPath,_tagFileInfo* fileInfo);

//	创建文件路径，封装_mkdir，参数、返回值亦与之相同
int DiskMkDir(const char *dirname );
//	删除文件，封装_rmdir，参数、返回值亦与之相同
BOOL DiskDelFile(LPCTSTR lpFileName);
//	文件拷贝，封装CopyFile，参数、返回值亦与之相同
BOOL DiskCopyFile(  LPCTSTR lpExistingFileName,// pointer to name of an existing file                          
					LPCTSTR lpNewFileName,  // pointer to filename to copy to
					BOOL bFailIfExists      // flag for operation if file exists
				);
//	文件移动，封装MoveFile，参数、返回值亦与之相同
BOOL DiskMoveFile( LPCTSTR lpExistingFileName, // pointer to the name of the existing file
					LPCTSTR lpNewFileName       // pointer to the new name for the file
				);
#ifndef PPC_LINUX
//	查找文件，封装FindFirstFile，参数、返回值亦与之相同
HANDLE DiskFindFile(	LPCTSTR lpFileName,  // pointer to name of file to search for
						PFileInfo lpFindFileData  // pointer to returned information
				);

//	找到下一份文件，封装FindNextFile，参数、返回值亦与之相同
BOOL DiskFindNextFile(	HANDLE hFindFile,  // handle to search
					PFileInfo lpFindFileData // pointer to structure for data on found file
				);
//关闭查找句柄，封装FindClose，参数、返回值亦与之相同
BOOL DiskFindClose(HANDLE hFindFile);
#endif
#endif
