#pragma once

#include "base_screen.h"

namespace screen {

class ScheduleScreen : public BaseScreen {
public:
    ScheduleScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

private:
    void build_content(lv_obj_t* content) override;
};

}
