#include "base_viewmodel.h"

#include "power_control.h"

#include <cstdio>
#include <string>

namespace viewmodel {
namespace {

int page_to_int(model::AppPage page) {
    return static_cast<int>(page);
}

int action_to_int(model::PowerAction action) {
    return static_cast<int>(action);
}

}

BaseViewModel::BaseViewModel()
    : title_subject_(model_.app_title()),
      prompt_subject_(model_.prompt()),
      status_subject_(""),
      dark_mode_subject_(model_.dark_mode()),
      current_page_subject_(page_to_int(model_.current_page())),
      focused_action_subject_(action_to_int(model_.focused_action())),
      schedule_option_subject_(model_.schedule_option()),
      delay_minutes_subject_(static_cast<int>(model_.delay_minutes())),
      custom_input_subject_(false),
      quit_requested_subject_(false) {}

BaseViewModel::~BaseViewModel() = default;

lv_subject_t* BaseViewModel::title_subject() {
    return title_subject_.native();
}

lv_subject_t* BaseViewModel::prompt_subject() {
    return prompt_subject_.native();
}

lv_subject_t* BaseViewModel::status_subject() {
    return status_subject_.native();
}

lv_subject_t* BaseViewModel::dark_mode_subject() {
    return dark_mode_subject_.native();
}

lv_subject_t* BaseViewModel::current_page_subject() {
    return current_page_subject_.native();
}

lv_subject_t* BaseViewModel::focused_action_subject() {
    return focused_action_subject_.native();
}

lv_subject_t* BaseViewModel::schedule_option_subject() {
    return schedule_option_subject_.native();
}

lv_subject_t* BaseViewModel::delay_minutes_subject() {
    return delay_minutes_subject_.native();
}

lv_subject_t* BaseViewModel::quit_requested_subject() {
    return quit_requested_subject_.native();
}

bool BaseViewModel::is_dark_mode() const {
    return model_.dark_mode();
}

void BaseViewModel::set_dark_mode(bool enabled) {
    model_.set_dark_mode(enabled);
    publish_all();
}

void BaseViewModel::toggle_dark_mode() {
    model_.toggle_dark_mode();
    publish_all();
}

model::AppPage BaseViewModel::current_page() const {
    return model_.current_page();
}

model::PowerAction BaseViewModel::focused_action() const {
    return model_.focused_action();
}

model::PowerAction BaseViewModel::pending_action() const {
    return model_.pending_action();
}

int BaseViewModel::schedule_option() const {
    return model_.schedule_option();
}

unsigned BaseViewModel::delay_minutes() const {
    return model_.delay_minutes();
}

unsigned BaseViewModel::custom_delay_minutes() const {
    return model_.custom_delay_minutes();
}

bool BaseViewModel::is_custom_schedule_option() const {
    return model_.schedule_option() == model::kScheduleCustomOption;
}

bool BaseViewModel::custom_input_active() const {
    return model_.custom_input_active();
}

bool BaseViewModel::shutdown_scheduled() const {
    return model_.shutdown_scheduled();
}

void BaseViewModel::show_home_page() {
    model_.clear_pending_action();
    model_.set_current_page(model::AppPage::Home);
    set_status("");
    publish_all();
}

void BaseViewModel::focus_previous() {
    model_.focus_previous();
    publish_all();
}

void BaseViewModel::focus_next() {
    model_.focus_next();
    publish_all();
}

void BaseViewModel::set_focused_action(model::PowerAction action) {
    model_.set_focused_action(action);
    publish_all();
}

void BaseViewModel::activate_focused() {
    switch (model_.focused_action()) {
    case model::PowerAction::Shutdown:
        begin_shutdown();
        break;
    case model::PowerAction::DelayedShutdown:
        begin_delayed_shutdown();
        break;
    case model::PowerAction::Restart:
    default:
        begin_restart();
        break;
    }
}

void BaseViewModel::begin_restart() {
    model_.set_focused_action(model::PowerAction::Restart);
    model_.set_pending_action(model::PowerAction::Restart);
    model_.set_custom_input_active(false);
    model_.set_shutdown_scheduled(false);
    model_.set_current_page(model::AppPage::Confirm);
    set_status("");
    publish_all();
}

void BaseViewModel::begin_shutdown() {
    model_.set_focused_action(model::PowerAction::Shutdown);
    model_.set_pending_action(model::PowerAction::Shutdown);
    model_.set_custom_input_active(false);
    model_.set_shutdown_scheduled(false);
    model_.set_current_page(model::AppPage::Confirm);
    set_status("");
    publish_all();
}

void BaseViewModel::begin_delayed_shutdown() {
    model_.set_focused_action(model::PowerAction::DelayedShutdown);
    model_.set_pending_action(model::PowerAction::DelayedShutdown);
    model_.set_schedule_option(1);  // 5 min default; Custom stays first in the list
    model_.set_custom_delay_minutes(0);
    model_.set_custom_input_active(false);
    model_.set_shutdown_scheduled(false);
    model_.set_current_page(model::AppPage::Schedule);
    refresh_schedule_hint();
    publish_all();
}

void BaseViewModel::focus_schedule_previous() {
    model_.focus_schedule_previous();
    refresh_schedule_hint();
    publish_all();
}

void BaseViewModel::focus_schedule_next() {
    model_.focus_schedule_next();
    refresh_schedule_hint();
    publish_all();
}

void BaseViewModel::set_schedule_option(int option) {
    model_.set_schedule_option(option);
    if (option == model::kScheduleCustomOption) {
        begin_custom_input();
        return;
    }
    refresh_schedule_hint();
    publish_all();
}

void BaseViewModel::begin_custom_input() {
    model_.set_custom_input_active(true);
    model_.set_custom_delay_minutes(0);
    refresh_custom_input_status();
    publish_all();
}

void BaseViewModel::end_custom_input() {
    model_.set_custom_input_active(false);
    refresh_schedule_hint();
    publish_all();
}

void BaseViewModel::append_custom_digit(unsigned digit) {
    if (!model_.custom_input_active()) {
        begin_custom_input();
    }
    model_.append_custom_digit(digit);
    refresh_custom_input_status();
    publish_all();
}

void BaseViewModel::backspace_custom_digit() {
    if (!model_.custom_input_active()) {
        return;
    }
    model_.backspace_custom_digit();
    refresh_custom_input_status();
    publish_all();
}

void BaseViewModel::cancel_power_action() {
    if (model_.current_page() == model::AppPage::Schedule && model_.custom_input_active()) {
        end_custom_input();
        model_.set_schedule_option(model::kScheduleCustomOption);
        publish_all();
        return;
    }
    show_home_page();
}

bool BaseViewModel::cancel_scheduled_shutdown() {
    if (!model_.shutdown_scheduled()) {
        set_status("No timer scheduled");
        publish_all();
        return false;
    }

    std::string error;
    if (!platform::cancel_scheduled_shutdown(error)) {
        set_status(error.c_str());
        publish_all();
        return false;
    }

    model_.set_shutdown_scheduled(false);
    set_status("Timer cancelled");
    publish_all();
    return true;
}

bool BaseViewModel::confirm_power_action() {
    std::string error;
    bool ok = false;

    switch (model_.pending_action()) {
    case model::PowerAction::Restart:
        set_status("Restarting...");
        ok = platform::safe_reboot(error);
        break;
    case model::PowerAction::Shutdown:
        set_status("Shutting down...");
        ok = platform::safe_shutdown(error);
        break;
    case model::PowerAction::DelayedShutdown: {
        if (model_.schedule_option() == model::kScheduleCustomOption &&
            !model_.custom_input_active()) {
            begin_custom_input();
            return false;
        }

        const unsigned minutes = model_.delay_minutes();
        if (minutes == 0) {
            if (model_.custom_input_active()) {
                refresh_custom_input_status();
                publish_all();
            }
            else {
                set_status("Enter a delay first");
            }
            return false;
        }

        char status[64];
        std::snprintf(status, sizeof(status), "Scheduled: off in %u min", minutes);
        set_status(status);
        ok = platform::safe_shutdown_after(minutes, error);
        if (ok) {
            model_.set_custom_input_active(false);
            model_.set_shutdown_scheduled(true);
        }
        break;
    }
    case model::PowerAction::None:
    default:
        set_status("No action selected");
        return false;
    }

    if (!ok) {
        model_.set_shutdown_scheduled(false);
        set_status(error.c_str());
    }
    return ok;
}

void BaseViewModel::request_quit() {
    quit_requested_subject_.set(true);
}

void BaseViewModel::publish_all() {
    title_subject_.set(model_.app_title());
    prompt_subject_.set(model_.prompt());
    dark_mode_subject_.set(model_.dark_mode());
    current_page_subject_.set(page_to_int(model_.current_page()));
    focused_action_subject_.set(action_to_int(model_.focused_action()));
    schedule_option_subject_.set(model_.schedule_option());
    delay_minutes_subject_.set(static_cast<int>(model_.delay_minutes()));
    custom_input_subject_.set(model_.custom_input_active());
}

void BaseViewModel::set_status(const char* message) {
    status_subject_.set(message ? message : "");
}

void BaseViewModel::refresh_schedule_hint() {
    if (model_.current_page() != model::AppPage::Schedule) {
        return;
    }
    if (model_.custom_input_active()) {
        refresh_custom_input_status();
        return;
    }
    if (model_.schedule_option() == model::kScheduleCustomOption) {
        set_status("Enter to type minutes");
    }
    else {
        set_status("");
    }
}

void BaseViewModel::refresh_custom_input_status() {
    // Value is on the Custom row; footer reinforces the next step.
    set_status("Type digits, Enter to schedule");
}

}
