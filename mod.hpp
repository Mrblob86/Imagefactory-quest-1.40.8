#pragma once

#include "main.hpp"
#include "game.hpp"

// ---------- the image shown in game ----------
DECLARE_CLASS_CODEGEN(ImageFactory, IFImage, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, image);
    DECLARE_INSTANCE_FIELD(UnityEngine::Sprite*, sprite);
    DECLARE_INSTANCE_FIELD(UnityEngine::GameObject*, screen);

    public:
        float width, height, x, y, z, angleX, angleY, angleZ, scaleX, scaleY;
        bool hasBeenCreated, enabled;
        std::string name, internalName, fileName, path, presentationoption;
        std::unordered_map<std::string, std::string>* extraData;

        void Setup(UnityEngine::Sprite* sprite, std::string path);
        void Create();
        void Spawn();
        void Despawn();
        void Refresh(bool handle);
        void Remove();
        void SetImage();
        void SetExtraData(std::string key, std::string value);
        std::string GetExtraData(std::string key, std::string defaultValue);
};

namespace ImageFactory {
    namespace Config {
        void Init();
        bool GetBool(char const* key);
        void SetBool(char const* key, bool value);
        std::string SavedImages();
        void Reset();
        void Add(IFImage* image);
        void Update(IFImage* image);
        void Delete(IFImage* image, bool clearInfo);
        custom_types::Helpers::Coroutine LoadImages();
    }

    namespace Presenters {
        extern std::vector<std::string> const ALL;
        extern std::unordered_map<IFImage*, std::string> MAP;
        void Parse(IFImage* image, std::string option);
        void ClearInfo(IFImage* image);
        void SpawnInMenu();
        void DespawnAll();
        void SpawnForAll(std::string const& option);
        void DespawnForAll(std::string const& option);
        std::vector<UnityEngine::GameObject*> GetUIElements(UnityEngine::Transform* parent, IFImage* image);
        void InstallHooks();
    }

    namespace Utils {
        std::vector<std::string> Split(std::string const& s, char c);
        std::vector<std::string> GetFiles(std::string const& path);
        std::string FileName(std::string const& path);
        bool IsGif(std::string const& path);
        void SetFirstFrame(HMUI::ImageView* image, std::string const& path);
        bool NoHud();
    }
}
