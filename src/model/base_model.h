#pragma once

namespace model {

enum class AppPage {
    Home     = 0,
    Confirm  = 1,
    Schedule = 2,
};

enum class PowerAction {
    None             = 0,
    Restart          = 1,
    Shutdown         = 2,
    DelayedShutdown  = 3,
};

inline constexpr int kScheduleCustomOption = 0;
inline constexpr unsigned kSchedulePresets[] = {5, 10, 15, 30, 60, 120};
inline constexpr int kSchedulePresetCount = 6;
inline constexpr int kScheduleOptionCount = kSchedulePresetCount + 1;
inline constexpr unsigned kMaxCustomDelayMinutes = 999;

class BaseModel {
public:
    const char* app_title() const;
    const char* prompt() const;

    bool dark_mode() const;
    void set_dark_mode(bool enabled);
    void toggle_dark_mode();

    AppPage current_page() const;
    void set_current_page(AppPage page);

    PowerAction focused_action() const;
    void set_focused_action(PowerAction action);
    void focus_previous();
    void focus_next();

    PowerAction pending_action() const;
    void set_pending_action(PowerAction action);
    void clear_pending_action();

    int schedule_option() const;
    void set_schedule_option(int option);
    void focus_schedule_previous();
    void focus_schedule_next();

    unsigned custom_delay_minutes() const;
    void set_custom_delay_minutes(unsigned minutes);
    void append_custom_digit(unsigned digit);
    void backspace_custom_digit();

    bool custom_input_active() const;
    void set_custom_input_active(bool active);

    unsigned delay_minutes() const;
    bool shutdown_scheduled() const;
    void set_shutdown_scheduled(bool scheduled);

private:
    bool dark_mode_ = true;
    AppPage current_page_ = AppPage::Home;
    PowerAction focused_action_ = PowerAction::Restart;
    PowerAction pending_action_ = PowerAction::None;
    int schedule_option_ = 1;  // default: 5 min
    unsigned custom_delay_minutes_ = 0;
    bool custom_input_active_ = false;
    bool shutdown_scheduled_ = false;
};

}
