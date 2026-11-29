#include "app.h"

#include "application_config.h"
#include "asset_manager.h"
#include "help_popup.h"
#include "logger.h"
#include "linux_input.h"
#include "screenshot_service.h"
#include "screen_manager.h"
#include "base_viewmodel.h"
#include "theme.h"
#include "toast.h"

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>

#if USE_DESKTOP
#include "desktop_simulator_frame.h"
#endif

#if !USE_DESKTOP
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif

#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif

#ifndef APP_DRM_DEVICE
#define APP_DRM_DEVICE "/dev/dri/card0"
#endif

#ifndef APP_DRM_CONNECTOR_ID
#define APP_DRM_CONNECTOR_ID -1
#endif

#ifndef APP_CONFIG_FILE
#define APP_CONFIG_FILE "pwr.conf"
#endif

namespace app {
namespace {

void quit_requested_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* running = static_cast<bool*>(lv_observer_get_user_data(observer));
    if (running && lv_subject_get_int(subject)) {
        *running = false;
    }
}

struct DarkModePersistence {
    std::string config_path;
    bool last_dark_mode;
};

std::string writable_config_path() {
#if USE_DESKTOP
    return APP_CONFIG_FILE;
#else
    if (const char* xdg_config_home = std::getenv("XDG_CONFIG_HOME")) {
        const std::filesystem::path root(xdg_config_home);
        if (!root.empty() && root.is_absolute()) {
            return (root / "pwr" / "pwr.conf").string();
        }
    }
    if (const char* home = std::getenv("HOME")) {
        const std::filesystem::path root(home);
        if (!root.empty() && root.is_absolute()) {
            return (root / ".config" / "pwr" / "pwr.conf").string();
        }
    }
    return APP_CONFIG_FILE;
#endif
}

void persist_dark_mode_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* persistence = static_cast<DarkModePersistence*>(lv_observer_get_user_data(observer));
    if (!persistence) {
        return;
    }
    const bool dark_mode = lv_subject_get_int(subject) != 0;
    if (dark_mode == persistence->last_dark_mode) {
        return;
    }
    persistence->last_dark_mode = dark_mode;

    ApplicationConfig config;
    config.dark_mode = dark_mode;
    std::string error;
    if (save_application_config(persistence->config_path, config, error)) {
        LOG_INFO("saved config: {} (dark_mode={})",
                 persistence->config_path,
                 config.dark_mode ? "yes" : "no");
    } else {
        LOG_WARN("failed to save config {}: {}", persistence->config_path, error);
    }
}

class ShortcutController {
public:
    ShortcutController(viewmodel::BaseViewModel& view_model, AssetManager& assets)
        : view_model_(view_model),
          toast_(std::make_unique<view::widgets::Toast>(lv_layer_top(), view_model, assets)),
          help_popup_(std::make_unique<view::widgets::HelpPopup>(lv_layer_top(), view_model, assets)) {
        toast_->build();
        // HelpPopup builds on first show() — keep cold start free of its widget tree.
        platform::set_global_key_listener(global_key_listener, this);
        platform::set_key_release_listener(key_release_listener, this);
    }

    ~ShortcutController() {
        lv_async_call_cancel(deferred_activate_cb, this);
        lv_async_call_cancel(deferred_confirm_cb, this);
        platform::clear_key_release_listener(key_release_listener, this);
        platform::clear_global_key_listener(global_key_listener, this);
    }

private:
    static void deferred_activate_cb(void* user_data) {
        auto* self = static_cast<ShortcutController*>(user_data);
        if (self) {
            self->view_model_.activate_focused();
        }
    }

    static void deferred_confirm_cb(void* user_data) {
        auto* self = static_cast<ShortcutController*>(user_data);
        if (self) {
            self->view_model_.confirm_power_action();
        }
    }

    bool handle_key(uint32_t key, bool long_pressed) {
        if (key == platform::kKeyPrintScreen) {
            if (!long_pressed) {
                const auto result = platform::screenshot::capture_active_screen();
                if (result.success) {
                    LOG_INFO("screenshot saved: {}", result.path);
                    toast_->show_highlighted("Saved to ",
                                             result.path,
                                             "",
                                             view::widgets::ToastTone::Success,
                                             5200,
                                             true);
                }
                else {
                    LOG_WARN("screenshot failed: {}", result.error);
                    toast_->show("Screenshot failed: " + result.error,
                                 view::widgets::ToastTone::Error,
                                 3200);
                }
            }
            return true;
        }

        if (key == platform::kKeyHelp) {
            if (!long_pressed) {
                toast_->hide();
                if (help_popup_->visible()) {
                    help_popup_->hide();
                }
                else {
                    help_popup_->show(view_model_.current_page());
                }
            }
            return true;
        }

        if (help_popup_->visible()) {
            if (key == LV_KEY_ESC && !long_pressed) {
                help_popup_->hide();
            }
            return true;
        }

        if (!long_pressed) {
            if (view_model_.current_page() == model::AppPage::Home) {
                if (key == LV_KEY_LEFT || key == 'z' || key == 'Z') {
                    view_model_.focus_previous();
                    return true;
                }
                if (key == LV_KEY_RIGHT || key == 'c' || key == 'C') {
                    view_model_.focus_next();
                    return true;
                }
                if (key == LV_KEY_ENTER) {
                    // Defer screen teardown until LVGL finishes keypad processing.
                    lv_async_call(deferred_activate_cb, this);
                    return true;
                }
            }
            else if (view_model_.current_page() == model::AppPage::Confirm) {
                if (key == LV_KEY_ENTER) {
                    lv_async_call(deferred_confirm_cb, this);
                    return true;
                }
            }
            else if (view_model_.current_page() == model::AppPage::Schedule) {
                if (view_model_.custom_input_active()) {
                    if (key == LV_KEY_BACKSPACE || key == LV_KEY_DEL) {
                        view_model_.backspace_custom_digit();
                        return true;
                    }
                    if (key >= '0' && key <= '9') {
                        view_model_.append_custom_digit(static_cast<unsigned>(key - '0'));
                        return true;
                    }
                    if (key == LV_KEY_ENTER) {
                        lv_async_call(deferred_confirm_cb, this);
                        return true;
                    }
                    if (key != LV_KEY_ESC) {
                        return true;
                    }
                }
                else {
                    if (key == LV_KEY_LEFT || key == 'z' || key == 'Z' ||
                        key == LV_KEY_UP) {
                        view_model_.focus_schedule_previous();
                        return true;
                    }
                    if (key == LV_KEY_RIGHT || key == 'c' || key == 'C' ||
                        key == LV_KEY_DOWN) {
                        view_model_.focus_schedule_next();
                        return true;
                    }
                    if (key == LV_KEY_ENTER) {
                        lv_async_call(deferred_confirm_cb, this);
                        return true;
                    }
                }
            }
        }

        const bool is_escape = key == LV_KEY_ESC;
        const bool is_home_exit_key =
            key == '4' &&
            ((!long_pressed && view_model_.current_page() == model::AppPage::Home) ||
             (long_pressed && exit_key_pressed_ == key));
        if (!is_escape && !is_home_exit_key) {
            return false;
        }

        if (long_pressed) {
            if (exit_key_pressed_ == key && exit_armed_) {
                toast_->hide();
                view_model_.request_quit();
            }
        }
        else {
            exit_key_pressed_ = key;
            exit_armed_ = view_model_.current_page() == model::AppPage::Home;
            if (exit_armed_) {
                toast_->show_persistent_highlighted("Hold ",
                                                    "ESC",
                                                    " to exit",
                                                    view::widgets::ToastTone::Warning);
            }
        }
        return true;
    }

    void handle_release(uint32_t key) {
        if (key != exit_key_pressed_) {
            return;
        }

        if (exit_armed_) {
            toast_->hide();
        } else if (key == LV_KEY_ESC &&
                   (view_model_.current_page() == model::AppPage::Confirm ||
                    view_model_.current_page() == model::AppPage::Schedule)) {
            view_model_.cancel_power_action();
        }
        exit_key_pressed_ = 0;
        exit_armed_ = false;
    }

    static bool global_key_listener(uint32_t key,
                                    const char*,
                                    bool long_pressed,
                                    void* user_data) {
        auto* controller = static_cast<ShortcutController*>(user_data);
        return controller && controller->handle_key(key, long_pressed);
    }

    static void key_release_listener(uint32_t key, const char*, void* user_data) {
        auto* controller = static_cast<ShortcutController*>(user_data);
        if (controller) {
            controller->handle_release(key);
        }
    }

    viewmodel::BaseViewModel& view_model_;
    std::unique_ptr<view::widgets::Toast> toast_;
    std::unique_ptr<view::widgets::HelpPopup> help_popup_;
    uint32_t exit_key_pressed_{0};
    bool exit_armed_{false};
};

#if !USE_DESKTOP
lv_display_t* init_device_display() {
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (!display) {
        return nullptr;
    }

    if (lv_linux_drm_set_file(display, APP_DRM_DEVICE, APP_DRM_CONNECTOR_ID) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }

    platform::init_key_input(display);
    return display;
#else
    auto* display = lv_linux_fbdev_create();
    if (!display) {
        return nullptr;
    }

    if (lv_linux_fbdev_set_file(display, APP_FRAMEBUFFER_DEVICE) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }

    platform::init_key_input(display);
    return display;
#endif
}
#endif

}
int Application::run() {
    logger::Logger::init();
    logger::Logger::set_tag("pwr");

    lv_init();

    AssetManager assets;
    for (const auto& root : assets.roots()) {
        LOG_INFO("asset root: {}", root.string());
    }

    viewmodel::BaseViewModel view_model;
    const std::string user_config_path = writable_config_path();
    std::string loaded_config_path = APP_CONFIG_FILE;
    if (user_config_path != APP_CONFIG_FILE) {
        std::error_code filesystem_error;
        if (std::filesystem::is_regular_file(user_config_path, filesystem_error)) {
            loaded_config_path = user_config_path;
        }
    }

    ApplicationConfig config;
    std::string config_error;
    if (load_application_config(loaded_config_path, config, config_error)) {
        view_model.set_dark_mode(config.dark_mode);
        LOG_INFO("loaded config: {} (dark_mode={})",
                 loaded_config_path,
                 config.dark_mode ? "yes" : "no");
    } else {
        LOG_WARN("failed to load config {}: {}; using defaults", loaded_config_path, config_error);
    }

#if USE_DESKTOP
    DesktopSimulatorFrame simulator_frame(assets);
    auto* display = simulator_frame.display();
#else
    auto* display = init_device_display();
#endif
    if (!display) {
        LOG_ERROR("failed to initialize display");
        return 1;
    }

    auto* standard_font = assets.load_standard_font(14);
    view::apply_lvgl_theme(display,
                           view_model.is_dark_mode(),
                           standard_font ? standard_font : LV_FONT_DEFAULT);

#if USE_DESKTOP
    simulator_frame.bind_dark_mode(view_model.dark_mode_subject());
#endif

    ScreenManager screen_manager(view_model, assets);
    screen_manager.start();
    ShortcutController shortcuts(view_model, assets);

    DarkModePersistence dark_mode_persistence{user_config_path, view_model.is_dark_mode()};
    auto* dark_mode_observer = lv_subject_add_observer(view_model.dark_mode_subject(),
                                                        persist_dark_mode_observer,
                                                        &dark_mode_persistence);

    bool running = true;
    auto* quit_observer = lv_subject_add_observer(view_model.quit_requested_subject(),
                                                  quit_requested_observer,
                                                  &running);

    LOG_INFO("LVGL app started at {}x{}", lv_display_get_horizontal_resolution(display),
             lv_display_get_vertical_resolution(display));

#if USE_DESKTOP
    const bool capture_store = std::getenv("PWR_CAPTURE_STORE") != nullptr;
    int capture_step = 0;
    int settle_frames = 0;
    const auto pump_ui = [&]() {
        for (int i = 0; i < 12; ++i) {
            lv_timer_handler();
            lv_delay_ms(16);
            if (!simulator_frame.process_events()) {
                running = false;
                break;
            }
        }
    };
    const auto save_shot = [](const char* relative_path) {
        const auto result = platform::screenshot::capture_active_screen_to(relative_path);
        if (result.success) {
            LOG_INFO("store capture: {}", result.path);
        } else {
            LOG_WARN("store capture failed ({}): {}", relative_path, result.error);
        }
    };
#endif

    while (running
#if USE_DESKTOP
           && simulator_frame.process_events()
#endif
    ) {
        lv_timer_handler();
        lv_delay_ms(5);

#if USE_DESKTOP
        if (capture_store && running) {
            if (settle_frames < 20) {
                ++settle_frames;
                continue;
            }

            switch (capture_step) {
            case 0:
                view_model.set_dark_mode(true);
                view_model.show_home_page();
                view_model.set_focused_action(model::PowerAction::Shutdown);
                pump_ui();
                save_shot("screenshot/store-home-dark.png");
                ++capture_step;
                break;
            case 1:
                view_model.begin_shutdown();
                pump_ui();
                save_shot("screenshot/store-confirm-dark.png");
                ++capture_step;
                break;
            case 2:
                view_model.cancel_power_action();
                view_model.set_dark_mode(false);
                view_model.set_focused_action(model::PowerAction::Restart);
                pump_ui();
                save_shot("screenshot/store-home-light.png");
                ++capture_step;
                break;
            default:
                running = false;
                break;
            }
        }
#endif
    }

    if (quit_observer) {
        lv_observer_remove(quit_observer);
    }
    if (dark_mode_observer) {
        lv_observer_remove(dark_mode_observer);
    }

    return 0;
}

}