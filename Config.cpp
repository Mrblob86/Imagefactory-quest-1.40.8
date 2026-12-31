#include "ui.hpp"

#include <filesystem>

using namespace UnityEngine;

namespace ImageFactory::Config {
    static void SetMember(rapidjson::Value& object, char const* key, rapidjson::Value value) {
        auto& allocator = getConfig().config.GetAllocator();
        if (object.HasMember(key)) object[key] = value;
        else object.AddMember(rapidjson::Value(key, allocator), value, allocator);
    }

    static rapidjson::Value Text(std::string const& s) {
        return rapidjson::Value(s.c_str(), getConfig().config.GetAllocator());
    }

    bool GetBool(char const* key) {
        auto& doc = getConfig().config;
        return doc.HasMember(key) && doc[key].IsBool() && doc[key].GetBool();
    }

    void SetBool(char const* key, bool value) {
        SetMember(getConfig().config, key, rapidjson::Value(value));
        getConfig().Write();
    }

    std::string SavedImages() {
        auto& doc = getConfig().config;
        return doc.HasMember("Saved Images") ? doc["Saved Images"].GetString() : "";
    }

    static int Amount() {
        auto& doc = getConfig().config;
        return doc.HasMember("Images") ? doc["Images"].GetInt() : 0;
    }

    void Init() {
        getConfig().Load();
        auto& doc = getConfig().config;
        if (!doc.HasMember("Saved Images")) SetMember(doc, "Saved Images", Text(""));
        if (!doc.HasMember("Images")) SetMember(doc, "Images", rapidjson::Value(0));
        if (!doc.HasMember("Enabled")) SetMember(doc, "Enabled", rapidjson::Value(true));
        if (!doc.HasMember("AnimateImages")) SetMember(doc, "AnimateImages", rapidjson::Value(true));
        if (!doc.HasMember("IgnoreNoTextAndHud")) SetMember(doc, "IgnoreNoTextAndHud", rapidjson::Value(false));
        getConfig().Write();
    }

    static void Save(IFImage* image, rapidjson::Value& object) {
        std::pair<char const*, float> numbers[] = {
            {"x", image->x}, {"y", image->y}, {"z", image->z},
            {"angleX", image->angleX}, {"angleY", image->angleY}, {"angleZ", image->angleZ},
            {"scaleX", image->scaleX}, {"scaleY", image->scaleY},
            {"width", image->width}, {"height", image->height}};
        for (auto const& [key, value] : numbers) SetMember(object, key, rapidjson::Value(value));

        std::string extraData;
        for (auto const& [key, value] : *image->extraData) extraData += key + ";" + value + "/";

        SetMember(object, "enabled", rapidjson::Value(image->enabled));
        SetMember(object, "path", Text(image->path));
        SetMember(object, "name", Text(image->name));
        SetMember(object, "presentationOption", Text(image->presentationoption));
        SetMember(object, "extraData", Text(extraData));
    }

    void Add(IFImage* image) {
        auto& doc = getConfig().config;

        int number = Amount() + 1;
        std::string key = image->fileName + "_" + std::to_string(number);
        while (doc.HasMember(key.c_str())) key = image->fileName + "_" + std::to_string(++number);
        image->internalName = key;

        rapidjson::Value object(rapidjson::kObjectType);
        Save(image, object);
        SetMember(doc, key.c_str(), std::move(object));
        SetMember(doc, "Saved Images", Text(SavedImages() + "/" + key));
        SetMember(doc, "Images", rapidjson::Value(Amount() + 1));
        getConfig().Write();
    }

    void Update(IFImage* image) {
        auto& doc = getConfig().config;
        if (!doc.HasMember(image->internalName.c_str())) return;
        Save(image, doc[image->internalName.c_str()]);
        getConfig().Write();
    }

    void Delete(IFImage* image, bool clearInfo) {
        auto& doc = getConfig().config;
        if (!doc.HasMember(image->internalName.c_str())) return;

        doc.RemoveMember(image->internalName.c_str());
        SetMember(doc, "Images", rapidjson::Value(Amount() - 1));

        std::string images;
        for (auto const& entry : Utils::Split(SavedImages(), '/'))
            if (!entry.empty() && entry != image->internalName) images += "/" + entry;
        SetMember(doc, "Saved Images", Text(images));
        getConfig().Write();

        image->Remove();
        if (clearInfo) Presenters::ClearInfo(image);
        Object::Destroy(image);
    }

    void Reset() {
        std::vector<IFImage*> images;
        for (auto const& pair : Presenters::MAP) images.push_back(pair.first);
        for (auto image : images) {
            Delete(image, false);
            Presenters::ClearInfo(image);
        }

        auto& doc = getConfig().config;
        SetMember(doc, "Images", rapidjson::Value(0));
        SetMember(doc, "AnimateImages", rapidjson::Value(true));
        SetMember(doc, "Enabled", rapidjson::Value(true));
        SetMember(doc, "IgnoreNoTextAndHud", rapidjson::Value(false));
        SetMember(doc, "Saved Images", Text(""));
        getConfig().Write();

        auto flow = Object::FindObjectOfType<UI::ImageFactoryFlowCoordinator*>();
        if (flow) flow->imageEditingViewController->ClearList();
    }

    custom_types::Helpers::Coroutine LoadImages() {
        GameObject* obj = GameObject::New_ctor("IFImages");
        Object::DontDestroyOnLoad(obj);

        for (auto const& fileName : Utils::Split(SavedImages(), '/')) {
            auto& doc = getConfig().config;
            if (fileName.empty() || !doc.HasMember(fileName.c_str())) continue;

            rapidjson::Value& value = doc[fileName.c_str()];
            IFImage* image = obj->AddComponent<IFImage*>();
            image->internalName = fileName;
            image->path = value["path"].GetString();

            // remove images whose file no longer exists
            if (!std::filesystem::exists(image->path)) {
                Delete(image, false);
                continue;
            }

            if (!Utils::IsGif(image->path)) image->sprite = BSML::Lite::FileToSprite(image->path);
            image->x = value["x"].GetFloat();
            image->y = value["y"].GetFloat();
            image->z = value["z"].GetFloat();
            image->angleX = value["angleX"].GetFloat();
            image->angleY = value["angleY"].GetFloat();
            image->angleZ = value["angleZ"].GetFloat();
            image->scaleX = value["scaleX"].GetFloat();
            image->scaleY = value["scaleY"].GetFloat();
            image->width = value["width"].GetFloat();
            image->height = value["height"].GetFloat();
            image->name = value["name"].GetString();
            image->presentationoption = value["presentationOption"].GetString();
            image->enabled = value["enabled"].GetBool();
            image->extraData = new std::unordered_map<std::string, std::string>();

            for (auto const& pair : Utils::Split(value["extraData"].GetString(), '/')) {
                auto parts = Utils::Split(pair, ';');
                if (parts.size() > 1) image->SetExtraData(parts[0], parts[1]);
            }

            image->fileName = Utils::FileName(image->path);
            Presenters::Parse(image, image->presentationoption);

            image->Create();
            image->Refresh(false);
            image->Despawn();
            image->SetImage();

            co_yield Wait(0.05f);
        }

        Presenters::SpawnInMenu();
        PaperLogger.info("DONE LOADING");
    }
}
