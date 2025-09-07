#include "Inirwcfg.h"
#include "CtiOp.h"
#include "map"

pthread_mutex_t g_mu;
bool g_bAlreadyInitLock = FALSE;
/* ------------------------------------------------------------------------- */
/*
>;0        OK
-1        EOF
-2        ERROR
*/
int  fReadLine(FILE *fp, char *buffer)
{
    int  i = 0;

    if (fgets(buffer, MAX_LINE_LENGTH, fp) == NULL)
    {
        i = strlen(buffer);

        if (feof(fp) != 0)
        {
            if (i == 0) return -1;          /* EOF */
        }
        else return -2;                         /* error */
    }

    i = strlen(buffer);

    if (i > 0 && (buffer[i-1] == '\n'))
        buffer[--i] = '\0';

    return i;
}

/* ------------------------------------------------------------------------- */
linelink fInitCfg(const char *pcFileName)
{
    FILE *fp;
    linelink head, ptr;

    head = ptr = NULL;

    assert(pcFileName != NULL);

    fp = fopen(pcFileName, "r");
 //printf("file name is %s \n", pcFileName);

    if (fp == NULL)
        printf("open file %s failed.\n",pcFileName);

    assert(fp != NULL);

    char buffer[MAX_LINE_LENGTH+1];

    memset(buffer, 0x00, MAX_LINE_LENGTH + 1);

    int i = 0;

    //while ((fReadLine(fp, buffer) >= 0) && (!feof(fp)))//masked by yy for SC-4444
	do 
    {
        char bufName[MAX_LINE_LENGTH+1];
        char bufValue[MAX_LINE_LENGTH+1];
        char bufComment[MAX_LINE_LENGTH+1];

        i++;
        //printf("i is %d \n",i);
        //printf("buffer is %s \n", buffer);
        memset(bufName, 0x00, MAX_LINE_LENGTH + 1);
        memset(bufValue, 0x00, MAX_LINE_LENGTH + 1);
        memset(bufComment, 0x00, MAX_LINE_LENGTH + 1);
        int nType;
        nType = strAnalyse(bufName, bufValue, bufComment, buffer, MAX_LINE_LENGTH);
	//printf("nType=%u  buffer=%s\n",nType,buffer);
        //printf("nType is %d \n", nType);

        if (nType > 0)
        {
            char *pcName = NULL;
            char *pcValue = NULL;
            char *pcComment = NULL;

            linelink t = (linelink)malloc(sizeof(linenode));
            assert(t != NULL);

            t->nType = nType;
            t->pcName = NULL;
            t->pcValue = NULL;
            t->pcComment = NULL;
            t->next = NULL;

            if (nType == 1)
                nType = 1;

            if (((nType == 1) || (nType == 2)) && (bufName[0] != '\0'))
            {
                pcName = (char *)malloc(sizeof(char) * (200));
                assert(pcName != NULL);

                strcpy(pcName, bufName);
                pcName[strlen(bufName)] = '\0';

                t->pcName = pcName;
            }

            if (nType == 2) //&& (bufValue[0] != '\0'))
            {
	        if(bufValue[0] != '\0')
		{
                    //pcValue=(char *)malloc(sizeof(char)*(200));
                    pcValue = (char *)malloc(sizeof(char) * (strlen(bufValue) + 1));
                    assert(pcValue != NULL);

                    strcpy(pcValue, bufValue);

                    pcValue[strlen(bufValue)] = '\0';

                    t->pcValue = pcValue;
		}
		else
		{
		    pcValue = (char *)malloc(sizeof(char) * (strlen(bufValue) + 1));
                    assert(pcValue != NULL);

                    strcpy(pcValue, bufValue);
		    
                    t->pcValue = pcValue;

		
		}
            }

            if (bufComment[0] != '\0')
            {
                //pcComment=(char *)malloc(sizeof(char)*(500));
                pcComment = (char *)malloc(sizeof(char) * (strlen(bufComment) + 1));
                assert(pcComment != NULL);

                strcpy(pcComment, bufComment);
                pcComment[strlen(bufComment)] = '\0';

                t->pcComment = pcComment;
            }

            if (head == NULL)
            {
                head = t;
                ptr = t;
            }
            else
            {


                ptr->next = t;
                ptr = t;

            }
        }
    }while ((fReadLine(fp, buffer) >= 0) && (!feof(fp)));//added by yy for SC-4444

    fclose(fp);

    return head;
}

/* ------------------------------------------------------------------------- */
void fCloseCfg(linelink head)
{
	linelink ptr = head;

	while (ptr != NULL)
	{
		linelink temp = ptr;
		ptr = ptr->next;

		if (temp->pcName != NULL)
		{
			free(temp->pcName);
			temp->pcName = NULL;
		}

		if (temp->pcValue != NULL)
		{
			free(temp->pcValue);
			temp->pcValue = NULL;
		}

		if (temp->pcComment != NULL)
		{
			free(temp->pcComment);
			temp->pcComment = NULL;
		}
		
		if(temp != NULL)
		{
			free(temp);
			temp = NULL;
		}
	}

	head = NULL;
}

/* ------------------------------------------------------------------------- */
void fWriteCfg(const char *filename, linelink head)
{
    //assert(head != NULL);
    if(head == NULL)
		return;

    FILE *fp;
    linelink ptr = head;

    fp = fopen(filename, "w");
    //assert(fp != NULL);
    if(fp == NULL)
		return;

    while (ptr != NULL)
    {
        char buf[MAX_LINE_LENGTH+1];
        memset(buf, 0x00, MAX_LINE_LENGTH + 1);

        int i = 0;
        int j = 0;

        if (ptr->nType == 1)
        {
            buf[i++] = SECTION_START_FLAG;

            for (j = 0;j < strlen(ptr->pcName);j++)
                buf[i++] = ptr->pcName[j];

            buf[i++] = SECTION_END_FLAG;

            if (ptr->pcComment != NULL)
            {
                buf[i++] = '\t';
                buf[i++] = COMMENT_FLAG;

                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }

            buf[i] = '\0';
        }
        else if (ptr->nType == 2)
        {
//                        buf[i++]='\t';

            for (j = 0;j < strlen(ptr->pcName);j++)
                buf[i++] = ptr->pcName[j];

//                        buf[i++]=' ';
            buf[i++] = KEY_FLAG;

//                        buf[i++]=' ';

            if (NULL != ptr->pcValue)
            {
                for (j = 0;j < strlen(ptr->pcValue);j++)
                    buf[i++] = ptr->pcValue[j];
            }

            if (ptr->pcComment != NULL)
            {
                buf[i++] = '\t';
                buf[i++] = COMMENT_FLAG;

                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }

            buf[i] = '\0';
        }
        else
        {
            if (NULL != ptr->pcComment)
            {
                buf[i++] = COMMENT_FLAG;

                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }

            buf[i] = '\0';
        }

        if(i != 0){
        	fputs(buf, fp);

        	if (i < 1 || '\n' != buf[i-1])
        		fputs("\n", fp);
        }

        ptr = ptr->next;

//                if((ptr!=NULL)&&(ptr->nType==1))
//                      fputs("\n", fp);
    }

    fclose(fp);
}

/* ------------------------------------------------------------------------- */
void fFormatCfg(char *filename)
{
    assert(filename != NULL);

    linelink head = fInitCfg(filename);

    fWriteCfg(filename, head);

    fCloseCfg(head);
}

/* ------------------------------------------------------------------------- */
linelink locateSection(const linelink head, const char *secName)
{
    assert((head != NULL) && (secName != NULL));

    linelink ptr = head;

    while (ptr != NULL)
    {

//   printf("ptr->pcName is %s\n", ptr->pcName);
//   printf("secname is %s \n", secName);
        if ((ptr->nType == 1) && (strcmp(ptr->pcName, secName) == 0))
            return ptr;

        ptr = ptr->next;
    }

    return NULL;
}

/* ------------------------------------------------------------------------- */
linelink locateKey(const linelink head, const char *secName, const char *keyName)
{
    assert(((head != NULL) && (secName != NULL)) && (keyName != NULL));

    linelink ptr = locateSection(head, secName);

    if (ptr == NULL)
        return NULL;

    ptr = ptr->next;

    while ((ptr != NULL) && (ptr->nType != 1))
    {
        if ((ptr->nType == 2) && (strcmp(ptr->pcName, keyName) == 0))
            return ptr;

        ptr = ptr->next;
    }

    return NULL;
}


int locateKeyMap(const linelink head, const char *secName, void *mMap, int nDefault)
{
    assert(((head != NULL) && (secName != NULL)) && (mMap != NULL));
	int nValue = nDefault;
    linelink ptr = locateSection(head, secName);

    if (ptr == NULL)
        return -1;

    ptr = ptr->next;
	map<string, int> tmpMap;
    while ((ptr != NULL) && (ptr->nType != 1))
    {
        if (ptr->nType == 2 && ptr->pcName != NULL)
        {
        	if (ptr->pcValue && (ptr->pcValue[0] != '\0'))
        		nValue = atoi(ptr->pcValue);
        	else
        		nValue = nDefault;
        	tmpMap[ptr->pcName] = nValue;
        	//printf("%s, %s\n", ptr->pcName, ptr->pcValue);
		}
        ptr = ptr->next;
    }
	*((map<string, int> *)mMap) = tmpMap;
    return 0;
}


/* ------------------------------------------------------------------------- */
char *getKey(linelink head, const char *secName, const char *keyName)
{
    assert(((head != NULL) && (secName != NULL)) && (keyName != NULL));

    linelink ptr = locateKey(head, secName, keyName);

    if (ptr == NULL)
    {
        return NULL;
    } 
    else
    {
        return ptr->pcValue;
    }
}


int getKeyMap(linelink head, const char *secName, void *map, int nDefault)
{
    assert(((head != NULL) && (secName != NULL)) && (map != NULL));

    int nRst = locateKeyMap(head, secName, map, nDefault);

   	return nRst;
}


/* ------------------------------------------------------------------------- */
int GetPrivateProfileIntB(const char *secName, const char *keyName, int i, linelink head)
{
    char *str;
    int num;
    str = getKey(head, secName, keyName);

    if (str && (str[0] != '\0'))
        //sprintf(num,"%d", str);
        num = atoi(str);
    else
        num = i;

    return num;

}

int GetPrivateProfileIntMapB(const char *secName, void *map, int nDefault, linelink head)
{
	int num;
    num = getKeyMap(head, secName, map, nDefault);

    return num;

}


int GetPrivateProfileStringB(const char * secName, const char * keyName, const char *str, char *buf, unsigned int num, linelink head)
{
    const char *tmp;
   	unsigned int i;
	unsigned int numtmp;

    tmp = getKey(head, secName, keyName);
    
    //printf("nVal=%u\n",nVal);

    if (!tmp)
    {
        tmp = str;
    }

	numtmp = strlen(tmp) >= num?num-1:strlen(tmp);

    for (i = 0; i < numtmp; i++)
    {
        buf[i] = tmp[i];

    }
	buf[i] = '\0';

    return i;
}

/*--------------------------------------------------------------------------*/
int modifyKey(const char *secName, const char *keyName, const char *newValue, const linelink head)
{
	assert(((head != NULL) && (secName != NULL)) && ((keyName != NULL) && (newValue != NULL)));

	linelink ptr = locateKey(head, secName, keyName);

	if (ptr == NULL)
		return -1;
	else
	{
		if(ptr->pcValue != NULL)
		{
			free(ptr->pcValue);
			ptr->pcValue = NULL;
		}
		ptr->pcValue = (char *)malloc(sizeof(char) * (strlen(newValue) + 1));
		memset(ptr->pcValue, 0x00, sizeof(char)*(strlen(newValue) + 1));
		strcpy(ptr->pcValue, newValue);

		return 0;
	}
}

/* ------------------------------------------------------------------------- */

linelink addSection(const linelink head, const char *secName)
{
    assert((head != NULL) && (secName != NULL));

    int nType = 1;
    linelink t = (linelink)malloc(sizeof(linenode));
    assert(t != NULL);
    t->nType = nType;
    t->pcName = NULL;
    t->pcValue = NULL;
    t->pcComment = NULL;
    t->next = NULL;

    linelink ptr = head;

    while (ptr ->next != NULL)
        ptr = ptr -> next;

    t->pcName = (char *)malloc(sizeof(char) * (strlen(secName) + 1));

    memset(t->pcName, 0x00, sizeof(char)*(strlen(secName) + 1));

    strcpy(t->pcName, secName);

    t->nType = nType;

    ptr->next = t;

    ptr = t;

    return ptr;

}

int addKey(const char *secName, const char *keyName, const char *keyValue, const linelink head)
{
    assert(((head != NULL) && (secName != NULL)) && ((keyName != NULL) && (keyValue != NULL)));

    linelink ptr = locateSection(head, secName);

    if (ptr == NULL)
        ptr = addSection(head, secName);

    if (ptr == NULL)
        return -1;
    else
    {
        linelink t = (linelink)malloc(sizeof(linenode));
        assert(t != NULL);

        t->nType = 2;

        t->pcName = (char *)malloc(sizeof(char) * (strlen(keyName) + 1));
        memset(t->pcName, 0x00, sizeof(char)*(strlen(keyName) + 1));
        strcpy(t->pcName, keyName);

        t->pcValue = (char *)malloc(sizeof(char) * (strlen(keyValue) + 1));
        memset(t->pcValue, 0x00, sizeof(char)*(strlen(keyValue) + 1));
        strcpy(t->pcValue, keyValue);

        t->pcComment = NULL;

        t->next = ptr->next;
        ptr->next = t;

        return 0;
    }
}

/* -------------------------------------------------------------------------*/
int deleteKey(const char *secName, const char *keyName, const linelink head)
{
	assert(((head != NULL) && (secName != NULL)) && (keyName != NULL));

	linelink ptr = locateSection(head, secName);

	if (ptr == NULL)
		return -1;
	else
	{
		linelink t = ptr->next;

		while ((t != NULL) && (t->nType != 1))
		{
			if ((t->nType == 2) && (strcmp(t->pcName, keyName) == 0))
			{
				ptr->next = t->next;

				if (t->pcName != NULL)
				{
					free(t->pcName);
					t->pcName = NULL;
				}

				if (t->pcValue != NULL)
				{
					free(t->pcValue);
					t->pcValue = NULL;
				}

				if (t->pcComment != NULL)
				{
					free(t->pcComment);
					t->pcComment = NULL;
				}

				if(t != NULL)
				{
					free(t);
					t = NULL;
				}

				return 0;
			}
			else
			{
				ptr = t;
				t = ptr->next;
			}
		}

		return -1;
	}
}


BOOL WjWritePrivateProfileString(
    const char *lpAppName,  // pointer to section name
    const char *lpKeyName,  // pointer to key name
    const char *lpString,   // pointer to string to add
    linelink lpFileName  // pointer to initialization filename
)
{
    int nResult;
    //nResult = WritePrivateProfileString(lpAppName, lpKeyName, lpString, lpFileName);

    if (NULL != lpString)
    {
        nResult = modifyKey(lpAppName, lpKeyName, lpString, lpFileName);

        if (0 != nResult)
        {
            addKey(lpAppName, lpKeyName, lpString, lpFileName);
        }
    }
    else
        nResult = deleteKey(lpAppName, lpKeyName, lpFileName);

    if (0 != nResult)
    {
        // DWORD dwError = GetLastError();
        // char str[400];
        // sprintf(str, "Error! WritePrivateProfileString failed, error code is %d\n. File Name is:", dwError);
        // strcat(str, lpFileName);
        // MessageBox(str);
        //
        // exit(0);
        return FALSE;
    }

    return TRUE;
}

BOOL WritePrivateProfileStringB(char *lpAppName,    // pointer to section name
                                    char *lpKeyName,  // pointer to key name
                                    char *lpString,   // pointer to string to add
                                    linelink lpFileName  // pointer to initialization filename
                                   )
{
    int nResult;

    nResult = modifyKey(lpAppName, lpKeyName, lpString, lpFileName);

    if (0 != nResult)
    {
        addKey(lpAppName, lpKeyName, lpString, lpFileName);
    }

// fWriteCfg(cfgfilename, lpFileName);
    return TRUE;
}



static PROFILE_PATH ProPath[MAX_PORFILE];

linelink searchProfile(LPCTSTR lpFileName)
{
	linelink lpFile = NULL;
	int i;

	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}
	
	pthread_mutex_lock(&g_mu);
	for(i = 0;i<MAX_PORFILE;i++){
		if(ProPath[i].bHasLink == TRUE){
			if(strcmp(ProPath[i].path,lpFileName) == 0){
				lpFile = ProPath[i].lpFileName;
				break;
			}
		}
	}

	if(MAX_PORFILE == i){
		for(i = 0;i<MAX_PORFILE;i++){
			if(ProPath[i].bHasLink == FALSE){
				strcpy(ProPath[i].path,lpFileName);
				ProPath[i].lpFileName = fInitCfg(lpFileName);
				ProPath[i].bHasLink = TRUE;
				lpFile = ProPath[i].lpFileName;
				break;
			}
		}
		if(MAX_PORFILE == i)
		{
			pthread_mutex_unlock(&g_mu);
			return NULL;
		}
	}
	pthread_mutex_unlock(&g_mu);
	return lpFile;
}

BOOL WritePrivateProfileString(
    LPCTSTR lpAppName,
    LPCTSTR lpKeyName,
    LPCTSTR lpString,
    LPCTSTR lpFileName)
{
	linelink lpFile = NULL;
	int nRet;
	lpFile = searchProfile(lpFileName);
	if(lpFile == NULL) return FALSE;

	/* +++ start +++ add by jince problem: 	DS-56750  ±ÀÀ££¬¼ÓËø */
	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	nRet =  WjWritePrivateProfileString(lpAppName,lpKeyName,lpString,lpFile);
	pthread_mutex_unlock(&g_mu);

	return nRet;
	/* +++ end +++ 2017.9.14 */
}


UINT GetPrivateProfileInt(LPCTSTR lpAppName, LPCTSTR lpKeyName,
                          INT nDefault, LPCTSTR lpFileName)
{
	linelink lpFile = NULL;
	int nRet;
	lpFile = searchProfile(lpFileName);
	if(lpFile == NULL) return nDefault;

	/* +++ start +++ add by jince problem: 	DS-56750  ±ÀÀ££¬¼ÓËø */
	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	nRet =  GetPrivateProfileIntB(lpAppName,lpKeyName,nDefault,lpFile);
	pthread_mutex_unlock(&g_mu);

	return nRet;
	/* +++ end +++ 2017.9.14 */
}

int GetPrivateProfileIntMap(LPCTSTR lpAppName, void *tmpMap,
                          INT nDefault, LPCTSTR lpFileName)
{
	linelink lpFile = NULL;
	lpFile = searchProfile(lpFileName);
	if(lpFile == NULL) return -1;
	return GetPrivateProfileIntMapB(lpAppName,tmpMap,nDefault,lpFile);
}

DWORD GetPrivateProfileString(
    LPCTSTR lpAppName, LPCTSTR lpKeyName,
    LPCTSTR lpDefault, LPTSTR lpReturnedString,
    DWORD nSize, LPCTSTR lpFileName)
{
	linelink lpFile = NULL;
	int    nRet;
	lpFile = searchProfile(lpFileName);
	if(lpFile == NULL) {
		strncpy(lpReturnedString,lpDefault,nSize);
		return strlen(lpDefault);
	}
	/* +++ start +++ add by jince problem: 	DS-56750  ±ÀÀ££¬¼ÓËø */
	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	nRet = GetPrivateProfileStringB(lpAppName,lpKeyName,lpDefault,lpReturnedString,nSize,lpFile);
	pthread_mutex_unlock(&g_mu);

	return nRet;
	/* +++ end +++ 2017.9.14 */
}

void fWriteCfgA(const char *filename)
{
	linelink lpFile = NULL;
	int i;

	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	for(i = 0;i<MAX_PORFILE;i++){
		if(ProPath[i].bHasLink == TRUE){
			if(strcmp(ProPath[i].path,filename) == 0){
				lpFile = ProPath[i].lpFileName;
				break;
			}
		}
	}
	pthread_mutex_unlock(&g_mu);

	if(MAX_PORFILE == i) return;
	fWriteCfg(filename,lpFile);
}

void fCloseCfgA(const char *filename)
{
	linelink lpFile = NULL;
	int i;

	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	for(i = 0;i<MAX_PORFILE;i++){
		if(ProPath[i].bHasLink == TRUE){
			if(strcmp(ProPath[i].path,filename) == 0){
				lpFile = ProPath[i].lpFileName;
				ProPath[i].bHasLink = FALSE;
				break;
			}
		}
	}

	if(MAX_PORFILE == i)
	{
		 pthread_mutex_unlock(&g_mu);
		 return;
	}
	fCloseCfg(lpFile);
	pthread_mutex_unlock(&g_mu);
}

void fCloseCfgAll()
{
	int i;

	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	for(i = 0;i<MAX_PORFILE;i++){
		if(ProPath[i].bHasLink == TRUE){
			fCloseCfg(ProPath[i].lpFileName);
			ProPath[i].lpFileName = NULL;
			ProPath[i].bHasLink = FALSE;
		}
	}
	pthread_mutex_unlock(&g_mu);
}

void fzeroCfg()
{
	int i;

	if (g_bAlreadyInitLock == FALSE)
	{
		pthread_mutex_init(&g_mu, NULL);
		g_bAlreadyInitLock = TRUE;
	}

	pthread_mutex_lock(&g_mu);
	for(i = 0;i<MAX_PORFILE;i++){
		ProPath[i].bHasLink = FALSE;
		ProPath[i].lpFileName = NULL;
		memset(ProPath[i].path,0,sizeof(ProPath[i].path));
	}
	pthread_mutex_unlock(&g_mu);
}

