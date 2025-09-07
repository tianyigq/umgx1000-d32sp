
#ifdef _IBMRECOGNIZE_CPP
#define IBMRECOGNIZE_CPP
#else
#define IBMRECOGNIZE_CPP extern
#endif

IBMRECOGNIZE_CPP BOOL LoadRecognizeDll(LPSTR errmsg);
IBMRECOGNIZE_CPP BOOL FreeRecognizeDll(LPSTR errmsg);
IBMRECOGNIZE_CPP void InitRecognizeOp();

// shreco.dll export function
IBMRECOGNIZE_CPP int (WINAPI *pfnStartSendData)(int channo, int bytes, int grammarid);
IBMRECOGNIZE_CPP int (WINAPI *pfnSendData)(LPSTR buf, int cbsize, int channo);
IBMRECOGNIZE_CPP int (WINAPI *pfnGetRcount)(int channo);
IBMRECOGNIZE_CPP int (WINAPI *pfnGetSens)(int channo);
IBMRECOGNIZE_CPP int (WINAPI *pfnGetNStatus)(int id, LPSTR Result, int channo, LPSTR score, LPSTR index);
IBMRECOGNIZE_CPP int (WINAPI *pfnGetStatus)(LPSTR Result, int channo, LPSTR score, LPSTR index);
IBMRECOGNIZE_CPP int (WINAPI *pfnGetError)(int *err, LPSTR Errmsg);
IBMRECOGNIZE_CPP void (WINAPI *pfnShutDown)();
IBMRECOGNIZE_CPP void (WINAPI *pfnSetS)(int value);
IBMRECOGNIZE_CPP void (WINAPI *pfnSetRecoPara)(int begin, int end, int sound);
IBMRECOGNIZE_CPP void (WINAPI *pfnSetRecoWait)(int reco, int wait);
