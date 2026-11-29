#include "base_model.h"

namespace model {
namespace {

bool is_home_action(PowerAction action) {
    return action == PowerAction::Restart ||
           action == PowerAction::Shutdown ||
           action == PowerAction::DelayedShutdown;
}

PowerAction previous_home_action(PowerAction action) {
    switch (action) {
    case PowerAction::Shutdown:
        return PowerAction::Restart;
    case PowerAction::DelayedShutdown:
        return PowerAction::Shutdown;
    case PowerAction::Restart:
    default:
        return PowerAction::DelayedShutdown;
    }
}

PowerAction next_home_action(PowerAction action) {
    switch (action) {
    case PowerAction::Restart:
        return PowerAction::Shutdown;
    case PowerAction::Shutdown:
        return PowerAction::DelayedShutdown;
    case PowerAction::DelayedShutdown:
    default:
        return PowerAction::Restart;
    }
}

}

const char* BaseModel::app_title() const {
    return "PWR";
}

const char* BaseModel::prompt() const {
    switch (pending_action_) {
    case PowerAction::Restart:
        return "Restart the device?";
    case PowerAction::Shutdown:
        return "Shut down the device?";
    case PowerAction::DelayedShutdown:
        return "Shut down later?";
    case PowerAction::None:
    default:
        return "Choose an action";
    }
}

bool BaseModel::dark_mode() const {
    return dark_mode_;
}

void BaseModel::set_dark_mode(bool enabled) {
    dark_mode_ = enabled;
}

void BaseModel::toggle_dark_mode() {
    dark_mode_ = !dark_mode_;
}

AppPage BaseModel::current_page() const {
    return current_page_;
}

void BaseModel::set_current_page(AppPage page) {
    current_page_ = page;
}

PowerAction BaseModel::focused_action() const {
    return focused_action_;
}

void BaseModel::set_focused_action(PowerAction action) {
    if (is_home_action(action)) {
        focused_action_ = action;
    }
}

void BaseModel::focus_previous() {
    focused_action_ = previous_home_action(focused_action_);
}

void BaseModel::focus_next() {
    focused_action_ = next_home_action(focused_action_);
}

PowerAction BaseModel::pending_action() const {
    return pending_action_;
}

void BaseModel::set_pending_action(PowerAction action) {
    pending_action_ = action;
}

void BaseModel::clear_pending_action() {
    pending_action_ = PowerAction::None;
    custom_input_active_ = false;
    shutdown_scheduled_ = false;
}

int BaseModel::schedule_option() const {
    return schedule_option_;
}

void BaseModel::set_schedule_option(int option) {
    if (option < 0) {
        option = 0;
    }
    if (option >= kScheduleOptionCount) {
        option = kScheduleOptionCount - 1;
    }
    if (option != kScheduleCustomOption) {
        custom_input_active_ = false;
    }
    schedule_option_ = option;
}

void BaseModel::focus_schedule_previous() {
    schedule_option_ = (schedule_option_ + kScheduleOptionCount - 1) % kScheduleOptionCount;
    if (schedule_option_ != kScheduleCustomOption) {
        custom_input_active_ = false;
    }
}

void BaseModel::focus_schedule_next() {
    schedule_option_ = (schedule_option_ + 1) % kScheduleOptionCount;
    if (schedule_option_ != kScheduleCustomOption) {
        custom_input_active_ = false;
    }
}

unsigned BaseModel::custom_delay_minutes() const {
    return custom_delay_minutes_;
}

void BaseModel::set_custom_delay_minutes(unsigned minutes) {
    if (minutes > kMaxCustomDelayMinutes) {
        minutes = kMaxCustomDelayMinutes;
    }
    custom_delay_minutes_ = minutes;
}

void BaseModel::append_custom_digit(unsigned digit) {
    if (digit > 9) {
        return;
    }
    const unsigned next = custom_delay_minutes_ * 10u + digit;
    if (next > kMaxCustomDelayMinutes) {
        return;
    }
    custom_delay_minutes_ = next;
}

void BaseModel::backspace_custom_digit() {
    custom_delay_minutes_ /= 10u;
}

bool BaseModel::custom_input_active() const {
    return custom_input_active_;
}

void BaseModel::set_custom_input_active(bool active) {
    custom_input_active_ = active;
    if (active) {
        schedule_option_ = kScheduleCustomOption;
    }
}

unsigned BaseModel::delay_minutes() const {
    if (schedule_option_ == kScheduleCustomOption) {
        return custom_delay_minutes_;
    }
    const int preset_index = schedule_option_ - 1;
    if (preset_index >= 0 && preset_index < kSchedulePresetCount) {
        return kSchedulePresets[preset_index];
    }
    return 0;
}

bool BaseModel::shutdown_scheduled() const {
    return shutdown_scheduled_;
}

void BaseModel::set_shutdown_scheduled(bool scheduled) {
    shutdown_scheduled_ = scheduled;
}

}
