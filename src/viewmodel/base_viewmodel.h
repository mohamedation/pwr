#pragma once

#include "subjects.h"
#include "base_model.h"

#include "lvgl.h"

namespace viewmodel {

class BaseViewModel {
public:
    BaseViewModel();
    ~BaseViewModel();

    BaseViewModel(const BaseViewModel&) = delete;
    BaseViewModel& operator=(const BaseViewModel&) = delete;

    lv_subject_t* title_subject();
    lv_subject_t* prompt_subject();
    lv_subject_t* status_subject();
    lv_subject_t* dark_mode_subject();
    lv_subject_t* current_page_subject();
    lv_subject_t* focused_action_subject();
    lv_subject_t* schedule_option_subject();
    lv_subject_t* delay_minutes_subject();
    lv_subject_t* quit_requested_subject();

    bool is_dark_mode() const;
    void set_dark_mode(bool enabled);
    void toggle_dark_mode();

    model::AppPage current_page() const;
    model::PowerAction focused_action() const;
    model::PowerAction pending_action() const;
    int schedule_option() const;
    unsigned delay_minutes() const;
    unsigned custom_delay_minutes() const;
    bool is_custom_schedule_option() const;
    bool custom_input_active() const;
    bool shutdown_scheduled() const;

    void show_home_page();
    void focus_previous();
    void focus_next();
    void set_focused_action(model::PowerAction action);
    void activate_focused();
    void begin_restart();
    void begin_shutdown();
    void begin_delayed_shutdown();
    void focus_schedule_previous();
    void focus_schedule_next();
    void set_schedule_option(int option);
    void begin_custom_input();
    void end_custom_input();
    void append_custom_digit(unsigned digit);
    void backspace_custom_digit();
    void cancel_power_action();
    bool cancel_scheduled_shutdown();
    bool confirm_power_action();
    void request_quit();

private:
    void publish_all();
    void set_status(const char* message);
    void refresh_schedule_hint();
    void refresh_custom_input_status();

    model::BaseModel model_;
    reactive::StringSubject<32> title_subject_;
    reactive::StringSubject<48> prompt_subject_;
    reactive::StringSubject<96> status_subject_;
    reactive::BoolSubject dark_mode_subject_;
    reactive::IntSubject current_page_subject_;
    reactive::IntSubject focused_action_subject_;
    reactive::IntSubject schedule_option_subject_;
    reactive::IntSubject delay_minutes_subject_;
    reactive::BoolSubject custom_input_subject_;
    reactive::BoolSubject quit_requested_subject_;
};

}
