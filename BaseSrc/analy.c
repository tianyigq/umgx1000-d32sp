/*analyse.c*/
#include "analy.h"

/* ------------------------------------------------------------------------- */
int  strTrimSpace(char *pcResult, const char *pcSource, int maxlength)
{
    assert(pcResult != NULL);
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));

    /*delete the head space&TAB */
    int i = 0;
    //char source[20];
    //strcpy(source, pcSource);

    while (((32 == (pcSource[i])) || (9 == (pcSource[i]))) && (i < strlen(pcSource)))
        i++;

    /*delete the tail space&TAB&'\r' */
    int j = strlen(pcSource) - 1;

    while (((32 == pcSource[j]) || (9 == pcSource[j]) || ('\r' == pcSource[j])) && (j >= 0))
        j--;

    /*save result*/
    int k = 0;

    for (k = 0;k <= j - i;k++)
        pcResult[k] = pcSource[i+k];

    pcResult[k] = '\0';

    return 0;
}

/* ------------------------------------------------------------------------- */
int strSplitComment(char *pcNComment, char *pcComment, const char *pcSource, int maxlength)
{
    char source[20];
    //strcpy(source, pcSource);
    assert((pcNComment != NULL) && (pcComment != NULL));
    assert((pcSource != NULL) && (strlen(source) <= maxlength));

    /*locate the index of COMMENT_FLAG*/
    int i = 0;

    while ((pcSource[i] != COMMENT_FLAG) && (i < strlen(pcSource)))
        i++;

    /*save result*/
    int j = 0;

    for (j = 0;j < i;j++)
        pcNComment[j] = pcSource[j];

    pcNComment[j] = '\0';


    for (j = i + 1;j < strlen(pcSource);j++)
        pcComment[j-i-1] = pcSource[j];

    pcComment[j-i-1] = '\0';


    char temp[maxlength+1];

    memset(temp, 0x00, maxlength + 1);

    strcpy(temp, pcNComment);

    strTrimSpace(pcNComment, temp, maxlength);

    strcpy(temp, pcComment);

    strTrimSpace(pcComment, temp, maxlength);

    return 0;
}

/* -------------------------------------------------------------------------
*return value:
*0        success,pcResult ->; section name
*-1        not section
*/
int strGetSection(char *pcResult, const char *pcSource, int maxlength)
{
    int i;
    int len;


    assert(pcResult != NULL);        assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));

    if (strlen(pcSource) > 2)
    {
        int l = strlen(pcSource);
        int len = l - 1;

        if ((pcSource[0] == SECTION_START_FLAG) && (pcSource[len] == SECTION_END_FLAG))
        {
            for (i = 0;i < len - 1;i++)
                pcResult[i] = pcSource[i+1];

            pcResult[i] = '\0';

            //printf("result is %s\n", pcResult);
            char temp[maxlength+1];

            memset(temp, 0x00, maxlength + 1);

            strcpy(temp, pcResult);

            strTrimSpace(pcResult, temp, maxlength);

            len = strlen(pcSource);

            //printf("sec len is %d \n", len);
            if (pcResult[0] != '\0')
                return 0;
        }
    }

    return -1;
}

/* ------------------------------------------------------------------------- */
int strGetKeyAndValue(char *pcKey, char *pcValue, const char *pcSource, int maxlength)
{
    assert(pcValue != NULL);
    assert(pcKey != NULL);
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));

    char temp[maxlength+1];
    memset(temp, 0x00, maxlength + 1);

    char keyTemp[maxlength+1];
    char valueTemp[maxlength+1];

    memset(keyTemp, 0x00, maxlength + 1);
    memset(valueTemp, 0x00, maxlength + 1);
    /*locate the index of KEY_FLAG*/
    int i = 0;

    while ((KEY_FLAG != pcSource[i]) && (i < strlen(pcSource)))
        i++;

    /*get key name*/
    int j = 0;

    for (j = 0;j < i;j++)
        keyTemp[j] = pcSource[j];

    keyTemp[j] = '\0';

    strcpy(temp, keyTemp);

    //printf("key is %s\n", temp);
    strTrimSpace(keyTemp, temp, maxlength);

    if (keyTemp[0] == '\0')
        return -1;

    /*get key value*/
    for (j = i + 1;j < strlen(pcSource);j++)
        valueTemp[j-i-1] = pcSource[j];

    valueTemp[j-i-1] = '\0';

    strcpy(temp, valueTemp);

    //printf("key is %s\n", temp);
    strTrimSpace(valueTemp, temp, maxlength);

#if 0
    if (valueTemp[0] == '\0')
    {
         bLn = true;  
        //return -1;  //masked by byl becase of string
    }
#endif    

    /*save result*/
    strcpy(pcKey, keyTemp);

    strcpy(pcValue, valueTemp);

    return 0;
}

/* -------------------------------------------------------------------------
*return value:
*1   section        ;pcName ->; section name,pcComment ->; comment
*2   key        ;pcName ->; key name ,pcValue ->; key value,pcComment ->; comment
*3   comment        ;pcComment ->; comment
*-1  other
*/
int strAnalyse(char *pcName, char *pcValue, char *pcComment, const char *pcSource, int maxlength)
{
    assert(((pcName != NULL) && (pcValue != NULL)) && (pcComment != NULL));
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));

    char temp[maxlength+1];
    memset(temp, 0x00, maxlength + 1);

    if (pcSource[0] == ';')
    {
        strcpy(pcComment, pcSource + 1);
        return 3;
    }

    /* COMMENT is prior to SECTION,KEY*/

    strSplitComment(temp, pcComment, pcSource, maxlength);

    if (temp[0] == '\0')
    {
//  if(pcComment[0]!='\0')
        return 3;
//  else
//   return -1;
    }

    /*SECTION is prior to KEY*/
    else if (strGetSection(pcName, temp, maxlength) == 0)
        return 1;

    /*KEY is prior to others*/
    else if ((strGetKeyAndValue(pcName, pcValue, temp, maxlength)) == 0)
        return 2;

    return -1;
}
