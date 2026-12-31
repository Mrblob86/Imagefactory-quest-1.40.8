#pragma once

#include "scotland2/shared/modloader.h"
#include "beatsaber-hook/shared/utils/logging.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/config/config-utils.hpp"
#include "paper2_scotland2/shared/logger.hpp"

#include <string>

inline constexpr auto PaperLogger = Paper::ConstLoggerContext("ImageFactory");
Configuration& getConfig();
