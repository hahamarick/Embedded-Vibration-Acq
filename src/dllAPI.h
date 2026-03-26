#ifndef DLLAPI_HEADER
#define DLLAPI_HEADER
#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DLL_EXPORT
#ifdef DLL_EXPORT
  #define EXPORT_API __declspec(dllexport)
#else
  #define EXPORT_API 
#endif

static LPVOID lpvMem = NULL;      // pointer to shared memory
static HANDLE hMapObject = NULL;  // handle to file mapping
static HANDLE mutex = NULL;
static wchar_t muetexName[20] = L"ODKSharedLock";
static int locktime = 10000/*ms*/;
EXPORT_API int* getSharedMemory(int memorySize);
EXPORT_API int unlockMemory();
EXPORT_API int lockMemory();

#ifdef __cplusplus
}
#endif


#endif