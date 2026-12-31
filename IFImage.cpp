#include "mod.hpp"

#include <fstream>

DEFINE_TYPE(ImageFactory, IFImage);

using namespace UnityEngine;

namespace ImageFactory {
    void IFImage::Setup(Sprite* s, std::string p) {
        sprite = s;
        x = 0.0f;
        y = 3.0f;
        z = 5.0f;
        angleX = angleY = angleZ = 0.0f;
        scaleX = scaleY = 1.0f;
        enabled = true;
        name = Utils::FileName(p);
        fileName = name;
        path = p;
        presentationoption = "Everywhere";
        extraData = new std::unordered_map<std::string, std::string>();

        if (Utils::IsGif(p)) {
            // a GIF stores its size in bytes 6 to 9
            unsigned char header[10] = {};
            std::ifstream file(p, std::ios::binary);
            file.read(reinterpret_cast<char*>(header), sizeof(header));
            width = header[6] | (header[7] << 8);
            height = header[8] | (header[9] << 8);
        } else if (sprite) {
            width = sprite->get_textureRect().get_width();
            height = sprite->get_textureRect().get_height();
        }

        Create();
        Refresh(true);
        SetImage();
    }

    void IFImage::Create() {
        if (hasBeenCreated) return;

        Vector2 size = V2(scaleX * (width / 3), scaleY * (height / 3));
        auto floating = BSML::Lite::CreateFloatingScreen(size, {x, y, z}, {angleX, angleY, angleZ}, 0.0f, false, true, BSML::Side::Full);
        screen = floating->get_gameObject();
        image = BSML::Lite::CreateImage(screen->get_transform(), sprite, V2(x, y), size);
        Object::DontDestroyOnLoad(screen);

        screen->SetActive(false);
        hasBeenCreated = true;
    }

    void IFImage::Spawn() {
        if (!enabled || !screen || !Config::GetBool("Enabled")) return;
        screen->SetActive(true);
    }

    void IFImage::Despawn() {
        if (screen) screen->SetActive(false);
    }

    void IFImage::Refresh(bool handle) {
        if (!enabled) {
            Despawn();
            return;
        }
        if (!screen) return;

        Vector3 oldPosition = screen->get_transform()->get_localPosition();
        Vector3 oldRotation = screen->get_transform()->get_eulerAngles();
        Vector2 size = V2(scaleX * (width / 3), scaleY * (height / 3));

        BSML::FloatingScreen* floating = screen->GetComponent<BSML::FloatingScreen*>();
        floating->set_ScreenSize(size);
        floating->set_HandleSide(BSML::Side::Full);
        floating->set_ShowHandle(handle);

        screen->get_transform()->set_position(oldPosition);
        screen->get_transform()->set_eulerAngles(oldRotation);

        auto rect = image->get_rectTransform();
        rect->set_sizeDelta(size);
        rect->set_anchoredPosition(V2(x, y));

        screen->SetActive(true);
        image->get_gameObject()->SetActive(true);
    }

    void IFImage::Remove() {
        if (!hasBeenCreated) return;
        hasBeenCreated = false;
        if (screen) Object::Destroy(screen);
    }

    void IFImage::SetImage() {
        if (!image) return;
        if (Utils::IsGif(path)) BSML::Utilities::SetImage(image, "file://" + path);
        else image->set_sprite(sprite);
    }

    void IFImage::SetExtraData(std::string key, std::string value) {
        (*extraData)[key] = value;
    }

    std::string IFImage::GetExtraData(std::string key, std::string defaultValue) {
        auto found = extraData->find(key);
        return found != extraData->end() ? found->second : defaultValue;
    }
}
