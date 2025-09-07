/* $Id: DiskBase.cpp 2012-02-15 18:30 netwolf$ */
/* 磁盘基础操作统一接口源文件
/* 
/* 
*/

#ifndef __DISKBASE_CPP__
#define __DISKBASE_CPP__
#include "DiskBase.h"
#include "CmmHeader.h"
#ifdef PPC_LINUX
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <mntent.h>
#include <sys/vfs.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include <ftw.h>
#else
#include <direct.h>
#endif
#include "DbgLog.h"


#ifdef PPC_LINUX
#define KILOBYTE 1024

long kscale(long b, long bs)
{
	return ( b * (long long) bs + KILOBYTE/2 ) / KILOBYTE;
}

//将filename字符串连接到path字符串后面，返回新的字符串地址，不改变原字符串
char *concat_path_file(const char *path, const char *filename)
{
	char *ptr;
	char *output = new char[1024];
	if(!path){
		return NULL;
	}
	while(*filename == '/')
		filename++;
	strcpy(output,path);
	ptr = strrchr(output,'/');
	if(ptr && *(ptr+1) == '\0'){
		strcat(output,filename);
	}
	else{
		strcat(output,"/");
		strcat(output,filename);
	}

	return output;

}

//获取name路径所在盘的挂载点,table一般是"/proc/mounts"
struct mntent *find_mount_point(const char *name, const char *table)
{
	struct stat s;
	dev_t mountDevice;
	FILE *mountTable;
	struct mntent *mountEntry;

	if (stat(name, &s) != 0)
		return 0;

	if ((s.st_mode & S_IFMT) == S_IFBLK)
		mountDevice = s.st_rdev;
	else
		mountDevice = s.st_dev;


	if ((mountTable = setmntent(table, "r")) == 0)
		return 0;

	while ((mountEntry = getmntent(mountTable)) != 0) {
		if(strcmp("rootfs", mountEntry->mnt_fsname) == 0)
			continue;
		if (strcmp(name, mountEntry->mnt_dir) == 0
			|| strcmp(name, mountEntry->mnt_fsname) == 0)	/* String match. */
			break;
		if (stat(mountEntry->mnt_fsname, &s) == 0 && s.st_rdev == mountDevice)	/* Match the device. */
			break;
		if (stat(mountEntry->mnt_dir, &s) == 0 && s.st_dev == mountDevice)	/* Match the directory's mount point. */
			break;
	}
	endmntent(mountTable);
	return mountEntry;
}

//找到根目录所在的设备名
char *find_real_root_device_name(const char* name)
{
	DIR *dir;
	struct dirent *entry;
	struct stat statBuf, rootStat;
	char *fileName = NULL;
	dev_t dev;

	char *rtname = strdup(name);

	if (stat("/", &rootStat) != 0)
		return rtname;
	else {
		/* This check is here in case they pass in /dev name */
		if ((rootStat.st_mode & S_IFMT) == S_IFBLK)
			dev = rootStat.st_rdev;
		else
			dev = rootStat.st_dev;

		dir = opendir("/dev");
		if (!dir)
			return rtname;
		else {
			while((entry = readdir(dir)) != NULL) {
				const char *myname = entry->d_name;
				/* Must skip ".." since that is "/", and so we
				 * would get a false positive on ".."  */
				if (myname[0] == '.' && myname[1] == '.' && !myname[2])
					continue;

				fileName = concat_path_file("/dev", myname);

				/* Some char devices have the same dev_t as block
				 * devices, so make sure this is a block device */
				if (stat(fileName, &statBuf) == 0 &&
						S_ISBLK(statBuf.st_mode)!=0 &&
						statBuf.st_rdev == dev &&
						strcmp(fileName,name) != 0){
						break;
				}
				delete fileName;
				fileName=NULL;
			}
			closedir(dir);
		}
	}
	if(fileName==NULL)
		fileName = rtname;
	return fileName;
}

//获取目录所在的盘的信息
int readOneDiskInfo(DiskInfo *diskInfo,const char *pathname)
{
	
	long blocksUsed;
	const char pathMountFile[] = "/proc/mounts";
	char pathnamef[256];
	const char *device;
	const char *type;
	const char *mountPoint;
	char *device2;
	struct mntent *mountEntry;
	struct statfs fsStatus;
	if(access(pathname,F_OK) == -1)
	{
 		strcpy(pathnamef,pathname);
 		char *pf = strrchr(pathnamef,'/');
 		*pf = '\0';
 		mountEntry = find_mount_point(pathnamef,pathMountFile);
	}
	else
	{
		mountEntry = find_mount_point(pathname,pathMountFile);
	}
	if(mountEntry == NULL) 
	{
		LogWrite(LOG_ERROR,"readOneDiskInfo(%s): mount point is NULL!",pathname);
		return -1;
	}
	device = mountEntry->mnt_fsname;
	mountPoint = mountEntry->mnt_dir;
	type = mountEntry->mnt_type;

	if (statfs(mountPoint, &fsStatus) != 0) 
	{
		LogWrite(LOG_ERROR,"readOneDiskInfo(%s): get mount point failed!",pathname);
		return -1;
	}
	if ((fsStatus.f_blocks > 0))
	{
		blocksUsed = fsStatus.f_blocks - fsStatus.f_bfree;
	}
	else
	{
		LogWrite(LOG_ERROR,"readOneDiskInfo(%s): blocks < 0!",pathname);
		return -1;
	}

	if (strcmp(device, "rootfs") == 0) 
	{
		LogWrite(LOG_ERROR,"readOneDiskInfo(%s): device is rootfs!",pathname);
		return -1;
	}
	else if (strcmp(device, "/dev/root") == 0) 
	{
		/* Adjusts device to be the real root device,
		* or leaves device alone if it can't find it */
		
		if ((device2 = find_real_root_device_name(device)) == NULL) 
		{
			LogWrite(LOG_ERROR,"readOneDiskInfo(%s): find real root device failed!",pathname);
			return -1;
		}
		strcpy(diskInfo->szDiskIndex,device2);
		delete device2;
		device2 = NULL;
	}
	else
	{
		strcpy(diskInfo->szDiskIndex,device);
	}
	strcpy(diskInfo->szDiskName,mountPoint);
	strcpy(diskInfo->szFileSysType,type);
	diskInfo->dwDiskTotalSpace = kscale(fsStatus.f_blocks, fsStatus.f_bsize)/1024;
	diskInfo->dwDiskFreeSpace = kscale(fsStatus.f_bavail, fsStatus.f_bsize)/1024;
//	printf("diskInfo: %s,%s,%s,%d,%d\n",diskInfo->szDiskIndex,diskInfo->szDiskName,diskInfo->szDiskType,
//		diskInfo->dwDiskTotalSpace,diskInfo->dwDiskFreeSpace);
//	LogWrite(LOG_INFO,"readOneDiskInfo: get info from %s sucess!",pathname);
	return 0;
}



int readAllDiskInfo()
{
	long blocksUsed;
	const char pathMountFile[] = "/proc/mounts";
	FILE *mountTable;
	const char *device;
	const char *type;
	const char *mountPoint;
	char *device2;
	struct mntent *mountEntry;
	struct statfs fsStatus;
	struct stat status;

	if(!(mountTable = setmntent(pathMountFile, "r"))){

	}

	while(1){
		if(mountTable){
			if (!(mountEntry = getmntent(mountTable))) {
					endmntent(mountTable);
					break;
			}
		}
		else{
			LogWrite(LOG_ERROR,"readAllDiskInfo: read /proc/mounts failed!");
			return -1;
		}

		device = mountEntry->mnt_fsname;
		mountPoint = mountEntry->mnt_dir;
		type = mountEntry->mnt_type;

		if (statfs(mountPoint, &fsStatus) != 0) {
			LogWrite(LOG_ERROR,"readAllDiskInfo: get mount point status failed!");
			return -1;
		}
		if ((fsStatus.f_blocks > 0) || !mountTable){
			blocksUsed = fsStatus.f_blocks - fsStatus.f_bfree;
		}
		else{
			continue;
		}

		if(stat(mountPoint,&status) != 0){
			LogWrite(LOG_ERROR,"readAllDiskInfo: get mount point status failed!");
			return -1;
		}
		if(S_ISDIR(status.st_mode)){
			//continue;
		}

		if (strcmp(device, "rootfs") == 0) {
			continue;
		}
		else if (strcmp(device, "/dev/root") == 0) {
			/* Adjusts device to be the real root device,
			* or leaves device alone if it can't find it */
			if ((device2 = find_real_root_device_name(device)) == NULL) {
				LogWrite(LOG_ERROR,"readAllDiskInfo: find real root device failed!");
				return -1;
			}
			delete device2;
			device2 = NULL;
		}
/*		printf("%-21s%9ld %9ld %9ld  %s %s, dev:%d,%d,%u,%u,$$%d,%d\n",
		  device,
		  kscale(fsStatus.f_blocks, fsStatus.f_bsize),
		  kscale(fsStatus.f_blocks-fsStatus.f_bfree, fsStatus.f_bsize),
		  kscale(fsStatus.f_bavail, fsStatus.f_bsize),
		  type,mountPoint,status.st_dev,status.st_rdev,status.st_mode,status.st_nlink,
		  fsStatus.f_fsid,fsStatus.f_type);*/


	}
	return 0;
}

#endif

#ifndef PPC_LINUX
//将磁盘类型转换成文字描述
int DiskTypeToStr(char* szRootName,char* szTypeName)
{
	switch(GetDriveType(szRootName))
	{
	case DRIVE_UNKNOWN: //The drive type cannot be determined. 
		strcpy(szTypeName,"UNKNOWN DISK TYPE");
		return DRIVE_UNKNOWN;
	case DRIVE_NO_ROOT_DIR: //The root directory does not exist. 
		strcpy(szTypeName,"NO ROOT DIR");
		return DRIVE_NO_ROOT_DIR;
	case DRIVE_REMOVABLE: //The disk can be removed from the drive. 
		strcpy(szTypeName,"REMOVABLE DISK");
		return DRIVE_REMOVABLE;
	case DRIVE_FIXED: //The disk cannot be removed from the drive. 
		strcpy(szTypeName,"FIXED DISK");
		return DRIVE_FIXED;
	case DRIVE_REMOTE: //The drive is a remote (network) drive. 
		strcpy(szTypeName,"REMOTE(NETWORK) DISK");
		return DRIVE_REMOTE;
	case DRIVE_CDROM: //The drive is a CD-ROM drive. 
		strcpy(szTypeName,"CD-ROM");
		return DRIVE_CDROM;
	case DRIVE_RAMDISK: //The drive is a RAM disk. 
		strcpy(szTypeName,"RAM DISK");
		return DRIVE_RAMDISK;
	default:
		strcpy(szTypeName,"UNKNOWN DISK TYPE");
		return DRIVE_UNKNOWN;
	}
}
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
int CheckDiskExist(char *szDiskName)
{
	DIR *handle;
	int nCount = 0;
	struct dirent *filestruct;
	if((handle = opendir("/dev")) == NULL) return 0;
	
	while((filestruct = readdir(handle)) != NULL)
	{
		if(filestruct->d_name[0] != '.')
		{
			if (!strncmp(filestruct->d_name,szDiskName,strlen(szDiskName)))
			{
				//printf("szDiskName = %s,filestruct->d_name=%s\n",szDiskName,filestruct->d_name);
				nCount ++;
			}
		}
	}
	closedir(handle);
	return nCount;
}

/******************************************************************************
 *	DiskScan
 * ----------------------------------------------------------------------------
 *	General: 扫描磁盘情况。
 *
 *	diskInfo: 磁盘信息
 *
 *	return:	 磁盘数量
 *****************************************************************************/
int DiskScan(_tagDiskInfo* diskInfo)
{
#ifdef PPC_LINUX
	DIR *handle;
	struct dirent *filestruct;
	char scanPath[MAX_PATH];
	int nDisk = 0;
	int nResult = -1;
	nResult = readOneDiskInfo(&diskInfo[nDisk],"/mnt/sd");
	if(nResult != -1)
	{
		strcpy(diskInfo[nDisk].szDiskType,"sd");
		nDisk ++;
	}
	if((handle = opendir("/mnt/hd")) == NULL) 
	{
		LogWrite(LOG_ERROR,"DiskScan: opendir(/mnt/hd) error!");
		return nDisk;
	}
	while((filestruct = readdir(handle)) != NULL)
	{
		if(filestruct->d_name[0] != '.' && !strncmp(filestruct->d_name,"hd",2))
		{
			memset(scanPath,0,sizeof(scanPath));
			strcpy(scanPath,"/mnt/hd/");
			strcat(scanPath,filestruct->d_name);
			nResult = readOneDiskInfo(&diskInfo[nDisk],scanPath);
			if(nResult != -1)
			{
				strcpy(diskInfo[nDisk].szDiskType,"hd");
				diskInfo[nDisk].nDiskType = nDisk;
				nDisk ++;
			}
		}
	}
	closedir(handle);
	LogWrite(LOG_INFO,"DiskScan()=%d",nDisk-1);
	return nDisk;	
#else
	char cbDrBuf[1024];
	int nLen = GetLogicalDriveStrings(1024,cbDrBuf);
	int nDisk = 0;
	char szDisk[64];
	int i = 0;
	int j = 0;

	while(i < nLen)
	{
		if(cbDrBuf[i++] != 0)
			szDisk[j++] = cbDrBuf[i-1];
		else
		{
			szDisk[j] = 0;
			j = 0;
			strcpy(diskInfo[nDisk].szDiskIndex,szDisk);
			if(DiskGetSpace(&diskInfo[nDisk]) != 0) continue;
			DiskGetType(&diskInfo[nDisk]);
			nDisk++;
		}
	}

	LogWrite(LOG_INFO,"DiskScan()=%d",nDisk);
	return nDisk;
#endif
}

/******************************************************************************
 *	DiskGetType
 * ----------------------------------------------------------------------------
 *	General: 获取指定磁盘的文件系统信息。
 *
 *	diskInfo: diskInfo-> szDiskIndex需指定要查询的磁盘索引
 *
 *	return:	 0成功，否则失败
 *****************************************************************************/
#ifndef PPC_LINUX
int DiskGetType(_tagDiskInfo* diskInfo)
{
	DWORD dwSerNum;
	DWORD dwCmpLen;
	DWORD dwFileFlag;

	if(!GetVolumeInformation(diskInfo->szDiskIndex,diskInfo->szDiskName,
						sizeof(diskInfo->szDiskName),&dwSerNum,
						&dwCmpLen,&dwFileFlag,
						diskInfo->szFileSysType,sizeof(diskInfo->szFileSysType)))
	{
		LogWrite(LOG_WARNING,"DiskGetType(%s) Failed! ErrCode=%d",diskInfo->szDiskIndex,GetLastError());
		return -1;
	}
	else
	{
		//LogWrite(LOG_INFO,"DiskGetType(%s) Successed DiskName(%s) FileSysType(%s)!",
		//			diskInfo->szDiskIndex,
		//			diskInfo->szDiskName,diskInfo->szFileSysType
		//			);
		return 0;
	}

}
#endif
/******************************************************************************
 *	DiskGetSpace
 * ----------------------------------------------------------------------------
 *	General: 获取指定磁盘的空间信息。
 *
 *	diskInfo: diskInfo-> szDiskIndex需指定要查询的磁盘索引
 *
 *	return:	 0成功，否则失败
 *****************************************************************************/
#ifndef PPC_LINUX
int DiskGetSpace(_tagDiskInfo* diskInfo)
{
	unsigned __int64 i64FreeBytesToCaller;
	unsigned __int64 i64TotalBytes;
	unsigned __int64 i64FreeBytes;
	char szDiskType[64];
	int nDiskType;
	//获取磁盘的空间状态
	nDiskType = DiskTypeToStr(diskInfo->szDiskIndex,szDiskType);			
	if(!GetDiskFreeSpaceEx(diskInfo->szDiskIndex,
									(PULARGE_INTEGER)&i64FreeBytesToCaller,
									(PULARGE_INTEGER)&i64TotalBytes,
									(PULARGE_INTEGER)&i64FreeBytes))
	{
		LogWrite(LOG_WARNING,"DiskGetSpace(%s) failed! ErrCode = %d",
				diskInfo->szDiskIndex,
				GetLastError());
		return -1;
	}
	i64TotalBytes >>= 20;
	i64FreeBytes >>= 20;
	strcpy(diskInfo->szDiskType,szDiskType);
	diskInfo->nDiskType = nDiskType;
	diskInfo->dwDiskTotalSpace = (DWORD)i64TotalBytes;
	diskInfo->dwDiskFreeSpace = (DWORD)i64FreeBytes;	
	//LogWrite(LOG_INFO,"DiskGetSpace(%s) successed totalspace %uMB,freespace %uMB!",
	//		diskInfo->szDiskIndex,(DWORD)i64TotalBytes,(DWORD)i64FreeBytes);
	return 0;
}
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
int DiskGetAbsPath(char* szPath)
{
#ifdef PPC_LINUX
	  char FileName[MAX_PATH];
		char *p = NULL;
		int npath;
		char procpath[MAX_PATH];
		sprintf(procpath,"/proc/%d/exe",getpid());
		npath = readlink(procpath,FileName,sizeof(FileName));
		if(npath <=0 || npath >= MAX_PATH){
			szPath = NULL;
			return -1;
		}
		FileName[npath] = '\0';
		p = &FileName[strlen(FileName)-1];

		while (*p != '/') p--;
		p++;
		if (p) *p = '\0';
		strcpy(szPath,FileName);

#else
	char FullFileName[MAX_PATH];
	char *p = NULL;
	HANDLE hFile = NULL;
    GetModuleFileName(NULL, FullFileName, _MAX_PATH);
    p = &FullFileName[strlen(FullFileName)-1];

    while (*p != '\\') p--;

    if (p) *p = '\0';

	strcpy(szPath,p);
#endif
	LogWrite(LOG_INFO,"DiskGetAbsPath(%s) successed!",szPath);

	return 0;
}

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
int DiskGetFileInfo(char* szPath,_tagFileInfo* fileInfo)
{
#ifdef PPC_LINUX
	struct stat status;
	if(stat(szPath,&status) != 0){
		LogWrite(LOG_WARNING,"DiskGetFileInfo(%s) failed ErrCode = %d",szPath,errno);
		return -1;
	}
#else
	if(!FindFirstFile(szPath,(LPWIN32_FIND_DATA)fileInfo))
	{
		LogWrite(LOG_WARNING,"DiskGetFileInfo(%s) failed ErrCode = %d",szPath,GetLastError());
		return -1;
	}
#endif

	LogWrite(LOG_INFO,"DiskGetFileInfo(%s) successed",szPath);
	return 0;
}

//	创建文件路径，封装_mkdir，参数、返回值亦与之相同
int DiskMkDir(const char *dirname )
{
#ifdef PPC_LINUX
	int nRslt = mkMultiDir(dirname);
	if(nRslt != 0){
		LogWrite(LOG_WARNING,"DiskMkDir(%s) failed cause Path was not found!",dirname);
		return -1;
	}
#else
	int nRslt = _mkdir(dirname);
	if(nRslt != 0)
	{
		int nErr = GetLastError();
		if(nErr = EEXIST)
		{
			LogWrite(LOG_INFO,"DiskMkDir(%s) failed cause Directory was not created because dirname is the name of an existing file, directory, or device!",dirname);
			return 0;
		}
		else
			LogWrite(LOG_WARNING,"DiskMkDir(%s) failed cause Path was not found!",dirname);
		return -1;
	}
#endif

	LogWrite(LOG_INFO,"DiskMkDir(%s),successed!",dirname);
	return 0;
}



#ifdef PPC_LINUX
int delFile(const char *file,const struct stat *sb,int flag,struct FTW *s){
	remove(file);
	return 0;
}
long int DelInFile(const char* szSubFile){
	int result = 0;
	result = nftw(szSubFile,delFile,500,FTW_PHYS);
	if(result != 0) return result;
	result = nftw(szSubFile,delFile,500,FTW_PHYS);
	return result;
}
#endif

//	删除文件，封装_rmdir，参数、返回值亦与之相同
BOOL DiskDelFile(LPCTSTR lpFileName)
{
#ifdef PPC_LINUX
	if(remove(lpFileName) != 0){
		DelInFile(lpFileName);
		remove(lpFileName);
	}
#else
	BOOL bRslt = DeleteFile(lpFileName);
	if(!bRslt)
	{
		LogWrite(LOG_WARNING,"DiskDelFile(%s) failed ErrCode = %d",lpFileName,GetLastError());
		return FALSE;
	}
#endif
	LogWrite(LOG_INFO,"DiskDelFile(%s) successed!",lpFileName);
	return TRUE;
}

//	文件拷贝，封装CopyFile，参数、返回值亦与之相同
#ifdef PPC_LINUX
int copyFile(LPCTSTR lpExistingFileName,LPCTSTR lpNewFileName,BOOL bFailIfExists)
{
	int readfile,writefile;
	int bytes_read,bytes_write;
	int count = 0;
	struct stat status;
	char temp[1024];
	char *ptr;
	if(stat(lpExistingFileName,&status) != 0)
	{
		return -1;
	}

	if(bFailIfExists)
	{
		if((writefile = open(lpNewFileName,O_WRONLY | O_CREAT | O_EXCL,status.st_mode)) < 0)
		{
			return -1;
		}
	}
	else
	{
		if((writefile = open(lpNewFileName,O_WRONLY | O_CREAT | O_TRUNC,status.st_mode)) < 0)
		{
			return -1;
		}
	}

	if((readfile = open(lpExistingFileName,O_RDONLY)) < 0)
	{
		close(writefile);	
		return -1;
	}
	while((bytes_read = read(readfile,temp,1024)) > 0)
	{
		if (bytes_read == -1)
		{
			break;
		}
		else if (bytes_read > 0)
		{
			ptr = temp;
			while(bytes_write = write(writefile,ptr,bytes_read))
			{
				if (bytes_write == -1 || bytes_write == bytes_read)
				{
					break;
				}
				else if (bytes_write > 0)
				{
					ptr += bytes_write;
					bytes_read -= bytes_write;	
				}
			}
			if (bytes_write == -1)
			{
				break;
			}
		}
	}
	close(readfile);
	close(writefile);
	return 0;
}
#endif
BOOL DiskCopyFile(  LPCTSTR lpExistingFileName,// pointer to name of an existing file                          
					LPCTSTR lpNewFileName,  // pointer to filename to copy to
					BOOL bFailIfExists      // flag for operation if file exists
				)
{
#ifdef PPC_LINUX
	int result = copyFile(lpExistingFileName,lpNewFileName,bFailIfExists);
	if(result != 0){
		LogWrite(LOG_WARNING,"DiskCopyFile(%s,%s,%d) failed!",
			lpExistingFileName,lpNewFileName,bFailIfExists);
		return FALSE;
	}
#else
	BOOL bRslt = CopyFile(lpExistingFileName,lpNewFileName,bFailIfExists);
	if(!bRslt)
	{
		LogWrite(LOG_WARNING,"DiskCopyFile(%s,%s,%d) failed ErrCode = %d",
			lpExistingFileName,lpNewFileName,bFailIfExists,GetLastError());
		return FALSE;
	}
#endif
	LogWrite(LOG_INFO,"DiskCopyFile(%s,%s,%d) successed",
			lpExistingFileName,lpNewFileName,bFailIfExists);
	return TRUE;
}
//	文件移动，封装MoveFile，参数、返回值亦与之相同
BOOL DiskMoveFile( LPCTSTR lpExistingFileName, // pointer to the name of the existing file
					LPCTSTR lpNewFileName       // pointer to the new name for the file
				)
{
#ifdef PPC_LINUX
	if(!DiskCopyFile(lpExistingFileName,lpNewFileName,FALSE))
	{
		LogWrite(LOG_WARNING,"DiskMoveFile(%s,%s) failed!",lpExistingFileName,lpNewFileName);
		return FALSE;
	}
	remove(lpExistingFileName);

#else
	BOOL bRslt = MoveFile(lpExistingFileName,lpNewFileName);
	if(!bRslt)
	{
		LogWrite(LOG_WARNING,"DiskMoveFile(%s,%s) failed ErrCode = %d",
			lpExistingFileName,lpNewFileName,GetLastError());
		return FALSE;
	}
#endif
	LogWrite(LOG_INFO,"DiskMoveFile(%s,%s) successed",
			lpExistingFileName,lpNewFileName);
	return TRUE;
}
//	查找文件，封装FindFirstFile，参数、返回值亦与之相同
HANDLE DiskFindFile(	LPCTSTR lpFileName,  // pointer to name of file to search for
						PFileInfo lpFindFileData  // pointer to returned information
				)
{
	HANDLE h;
#ifdef PPC_LINUX
	h = NULL;
#else
	if((h = FindFirstFile(lpFileName,(LPWIN32_FIND_DATA)lpFindFileData)) == INVALID_HANDLE_VALUE)
	{
		LogWrite(LOG_WARNING,"DiskFindFile(%s) failed ErrCode=%d",lpFileName,GetLastError());
		return INVALID_HANDLE_VALUE;
	}
#endif

	LogWrite(LOG_INFO,"DiskFindFile(%s) successed",lpFileName);
	return h;
}

//	找到下一份文件，封装FindNextFile，参数、返回值亦与之相同
BOOL DiskFindNextFile(	HANDLE hFindFile,  // handle to search
					PFileInfo lpFindFileData // pointer to structure for data on found file
				)
{
#ifdef PPC_LINUX
#else
	BOOL bRslt = FindNextFile(hFindFile,(LPWIN32_FIND_DATA)lpFindFileData);
	if(!bRslt)
	{
		LogWrite(LOG_WARNING,"DiskFindNextFile(0x%x) failed ErrCode = %d",hFindFile,GetLastError());
		return FALSE;
	}
#endif
	LogWrite(LOG_INFO,"DiskFindNextFile(0x%x) successed",hFindFile);
	return TRUE;
}

//关闭查找句柄
BOOL DiskFindClose(HANDLE hFindFile)
{
#ifdef PPC_LINUX
#else
	BOOL bRslt = FindClose(hFindFile);
	if(!bRslt)
	{
		LogWrite(LOG_WARNING,"DiskFindClose(0x%x) failed!ErrCode = %d",hFindFile,GetLastError());
		return FALSE;
	}
#endif
	LogWrite(LOG_INFO,"DiskFindClose(0x%x) successed",hFindFile);
	return TRUE;
}

#endif
