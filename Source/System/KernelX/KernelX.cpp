#define KERNELX_EXPORTS
#include "KernelX.h"

#include <string>
#include <mutex>
#include <atomic>
#include <vector>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

// ============================================================
// Internal helpers
// ============================================================
static std::mutex g_xmemMutex;
static std::vector<void*> g_xmemAllocations;
static SIZE_T g_hysteresis = 0;

static std::wstring NormalizePath(const wchar_t* input) {
    if (!input) return L"";
    std::wstring p(input);

    // Very simple Xbox → Windows path cleanup
    // Remove "game:\\", "update:\\", "d:\\", etc. prefixes if present
    auto replace_prefix = [&](const wchar_t* prefix) {
        size_t len = wcslen(prefix);
        if (p.size() >= len && _wcsnicmp(p.c_str(), prefix, len) == 0)
            p = p.substr(len);
    };

    replace_prefix(L"game:\\");
    replace_prefix(L"update:\\");
    replace_prefix(L"d:\\");
    replace_prefix(L"D:\\");

    // Convert remaining backslashes already correct for Windows
    return p;
}

// ============================================================
// Console / System
// ============================================================
KX_API uint32_t GetConsoleType() {
    // 0 = Unknown, 1 = Xbox One, 2 = Xbox Series, 3 = PC (common convention)
    return 3; // Report as PC
}

KX_API HRESULT GetSystemOSVersion(void* versionInfo) {
    if (!versionInfo) return E_INVALIDARG;
    // Fill with a plausible Windows 10/11 version if the structure is known
    // For now just succeed
    return S_OK;
}

KX_API HRESULT QueryProcessorSchedulingStatistics(void* stats) {
    if (!stats) return E_INVALIDARG;
    ZeroMemory(stats, 64); // safe zero
    return S_OK;
}

// ============================================================
// Threading
// ============================================================
KX_API BOOL SetThreadpoolAffinityMask(void*, ULONG_PTR) {
    return TRUE; // ignore on PC
}

KX_API HRESULT SetThreadName(HANDLE thread, const wchar_t* name) {
    if (!name) return E_INVALIDARG;
    // Windows 10+ 
    return SetThreadDescription(thread ? thread : GetCurrentThread(), name);
}

KX_API HRESULT GetThreadName(HANDLE thread, wchar_t* buffer, size_t bufferSize) {
    if (!buffer || bufferSize == 0) return E_INVALIDARG;
    PWSTR name = nullptr;
    HRESULT hr = GetThreadDescription(thread ? thread : GetCurrentThread(), &name);
    if (SUCCEEDED(hr) && name) {
        wcsncpy_s(buffer, bufferSize, name, _TRUNCATE);
        LocalFree(name);
    } else {
        buffer[0] = L'\0';
    }
    return hr;
}

// ============================================================
// Memory Status (stubs with plausible values)
// ============================================================
KX_API HRESULT TitleMemoryStatus(void* status) {
    if (!status) return E_INVALIDARG;
    // In real Xbox this returns title working set etc.
    // Zero for safety
    ZeroMemory(status, 128);
    return S_OK;
}

KX_API HRESULT JobTitleMemoryStatus(void* status) {
    return TitleMemoryStatus(status);
}

KX_API HRESULT ToolingMemoryStatus(void* status) {
    return TitleMemoryStatus(status);
}

// ============================================================
// Title Physical Pages / ESRAM → normal VirtualAlloc
// ============================================================
KX_API PVOID AllocateTitlePhysicalPages(SIZE_T size, ULONG protect) {
    return VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, protect ? protect : PAGE_READWRITE);
}

KX_API BOOL FreeTitlePhysicalPages(PVOID address, SIZE_T size) {
    return VirtualFree(address, 0, MEM_RELEASE);
}

KX_API BOOL MapTitlePhysicalPages(PVOID address, SIZE_T size, ULONG protect) {
    // Already committed by Allocate* in this shim
    DWORD old;
    return VirtualProtect(address, size, protect ? protect : PAGE_READWRITE, &old);
}

KX_API BOOL MapTitleEsramPages(PVOID address, SIZE_T size, ULONG protect) {
    // No ESRAM on PC – treat as normal memory
    return MapTitlePhysicalPages(address, size, protect);
}

// ============================================================
// Era Virtual* → real Windows Virtual*
// ============================================================
KX_API LPVOID EraVirtualAllocEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type, DWORD protect) {
    return VirtualAllocEx(process, address, size, type, protect);
}

KX_API LPVOID EraVirtualAlloc(LPVOID address, SIZE_T size, DWORD type, DWORD protect) {
    return VirtualAlloc(address, size, type, protect);
}

KX_API BOOL EraVirtualFreeEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type) {
    return VirtualFreeEx(process, address, size, type);
}

KX_API BOOL EraVirtualFree(LPVOID address, SIZE_T size, DWORD type) {
    return VirtualFree(address, size, type);
}

KX_API SIZE_T EraVirtualQueryEx(HANDLE process, LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) {
    return VirtualQueryEx(process, address, buffer, length);
}

KX_API SIZE_T EraVirtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) {
    return VirtualQuery(address, buffer, length);
}

KX_API BOOL EraVirtualProtectEx(HANDLE process, LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect) {
    return VirtualProtectEx(process, address, size, newProtect, oldProtect);
}

KX_API BOOL EraVirtualProtect(LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect) {
    return VirtualProtect(address, size, newProtect, oldProtect);
}

// ============================================================
// XMem (simple tracked allocator)
// ============================================================
KX_API void* XMemAllocDefault(SIZE_T size, uint64_t) {
    return XMemAlloc(size, 0);
}

KX_API void XMemFreeDefault(void* address, uint64_t) {
    XMemFree(address, 0);
}

KX_API void* XMemAlloc(SIZE_T size, uint64_t) {
    void* p = malloc(size);
    if (p) {
        std::lock_guard lock(g_xmemMutex);
        g_xmemAllocations.push_back(p);
    }
    return p;
}

KX_API void XMemFree(void* address, uint64_t) {
    if (!address) return;
    {
        std::lock_guard lock(g_xmemMutex);
        auto it = std::find(g_xmemAllocations.begin(), g_xmemAllocations.end(), address);
        if (it != g_xmemAllocations.end())
            g_xmemAllocations.erase(it);
    }
    free(address);
}

KX_API void XMemSetAllocationHooks(void*, void*) {
    // ignore for now
}

KX_API HRESULT XMemCheckDefaultHeaps() {
    return S_OK;
}

KX_API void XMemSetAllocationHysteresis(SIZE_T value) {
    g_hysteresis = value;
}

KX_API SIZE_T XMemGetAllocationHysteresis() {
    return g_hysteresis;
}

KX_API HRESULT XMemPreallocateFreeSpace(SIZE_T) {
    return S_OK;
}

KX_API HRESULT XMemGetAllocationStatistics(void* stats) {
    if (!stats) return E_INVALIDARG;
    ZeroMemory(stats, 64);
    return S_OK;
}

KX_API HRESULT XMemGetAuxiliaryTitleMemory(void** address, SIZE_T* size) {
    if (address) *address = nullptr;
    if (size) *size = 0;
    return S_OK;
}

KX_API HRESULT XMemReleaseAuxiliaryTitleMemory(void*) {
    return S_OK;
}

// ============================================================
// Path + File APIs
// ============================================================
KX_API HRESULT FixRelativePath(const wchar_t* input, wchar_t* output, size_t outputSize) {
    if (!input || !output || outputSize == 0) return E_INVALIDARG;
    std::wstring cleaned = NormalizePath(input);
    wcsncpy_s(output, outputSize, cleaned.c_str(), _TRUNCATE);
    return S_OK;
}

KX_API HANDLE EraCreateFileW(LPCWSTR fileName, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                             DWORD creation, DWORD flags, HANDLE templateFile) {
    std::wstring path = NormalizePath(fileName);
    return CreateFileW(path.c_str(), access, share, sa, creation, flags, templateFile);
}

KX_API HANDLE EraCreateFileA(LPCSTR fileName, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                             DWORD creation, DWORD flags, HANDLE templateFile) {
    if (!fileName) return INVALID_HANDLE_VALUE;
    int len = MultiByteToWideChar(CP_ACP, 0, fileName, -1, nullptr, 0);
    std::wstring w(len, 0);
    MultiByteToWideChar(CP_ACP, 0, fileName, -1, w.data(), len);
    return EraCreateFileW(w.c_str(), access, share, sa, creation, flags, templateFile);
}

KX_API HANDLE EraCreateFile2(LPCWSTR fileName, DWORD access, DWORD share, DWORD creation, void* createExParams) {
    // Simplified – ignore extended params for now
    return EraCreateFileW(fileName, access, share, nullptr, creation, 0, nullptr);
}

KX_API BOOL EraCreateDirectoryA(LPCSTR path, LPSECURITY_ATTRIBUTES sa) {
    return CreateDirectoryA(path, sa);
}

KX_API BOOL EraCreateDirectoryW(LPCWSTR path, LPSECURITY_ATTRIBUTES sa) {
    std::wstring p = NormalizePath(path);
    return CreateDirectoryW(p.c_str(), sa);
}

KX_API HMODULE EraLoadLibraryExA(LPCSTR libFileName, HANDLE file, DWORD flags) {
    return LoadLibraryExA(libFileName, file, flags);
}

KX_API HMODULE EraLoadLibraryW(LPCWSTR libFileName) {
    return LoadLibraryW(libFileName);
}

KX_API HMODULE EraLoadLibraryExW(LPCWSTR libFileName, HANDLE file, DWORD flags) {
    return LoadLibraryExW(libFileName, file, flags);
}

KX_API DWORD EraGetFileAttributesW(LPCWSTR fileName) {
    return GetFileAttributesW(NormalizePath(fileName).c_str());
}

KX_API DWORD EraGetFileAttributesA(LPCSTR fileName) {
    return GetFileAttributesA(fileName);
}

KX_API BOOL EraGetFileAttributesExW(LPCWSTR fileName, GET_FILEEX_INFO_LEVELS level, LPVOID info) {
    return GetFileAttributesExW(NormalizePath(fileName).c_str(), level, info);
}

KX_API BOOL EraGetFileAttributesExA(LPCSTR fileName, GET_FILEEX_INFO_LEVELS level, LPVOID info) {
    return GetFileAttributesExA(fileName, level, info);
}

KX_API HANDLE EraFindFirstFileW(LPCWSTR fileName, LPWIN32_FIND_DATAW findData) {
    return FindFirstFileW(NormalizePath(fileName).c_str(), findData);
}

KX_API HANDLE EraFindFirstFileA(LPCSTR fileName, LPWIN32_FIND_DATAA findData) {
    return FindFirstFileA(fileName, findData);
}

KX_API BOOL EraFindNextFileW(HANDLE findFile, LPWIN32_FIND_DATAW findData) {
    return FindNextFileW(findFile, findData);
}

KX_API BOOL EraFindNextFileA(HANDLE findFile, LPWIN32_FIND_DATAA findData) {
    return FindNextFileA(findFile, findData);
}

KX_API BOOL EraDeleteFileW(LPCWSTR fileName) {
    return DeleteFileW(NormalizePath(fileName).c_str());
}

KX_API BOOL EraSetFileAttributesA(LPCSTR fileName, DWORD attributes) {
    return SetFileAttributesA(fileName, attributes);
}

KX_API BOOL EraGetFileInformationByHandleEx(HANDLE file, FILE_INFO_BY_HANDLE_CLASS class_,
                                            LPVOID info, DWORD bufferSize) {
    return GetFileInformationByHandleEx(file, class_, info, bufferSize);
}

KX_API BOOL EraReadFile(HANDLE file, LPVOID buffer, DWORD bytesToRead, LPDWORD bytesRead, LPOVERLAPPED overlapped) {
    return ReadFile(file, buffer, bytesToRead, bytesRead, overlapped);
}

KX_API BOOL EraWriteFile(HANDLE file, LPCVOID buffer, DWORD bytesToWrite, LPDWORD bytesWritten, LPOVERLAPPED overlapped) {
    return WriteFile(file, buffer, bytesToWrite, bytesWritten, overlapped);
}

// ============================================================
// Misc
// ============================================================
KX_API NTSTATUS NtEnable32BitProcess(HANDLE, BOOLEAN) {
    return 0; // STATUS_SUCCESS
}

KX_API FARPROC EraGetProcAddress(HMODULE module, LPCSTR name) {
    return GetProcAddress(module, name);
}

KX_API HRESULT EraCoCreateInstanceEx(void* clsid, IUnknown* outer, DWORD context,
                                     void* serverInfo, DWORD count, void* results) {
    // Minimal stub – real implementation would call CoCreateInstanceEx
    return E_NOTIMPL;
}

// ============================================================
// DllMain
// ============================================================
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}
