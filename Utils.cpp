#include "mod.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

using namespace UnityEngine;

namespace ImageFactory::Utils {
    std::vector<std::string> Split(std::string const& s, char c) {
        std::vector<std::string> tokens;
        std::string token;
        std::stringstream stream(s);
        while (std::getline(stream, token, c)) tokens.push_back(token);
        return tokens;
    }

    std::vector<std::string> GetFiles(std::string const& path) {
        std::vector<std::string> files;
        std::error_code error;
        for (auto const& entry : std::filesystem::directory_iterator(path, error))
            if (entry.is_regular_file()) files.push_back(entry.path().string());
        return files;
    }

    std::string FileName(std::string const& path) {
        auto slash = path.find_last_of('/');
        return slash == std::string::npos ? path : path.substr(slash + 1);
    }

    bool IsGif(std::string const& path) {
        return path.ends_with(".gif");
    }

    // shows the first frame of a GIF without animating it
    void SetFirstFrame(HMUI::ImageView* image, std::string const& path) {
        std::ifstream file(path, std::ios::binary);
        std::vector<char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (bytes.empty()) return;

        ArrayW<uint8_t> data(static_cast<il2cpp_array_size_t>(bytes.size()));
        std::copy(bytes.begin(), bytes.end(), data.begin());

        SafePtrUnity<HMUI::ImageView> target(image);
        BSML::AnimationLoader::Process(BSML::AnimationLoader::AnimationType::GIF, data,
            [target](Texture2D* texture, ArrayW<Rect> uvs, ArrayW<float>) mutable {
                if (!target || !texture || !uvs || uvs.size() == 0) return;
                Rect uv = uvs[0];
                float w = texture->get_width(), h = texture->get_height();
                Rect pixels(uv.get_x() * w, uv.get_y() * h, uv.get_width() * w, uv.get_height() * h);
                target->set_sprite(Sprite::Create(texture, pixels, V2(0.5f, 0.5f), 100.0f));
            });
    }

    bool NoHud() {
        if (Config::GetBool("IgnoreNoTextAndHud")) return true;
        auto model = Object::FindObjectOfType<GlobalNamespace::PlayerDataModel*>();
        if (!model) return true;
        return !model->get_playerData()->get_playerSpecificSettings()->get_noTextsAndHuds();
    }
}
