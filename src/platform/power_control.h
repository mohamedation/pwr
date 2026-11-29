#pragma once

#include <string>

namespace platform {

// Privileged system actions. Call only after explicit user confirmation.
bool safe_reboot(std::string& error);
bool safe_shutdown(std::string& error);
bool safe_shutdown_after(unsigned minutes, std::string& error);
bool cancel_scheduled_shutdown(std::string& error);

}
