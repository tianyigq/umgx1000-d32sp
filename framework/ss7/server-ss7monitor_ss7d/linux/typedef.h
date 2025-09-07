#ifndef TYPEDEF_H
#define TYPEDEF_H
#include <pthread.h>
#include <fcntl.h>

typedef int        BOOL;
typedef int             INT;
typedef void            VOID;
typedef char          CHAR;
typedef char          WCHAR;
typedef INT  LONG;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef float           FLOAT;
typedef unsigned int DWORD;
typedef unsigned int    UINT;
typedef UINT   ULONG;
typedef short           SHORT;
typedef unsigned short  USHORT;
typedef unsigned char   UCHAR;
typedef unsigned short* PUSHORT;
typedef BOOL            *LPBOOL;
typedef BYTE            *LPBYTE;
typedef BYTE            *PBYTE;
typedef WORD            *LPWORD;
typedef DWORD           *LPDWORD;
typedef void            *LPVOID;
typedef void            *PVOID;
typedef const void      *LPCVOID;
typedef CHAR            *LPSTR;
typedef const CHAR      *LPCSTR;
typedef CHAR            *LPTSTR;
typedef INT  *LPLONG;
typedef INT  *PLONG;
typedef const CHAR      *LPCTSTR;
typedef WORD            *PWORD;
typedef DWORD           *PDWORD;
typedef ULONG           *PULONG;
typedef CHAR            *PCHAR;
typedef UCHAR           *PUCHAR;
typedef double          LONGLONG;
typedef CHAR  *HPSTR;
typedef WCHAR  *PWSTR;
typedef const WCHAR     *PCWSTR;
typedef int             HANDLE;
typedef HANDLE   *PHANDLE;
typedef UCHAR  BOOLEAN;
typedef LONG  NTSTATUS;
typedef BOOL  *PBOOL;
typedef WCHAR  *LPWSTR;
typedef pthread_mutex_t  CRITICAL_SECTION;
typedef pthread_mutex_t  *PCRITICAL_SECTION;
typedef pthread_mutex_t  *LPCRITICAL_SECTION;
#ifdef _LP64

typedef unsigned long u64;
#else
typedef long long u64;

#endif
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
#define L
#define CALLBACK
#define WINAPI
#define TRUE  1
#define FALSE  0

typedef enum _POOL_TYPE
{
    NonPagedPool,
    PagedPool,
    NonPagedPoolMustSucceed,
    DontUseThisType,
    NonPagedPoolCacheAligned,
    PagedPoolCacheAligned,
    NonPagedPoolCacheAlignedMustS,
    MaxPoolType,
    NonPagedPoolSession = 32,
    PagedPoolSession = NonPagedPoolSession + 1,
    NonPagedPoolMustSucceedSession = PagedPoolSession + 1,
    DontUseThisTypeSession = NonPagedPoolMustSucceedSession + 1,
    NonPagedPoolCacheAlignedSession = DontUseThisTypeSession + 1,
    PagedPoolCacheAlignedSession = NonPagedPoolCacheAlignedSession + 1,
    NonPagedPoolCacheAlignedMustSSession = PagedPoolCacheAlignedSession + 1,
} POOL_TYPE;

#endif



