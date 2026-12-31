#include "main.hpp"
#include "ui.hpp"

#include <filesystem>

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

Configuration& getConfig() {
    static Configuration config(modInfo);
    return config;
}

extern "C" __attribute__((visibility("default"))) void setup(CModInfo* info) {
    info->id = MOD_ID;
    info->version = VERSION;
    info->version_long = 0;
    ImageFactory::Config::Init();
}

extern "C" __attribute__((visibility("default"))) void late_load() {
    il2cpp_functions::Init();

    std::error_code error;
    std::filesystem::create_directories("/sdcard/ModData/com.beatgames.beatsaber/Mods/ImageFactory/Images/", error);

    BSML::Init();
    custom_types::Register::AutoRegister();
    BSML::Register::RegisterSettingsMenu<ImageFactory::UI::ImageFactoryFlowCoordinator*>("ImageFactory");
    ImageFactory::Presenters::InstallHooks();
    PaperLogger.info("Installed all hooks!");
}
