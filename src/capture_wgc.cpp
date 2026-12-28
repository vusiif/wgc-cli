#include "capture_wgc.h"
#include "d3d_helpers.h"

#include <windows.h>
#include <dwmapi.h>
#include <algorithm>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>
#include <iomanip>
#include <thread>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002
#endif

#define _SILENCE_EXPERIMENTAL_COROUTINE_DEPRECATION_WARNINGS
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>

#include <Windows.Graphics.Capture.Interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>

using Microsoft::WRL::ComPtr;

namespace wgc = winrt::Windows::Graphics::Capture;
namespace wgdx = winrt::Windows::Graphics::DirectX;
namespace wgdxdd = winrt::Windows::Graphics::DirectX::Direct3D11;

static std::wstring hresult_to_hex(HRESULT hr) {
    std::wostringstream oss;
    oss << L"0x" << std::uppercase << std::setfill(L'0')
        << std::setw(8) << std::hex << static_cast<uint32_t>(hr);
    return oss.str();
}

static wgdxdd::IDirect3DDevice make_winrt_device(ID3D11Device* device) {
    ComPtr<IDXGIDevice> dxgi_device;
    HRESULT hr = device->QueryInterface(IID_PPV_ARGS(&dxgi_device));
    if (FAILED(hr)) return nullptr;

    wgdxdd::IDirect3DDevice rt_device{ nullptr };
    hr = CreateDirect3D11DeviceFromDXGIDevice(dxgi_device.Get(),
        reinterpret_cast<IInspectable**>(winrt::put_abi(rt_device)));
    if (FAILED(hr)) return nullptr;

    return rt_device;
}

static ComPtr<ID3D11Texture2D> get_texture_from_surface(wgdxdd::IDirect3DSurface surface) {
    auto* raw = static_cast<IUnknown*>(winrt::get_abi(surface));
    if (!raw) return nullptr;

    ::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess* dxgi_access = nullptr;
    HRESULT hr = raw->QueryInterface(
        __uuidof(::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess),
        reinterpret_cast<void**>(&dxgi_access));

    if (FAILED(hr)) return nullptr;

    ComPtr<ID3D11Texture2D> texture;
    hr = dxgi_access->GetInterface(IID_PPV_ARGS(&texture));
    dxgi_access->Release();
    return SUCCEEDED(hr) ? texture : nullptr;
}

static bool is_owned_window(HWND hwnd) {
    return GetWindow(hwnd, GW_OWNER) != nullptr;
}

static bool capture_window_print_window_sync(HWND hwnd, CaptureResult& out) {
    if (!IsWindow(hwnd)) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"Target window handle is no longer valid";
        return false;
    }
    if (IsIconic(hwnd)) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"Cannot capture minimized owned window via PrintWindow";
        return false;
    }

    // Temporarily run this worker thread in Per-Monitor V2 DPI awareness so
    // GetWindowRect, DWMWA_EXTENDED_FRAME_BOUNDS, and PrintWindow share 1:1 physical pixels.
    DPI_AWARENESS_CONTEXT prev_dpi =
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    struct DpiGuard {
        DPI_AWARENESS_CONTEXT prev;
        ~DpiGuard() {
            if (prev) SetThreadDpiAwarenessContext(prev);
        }
    } dpi_guard{ prev_dpi };

    RECT win_rect{};
    if (!GetWindowRect(hwnd, &win_rect)) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"GetWindowRect failed for owned window";
        return false;
    }

    const int64_t raw_w = static_cast<int64_t>(win_rect.right) - static_cast<int64_t>(win_rect.left);
    const int64_t raw_h = static_cast<int64_t>(win_rect.bottom) - static_cast<int64_t>(win_rect.top);
    if (raw_w <= 0 || raw_h <= 0 || raw_w > 16384 || raw_h > 16384) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"Invalid owned window dimensions for PrintWindow";
        return false;
    }
    const uint32_t win_w = static_cast<uint32_t>(raw_w);
    const uint32_t win_h = static_cast<uint32_t>(raw_h);

    HDC mem_dc = CreateCompatibleDC(nullptr);
    if (!mem_dc) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"CreateCompatibleDC failed";
        return false;
    }
    struct DcGuard {
        HDC dc;
        ~DcGuard() { if (dc) DeleteDC(dc); }
    } dc_guard{ mem_dc };

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = static_cast<LONG>(win_w);
    bmi.bmiHeader.biHeight = -static_cast<LONG>(win_h); // top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* dib_bits = nullptr;
    HBITMAP hbm = CreateDIBSection(mem_dc, &bmi, DIB_RGB_COLORS, &dib_bits, nullptr, 0);
    if (!hbm || !dib_bits) {
        if (hbm) DeleteObject(hbm);
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"CreateDIBSection failed";
        return false;
    }
    struct BitmapGuard {
        HBITMAP bm;
        ~BitmapGuard() { if (bm) DeleteObject(bm); }
    } bm_guard{ hbm };

    HGDIOBJ old_obj = SelectObject(mem_dc, hbm);
    struct SelectGuard {
        HDC dc;
        HGDIOBJ obj;
        ~SelectGuard() { if (dc && obj) SelectObject(dc, obj); }
    } sel_guard{ mem_dc, old_obj };

    const size_t full_bytes = static_cast<size_t>(win_w) * static_cast<size_t>(win_h) * 4;
    memset(dib_bits, 0, full_bytes);

    BOOL printed = PrintWindow(hwnd, mem_dc, PW_RENDERFULLCONTENT);
    if (!printed) {
        printed = PrintWindow(hwnd, mem_dc, 0);
    }
    GdiFlush();

    if (!printed) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"PrintWindow fallback failed for owned window";
        return false;
    }

    // Determine visible crop region using DWMWA_EXTENDED_FRAME_BOUNDS to trim
    // invisible Windows 10/11 resize borders when applicable.
    uint32_t crop_x = 0;
    uint32_t crop_y = 0;
    uint32_t crop_w = win_w;
    uint32_t crop_h = win_h;

    wchar_t cls_buf[64]{};
    const int cls_len = GetClassNameW(hwnd, cls_buf, static_cast<int>(std::size(cls_buf)));
    const bool is_std_dialog = (cls_len > 0 && std::wstring_view(cls_buf, cls_len) == L"#32770");

    RECT ext_rect{};
    if (!is_std_dialog &&
        SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &ext_rect, sizeof(ext_rect)))) {
        const int64_t ew = static_cast<int64_t>(ext_rect.right) - static_cast<int64_t>(ext_rect.left);
        const int64_t eh = static_cast<int64_t>(ext_rect.bottom) - static_cast<int64_t>(ext_rect.top);
        if (ew > 0 && eh > 0 &&
            ext_rect.left >= win_rect.left &&
            ext_rect.top >= win_rect.top &&
            ext_rect.right <= win_rect.right &&
            ext_rect.bottom <= win_rect.bottom) {
            crop_x = static_cast<uint32_t>(ext_rect.left - win_rect.left);
            crop_y = static_cast<uint32_t>(ext_rect.top - win_rect.top);
            crop_w = static_cast<uint32_t>(ew);
            crop_h = static_cast<uint32_t>(eh);
        }
    }

    const auto* src_base = static_cast<const uint8_t*>(dib_bits);
    const size_t src_stride = static_cast<size_t>(win_w) * 4;

    CapturedImage img{};
    img.width = crop_w;
    img.height = crop_h;
    img.stride = crop_w * 4;
    img.bgra.resize(static_cast<size_t>(img.stride) * crop_h);

    bool any_nonzero_pixel = false;
    bool any_nonzero_alpha = false;
    for (uint32_t y = 0; y < crop_h; ++y) {
        const uint8_t* src_row = src_base + static_cast<size_t>(crop_y + y) * src_stride + static_cast<size_t>(crop_x) * 4;
        uint8_t* dst_row = img.bgra.data() + static_cast<size_t>(y) * img.stride;
        memcpy(dst_row, src_row, img.stride);
        for (uint32_t x = 0; x < crop_w; ++x) {
            const uint8_t b = dst_row[x * 4 + 0];
            const uint8_t g = dst_row[x * 4 + 1];
            const uint8_t r = dst_row[x * 4 + 2];
            const uint8_t a = dst_row[x * 4 + 3];
            if ((b | g | r | a) != 0) any_nonzero_pixel = true;
            if (a != 0) any_nonzero_alpha = true;
        }
    }

    if (!any_nonzero_pixel) {
        out.error_code = L"CAPTURE_FAILED";
        out.stage = L"PrintWindow";
        out.message = L"PrintWindow fallback produced an empty frame";
        return false;
    }

    // GDI PrintWindow commonly leaves the alpha byte 0 on opaque Win32/Qt surfaces;
    // force opaque alpha for non-layered windows or when all alpha bytes are zero.
    const LONG_PTR ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if ((ex_style & WS_EX_LAYERED) == 0 || !any_nonzero_alpha) {
        for (size_t i = 3; i < img.bgra.size(); i += 4) {
            img.bgra[i] = 255;
        }
    }

    out.ok = true;
    out.capture_method = L"print_window_fallback";
    out.image = std::move(img);
    return true;
}

static CaptureResult capture_window_print_window(HWND hwnd, uint32_t timeout_ms) {
    CaptureResult res;
    // Guard against hung UI threads before issuing synchronous PrintWindow.
    DWORD_PTR ping_res = 0;
    const UINT ping_timeout = std::min<uint32_t>(timeout_ms, 1000u);
    if (!SendMessageTimeoutW(hwnd, WM_NULL, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, ping_timeout, &ping_res)) {
        res.error_code = L"TIMEOUT";
        res.stage = L"PrintWindow";
        res.message = L"Owned window did not respond before PrintWindow fallback";
        res.hresult = hresult_to_hex(E_INVALIDARG);
        res.suggestion = L"The target owned dialog appears unresponsive. Retry when the window finishes processing.";
        return res;
    }

    struct Job {
        HANDLE done_event = nullptr;
        CaptureResult result;
        ~Job() { if (done_event) CloseHandle(done_event); }
    };
    auto job = std::make_shared<Job>();
    job->done_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!job->done_event) {
        capture_window_print_window_sync(hwnd, res);
        return res;
    }

    std::thread worker([job, hwnd]() {
        capture_window_print_window_sync(hwnd, job->result);
        SetEvent(job->done_event);
    });

    DWORD wait_res = WaitForSingleObject(job->done_event, timeout_ms);
    if (wait_res == WAIT_OBJECT_0) {
        if (worker.joinable()) worker.join();
        return std::move(job->result);
    }

    worker.detach();
    res.error_code = L"TIMEOUT";
    res.stage = L"PrintWindow";
    res.message = L"Timed out waiting for PrintWindow fallback on owned window";
    res.hresult = hresult_to_hex(E_INVALIDARG);
    res.suggestion = L"Increase --timeout-ms or ensure the owned dialog is responsive.";
    return res;
}

CaptureResult capture_window(ID3D11Device* device, HWND hwnd, uint32_t timeout_ms) {
    CaptureResult result;
    try {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
    } catch (...) {}

    try {
        auto rt_device = make_winrt_device(device);
        if (!rt_device) {
            result.error_code = L"WGC_INIT_FAILED";
            result.message = L"Failed to create WinRT D3D device";
            result.stage = L"MakeWinrtDevice";
            result.suggestion = L"Ensure D3D11 is available and the process has GPU access.";
            return result;
        }

        auto interop = winrt::get_activation_factory<wgc::GraphicsCaptureItem>()
            .as<IGraphicsCaptureItemInterop>();

        wgc::GraphicsCaptureItem item{ nullptr };
        HRESULT hr = interop->CreateForWindow(hwnd,
            winrt::guid_of<wgc::GraphicsCaptureItem>(),
            winrt::put_abi(item));

        if (FAILED(hr) || !item) {
            if (hr == E_INVALIDARG && is_owned_window(hwnd)) {
                auto pw = capture_window_print_window(hwnd, timeout_ms);
                if (pw.ok) {
                    return pw;
                }
                pw.hresult = hresult_to_hex(hr);
                if (pw.suggestion.empty()) {
                    pw.suggestion = L"WGC rejected this owned popup/dialog (E_INVALIDARG) and PrintWindow fallback also failed. Ensure the dialog is visible and not elevated/protected.";
                }
                return pw;
            }

            result.error_code = L"CAPTURE_FAILED";
            result.message = L"CreateForWindow failed";
            result.stage = L"CreateForWindow";
            result.hresult = hresult_to_hex(hr);
            if (hr == 0x80070005) {
                result.suggestion = L"Access denied. The target window may be elevated or protected. Try matching elevation or use server/client mode.";
            } else if (hr == E_INVALIDARG) {
                result.suggestion = L"WGC rejected this window handle (E_INVALIDARG). Owned dialogs, tool windows, child windows, or minimized windows may not be directly capturable by WGC.";
            } else {
                result.suggestion = L"The window may be minimized, cloaked, or on a different desktop. Try --restore or run in the interactive session.";
            }
            return result;
        }

        auto size = item.Size();

        auto frame_pool = wgc::Direct3D11CaptureFramePool::CreateFreeThreaded(
            rt_device,
            wgdx::DirectXPixelFormat::B8G8R8A8UIntNormalized,
            1,
            size);

        auto session = frame_pool.CreateCaptureSession(item);
        // IsBorderRequired requires Windows 10 2104+, skip for compatibility
        try { session.IsCursorCaptureEnabled(false); } catch (...) {}

        winrt::handle frame_event{ CreateEvent(nullptr, TRUE, FALSE, nullptr) };
        std::optional<CapturedImage> result_image;
        std::wstring error_stage;
        HRESULT error_hr = S_OK;

        frame_pool.FrameArrived([&](wgc::Direct3D11CaptureFramePool const& pool,
                                     winrt::Windows::Foundation::IInspectable const&) {
            try {
                auto frame = pool.TryGetNextFrame();
                if (!frame) {
                    SetEvent(frame_event.get());
                    return;
                }

                auto frame_size = frame.ContentSize();
                auto surface = frame.Surface();

                auto texture = get_texture_from_surface(surface);
                if (!texture) {
                    error_stage = L"GetTextureFromSurface";
                    error_hr = E_FAIL;
                    SetEvent(frame_event.get());
                    return;
                }

                D3D11_TEXTURE2D_DESC desc{};
                texture->GetDesc(&desc);

                // Create staging texture matching the SOURCE texture dimensions
                D3D11_TEXTURE2D_DESC staging_desc{};
                staging_desc.Width = desc.Width;
                staging_desc.Height = desc.Height;
                staging_desc.MipLevels = 1;
                staging_desc.ArraySize = 1;
                staging_desc.Format = desc.Format;
                staging_desc.SampleDesc.Count = 1;
                staging_desc.Usage = D3D11_USAGE_STAGING;
                staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

                ComPtr<ID3D11Texture2D> staging;
                ComPtr<ID3D11Device> tex_device;
                texture->GetDevice(&tex_device);
                hr = tex_device->CreateTexture2D(&staging_desc, nullptr, &staging);
                if (FAILED(hr)) {
                    error_stage = L"CreateTexture2D";
                    error_hr = hr;
                    SetEvent(frame_event.get());
                    return;
                }

                ComPtr<ID3D11DeviceContext> ctx;
                tex_device->GetImmediateContext(&ctx);
                ctx->CopyResource(staging.Get(), texture.Get());

                D3D11_MAPPED_SUBRESOURCE mapped{};
                hr = ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped);
                if (FAILED(hr)) {
                    error_stage = L"Map";
                    error_hr = hr;
                    SetEvent(frame_event.get());
                    return;
                }

                CapturedImage img{};
                img.width = static_cast<uint32_t>(frame_size.Width);
                img.height = static_cast<uint32_t>(frame_size.Height);
                img.stride = img.width * 4;

                // Copy only the ContentSize region (may be smaller than texture due to DPI)
                uint32_t copy_bytes = img.stride;
                img.bgra.resize(copy_bytes * img.height);
                auto* src = static_cast<const uint8_t*>(mapped.pData);
                for (uint32_t y = 0; y < img.height; ++y) {
                    memcpy(img.bgra.data() + y * copy_bytes,
                           src + y * mapped.RowPitch,
                           copy_bytes);
                }

                ctx->Unmap(staging.Get(), 0);

                result_image = std::move(img);
                SetEvent(frame_event.get());
            } catch (...) {
                error_stage = L"FrameArrived";
                SetEvent(frame_event.get());
            }
        });

        session.StartCapture();

        DWORD wait_result = WaitForSingleObject(frame_event.get(), timeout_ms);
        session.Close();
        frame_pool.Close();

        if (wait_result != WAIT_OBJECT_0 || !result_image) {
            result.error_code = L"CAPTURE_FAILED";
            result.stage = L"FrameArrived";
            if (wait_result == WAIT_TIMEOUT) {
                result.error_code = L"TIMEOUT";
                result.message = L"Timed out waiting for capture frame";
                result.suggestion = L"Increase --timeout-ms. Ensure the window is visible and responsive.";
            } else if (!error_stage.empty()) {
                result.stage = error_stage;
                result.message = L"D3D operation failed: " + error_stage;
                result.hresult = hresult_to_hex(error_hr);
                result.suggestion = L"The window may be minimized or the GPU may be busy. Try --restore or --timeout-ms.";
            } else {
                result.message = L"Failed to get capture frame";
                result.suggestion = L"The window may be minimized or the capture session failed. Try --restore.";
            }
            return result;
        }

        result.ok = true;
        result.capture_method = L"wgc";
        result.image = std::move(*result_image);
        return result;

    } catch (const winrt::hresult_error& ex) {
        result.error_code = L"CAPTURE_FAILED";
        result.message = std::wstring(ex.message());
        result.stage = L"WGC_Runtime";
        result.hresult = hresult_to_hex(ex.code());
        result.suggestion = L"Windows.Graphics.Capture runtime error. Ensure the system supports WGC (Windows 10 1809+).";
        return result;
    } catch (...) {
        result.error_code = L"CAPTURE_FAILED";
        result.message = L"Unknown exception during capture";
        result.stage = L"Unknown";
        result.suggestion = L"An unexpected error occurred. Try running in the interactive desktop session.";
        return result;
    }
}
