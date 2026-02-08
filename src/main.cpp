#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <string>
#include <vector>

using namespace Gdiplus;

namespace {

constexpr wchar_t kWindowClassName[] = L"NgsEstOverlayWindow";
constexpr BYTE kMinAlpha = 0;
constexpr BYTE kMaxAlpha = 255;
constexpr int kAlphaStepPercent = 5;
constexpr int kUiPanelHeight = 56;

constexpr int IDC_ALPHA_SLIDER = 1001;
constexpr int IDC_ALPHA_EDIT = 1002;
constexpr int IDC_ALPHA_LABEL = 1003;

int AlphaToPercent(BYTE alpha) {
    return static_cast<int>((static_cast<int>(alpha) * 100 + 127) / 255);
}

BYTE PercentToAlpha(int percent) {
    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    return static_cast<BYTE>((percent * 255 + 50) / 100);
}

enum HotkeyId {
    HK_TOGGLE_POSITION_LOCK = 1,
    HK_TOGGLE_TOPMOST,
    HK_TOGGLE_CLICK_THROUGH,
    HK_ALPHA_UP,
    HK_ALPHA_DOWN,
    HK_NEXT_IMAGE,
    HK_PREV_IMAGE,
    HK_OPEN_IMAGE,
    HK_TOGGLE_UI,
    HK_QUIT
};

class OverlayApp {
public:
    bool Init(HINSTANCE instance);
    int Run();
    bool LoadStartupImage(const std::wstring& path);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    bool RegisterWindowClass();
    bool CreateMainWindow();
    void CreateUiControls();
    void RegisterHotkeys();
    void UnregisterHotkeys();

    bool OpenAndLoadImageFromDialog();
    bool LoadImageFromPath(const std::wstring& path, bool rebuildList);
    bool LoadImageByIndex(size_t index);
    void RefreshImageListFromCurrentDirectory(const std::wstring& selectedPath);
    void NextImage();
    void PrevImage();

    void ApplyWindowAlpha();
    void ApplyTopmost();
    void ApplyClickThrough();
    void UpdateTitle();
    void AdjustAlphaPercent(int deltaPercent);
    void SetAlphaPercent(int percent);
    int GetAlphaPercent() const;
    void SyncAlphaControls(bool syncSlider, bool syncEdit);
    bool TryApplyAlphaPercentFromEdit();

    void ToggleUiVisibility();
    void UpdateUiVisibility();
    void ResizeWindowToCurrentImage();
    RECT GetImageAreaRect() const;

    static bool IsSupportedImage(const std::filesystem::path& path);

private:
    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    HWND slider_ = nullptr;
    HWND alphaEdit_ = nullptr;
    HWND alphaLabel_ = nullptr;
    ULONG_PTR gdiplusToken_ = 0;
    std::vector<std::wstring> imagePaths_;
    size_t currentImageIndex_ = 0;
    Image* currentImage_ = nullptr;
    BYTE alpha_ = 220;
    bool topmost_ = true;
    bool positionLocked_ = false;
    bool clickThrough_ = false;
    bool uiVisible_ = true;
    bool suppressEditNotify_ = false;
};

bool OverlayApp::Init(HINSTANCE instance) {
    instance_ = instance;

    INITCOMMONCONTROLSEX icex{};
    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    GdiplusStartupInput gdiplusStartupInput;
    if (GdiplusStartup(&gdiplusToken_, &gdiplusStartupInput, nullptr) != Ok) {
        return false;
    }

    if (!RegisterWindowClass()) {
        return false;
    }

    if (!CreateMainWindow()) {
        return false;
    }

    return true;
}

int OverlayApp::Run() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

bool OverlayApp::LoadStartupImage(const std::wstring& path) {
    return LoadImageFromPath(path, true);
}

bool OverlayApp::RegisterWindowClass() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = OverlayApp::WindowProc;
    wc.hInstance = instance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kWindowClassName;
    return RegisterClassExW(&wc) != 0;
}

bool OverlayApp::CreateMainWindow() {
    hwnd_ = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        kWindowClassName,
        L"NGS Overlay",
        WS_POPUP,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        700,
        500,
        nullptr,
        nullptr,
        instance_,
        this);

    if (!hwnd_) {
        return false;
    }

    CreateUiControls();
    ApplyWindowAlpha();
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    RegisterHotkeys();
    UpdateUiVisibility();
    UpdateTitle();
    return true;
}

void OverlayApp::CreateUiControls() {
    slider_ = CreateWindowExW(
        0,
        TRACKBAR_CLASSW,
        L"",
        WS_CHILD | WS_VISIBLE | TBS_HORZ,
        0,
        0,
        100,
        24,
        hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_ALPHA_SLIDER)),
        instance_,
        nullptr);

    alphaEdit_ = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_CENTER | ES_AUTOHSCROLL,
        0,
        0,
        52,
        24,
        hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_ALPHA_EDIT)),
        instance_,
        nullptr);

    alphaLabel_ = CreateWindowExW(
        0,
        L"STATIC",
        L"%",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        0,
        0,
        24,
        24,
        hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_ALPHA_LABEL)),
        instance_,
        nullptr);

    SendMessageW(slider_, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(slider_, TBM_SETTICFREQ, 5, 0);
    SyncAlphaControls(true, true);
}

void OverlayApp::RegisterHotkeys() {
    RegisterHotKey(hwnd_, HK_TOGGLE_POSITION_LOCK, MOD_CONTROL | MOD_ALT, 'L');
    RegisterHotKey(hwnd_, HK_TOGGLE_TOPMOST, MOD_CONTROL | MOD_ALT, 'T');
    RegisterHotKey(hwnd_, HK_TOGGLE_CLICK_THROUGH, MOD_CONTROL | MOD_ALT, 'C');
    RegisterHotKey(hwnd_, HK_ALPHA_UP, MOD_CONTROL | MOD_ALT, VK_UP);
    RegisterHotKey(hwnd_, HK_ALPHA_DOWN, MOD_CONTROL | MOD_ALT, VK_DOWN);
    RegisterHotKey(hwnd_, HK_NEXT_IMAGE, MOD_CONTROL | MOD_ALT, VK_RIGHT);
    RegisterHotKey(hwnd_, HK_PREV_IMAGE, MOD_CONTROL | MOD_ALT, VK_LEFT);
    RegisterHotKey(hwnd_, HK_OPEN_IMAGE, MOD_CONTROL, VK_F12);
    RegisterHotKey(hwnd_, HK_TOGGLE_UI, MOD_CONTROL | MOD_ALT, 'H');
    RegisterHotKey(hwnd_, HK_QUIT, MOD_CONTROL | MOD_ALT, 'Q');
}

void OverlayApp::UnregisterHotkeys() {
    UnregisterHotKey(hwnd_, HK_TOGGLE_POSITION_LOCK);
    UnregisterHotKey(hwnd_, HK_TOGGLE_TOPMOST);
    UnregisterHotKey(hwnd_, HK_TOGGLE_CLICK_THROUGH);
    UnregisterHotKey(hwnd_, HK_ALPHA_UP);
    UnregisterHotKey(hwnd_, HK_ALPHA_DOWN);
    UnregisterHotKey(hwnd_, HK_NEXT_IMAGE);
    UnregisterHotKey(hwnd_, HK_PREV_IMAGE);
    UnregisterHotKey(hwnd_, HK_OPEN_IMAGE);
    UnregisterHotKey(hwnd_, HK_TOGGLE_UI);
    UnregisterHotKey(hwnd_, HK_QUIT);
}

void OverlayApp::ApplyWindowAlpha() {
    SetLayeredWindowAttributes(hwnd_, 0, alpha_, LWA_ALPHA);
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void OverlayApp::ApplyTopmost() {
    SetWindowPos(
        hwnd_,
        topmost_ ? HWND_TOPMOST : HWND_NOTOPMOST,
        0,
        0,
        0,
        0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void OverlayApp::ApplyClickThrough() {
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    if (clickThrough_) {
        exStyle |= WS_EX_TRANSPARENT;
    } else {
        exStyle &= ~WS_EX_TRANSPARENT;
    }
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, exStyle);
    SetWindowPos(
        hwnd_,
        nullptr,
        0,
        0,
        0,
        0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void OverlayApp::SetAlphaPercent(int percent) {
    alpha_ = PercentToAlpha(percent);
    ApplyWindowAlpha();
    SyncAlphaControls(true, true);
    UpdateTitle();
}

int OverlayApp::GetAlphaPercent() const {
    return AlphaToPercent(alpha_);
}

void OverlayApp::AdjustAlphaPercent(int deltaPercent) {
    SetAlphaPercent(GetAlphaPercent() + deltaPercent);
}

void OverlayApp::SyncAlphaControls(bool syncSlider, bool syncEdit) {
    const int percent = GetAlphaPercent();
    if (syncSlider && slider_) {
        SendMessageW(slider_, TBM_SETPOS, TRUE, percent);
    }
    if (syncEdit && alphaEdit_) {
        suppressEditNotify_ = true;
        SetWindowTextW(alphaEdit_, std::to_wstring(percent).c_str());
        suppressEditNotify_ = false;
    }
}

bool OverlayApp::TryApplyAlphaPercentFromEdit() {
    if (!alphaEdit_) {
        return false;
    }

    wchar_t buffer[16] = {0};
    GetWindowTextW(alphaEdit_, buffer, static_cast<int>(sizeof(buffer) / sizeof(buffer[0])));
    if (buffer[0] == L'\0') {
        return false;
    }

    for (const wchar_t ch : buffer) {
        if (ch == L'\0') {
            break;
        }
        if (!iswdigit(ch)) {
            return false;
        }
    }

    int value = _wtoi(buffer);
    if (value < 0) {
        value = 0;
    }
    if (value > 100) {
        value = 100;
    }

    alpha_ = PercentToAlpha(value);
    ApplyWindowAlpha();
    SyncAlphaControls(true, true);
    UpdateTitle();
    return true;
}

RECT OverlayApp::GetImageAreaRect() const {
    RECT rect{};
    GetClientRect(hwnd_, &rect);
    if (uiVisible_) {
        rect.bottom = std::max(rect.top, rect.bottom - kUiPanelHeight);
    }
    return rect;
}

void OverlayApp::UpdateTitle() {
    std::wstring title = L"NGS Overlay | Alpha=" + std::to_wstring(GetAlphaPercent()) + L"%"
        + L" | TopMost=" + (topmost_ ? std::wstring(L"ON") : std::wstring(L"OFF"))
        + L" | PosLock=" + (positionLocked_ ? std::wstring(L"ON") : std::wstring(L"OFF"))
        + L" | ClickThrough=" + (clickThrough_ ? std::wstring(L"ON") : std::wstring(L"OFF"))
        + L" | UI=" + (uiVisible_ ? std::wstring(L"ON") : std::wstring(L"OFF"));

    if (!imagePaths_.empty() && currentImageIndex_ < imagePaths_.size()) {
        title += L" | ";
        title += std::filesystem::path(imagePaths_[currentImageIndex_]).filename().wstring();
    }
    SetWindowTextW(hwnd_, title.c_str());
}

bool OverlayApp::IsSupportedImage(const std::filesystem::path& path) {
    std::wstring ext = path.extension().wstring();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    return ext == L".png" || ext == L".jpg" || ext == L".jpeg";
}

void OverlayApp::RefreshImageListFromCurrentDirectory(const std::wstring& selectedPath) {
    std::filesystem::path inputPath(selectedPath);
    std::filesystem::path dir = inputPath.parent_path();
    std::wstring fileName = inputPath.filename().wstring();

    imagePaths_.clear();
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        if (IsSupportedImage(entry.path())) {
            imagePaths_.push_back(entry.path().wstring());
        }
    }

    std::sort(imagePaths_.begin(), imagePaths_.end());
    currentImageIndex_ = 0;
    for (size_t i = 0; i < imagePaths_.size(); ++i) {
        if (std::filesystem::path(imagePaths_[i]).filename().wstring() == fileName) {
            currentImageIndex_ = i;
            break;
        }
    }
}

bool OverlayApp::LoadImageByIndex(size_t index) {
    if (imagePaths_.empty() || index >= imagePaths_.size()) {
        return false;
    }
    return LoadImageFromPath(imagePaths_[index], false);
}

void OverlayApp::ResizeWindowToCurrentImage() {
    if (!currentImage_) {
        return;
    }

    RECT rect{};
    GetWindowRect(hwnd_, &rect);
    const int width = std::max(100, static_cast<int>(currentImage_->GetWidth()));
    const int imageHeight = std::max(100, static_cast<int>(currentImage_->GetHeight()));
    const int height = imageHeight + (uiVisible_ ? kUiPanelHeight : 0);
    SetWindowPos(hwnd_, nullptr, rect.left, rect.top, width, height, SWP_NOACTIVATE | SWP_NOZORDER);
}

bool OverlayApp::LoadImageFromPath(const std::wstring& path, bool rebuildList) {
    Image* next = new Image(path.c_str());
    if (next->GetLastStatus() != Ok) {
        delete next;
        return false;
    }

    if (rebuildList) {
        RefreshImageListFromCurrentDirectory(path);
    } else {
        auto it = std::find(imagePaths_.begin(), imagePaths_.end(), path);
        if (it != imagePaths_.end()) {
            currentImageIndex_ = static_cast<size_t>(std::distance(imagePaths_.begin(), it));
        }
    }

    delete currentImage_;
    currentImage_ = next;

    ResizeWindowToCurrentImage();
    InvalidateRect(hwnd_, nullptr, TRUE);
    UpdateTitle();
    return true;
}

bool OverlayApp::OpenAndLoadImageFromDialog() {
    wchar_t fileBuffer[MAX_PATH] = {0};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFilter = L"Image Files (*.png;*.jpg;*.jpeg)\0*.png;*.jpg;*.jpeg\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuffer;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&ofn)) {
        return false;
    }
    return LoadImageFromPath(fileBuffer, true);
}

void OverlayApp::NextImage() {
    if (imagePaths_.empty()) {
        return;
    }
    currentImageIndex_ = (currentImageIndex_ + 1) % imagePaths_.size();
    LoadImageByIndex(currentImageIndex_);
}

void OverlayApp::PrevImage() {
    if (imagePaths_.empty()) {
        return;
    }
    if (currentImageIndex_ == 0) {
        currentImageIndex_ = imagePaths_.size() - 1;
    } else {
        --currentImageIndex_;
    }
    LoadImageByIndex(currentImageIndex_);
}

void OverlayApp::ToggleUiVisibility() {
    uiVisible_ = !uiVisible_;
    UpdateUiVisibility();
    ResizeWindowToCurrentImage();
    InvalidateRect(hwnd_, nullptr, TRUE);
    UpdateTitle();
}

void OverlayApp::UpdateUiVisibility() {
    const int showCmd = uiVisible_ ? SW_SHOW : SW_HIDE;
    if (slider_) {
        ShowWindow(slider_, showCmd);
    }
    if (alphaEdit_) {
        ShowWindow(alphaEdit_, showCmd);
    }
    if (alphaLabel_) {
        ShowWindow(alphaLabel_, showCmd);
    }
}

LRESULT CALLBACK OverlayApp::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    OverlayApp* app = reinterpret_cast<OverlayApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lparam);
        auto* appInstance = reinterpret_cast<OverlayApp*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(appInstance));
        return TRUE;
    }

    if (app) {
        return app->HandleMessage(hwnd, msg, wparam, lparam);
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

LRESULT OverlayApp::HandleMessage(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_SIZE: {
        if (slider_ && alphaEdit_ && alphaLabel_) {
            RECT client{};
            GetClientRect(hwnd_, &client);
            const int panelTop = client.bottom - kUiPanelHeight;
            const int margin = 12;
            const int editWidth = 52;
            const int labelWidth = 24;
            const int controlHeight = 24;
            const int sliderLeft = margin;
            const int sliderTop = panelTop + (kUiPanelHeight - controlHeight) / 2;
            const int sliderWidth = std::max(120, static_cast<int>(client.right) - (margin * 4 + editWidth + labelWidth));
            const int editLeft = sliderLeft + sliderWidth + margin;
            const int labelLeft = editLeft + editWidth + margin;

            MoveWindow(slider_, sliderLeft, sliderTop, sliderWidth, controlHeight, TRUE);
            MoveWindow(alphaEdit_, editLeft, sliderTop, editWidth, controlHeight, TRUE);
            MoveWindow(alphaLabel_, labelLeft, sliderTop, labelWidth, controlHeight, TRUE);
        }
        return 0;
    }
    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcW(hwnd, msg, wparam, lparam);
        if (hit == HTCLIENT && !positionLocked_ && !clickThrough_) {
            POINT pt{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
            ScreenToClient(hwnd_, &pt);
            RECT imageRect = GetImageAreaRect();
            if (PtInRect(&imageRect, pt)) {
                return HTCAPTION;
            }
            return HTCLIENT;
        }
        return hit;
    }
    case WM_HSCROLL: {
        if (reinterpret_cast<HWND>(lparam) == slider_) {
            const int code = LOWORD(wparam);
            if (code == TB_THUMBTRACK || code == TB_THUMBPOSITION || code == TB_LINEUP || code == TB_LINEDOWN
                || code == TB_PAGEUP || code == TB_PAGEDOWN || code == TB_TOP || code == TB_BOTTOM || code == TB_ENDTRACK) {
                const int pos = static_cast<int>(SendMessageW(slider_, TBM_GETPOS, 0, 0));
                SetAlphaPercent(pos);
            }
            return 0;
        }
        break;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wparam);
        const int code = HIWORD(wparam);
        if (id == IDC_ALPHA_EDIT && code == EN_CHANGE && !suppressEditNotify_) {
            TryApplyAlphaPercentFromEdit();
            return 0;
        }
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT clientRect{};
        GetClientRect(hwnd_, &clientRect);
        RECT imageRect = GetImageAreaRect();

        Graphics graphics(hdc);
        graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        SolidBrush bgBrush(Color(255, 0, 0, 0));
        graphics.FillRectangle(&bgBrush, 0, 0, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top);

        if (currentImage_) {
            graphics.DrawImage(
                currentImage_,
                imageRect.left,
                imageRect.top,
                imageRect.right - imageRect.left,
                imageRect.bottom - imageRect.top);
        } else {
            FontFamily fontFamily(L"Segoe UI");
            Font font(&fontFamily, 16, FontStyleRegular, UnitPixel);
            SolidBrush textBrush(Color(255, 240, 240, 240));
            const wchar_t* text = L"Ctrl+F12: Open Image\nCtrl+Alt+H: Toggle UI\nCtrl+Alt+Q: Quit";
            RectF layoutRect(16.0f, 16.0f, static_cast<REAL>(imageRect.right - 32), static_cast<REAL>(imageRect.bottom - 32));
            graphics.DrawString(text, -1, &font, layoutRect, nullptr, &textBrush);
        }

        if (uiVisible_) {
            SolidBrush panelBrush(Color(190, 20, 20, 20));
            graphics.FillRectangle(
                &panelBrush,
                0,
                imageRect.bottom,
                clientRect.right,
                clientRect.bottom - imageRect.bottom);
        }

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_HOTKEY: {
        switch (wparam) {
        case HK_TOGGLE_POSITION_LOCK:
            positionLocked_ = !positionLocked_;
            UpdateTitle();
            break;
        case HK_TOGGLE_TOPMOST:
            topmost_ = !topmost_;
            ApplyTopmost();
            UpdateTitle();
            break;
        case HK_TOGGLE_CLICK_THROUGH:
            clickThrough_ = !clickThrough_;
            ApplyClickThrough();
            UpdateTitle();
            break;
        case HK_ALPHA_UP:
            AdjustAlphaPercent(kAlphaStepPercent);
            break;
        case HK_ALPHA_DOWN:
            AdjustAlphaPercent(-kAlphaStepPercent);
            break;
        case HK_NEXT_IMAGE:
            NextImage();
            break;
        case HK_PREV_IMAGE:
            PrevImage();
            break;
        case HK_OPEN_IMAGE:
            OpenAndLoadImageFromDialog();
            break;
        case HK_TOGGLE_UI:
            ToggleUiVisibility();
            break;
        case HK_QUIT:
            DestroyWindow(hwnd);
            break;
        default:
            break;
        }
        return 0;
    }
    case WM_DESTROY:
        UnregisterHotkeys();
        delete currentImage_;
        currentImage_ = nullptr;
        if (gdiplusToken_) {
            GdiplusShutdown(gdiplusToken_);
            gdiplusToken_ = 0;
        }
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    OverlayApp app;
    if (!app.Init(instance)) {
        MessageBoxW(nullptr, L"Initialization failed.", L"Error", MB_ICONERROR | MB_OK);
        return -1;
    }

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv && argc > 1) {
        std::wstring path = argv[1];
        app.LoadStartupImage(path);
    }
    if (argv) {
        LocalFree(argv);
    }

    return app.Run();
}


