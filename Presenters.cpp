#include "mod.hpp"

#include <cmath>

using namespace UnityEngine;
using namespace GlobalNamespace;

namespace ImageFactory::Presenters {
    static std::string const EVERYWHERE = "Everywhere";
    static std::string const IN_MENU = "In Menu";
    static std::string const RESULTS_SCREEN = "Results Screen";
    static std::string const IN_SONG = "In Song";
    static std::string const PERCENT = "%";
    static std::string const PERCENT_RANGE = "% Range";
    static std::string const COMBO = "Combo";
    static std::string const COMBO_INCREMENT = "Combo Increment";
    static std::string const COMBO_HOLD = "Combo Hold";
    static std::string const COMBO_DROP = "Combo Drop";
    static std::string const FULL_COMBO = "Full Combo";
    static std::string const IN_PAUSE = "In Pause Menu";
    static std::string const LAST_NOTE = "On Last Note";

    std::vector<std::string> const ALL = {
        EVERYWHERE, IN_MENU, RESULTS_SCREEN, IN_SONG, PERCENT, PERCENT_RANGE, COMBO,
        COMBO_INCREMENT, COMBO_HOLD, COMBO_DROP, FULL_COMBO, IN_PAUSE, LAST_NOTE};

    std::unordered_map<IFImage*, std::string> MAP;

    static int currentNoteCount = 0;
    static int noteCount = 0;

    static float Number(IFImage* image, std::string const& key, std::string const& fallback) {
        return std::stof(image->GetExtraData(key, fallback));
    }

    void Parse(IFImage* image, std::string option) { MAP[image] = option; }

    void ClearInfo(IFImage* image) { MAP.erase(image); }

    void SpawnInMenu() {
        for (auto const& [image, option] : MAP) {
            if (option.starts_with(EVERYWHERE) || option.starts_with(IN_MENU)) image->Spawn();
            else image->Despawn();
        }
    }

    void DespawnAll() {
        for (auto const& [image, option] : MAP) image->Despawn();
    }

    void SpawnForAll(std::string const& value) {
        for (auto const& [image, option] : MAP)
            if (option.starts_with(value)) image->Spawn();
    }

    void DespawnForAll(std::string const& value) {
        for (auto const& [image, option] : MAP)
            if (option.starts_with(value)) image->Despawn();
    }

    static void SpawnResults(std::string const& when) {
        for (auto const& [image, option] : MAP)
            if (option == RESULTS_SCREEN && image->GetExtraData("results_when", when) == when) image->Spawn();
    }

    static custom_types::Helpers::Coroutine DespawnAfter(IFImage* image, float time) {
        image->Spawn();
        co_yield Wait(time);
        image->Despawn();
    }

    // ---------- settings shown for each presentation option ----------
    static GameObject* Number(Transform* parent, IFImage* image, char const* label, int decimals, float step,
                              std::string key, std::string fallback, float min, float max, bool whole = false) {
        return BSML::Lite::CreateIncrementSetting(parent, label, decimals, step, Number(image, key, fallback), min, max,
            [image, key, whole](float f) {
                image->SetExtraData(key, whole ? std::to_string(static_cast<int>(std::round(f))) : std::to_string(f));
            })->get_gameObject();
    }

    static GameObject* Dropdown(Transform* parent, IFImage* image, std::string key, std::string fallback,
                                std::vector<std::string_view> values) {
        auto dropdown = BSML::Lite::CreateDropdown(parent, "When", image->GetExtraData(key, fallback), std::span<std::string_view>(values),
            [image, key](StringW s) { image->SetExtraData(key, static_cast<std::string>(s)); });
        return dropdown->get_transform()->get_parent()->get_gameObject();
    }

    std::vector<GameObject*> GetUIElements(Transform* parent, IFImage* image) {
        std::string const& option = image->presentationoption;
        std::vector<GameObject*> ret;

        if (option == COMBO_DROP) {
            ret.push_back(Number(parent, image, "Duration (Seconds)", 2, 0.25f, "combo_drop_duration", "1", 0, 100));
        } else if (option == COMBO_HOLD) {
            auto dropdown = Dropdown(parent, image, "combo_hold_when", "Below", {"Below", "Above"});
            ret.push_back(Number(parent, image, "Combo", 0, 1, "combo_hold_combo", "100", 0, 10000, true));
            ret.push_back(dropdown);
        } else if (option == COMBO_INCREMENT) {
            ret.push_back(Number(parent, image, "On Every X Combo", 0, 1, "combo_inc_combo", "100", 0, 10000));
            ret.push_back(Number(parent, image, "Duration (Seconds)", 2, 0.25f, "combo_inc_duration", "1", 0, 100));
        } else if (option == COMBO) {
            ret.push_back(Number(parent, image, "Combo", 0, 1, "combo_combo", "100", 0, 10000));
            ret.push_back(Number(parent, image, "Duration (Seconds)", 2, 0.25f, "combo_duration", "1", 0.25f, 100));
        } else if (option == PERCENT_RANGE) {
            ret.push_back(Number(parent, image, "When above (%)", 0, 1, "percentrange_above", "80", 0, 100, true));
            ret.push_back(Number(parent, image, "When below (%)", 0, 1, "percentrange_below", "90", 0, 100, true));
        } else if (option == LAST_NOTE) {
            ret.push_back(Number(parent, image, "Duration (Seconds)", 2, 0.25f, "last_note_duration", "1", 0.25f, 100));
        } else if (option == PERCENT) {
            ret.push_back(Dropdown(parent, image, "percent_when", "Below", {"Below", "Above"}));
            ret.push_back(Number(parent, image, "%", 0, 1, "percent_%", "80", 0, 100, true));
        } else if (option == RESULTS_SCREEN) {
            ret.push_back(Dropdown(parent, image, "results_when", "Finished", {"Finished", "Passed", "Failed"}));
        }

        return ret;
    }
}

using namespace ImageFactory;
using namespace ImageFactory::Presenters;

MAKE_HOOK_MATCH(MainMenu_DidActivate, &MainMenuViewController::DidActivate, void,
                MainMenuViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    MainMenu_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    if (firstActivation) StartRoutine(Config::LoadImages());
}

MAKE_HOOK_MATCH(MenuTransitions_RestartGame, &MenuTransitionsHelper::RestartGame, void,
                MenuTransitionsHelper* self, System::Action_1<Zenject::DiContainer*>* finishCallback) {
    for (auto const& [image, option] : MAP) {
        image->Remove();
        Object::Destroy(image);
    }
    MAP.clear();
    MenuTransitions_RestartGame(self, finishCallback);
}

MAKE_HOOK_MATCH(ComboController_Start_Hook, &ComboController::Start, void, ComboController* self) {
    ComboController_Start_Hook(self);

    self->add_comboBreakingEventHappenedEvent(custom_types::MakeDelegate<System::Action*>(std::function<void()>([]() {
        if (!Utils::NoHud()) return;

        DespawnForAll(FULL_COMBO);
        for (auto const& [image, option] : MAP)
            if (option.starts_with(COMBO_DROP)) StartRoutine(DespawnAfter(image, Number(image, "combo_drop_duration", "1")));
    })));

    self->add_comboDidChangeEvent(custom_types::MakeDelegate<System::Action_1<int>*>(std::function<void(int)>([](int combo) {
        if (!Utils::NoHud()) return;

        for (auto const& [image, option] : MAP) {
            if (option == COMBO && combo == static_cast<int>(Number(image, "combo_combo", "100")))
                StartRoutine(DespawnAfter(image, Number(image, "combo_duration", "1")));

            if (option.starts_with(COMBO_INCREMENT)) {
                int every = static_cast<int>(Number(image, "combo_inc_combo", "100"));
                if (combo > 0 && every > 0 && combo % every == 0)
                    StartRoutine(DespawnAfter(image, Number(image, "combo_inc_duration", "1")));
            }

            if (option.starts_with(COMBO_HOLD)) {
                int target = static_cast<int>(Number(image, "combo_hold_combo", "100"));
                bool above = image->GetExtraData("combo_hold_when", "Below").starts_with("Above");
                if (above ? combo > target : combo < target) image->Spawn();
                else image->Despawn();
            }
        }
    })));
}

MAKE_HOOK_MATCH(ScoreController_Start_Hook, &ScoreController::Start, void, ScoreController* self) {
    ScoreController_Start_Hook(self);

    auto found = Object::FindObjectOfType<RelativeScoreAndImmediateRankCounter*>();
    if (!found) return;
    RelativeScoreAndImmediateRankCounter* counter = found.ptr();

    counter->add_relativeScoreOrImmediateRankDidChangeEvent(custom_types::MakeDelegate<System::Action*>(std::function<void()>([counter]() {
        if (!Utils::NoHud()) return;

        double percentage = static_cast<int>(counter->get_relativeScore() * 100);

        for (auto const& [image, option] : MAP) {
            if (option.starts_with(PERCENT)) {
                std::string when = image->GetExtraData("percent_when", "Below");
                float target = Number(image, "percent_%", "80");
                if (when.starts_with("Above")) {
                    if (percentage > target) image->Spawn();
                    else image->Despawn();
                } else if (when.starts_with("Below")) {
                    if (percentage < target) image->Spawn();
                    else image->Despawn();
                }
            }

            if (option.starts_with(PERCENT_RANGE)) {
                if (percentage > Number(image, "percentrange_above", "80") && percentage < Number(image, "percentrange_below", "90"))
                    image->Spawn();
                else image->Despawn();
            }
        }
    })));
}

MAKE_HOOK_MATCH(NoteController_Init_Hook, &NoteController::Init, void, NoteController* self, NoteData* noteData,
                ByRef<NoteSpawnData> noteSpawnData, float endRotation, float uniformScale, bool rotateTowardsPlayer, bool useRandomRotation) {
    currentNoteCount++;

    if (currentNoteCount == noteCount && Utils::NoHud()) {
        for (auto const& [image, option] : MAP)
            if (option.starts_with(LAST_NOTE)) StartRoutine(DespawnAfter(image, Number(image, "last_note_duration", "1")));
    }

    NoteController_Init_Hook(self, noteData, noteSpawnData, endRotation, uniformScale, rotateTowardsPlayer, useRandomRotation);
}

static int CountNotes() {
    auto updater = Object::FindObjectOfType<BeatmapCallbacksUpdater*>();
    if (!updater) return 0;
    auto data = updater->_beatmapCallbacksController->_beatmapData;
    int count = 0;
    for (auto node = data->get_allBeatmapDataItems()->get_First(); node; node = node->get_Next()) {
        BeatmapDataItem* item = node->get_Value();
        if (reinterpret_cast<Il2CppObject*>(item)->klass == classof(NoteData*)) count++;
    }
    return count;
}

MAKE_HOOK_MATCH(AudioTimeSync_StartSong, &AudioTimeSyncController::StartSong, void, AudioTimeSyncController* self, float startTimeOffset) {
    AudioTimeSync_StartSong(self, startTimeOffset);

    noteCount = CountNotes();
    currentNoteCount = 0;
    DespawnForAll(IN_MENU);

    if (!Utils::NoHud()) return;

    SpawnForAll(IN_SONG);
    SpawnForAll(FULL_COMBO);
}

MAKE_HOOK_MATCH(PauseMenu_ShowMenu, &PauseMenuManager::ShowMenu, void, PauseMenuManager* self) {
    SpawnForAll(IN_PAUSE);
    PauseMenu_ShowMenu(self);
}

MAKE_HOOK_MATCH(PauseMenu_MenuButtonPressed, &PauseMenuManager::MenuButtonPressed, void, PauseMenuManager* self) {
    DespawnForAll(IN_PAUSE);
    DespawnForAll(IN_SONG);
    PauseMenu_MenuButtonPressed(self);
    currentNoteCount = 0;
}

MAKE_HOOK_MATCH(PauseMenu_RestartButtonPressed, &PauseMenuManager::RestartButtonPressed, void, PauseMenuManager* self) {
    DespawnForAll(IN_PAUSE);
    SpawnForAll(FULL_COMBO);
    PauseMenu_RestartButtonPressed(self);
    currentNoteCount = 0;
}

MAKE_HOOK_MATCH(Pause_ResumeFinished, &PauseController::HandlePauseMenuManagerDidFinishResumeAnimation, void, PauseController* self) {
    DespawnForAll(IN_PAUSE);
    Pause_ResumeFinished(self);
}

MAKE_HOOK_MATCH(LevelSetupData_Finish, &StandardLevelScenesTransitionSetupDataSO::Finish, void,
                StandardLevelScenesTransitionSetupDataSO* self, LevelCompletionResults* results) {
    LevelSetupData_Finish(self, results);
    DespawnForAll(IN_SONG);
    SpawnInMenu();
}

MAKE_HOOK_MATCH(Results_DidActivate, &ResultsViewController::DidActivate, void,
                ResultsViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    Results_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    SpawnResults(self->_levelCompletionResults->energy <= 0 ? "Failed" : "Passed");
    SpawnResults("Finished");
}

MAKE_HOOK_MATCH(Results_DidDeactivate, &ResultsViewController::DidDeactivate, void,
                ResultsViewController* self, bool removedFromHierarchy, bool screenSystemDisabling) {
    Results_DidDeactivate(self, removedFromHierarchy, screenSystemDisabling);
    DespawnForAll(RESULTS_SCREEN);
}

void ImageFactory::Presenters::InstallHooks() {
    INSTALL_HOOK(PaperLogger, MainMenu_DidActivate);
    INSTALL_HOOK(PaperLogger, MenuTransitions_RestartGame);
    INSTALL_HOOK(PaperLogger, ComboController_Start_Hook);
    INSTALL_HOOK(PaperLogger, ScoreController_Start_Hook);
    INSTALL_HOOK(PaperLogger, NoteController_Init_Hook);
    INSTALL_HOOK(PaperLogger, AudioTimeSync_StartSong);
    INSTALL_HOOK(PaperLogger, PauseMenu_ShowMenu);
    INSTALL_HOOK(PaperLogger, PauseMenu_MenuButtonPressed);
    INSTALL_HOOK(PaperLogger, PauseMenu_RestartButtonPressed);
    INSTALL_HOOK(PaperLogger, Pause_ResumeFinished);
    INSTALL_HOOK(PaperLogger, LevelSetupData_Finish);
    INSTALL_HOOK(PaperLogger, Results_DidActivate);
    INSTALL_HOOK(PaperLogger, Results_DidDeactivate);
}
