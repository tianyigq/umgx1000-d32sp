/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct_common_hash.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Hash container.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdlib.h>
#include <string.h>

/* Octasic applications' common header files */
#include "oct_common_hash.h"

/***************************  TYPE DEFINITIONS  ******************************/

typedef struct tOCT_HELT_TAG
{
    void                 *pvKey;
    void                 *pvData;
    tOCT_UINT32          ulValue; /* Cached hash value for quick rejection. */
    struct tOCT_HELT_TAG *pNext;
} tOCT_HELT, *tPOCT_HELT, **tPPOCT_HELT;

typedef struct tOCT_HASH_TAG
{
    tOCT_UINT32            ulChains;
    tOCT_UINT32            ulUsed;
    tOCT_UINT32            ulKeySize;
    tPPOCT_HELT            ppElement;
    void                   *pvUserData;
    tOCT_HASH_KEY_EQUAL_FN pfnKeyEqual;
    tOCT_HASH_KEY_FREE_FN  pfnKeyFree;
    tOCT_HASH_DATA_FREE_FN pfnDataFree;
    tOCT_HASH_HASH_FN      pfnHash;
} tOCT_HASH, *tPOCT_HASH, **tPPOCT_HASH;

typedef struct tOCT_HASH_ENUM_TAG
{
    tPOCT_HASH  pHash;        /* The hash table whose elements are being enumerated. */
    tOCT_UINT32 ulChain;      /* The current element chain at which we're looking. */
    tPOCT_HELT  pElement;     /* The current element at which we're looking. */
    tPOCT_HELT  pNextElement; /* The next element. */
} tOCT_HASH_ENUM, *tPOCT_HASH_ENUM, **tPPOCT_HASH_ENUM;

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       HashDefaultFn

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static tOCT_UINT32 HashDefaultFn(tOCT_HASH_OBJ f_hash,
                                 void          *f_pvKey,
                                 void          *f_pvUserData)
{
    char        *p = f_pvKey;
    tOCT_UINT32 v  = 0;
    tOCT_UINT32 i;

    /* Unreferenced parameter. */
    (void)f_pvUserData;

    for (i = 0; i < f_hash->ulKeySize; i++)
    {
        v = v * 33 + p[i];
    }
    return v;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       HashFreeChain

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void HashFreeChain(tOCT_HASH_OBJ f_hash,
                          tPOCT_HELT    f_pElement)
{
    tPOCT_HELT pNextElement = NULL;

    for (; f_pElement; f_pElement = pNextElement)
    {
        pNextElement = f_pElement->pNext;
        if (f_pElement->pvData && f_hash->pfnDataFree)
        {
            f_hash->pfnDataFree(f_hash, f_pElement->pvData, f_hash->pvUserData);
            f_pElement->pvData = NULL;
        }
        if (f_pElement->pvKey && f_hash->pfnKeyFree)
        {
            f_hash->pfnKeyFree(f_hash, f_pElement->pvKey, f_hash->pvUserData);
            f_pElement->pvKey = NULL;
        }
        free(f_pElement);
        f_pElement = NULL;
    }
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       HashFreeTable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void HashFreeTable(tOCT_HASH_OBJ f_hash)
{
    tOCT_UINT32 i;

    for (i = 0; i < f_hash->ulChains; i++)
    {
        if (f_hash->ppElement[i])
        {
            HashFreeChain(f_hash, f_hash->ppElement[i]);
        }
    }
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       HashFind

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int HashFind(tOCT_HASH_OBJ f_hash,
                    void          *f_pvKey,
                    void          **f_ppvData,
                    tPPOCT_HELT   f_ppElement,
                    tPPOCT_HELT   f_ppPrevElement,
                    tOCT_UINT32   *f_pulValue,
                    tOCT_BOOL32   *f_pbFound)
{
    tPOCT_HELT  pElement     = NULL;
    tPOCT_HELT  pPrevElement = NULL;
    tOCT_UINT32 ulValue;
    tOCT_UINT32 ulPos;

    if (f_pbFound) { *f_pbFound = cOCT_FALSE; }

    if (f_hash && f_pvKey)
    {
        ulValue = f_hash->pfnHash(f_hash, f_pvKey, f_hash->pvUserData);
        if (f_pulValue)
        {
            *f_pulValue = ulValue;
        }
        ulPos = ulValue % f_hash->ulChains;

        for (pPrevElement = NULL, pElement = f_hash->ppElement[ulPos]; pElement; pPrevElement = pElement, pElement = pElement->pNext)
        {
            if (pElement->ulValue == ulValue)
            {
                if (0 == f_hash->pfnKeyEqual(f_pvKey, pElement->pvKey, f_hash->ulKeySize))
                {
                    if (f_ppvData)       { *f_ppvData = pElement->pvData; }
                    if (f_ppElement)     { *f_ppElement  = pElement; }
                    if (f_ppPrevElement) { *f_ppPrevElement = pPrevElement; }
                    if (f_pbFound)       { *f_pbFound = cOCT_TRUE; }
                    return 1;
                }
            }
        }
    }    
    return 0;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashNew

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashNew(tOCT_HASH_OBJ *f_pHash)
{
    if (f_pHash)
    {
        if (NULL != (*f_pHash = (tPOCT_HASH)malloc(sizeof(tOCT_HASH))))
        {
            (*f_pHash)->ulChains    = 0;
            (*f_pHash)->ulUsed      = 0;
            (*f_pHash)->ulKeySize   = 0;
            (*f_pHash)->ppElement   = NULL;
            (*f_pHash)->pfnKeyEqual = memcmp;
            (*f_pHash)->pfnKeyFree  = NULL;
            (*f_pHash)->pfnDataFree = NULL;
            (*f_pHash)->pfnHash     = HashDefaultFn;
            return 1;
        }
    }    
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashFree

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashFree(tOCT_HASH_OBJ *f_pHash)
{
    if (f_pHash && *f_pHash)
    {
        if ((*f_pHash)->ppElement)
        {
            HashFreeTable(*f_pHash);
            free((*f_pHash)->ppElement);
            (*f_pHash)->ppElement = NULL;
        }
        free(*f_pHash);
        *f_pHash = NULL;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashInsert

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashInsert(tOCT_HASH_OBJ f_hash,
                  void          *f_pvKey,
                  void          *f_pvData)
{
    tPOCT_HELT  pElement = NULL;
    tOCT_UINT32 ulValue;
    tOCT_UINT32 ulPos;

    /* NOTE: The data pointer is allowed to be null. */

    if (f_hash && f_pvKey)
    {
        if (!HashFind(f_hash, f_pvKey, NULL, NULL, NULL, &ulValue, NULL))
        {
            if (NULL != (pElement = (tPOCT_HELT)malloc(sizeof(tOCT_HELT))))
            {
                /*
                 * Initialize the hash element structure.
                 */
                pElement->pvKey   = f_pvKey;
                pElement->pvData  = f_pvData;
                pElement->ulValue = ulValue;
                pElement->pNext   = NULL;
                
                /*
                 * Insert the element at the beginning of the chain.
                 */
                ulPos                    = ulValue % f_hash->ulChains;
                pElement->pNext          = f_hash->ppElement[ulPos];
                f_hash->ppElement[ulPos] = pElement;
                f_hash->ulUsed++;
                return 1;
            }
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashDelete

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
                         
int OctHashDelete(tOCT_HASH_OBJ f_hash,
                  void          *f_pvKey)
{
    tPOCT_HELT  pElement     = NULL;
    tPOCT_HELT  pPrevElement = NULL;
    tOCT_UINT32 ulValue;
    tOCT_UINT32 ulPos;

    if (f_hash && f_pvKey)
    {
        if (HashFind(f_hash, f_pvKey, NULL, &pElement, &pPrevElement, &ulValue, NULL))
        {
            if (pPrevElement)
            {
                pPrevElement->pNext = pElement->pNext;
            }
            else
            {
                ulPos                  = ulValue % f_hash->ulChains;
                f_hash->ppElement[ulPos] = pElement->pNext;
            }
            if (f_hash->pfnKeyFree)
            {
                f_hash->pfnKeyFree(f_hash, pElement->pvKey, f_hash->pvUserData);
                pElement->pvKey = NULL;
            }
            if (f_hash->pfnDataFree)
            {
                f_hash->pfnDataFree(f_hash, pElement->pvData, f_hash->pvUserData);
                pElement->pvData = NULL;
            }
            free(pElement);
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashFind

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
                         
int OctHashFind(tOCT_HASH_OBJ f_hash,
                void          *f_pvKey,
                void          **f_ppvData,
                tOCT_BOOL32   *f_pbFound)
{
    if (f_hash && f_pvKey)
    {
        if (HashFind(f_hash, f_pvKey, f_ppvData, NULL, NULL, NULL, f_pbFound))
        {
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetKeyEqualFn

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashSetKeyEqualFn(tOCT_HASH_OBJ          f_hash,
                         tOCT_HASH_KEY_EQUAL_FN f_pfn)
{
    /* NOTE: You shouldn't change functions while there's data in the table. */

    if (f_hash && f_pfn)
    {
        if (0 == f_hash->ulUsed)
        {
            f_hash->pfnKeyEqual = f_pfn;
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetKeyFreeFn

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashSetKeyFreeFn(tOCT_HASH_OBJ         f_hash,
                        tOCT_HASH_KEY_FREE_FN f_pfn)
{
    /* NOTE: You shouldn't change functions while there's data in the table. */

    if (f_hash && f_pfn)
    {
        if (0 == f_hash->ulUsed)
        {
            f_hash->pfnKeyFree = f_pfn;
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetDataFreeFn

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashSetDataFreeFn(tOCT_HASH_OBJ          f_hash,
                         tOCT_HASH_DATA_FREE_FN f_pfn)
{
    /* NOTE: You shouldn't change functions while there's data in the table. */

    if (f_hash && f_pfn)
    {
        if (0 == f_hash->ulUsed)
        {
            f_hash->pfnDataFree = f_pfn;
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetHashFn

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashSetHashFn(tOCT_HASH_OBJ     f_hash,
                     tOCT_HASH_HASH_FN f_pfn)
{
    /* NOTE: You shouldn't change functions while there's data in the table. */

    if (f_hash && f_pfn)
    {
        if (0 == f_hash->ulUsed)
        {
            f_hash->pfnHash = f_pfn;
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetKeySize

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashSetKeySize(tOCT_HASH_OBJ f_hash,
                      tOCT_UINT32   f_ulSize)
{
    if (f_hash && (0 != f_ulSize))
    {
        f_hash->ulKeySize = f_ulSize;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetTableSize

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
                             
int OctHashSetTableSize(tOCT_HASH_OBJ f_hash,
                        tOCT_UINT32   f_ulSize)
{
    tOCT_HASH   OldHash;
    tPOCT_HELT  pElement = NULL;
    tOCT_UINT32 ulPos;
    tOCT_UINT32 i;

    if (f_hash)
    {
        if (0 == f_ulSize)
        {
            /*
             * Toast the existing table.
             */
            if (f_hash->ppElement)
            {
                HashFreeTable(f_hash);
                free(f_hash->ppElement);
                f_hash->ppElement = NULL;
            }
        }
        else
        {
            /*
             * Transfer the elements from the current table to a new table, then
             * destroy the old table.
             */
            memcpy(&OldHash, f_hash, sizeof(tOCT_HASH));
            f_hash->ulChains  = 0;
            f_hash->ulUsed    = 0;
            f_hash->ppElement = NULL;

            if (!(f_hash->ppElement = (tPPOCT_HELT)malloc(f_ulSize * sizeof *(f_hash->ppElement))))
            {
                /*
                 * Restore it upon an error.
                 */
                memcpy(f_hash, &OldHash, sizeof(tOCT_HASH));
                return 0;
            }

            /*
             * Pointers to hash table elements must be initialized; we'll need to
             * know whether a chain exists in this slot.
             */
            memset(f_hash->ppElement, 0, f_ulSize * sizeof *(f_hash->ppElement));
            f_hash->ulChains = f_ulSize;

            /*
             * Rehash each element in the old table into the new table.
             */
            for (i = 0; i < OldHash.ulChains; i++)
            {
                if (OldHash.ppElement[i])
                {
                    for (pElement = OldHash.ppElement[i]; pElement; pElement = OldHash.ppElement[i]->pNext)
                    {
                        ulPos                    = pElement->ulValue % f_hash->ulChains;
                        OldHash.ppElement[i]     = pElement->pNext;
                        pElement->pNext          = f_hash->ppElement[ulPos];
                        f_hash->ppElement[ulPos] = pElement;
                    }
                }
            }

            if (OldHash.ppElement)
            {
                free(OldHash.ppElement);
                OldHash.ppElement = NULL;
            }
        }
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashSetUserData

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashSetUserData(tOCT_HASH_OBJ f_hash,
                       void          *f_pvUserData)
{
    /* NOTE: The user data pointer is allowed to be null. */

    if (f_hash)
    {
        f_hash->pvUserData = f_pvUserData;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashTraverse

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashTraverse(tOCT_HASH_OBJ         f_hash,
                    tOCT_HASH_TRAVERSE_FN f_pfn,
                    void                  *f_pvUserData)
{
    tPOCT_HASH_ENUM pHashEnum = NULL;
    void            *pvKey = NULL;
    void            *pvData = NULL;
    int             nRetCode = 0;

    if (OctHashEnumNew(&pHashEnum))
    {
        OctHashEnumSetHash(pHashEnum, f_hash);

        while (OctHashEnumNext(pHashEnum))
        {
            if (!(OctHashEnumGetData(pHashEnum, &pvData) && OctHashEnumGetKey(pHashEnum, &pvKey)))
            {
                goto ErrorHandling;
            }
            if (!f_pfn(pvKey, pvData, f_pvUserData))
            {
                goto ErrorHandling;
            }
        }
        nRetCode = 1;
    }

ErrorHandling:
    if (pHashEnum)
    {
        OctHashEnumFree(&pHashEnum);
    }
    return nRetCode;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashEnumNew

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashEnumNew(tOCT_HASH_ENUM_OBJ *f_pHashEnum)
{
    if (f_pHashEnum)
    {
        if (NULL != (*f_pHashEnum = (tPOCT_HASH_ENUM)malloc(sizeof(tOCT_HASH_ENUM))))
        {
            (*f_pHashEnum)->ulChain      = 0;
            (*f_pHashEnum)->pElement     = NULL;
            (*f_pHashEnum)->pNextElement = NULL;
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashEnumFree

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashEnumFree(tOCT_HASH_ENUM_OBJ *f_pHashEnum)
{
    if (f_pHashEnum && *f_pHashEnum)
    {
        (*f_pHashEnum)->pHash    = NULL;
        (*f_pHashEnum)->ulChain  = 0;
        (*f_pHashEnum)->pElement = NULL;
        free(*f_pHashEnum);
        *f_pHashEnum             = NULL;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashEnumSetHash

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashEnumSetHash(tOCT_HASH_ENUM_OBJ f_hashEnum,
                       tOCT_HASH_OBJ      f_hash)
{
    tOCT_UINT32 i;

    if (f_hashEnum && f_hash)
    {
        f_hashEnum->pHash    = f_hash;
        f_hashEnum->ulChain  = 0;
        f_hashEnum->pElement = NULL;
        /*
         * Find the first element in the table
         */
        for (i = 0; i < f_hashEnum->pHash->ulChains; i++)
        {
            if ((f_hashEnum->pNextElement = f_hashEnum->pHash->ppElement[i]))
            {
                break;
            }
        }
        /*
         * If there are no elements in the hash table `i' will be invalid, but
         * pHashEnum->pNextElement will be null so OctHashEnumNext() will return an indication
         * that the table has been completely enumerated.
         */
        f_hashEnum->ulChain = i;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashEnumGetKey

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashEnumGetKey(tOCT_HASH_ENUM_OBJ f_hashEnum,
                      void               **f_ppvKey)
{
    if (f_hashEnum && f_ppvKey)
    {
        *f_ppvKey = f_hashEnum->pElement->pvKey;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashEnumGetData

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashEnumGetData(tOCT_HASH_ENUM_OBJ f_hashEnum,
                       void               **f_ppvData)
{
    if (f_hashEnum && f_ppvData)
    {
        *f_ppvData = f_hashEnum->pElement->pvData;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctHashEnumNext

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctHashEnumNext(tOCT_HASH_ENUM_OBJ f_hashEnum)
{
    tOCT_UINT32 i;

    if (f_hashEnum)
    {
        if (f_hashEnum->pNextElement)
        {
            f_hashEnum->pElement = f_hashEnum->pNextElement;
            /*
             * Find the next element by looking for a successor in the current chain,
             * or by looking for the next non-empty chain.
             */
            if (!(f_hashEnum->pNextElement = f_hashEnum->pElement->pNext))
            {
                for (i = f_hashEnum->ulChain + 1; i < f_hashEnum->pHash->ulChains; i++)
                {
                    if ((f_hashEnum->pNextElement = f_hashEnum->pHash->ppElement[i]))
                    {
                        break;
                    }
                }
                f_hashEnum->ulChain = i;
            }
            return 1;
        }
    }
    return 0;
}

