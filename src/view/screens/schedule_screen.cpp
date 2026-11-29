#include "schedule_screen.h"

#include "asset_manager.h"
#include "theme.h"
#include "ui_const.h"

#include <array>
#include <cstdio>
#include <cstddef>

namespace screen {
namespace {

constexpr int kContentHeight = view::kScreenHeight - view::kTitleBarHeight - view::kNavBarHeight;
constexpr int kSidePad = 16;
constexpr int kListWidth = view::kScreenWidth - (kSidePad * 2);
constexpr int kHeaderHeight = 18;
constexpr int kStatusHeight = 14;
constexpr int kRowHeight = 18;
constexpr int kRowTextPad = 12;
constexpr int kUiFontSize = 12;

struct OptionRow {
    lv_obj_t* row{nullptr};
    lv_obj_t* label{nullptr};
    int option_index{0};
};

struct ScheduleBinding {
    viewmodel::BaseViewModel* view_model{nullptr};
    std::array<OptionRow, model::kScheduleOptionCount> rows{};
    lv_obj_t* list{nullptr};
    lv_obj_t* title{nullptr};
    lv_obj_t* icon{nullptr};
    lv_obj_t* status{nullptr};
};

void format_option_label(char* buffer, size_t size, int option, unsigned custom_minutes,
                         bool custom_input_active, bool focused) {
    if (option == model::kScheduleCustomOption) {
        if (custom_input_active) {
            if (custom_minutes == 0) {
                std::snprintf(buffer, size, "Type minutes: _");
            }
            else {
                std::snprintf(buffer, size, "Type minutes: %u", custom_minutes);
            }
        }
        else if (focused) {
            std::snprintf(buffer, size, "Custom  (Enter to type)");
        }
        else {
            std::snprintf(buffer, size, "Custom...");
        }
        return;
    }

    const int preset_index = option - 1;
    if (preset_index >= 0 && preset_index < model::kSchedulePresetCount) {
        std::snprintf(buffer, size, "%u min", model::kSchedulePresets[preset_index]);
    }
}

void apply_row_style(OptionRow& row, bool focused, bool dark) {
    if (!row.row || !row.label) {
        return;
    }
    const auto colors = view::palette(dark);
    lv_obj_set_style_bg_color(row.row, focused ? colors.warning : colors.background, 0);
    lv_obj_set_style_bg_opa(row.row, focused ? LV_OPA_40 : LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row.row, 0, 0);
    lv_obj_set_style_text_color(row.label, focused ? colors.warning : colors.text, 0);
}

void refresh_schedule_ui(ScheduleBinding& binding) {
    if (!binding.view_model) {
        return;
    }

    const bool dark = binding.view_model->is_dark_mode();
    const auto colors = view::palette(dark);
    const int focused = binding.view_model->schedule_option();
    const unsigned custom = binding.view_model->custom_delay_minutes();
    const bool custom_input = binding.view_model->custom_input_active();

    if (binding.icon) {
        lv_obj_set_style_text_color(binding.icon, colors.warning, 0);
    }
    if (binding.title) {
        lv_obj_set_style_text_color(binding.title, colors.text, 0);
    }

    for (auto& row : binding.rows) {
        const bool is_focused = row.option_index == focused;
        char text[36];
        format_option_label(text, sizeof(text), row.option_index, custom, custom_input, is_focused);
        lv_label_set_text(row.label, text);
        apply_row_style(row, is_focused, dark);
        lv_obj_set_width(row.row, kListWidth);
        if (is_focused && row.row) {
            lv_obj_scroll_to_view(row.row, LV_ANIM_OFF);
        }
    }

    if (binding.status) {
        lv_obj_set_style_text_color(binding.status, colors.warning, 0);
        const char* text = lv_label_get_text(binding.status);
        if (text == nullptr || text[0] == '\0') {
            lv_obj_add_flag(binding.status, LV_OBJ_FLAG_HIDDEN);
        }
        else {
            lv_obj_remove_flag(binding.status, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

void schedule_observer(lv_observer_t* observer, lv_subject_t*) {
    auto* binding = static_cast<ScheduleBinding*>(lv_observer_get_user_data(observer));
    if (binding) {
        refresh_schedule_ui(*binding);
    }
}

void cleanup_schedule_binding(lv_event_t* event) {
    delete static_cast<ScheduleBinding*>(lv_event_get_user_data(event));
}

void option_clicked_cb(lv_event_t* event) {
    auto* binding = static_cast<ScheduleBinding*>(lv_event_get_user_data(event));
    if (!binding || !binding->view_model) {
        return;
    }

    auto* target = static_cast<lv_obj_t*>(lv_event_get_target(event));
    for (const auto& row : binding->rows) {
        if (row.row == target) {
            binding->view_model->set_schedule_option(row.option_index);
            return;
        }
    }
}

OptionRow make_row(lv_obj_t* parent,
                   ScheduleBinding* binding,
                   int option_index,
                   const lv_font_t* font) {
    OptionRow row;
    row.option_index = option_index;

    row.row = lv_obj_create(parent);
    lv_obj_remove_style_all(row.row);
    lv_obj_set_width(row.row, kListWidth);
    lv_obj_set_height(row.row, kRowHeight);
    lv_obj_set_style_min_width(row.row, kListWidth, 0);
    lv_obj_set_style_radius(row.row, 4, 0);
    lv_obj_set_style_pad_left(row.row, kRowTextPad, 0);
    lv_obj_set_style_pad_right(row.row, kRowTextPad, 0);
    lv_obj_set_style_bg_opa(row.row, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(row.row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(row.row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(row.row, option_clicked_cb, LV_EVENT_CLICKED, binding);

    row.label = lv_label_create(row.row);
    lv_obj_set_style_text_font(row.label, font ? font : &lv_font_montserrat_12, 0);
    lv_obj_align(row.label, LV_ALIGN_LEFT_MID, 0, 0);

    char text[36];
    format_option_label(text, sizeof(text), option_index, 0, false, false);
    lv_label_set_text(row.label, text);
    return row;
}

}

ScheduleScreen::ScheduleScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void ScheduleScreen::build_content(lv_obj_t* content) {
    auto* binding = new ScheduleBinding{};
    binding->view_model = &view_model();

    const int list_height = kContentHeight - kHeaderHeight - kStatusHeight;

    auto* root = lv_obj_create(content);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), kContentHeight);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(root, 0, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(root, cleanup_schedule_binding, LV_EVENT_DELETE, binding);

    auto* header = lv_obj_create(root);
    lv_obj_remove_style_all(header);
    lv_obj_set_size(header, kListWidth, kHeaderHeight);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(header, 6, 0);
    lv_obj_set_style_pad_left(header, kRowTextPad, 0);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    auto* icon_font = assets().load_font("Phosphor-Fill.ttf", kUiFontSize);
    binding->icon = lv_label_create(header);
    lv_label_set_text(binding->icon, view::ICON_TIMER);
    lv_obj_set_style_text_font(binding->icon, icon_font ? icon_font : &lv_font_montserrat_14, 0);
    lv_obj_set_style_translate_x(binding->icon, 2, 0);

    binding->title = lv_label_create(header);
    lv_label_set_text(binding->title, "Shut down in");
    auto* title_font = assets().load_standard_font(kUiFontSize);
    lv_obj_set_style_text_font(binding->title, title_font ? title_font : &lv_font_montserrat_12, 0);

    binding->list = lv_obj_create(root);
    lv_obj_remove_style_all(binding->list);
    lv_obj_set_size(binding->list, kListWidth, list_height);
    lv_obj_set_style_min_width(binding->list, kListWidth, 0);
    lv_obj_set_flex_flow(binding->list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(binding->list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(binding->list, 2, 0);
    lv_obj_add_flag(binding->list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(binding->list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(binding->list, LV_SCROLLBAR_MODE_AUTO);

    auto* row_font = assets().load_standard_font(kUiFontSize);
    for (int i = 0; i < model::kScheduleOptionCount; ++i) {
        binding->rows[static_cast<size_t>(i)] = make_row(binding->list, binding, i, row_font);
    }

    binding->status = lv_label_create(root);
    lv_label_bind_text(binding->status, view_model().status_subject(), nullptr);
    auto* status_font = assets().load_standard_font(kUiFontSize, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(binding->status, status_font ? status_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(binding->status, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_left(binding->status, kRowTextPad, 0);
    lv_label_set_long_mode(binding->status, LV_LABEL_LONG_CLIP);
    lv_obj_set_size(binding->status, kListWidth, kStatusHeight);
    lv_obj_add_flag(binding->status, LV_OBJ_FLAG_HIDDEN);

    lv_subject_add_observer_obj(view_model().schedule_option_subject(), schedule_observer, root, binding);
    lv_subject_add_observer_obj(view_model().delay_minutes_subject(), schedule_observer, root, binding);
    lv_subject_add_observer_obj(view_model().dark_mode_subject(), schedule_observer, root, binding);
    lv_subject_add_observer_obj(view_model().status_subject(), schedule_observer, root, binding);
    refresh_schedule_ui(*binding);
}

}
