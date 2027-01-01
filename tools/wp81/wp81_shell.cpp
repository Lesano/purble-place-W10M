#include <cstdio>

// Windows Phone 8.1 shell integration, the only C++/CX of our own.
// The phone draws its status bar over a CoreWindow app until the app hides it.
void wp81_hide_status_bar() {
    try {
        Windows::UI::ViewManagement::StatusBar::GetForCurrentView()->HideAsync();
    } catch (Platform::Exception^) {
        // Cosmetic: keep running with the bar visible.
    }
}

// One line for the touch test build (build-wp81-arm.ps1 -TouchTest): what the system says about the
// window and the last contact, before SDL converts anything.
void wp81_describe_window(char* out, unsigned size) {
    try {
        auto window = Windows::UI::Core::CoreWindow::GetForCurrentThread();
        auto display = Windows::Graphics::Display::DisplayInformation::GetForCurrentView();
        auto visible = Windows::UI::ViewManagement::ApplicationView::GetForCurrentView()->VisibleBounds;
        const auto b = window->Bounds;
        const auto p = window->PointerPosition;
        _snprintf_s(out, size, _TRUNCATE,
                    "bounds %.0f,%.0f %.0fx%.0f  visible %.0f,%.0f %.0fx%.0f  orient %d/%d  dpi %.0f  "
                    "pointer %.0f,%.0f",
                    b.X, b.Y, b.Width, b.Height, visible.X, visible.Y, visible.Width, visible.Height,
                    static_cast<int>(display->CurrentOrientation),
                    static_cast<int>(display->NativeOrientation), display->LogicalDpi, p.X, p.Y);
    } catch (Platform::Exception^ e) {
        _snprintf_s(out, size, _TRUNCATE, "window query failed %08x", static_cast<unsigned>(e->HResult));
    }
}
