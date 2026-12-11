#pragma once

#include <windows.h>
#include <stdint.h>

#ifdef KERNELX_EXPORTS
#define KX_API __declspec(dllexport)
#else
#define KX_API __declspec(dllimport)
#endif

// ============================================================
// Console / System
// ============================================================
KX_API uint32_t GetConsoleType();
KX_API HRESULT  GetSystemOSVersion(void* versionInfo);
KX_API HRESULT  QueryProcessorSchedulingStatistics(void* stats);

// ============================================================
// Threading
// ============================================================
KX_API BOOL     SetThreadpoolAffinityMask(void* pool, ULONG_PTR mask);
KX_API HRESULT  SetThreadName(HANDLE thread, const wchar_t* name);
KX_API HRESULT  GetThreadName(HANDLE thread, wchar_t* buffer, size_t bufferSize);

// ============================================================
// Memory Status
// ============================================================
KX_API HRESULT  TitleMemoryStatus(void* status);
KX_API HRESULT  JobTitleMemoryStatus(void* status);
KX_API HRESULT  ToolingMemoryStatus(void* status);

// ============================================================
// Title Physical Pages / ESRAM
// ============================================================
KX_API PVOID    AllocateTitlePhysicalPages(SIZE_T size, ULONG protect);
KX_API BOOL     FreeTitlePhysicalPages(PVOID address, SIZE_T size);
KX_API BOOL     MapTitlePhysicalPages(PVOID address, SIZE_T size, ULONG protect);
KX_API BOOL     MapTitleEsramPages(PVOID address, SIZE_T size, ULONG protect);

// ============================================================
// Era Virtual Memory (Xbox wrappers around VirtualAlloc family)
// ============================================================
KX_API LPVOID   EraVirtualAllocEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type, DWORD protect);
KX_API LPVOID   EraVirtualAlloc(LPVOID address, SIZE_T size, DWORD type, DWORD protect);
KX_API BOOL     EraVirtualFreeEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type);
KX_API BOOL     EraVirtualFree(LPVOID address, SIZE_T size, DWORD type);
KX_API SIZE_T   EraVirtualQueryEx(HANDLE process, LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length);
KX_API SIZE_T   EraVirtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length);
KX_API BOOL     EraVirtualProtectEx(HANDLE process, LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect);
KX_API BOOL     EraVirtualProtect(LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect);

// ============================================================
// XMem
// ============================================================
KX_API void*    XMemAllocDefault(SIZE_T size, uint64_t attributes);
KX_API void     XMemFreeDefault(void* address, uint64_t attributes);
KX_API void*    XMemAlloc(SIZE_T size, uint64_t attributes);
KX_API void     XMemFree(void* address, uint64_t attributes);
KX_API void     XMemSetAllocationHooks(void* allocHook, void* freeHook);
KX_API HRESULT  XMemCheckDefaultHeaps();
KX_API void     XMemSetAllocationHysteresis(SIZE_T value);
KX_API SIZE_T   XMemGetAllocationHysteresis();
KX_API HRESULT  XMemPreallocateFreeSpace(SIZE_T size);
KX_API HRESULT  XMemGetAllocationStatistics(void* stats);
KX_API HRESULT  XMemGetAuxiliaryTitleMemory(void** address, SIZE_T* size);
KX_API HRESULT  XMemReleaseAuxiliaryTitleMemory(void* address);

// ============================================================
// Path + File APIs
// ============================================================
KX_API HRESULT  FixRelativePath(const wchar_t* input, wchar_t* output, size_t outputSize);

KX_API HANDLE   EraCreateFileW(LPCWSTR fileName, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                               DWORD creation, DWORD flags, HANDLE templateFile);
KX_API HANDLE   EraCreateFileA(LPCSTR fileName, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                               DWORD creation, DWORD flags, HANDLE templateFile);
KX_API HANDLE   EraCreateFile2(LPCWSTR fileName, DWORD access, DWORD share, DWORD creation, void* createExParams);

KX_API BOOL     EraCreateDirectoryA(LPCSTR path, LPSECURITY_ATTRIBUTES sa);
KX_API BOOL     EraCreateDirectoryW(LPCWSTR path, LPSECURITY_ATTRIBUTES sa);

KX_API HMODULE  EraLoadLibraryExA(LPCSTR libFileName, HANDLE file, DWORD flags);
KX_API HMODULE  EraLoadLibraryW(LPCWSTR libFileName);
KX_API HMODULE  EraLoadLibraryExW(LPCWSTR libFileName, HANDLE file, DWORD flags);

KX_API DWORD    EraGetFileAttributesW(LPCWSTR fileName);
KX_API DWORD    EraGetFileAttributesA(LPCSTR fileName);
KX_API BOOL     EraGetFileAttributesExW(LPCWSTR fileName, GET_FILEEX_INFO_LEVELS level, LPVOID info);
KX_API BOOL     EraGetFileAttributesExA(LPCSTR fileName, GET_FILEEX_INFO_LEVELS level, LPVOID info);

KX_API HANDLE   EraFindFirstFileW(LPCWSTR fileName, LPWIN32_FIND_DATAW findData);
KX_API HANDLE   EraFindFirstFileA(LPCSTR fileName, LPWIN32_FIND_DATAA findData);
KX_API BOOL     EraFindNextFileW(HANDLE findFile, LPWIN32_FIND_DATAW findData);
KX_API BOOL     EraFindNextFileA(HANDLE findFile, LPWIN32_FIND_DATAA findData);

KX_API BOOL     EraDeleteFileW(LPCWSTR fileName);
KX_API BOOL     EraSetFileAttributesA(LPCSTR fileName, DWORD attributes);

KX_API BOOL     EraGetFileInformationByHandleEx(HANDLE file, FILE_INFO_BY_HANDLE_CLASS class_,
                                                LPVOID info, DWORD bufferSize);

KX_API BOOL     EraReadFile(HANDLE file, LPVOID buffer, DWORD bytesToRead, LPDWORD bytesRead, LPOVERLAPPED overlapped);
KX_API BOOL     EraWriteFile(HANDLE file, LPCVOID buffer, DWORD bytesToWrite, LPDWORD bytesWritten, LPOVERLAPPED overlapped);

// ============================================================
// Misc
// ============================================================
KX_API NTSTATUS NtEnable32BitProcess(HANDLE process, BOOLEAN enable);
KX_API FARPROC  EraGetProcAddress(HMODULE module, LPCSTR name);
KX_API HRESULT  EraCoCreateInstanceEx(void* clsid, IUnknown* outer, DWORD context,
                                      void* serverInfo, DWORD count, void* results);
