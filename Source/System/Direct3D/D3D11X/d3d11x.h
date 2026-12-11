#pragma once

#include <d3d11_1.h>
#include <atomic>

// ============================================================
// Forward declarations
// ============================================================
struct ID3D11DmaEngineContextX;
struct ID3D11DeviceX;
struct ID3D11DeviceContextX;

// ============================================================
// ID3D11DmaEngineContextX  (minimal)
// ============================================================
struct __declspec(uuid("A1B2C3D4-1234-5678-9ABC-DEF012345678")) // placeholder GUID
ID3D11DmaEngineContextX : public IUnknown
{
    virtual void STDMETHODCALLTYPE CopyMemory(void* dst, const void* src, SIZE_T size) = 0;
    virtual void STDMETHODCALLTYPE FillMemory(void* dst, SIZE_T size, UINT value) = 0;
    virtual void STDMETHODCALLTYPE SignalEvent(HANDLE evt) = 0;
    virtual void STDMETHODCALLTYPE WaitEvent(HANDLE evt) = 0;
};

// ============================================================
// ID3D11DeviceX
// ============================================================
struct __declspec(uuid("B2C3D4E5-2345-6789-ABCD-EF0123456789")) // placeholder
ID3D11DeviceX : public ID3D11Device1
{
    // Most commonly used Xbox extras
    virtual HRESULT STDMETHODCALLTYPE CreateDmaEngineContext(
        UINT engineIndex,
        ID3D11DmaEngineContextX** ppContext) = 0;

    virtual HRESULT STDMETHODCALLTYPE SetGpuCacheFlags(UINT flags) = 0;

    virtual HRESULT STDMETHODCALLTYPE GpuVirtualAddressToCpuAddress(
        UINT64 gpuVa,
        void** ppCpuAddress) = 0;
};

// ============================================================
// ID3D11DeviceContextX
// ============================================================
struct __declspec(uuid("C3D4E5F6-3456-789A-BCDE-F01234567890")) // placeholder
ID3D11DeviceContextX : public ID3D11DeviceContext1
{
    virtual void STDMETHODCALLTYPE FlushGpuCacheRange(
        UINT flags,
        void* address,
        SIZE_T size) = 0;

    virtual void STDMETHODCALLTYPE InsertWaitOnPresent(HANDLE eventHandle) = 0;

    virtual void STDMETHODCALLTYPE SetGpuCacheFlags(UINT flags) = 0;
};
