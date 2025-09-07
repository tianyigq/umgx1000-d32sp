/* $Id: PackFile.cpp 2012-04-06 13:36 netwolf$ */
/* 文件打包CPP文件
/* 
/* 
*/
#include "PackFile.h"
#ifdef PPC_LINUX
#include <dirent.h>
#else
#include <direct.h>
#endif
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>


CPackFile::CPackFile()
{
	memset(&m_packHead,0,sizeof(PACKFILEHEADINFO));
    strcpy(m_packHead.Tag,"SynwayPacket");
	m_pSrcFileList = NULL;
	m_vFileName.clear();
}
CPackFile::CPackFile(char* Tag)
{
	memset(&m_packHead,0,sizeof(PACKFILEHEADINFO));
    strcpy(m_packHead.Tag,"SynwayPacket");
	strcat(m_packHead.Tag,Tag);
	m_pSrcFileList = NULL;
	m_vFileName.clear();
}

CPackFile::~CPackFile()
{

}

void CPackFile::EmptyFileList()
{
	memset(&m_packHead,0,sizeof(PACKFILEHEADINFO));
	PACKFILELIST *p,*p1; 
	p = m_pSrcFileList;
	while (p)
	{
		p1 = p->next;
		delete p;
		p = p1;
	}
	m_pSrcFileList = NULL;

	for(int i = 0; i < m_vFileName.size(); i++)
	{
		if(m_vFileName[i])
		{
			delete m_vFileName[i];
			m_vFileName[i] = NULL;
		}
	}

	m_vFileName.clear();
}
//采用递归方式搜索文件,在当前目录搜索
void CPackFile::Search_Directory()
{
    char path_search[MAX_PATH];
	char *FileName;
#ifdef PPC_LINUX
	DIR *handle;
	struct dirent *filestruct;

	if((handle = opendir("./")) == NULL) return;
	while((filestruct = readdir(handle)) != NULL){
		if(filestruct->d_type == DT_DIR){
			if(filestruct->d_name[0] != '.'){
				chdir(filestruct->d_name);
				Search_Directory();
				chdir("..");
			}
		}
		else{
			getcwd(path_search,MAX_PATH);
			strcat(path_search,"/"); 
			strcat(path_search,filestruct->d_name); 
			FileName = new char[MAX_PATH];
		    strcpy(FileName,path_search);
			m_vFileName.push_back(FileName);
		}
	}
	closedir(handle);
#else
	void *handle; 
    WIN32_FIND_DATA filestruct;

    handle = FindFirstFile("*.*", &filestruct);
    if (handle == NULL) return;

    if( filestruct.dwFileAttributes &FILE_ATTRIBUTE_DIRECTORY ) 
    { 
	    if( filestruct.cFileName[0] != '.')
		{
		    _chdir(filestruct.cFileName); 
		    Search_Directory();
	        _chdir(".."); 
		}
	}  
	else // 如果第一个实体不是目录, 则检查是否是要查找的文件 
	{ 
		_getcwd(path_search,MAX_PATH); 
		strcat(path_search,"\\"); 
		strcat(path_search,filestruct.cFileName); 
		FileName = new char[MAX_PATH];
	    strcpy(FileName,path_search);
		m_vFileName.push_back(FileName);
	}
	
	while(FindNextFile(handle,&filestruct)) 
	{
		if (filestruct.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY ) 
		{
			if(filestruct.cFileName[0]!='.') 
			{
				_chdir(filestruct.cFileName); 
                Search_Directory(); 
                _chdir(".."); 
			} 
		} else
		{
			_getcwd(path_search,MAX_PATH); 
            strcat(path_search,"\\"); 
			strcat(path_search,filestruct.cFileName); 
			FileName = new char[MAX_PATH];
			strcpy(FileName,path_search);
			m_vFileName.push_back(FileName);
		}
	}
	
	FindClose(handle);  
#endif	
}

BOOL CPackFile::AddFileList(LPCSTR srcFileName)
{
	int result;
	char szBaseFile[MAX_PATH] = {0};
#ifdef PPC_LINUX
	char* pstr = (char*)strrchr(srcFileName,'/');
#else
	char* pstr = strrchr(srcFileName,'\\');
#endif
	if(pstr != NULL)
	{
		strncpy(szBaseFile,srcFileName,pstr - srcFileName);
		szBaseFile[pstr - srcFileName] = 0;
	}

#ifdef PPC_LINUX
	struct stat buf;
	char *pchar;
	
	if(stat(srcFileName, &buf) != 0) return FALSE;
	pchar = (char*)strrchr(srcFileName,'/');
	pchar++;
	if(S_ISDIR(buf.st_mode)){
		if(pchar[0] != '.'){
			char orgpath[MAX_PATH];
			getcwd(orgpath, MAX_PATH);
		    chdir(srcFileName); 
		    Search_Directory();
	        chdir(orgpath); 
		}
	}
#else
	void *handle; 
    WIN32_FIND_DATA filestruct;

	struct _stat buf;
    
//	m_fdFileCount = 0;
//	memset(m_fdFileName,0,sizeof(m_fdFileName));
   
    handle = FindFirstFile(srcFileName, &filestruct);
    if (handle == NULL) return FALSE;
	printf("name: %s\n",filestruct.cFileName);
    if( filestruct.dwFileAttributes &FILE_ATTRIBUTE_DIRECTORY ) 
    { //是目录则搜索其下所有文件
	    if( filestruct.cFileName[0] != '.' )
		{
			char orgpath[MAX_PATH];
			_getcwd( orgpath, _MAX_PATH );
		    _chdir(srcFileName); 
		    Search_Directory();
	        _chdir(orgpath); 
		}

	}
#endif	
	else 	
	{
		char *FileName = new char[MAX_PATH];
	    strcpy(FileName,srcFileName);
		m_vFileName.push_back(FileName);
	}
	
    for (int i=0;i<m_vFileName.size();i++)
	{
#ifdef PPC_LINUX
		result = stat(m_vFileName[i], &buf );
#else
		result = _stat(m_vFileName[i], &buf );
#endif
        if( result != 0 )
		   continue;
       else
	   {
		   m_packHead.nFileCount ++;
		   PACKFILELIST *p0,*p = new PACKFILELIST;
	       memset(p,0,sizeof(PACKFILELIST));
		   if(strlen(szBaseFile) > 0)
		   {
				strcpy(p->FileInfo.BasePath,szBaseFile);
				strcpy(p->FileInfo.path,m_vFileName[i] + strlen(szBaseFile) + 1);
		   }
		   else
		   {
				strcpy(p->FileInfo.path,m_vFileName[i]);
				p->FileInfo.BasePath[0] = 0;
		   }
	       p->FileInfo.size = buf.st_size;
#ifdef PPC_LINUX_0
		   p->FileInfo.mode = buf.st_mode;
#endif
	       p->next = NULL;
		   
		   p0 = m_pSrcFileList;
	       if (!p0)
			   m_pSrcFileList = p;
		   else
		   {
			   while (p0->next) p0 = p0->next;
			   p0->next = p;
		   }  

		   delete m_vFileName[i];
	   }
	}

	m_vFileName.clear();
	
	return TRUE;
}

BOOL CPackFile::PackFiles(LPCSTR packFileName)
{
	if (m_packHead.nFileCount==0) return FALSE;

	if (!m_pSrcFileList) return FALSE;

	FILE *fpack,*fsrc;
	long now_offset = 0;
	int i;

	m_ProgressPercent = 0;

	if (fpack = fopen(packFileName,"wb+"))
	{
		//写文件头
		fwrite(&m_packHead,1,sizeof(PACKFILEHEADINFO),fpack);
		now_offset = sizeof(PACKFILEHEADINFO);
		now_offset += m_packHead.nFileCount*(sizeof(PACKFILEITEM) - MAX_PATH_LEN);

		PACKFILELIST *p = m_pSrcFileList;

		for (i=0;i<m_packHead.nFileCount;i++)
		{
			p->FileInfo.offset = now_offset;
			fwrite(&p->FileInfo,1,sizeof(PACKFILEITEM) - MAX_PATH_LEN,fpack);
			now_offset += p->FileInfo.size;
			p=p->next;
		}

        //写文件内容
		p = m_pSrcFileList;
		BYTE buffer[102400];
		long readed,nCur;

		for (i=0;i<m_packHead.nFileCount;i++)
		{
			char szFullPath[MAX_PATH_LEN];
			strcpy(szFullPath,p->FileInfo.BasePath);
			if(strlen(szFullPath) > 0)
#ifdef PPC_LINUX
				strcat(szFullPath,"/");
#else
				strcat(szFullPath,"\\");
#endif
			strcat(szFullPath,p->FileInfo.path);
			if ((!p)||!(fsrc = fopen(szFullPath,"rb")))
			{
				fclose(fpack);
				remove( packFileName);
				return FALSE;
			}
			readed = 0;
			while (readed<p->FileInfo.size)
			{
				nCur = fread(buffer,1,sizeof(buffer), fsrc);
				if (nCur ==0) break;
				if (fwrite(buffer,1,nCur,fpack) != nCur)
				{
					fclose(fsrc);
					fclose(fpack);
					remove( packFileName);
					return FALSE;
				}
				readed += nCur;

			}
			fclose(fsrc);
			p=p->next;
		}

	}
	fclose(fpack);

	return TRUE;
}

void CPackFile::mkpath(LPCSTR strTargetPath,LPCSTR strFilepath,char* fullpath)
{
//	void *handle; 
 //   WIN32_FIND_DATA filestruct;    

	TCHAR temp[1024];
#ifdef PPC_LINUX
	const char *pt = NULL;
	if(strFilepath[0] == '/')
		pt = &strFilepath[1];
	else
		pt = strFilepath;

	if(pt){
		strcpy(fullpath,strTargetPath);
		strcat(fullpath,"/");
		strcat(fullpath,pt);
	}

	strcpy(temp, fullpath);
	char *lastone = strrchr(temp,'/');
	*lastone = '\0';
	mkMultiDir(temp);
#else
	char *pt = strstr(strFilepath,":\\");

	if (pt)
	{
		strcpy(fullpath,strTargetPath);
		pt++;
		strcat(fullpath,pt);
	}
	else
	{
		strcpy(fullpath,strTargetPath);
		strcat(fullpath,"\\");
		strcat(fullpath,strFilepath);
	}


	//根据路径生成相应的目录
	char *pstart;
	int k;
	memset(temp,0,sizeof(temp));
    pt = strstr(fullpath,"\\");

	while (pt)
	{
		pstart = fullpath;		
		if (pt)
		{
			k=0;
			while (pstart<pt)				temp[k++] = *(pstart++);

			_mkdir(temp);//生成目录,失败也不用管

			pt++;
			pt = strstr(pt,"\\");
		}

	}
#endif	
}

#ifdef PPC_LINUX
#ifdef CONVERTHIGHLOW
void convertHighLow(char * data, int num)
{
	unsigned int tmp4_data;
	unsigned int *tmp4;
	unsigned short *tmp2;
	if(num == 4){
		memcpy((char*)&tmp4_data,data,4);
		tmp4 = (unsigned int *)&tmp4_data;
		//tmp4 = (UINT *)data;
		*tmp4 = ((*tmp4 & 0x0000ffff) << 16) + ((*tmp4 & 0xffff0000) >> 16);
		//tmp2 = (USHORT *)data;
		tmp2 = (unsigned short *)&tmp4_data;
		usleep(1);
		*tmp2 = ((*tmp2 & 0x00ff) << 8) + ((*tmp2 & 0xff00) >> 8);
		tmp2++;
		usleep(1);
		*tmp2 = ((*tmp2 & 0x00ff) << 8) + ((*tmp2 & 0xff00) >> 8);
		memcpy(data,(char*)&tmp4_data,4);
	}
	else if(num == 2){
		tmp2 = (USHORT *)data;
		*tmp2 = ((*tmp2 & 0x00ff) << 8) + ((*tmp2 & 0xff00) >> 8);
	}
	else{

	}

}
#endif


void changeChar(char *str, char chold, char chnew)
{
	char *lastone;
	int i;
	for(i=0;i<strlen(str);i++){
		lastone = strchr(str,chold);
		if(lastone)
			*lastone = chnew;
		else
			return;
	}
}
#endif

//targetPath 最后不能有'\'
BOOL CPackFile::ExtractFile(LPCSTR packFileName,LPCSTR targetPath)
{
	long mode_size = 0;
#ifdef PPC_LINUX_0
	mode_size = sizeof(mode_t);
#endif
#ifdef PPC_LINUX
	struct stat buf;
    int result  = stat(packFileName, &buf );
    if (result < 0)	   return FALSE;
#else
	struct _stat buf;
    int result  = _stat(packFileName, &buf );
    if (result < 0)	   return FALSE;
#endif

	PACKFILEITEM     fitm;
    PACKFILEHEADINFO ph;
	long head_offset;

	char path_tosave[MAX_PATH_LEN*2];
	    
	BYTE buffer[102400];
	long readed,nCur,toread;
	FILE *fpack,*fsav;
    if (fpack = fopen(packFileName,"rb"))
	{
		fread(&ph,1,sizeof(PACKFILEHEADINFO),fpack);
#ifdef CONVERTHIGHLOW
		convertHighLow((char*)&ph.nFileCount,4);
#endif
		head_offset = sizeof(PACKFILEHEADINFO);

		for (int i = 0; i<ph.nFileCount;i++)
		{
			fseek(fpack,head_offset+i*(sizeof(PACKFILEITEM) - MAX_PATH_LEN - mode_size),0);
			fread(&fitm,1,sizeof(PACKFILEITEM) - MAX_PATH_LEN - mode_size,fpack);
#ifdef PPC_LINUX
#ifdef CONVERTHIGHLOW
			convertHighLow((char*)&fitm.offset,4);
			convertHighLow((char*)&fitm.size,4);
#endif
			changeChar(fitm.path,'\\','/');
#endif
			mkpath(targetPath,fitm.path,path_tosave);
#ifdef PPC_LINUX
			int file;
			file = creat(path_tosave,S_IRUSR|S_IWUSR|S_IROTH|S_IWOTH); //设置文件的属性
			close(file);
#endif
			if (!(fsav = fopen(path_tosave,"wb+")))
			{
				fclose(fpack);
				return FALSE;
			}

			fseek(fpack,fitm.offset,0);
			//读文件内容
			readed = 0;
			while (readed<fitm.size)
			{
				if ((fitm.size - readed)>sizeof(buffer))
					toread = sizeof(buffer);
				else
					toread = fitm.size - readed;
				

				nCur = fread(buffer,1,toread, fpack);
				if (nCur ==0) break;
				if (fwrite(buffer,1,nCur,fsav) != nCur)
				{
					fclose(fsav);
					fclose(fpack);
					return FALSE;
				}
				readed += nCur;
			}
			fclose(fsav);
		}

		fclose(fpack);
		return TRUE;
	} else
		return FALSE;
}

