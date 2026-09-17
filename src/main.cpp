/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "core/keyboard_guide_app.hpp"
#include "hal/keyboard_guide_lvgl_hal.hpp"

#include <core/hal/hal.hpp>
#include <lvgl.h>
#include <spdlog/spdlog.h>

#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace {

// The exit splash repaints the framebuffer after the lesson closes, which only
// makes sense when the caller keeps ownership of the screen afterwards (the
// LaunchWizard first-boot flow). Opt in explicitly so the launcher's desktop
// entry keeps APPLaunch's own home screen untouched.
constexpr const char* kExitLogoArgument = "--exit-logo";

bool exitLogoRequested(int argc, const char* const* argv)
{
    for (int index = 1; index < argc; ++index) {
        if (argv[index] && std::strcmp(argv[index], kExitLogoArgument) == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace

int main(int argc, char* argv[])
{
    const bool show_exit_logo       = exitLogoRequested(argc, argv);
    constexpr int32_t kScreenWidth  = 320;
    constexpr int32_t kScreenHeight = 170;

    lv_init();
    if (!keyboard_guide::initLvglHal(kScreenWidth, kScreenHeight)) {
        return 1;
    }

    lv_display_t* display = lv_display_get_default();
    if (!display) {
        std::fprintf(stderr, "Keyboard Guide: failed to create LVGL display\n");
        return 1;
    }
    spdlog::info("Keyboard Guide: display {}x{}", static_cast<int>(lv_display_get_horizontal_resolution(display)),
                 static_cast<int>(lv_display_get_vertical_resolution(display)));

    smooth_ui_toolkit::ui_hal::on_get_tick([]() { return lv_tick_get(); });
    smooth_ui_toolkit::ui_hal::on_delay([](uint32_t milliseconds) { usleep(milliseconds * 1000); });

    keyboard_guide::KeyboardGuideApp app;
    if (!app.start(lv_screen_active())) {
        keyboard_guide::shutdownLvglHal();
        return 1;
    }

    lv_obj_invalidate(lv_screen_active());
    while (!app.quitRequested()) {
        lv_timer_handler();
        if (!lv_display_get_default()) {
            spdlog::info("Keyboard Guide: display closed");
            break;
        }
        app.tick(lv_tick_get());
        usleep(8000);
    }

    spdlog::info("Keyboard Guide: exit requested");
    app.stop();
#if LV_USE_LINUX_FBDEV
    if (show_exit_logo)
        keyboard_guide::flushExitLogo();
#endif
    keyboard_guide::shutdownLvglHal();
    return 0;
}
