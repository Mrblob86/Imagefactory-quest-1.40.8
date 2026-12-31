#include "ui.hpp"
#include "Sprites.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>

DEFINE_TYPE(ImageFactory::UI, ImageFactoryViewController);
DEFINE_TYPE(ImageFactory::UI, ImageCreationViewController);
DEFINE_TYPE(ImageFactory::UI, ImageEditingViewController);
DEFINE_TYPE(ImageFactory::UI, ImageCreatorViewController);
DEFINE_TYPE(ImageFactory::UI, ImageFactoryFlowCoordinator);

using namespace UnityEngine;
using namespace UnityEngine::UI;
using namespace HMUI;
using namespace BSML::Lite;

static std::string const IMAGE_FOLDER = "/sdcard/ModData/com.beatgames.beatsaber/Mods/ImageFactory/Images/";

static void SetPreferredSize(GameObject* object, float width, float height) {
    auto layout = GetOrAdd<LayoutElement*>(object);
    layout->set_preferredWidth(width);
    layout->set_preferredHeight(height);
}

static void SetFits(GameObject* object) {
    auto fitter = GetOrAdd<ContentSizeFitter*>(object);
    fitter->set_verticalFit(ContentSizeFitter::FitMode::PreferredSize);
    fitter->set_horizontalFit(ContentSizeFitter::FitMode::PreferredSize);
}

static void CenteredText(Button* button, std::string const& value) {
    CreateText(button->get_transform(), value)->set_alignment(TMPro::TextAlignmentOptions::Center);
}

static void CreateHeader(Transform* transform, std::string const& title) {
    GameObject* mainLayout = GameObject::New_ctor();
    RectTransform* parent = mainLayout->AddComponent<RectTransform*>();
    parent->SetParent(transform, false);
    parent->set_localPosition({38.0f, 0.0f, 0.0f});

    Color color(0.1f, 0.1f, 0.1f, 0.0f);

    VerticalLayoutGroup* vertical = CreateVerticalLayoutGroup(parent);
    vertical->get_rectTransform()->set_anchoredPosition(V2(40.0f, 35.0f));
    HorizontalLayoutGroup* horizontal = CreateHorizontalLayoutGroup(vertical->get_transform());
    SetPreferredSize(horizontal->get_gameObject(), 100, 10);

    BSML::Backgroundable* background = horizontal->get_gameObject()->AddComponent<BSML::Backgroundable*>();
    background->ApplyBackground("round-rect-panel");
    background->ApplyAlpha(color.a);

    ImageView* imageView = background->get_gameObject()->GetComponentInChildren<ImageView*>();
    imageView->_gradient = true;
    imageView->_gradientDirection = ImageView::GradientDirection::Horizontal;
    imageView->set_color(Color(1, 1, 1, 1));
    imageView->set_color0(color);
    imageView->set_color1(color);
    imageView->_curvedCanvasSettingsHelper->Reset();

    HMUI::CurvedTextMeshPro* text = CreateText(horizontal->get_transform(), title);
    text->set_fontSize(text->get_fontSize() * 1.5f);
    text->set_alignment(TMPro::TextAlignmentOptions::Center);
}

static GlobalNamespace::LoadingControl* CreateLoadingControl(Transform* parent) {
    auto existing = Resources::FindObjectsOfTypeAll<GlobalNamespace::LoadingControl*>();
    if (!existing || existing.size() == 0) return nullptr;

    GameObject* original = existing[0]->get_gameObject();
    GameObject* copy = Object::Instantiate<GameObject*>(original, parent);
    GlobalNamespace::LoadingControl* control = copy->GetComponent<GlobalNamespace::LoadingControl*>();
    copy->SetActive(true);
    control->set_enabled(true);

    control->_refreshText->set_text("Loading Images...");
    control->_loadingText->set_text("Loading Images...");
    control->ShowLoading("Loading Images...");
    return control;
}

static GameObject* CreateList(Transform* transform) {
    auto listBar = CreateHorizontalLayoutGroup(transform);
    SetPreferredSize(listBar->get_gameObject(), 20, 60);
    return CreateScrollableSettingsContainer(listBar->get_transform());
}

static void CreateInfoModal(UnityEngine::Sprite* sprite, std::string const& description, Transform* parent,
                            std::string const& name, std::string const& buttonText, std::string const& url) {
    BSML::ModalView* modal = CreateModal(parent, V2(90.0f, 50.0f), nullptr, true);
    CreateScrollableModalContainer(modal);
    modal->Show();

    CreateImage(modal->get_transform(), sprite, V2(-38.0f, 19.0f), V2(name == "Help and FAQ" ? 6.0f : 9.0f, 9.0f));
    CreateUIButton(modal->get_transform(), "DISMISS", V2(-22.0f, -19.0f), V2(40.0f, 8.0f), [modal]() { modal->Hide(); });
    CreateUIButton(modal->get_transform(), buttonText, V2(22.0f, -19.0f), V2(40.0f, 8.0f), [url]() { Application::OpenURL(url); });
    CreateImage(modal->get_transform(), Base64ToSprite(Pixel), V2(0.0f, 13.0f), V2(85.0f, 0.8f));
    CreateText(modal->get_transform(), name, TMPro::FontStyles::Italic, V2(-32.0f, 25.0f))->set_fontSize(10.0f);
    CreateText(modal->get_transform(), description, TMPro::FontStyles::Italic, V2(-42.0f, 10.0f));
}

namespace ImageFactory::UI {
    // ---------- main page ----------
    void ImageFactoryViewController::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
        if (!firstActivation) return;
        get_gameObject()->AddComponent<Touchable*>();

        Transform* root = get_transform();
        UnityEngine::Sprite* logo = Base64ToSprite(Logo);
        UnityEngine::Sprite* optimus = Base64ToSprite(Optimus);
        UnityEngine::Sprite* bandoot = Base64ToSprite(Bandoot);
        UnityEngine::Sprite* github = Base64ToSprite(Github);
        UnityEngine::Sprite* help = Base64ToSprite(Help);

        CreateImage(root, logo, V2(0.0f, 0.0f), V2(58.0f, 58.0f));

        auto button = [root](UnityEngine::Sprite* sprite, float x, float y, std::string const& hint, std::function<void()> onClick) {
            auto clickable = CreateClickableImage(root, sprite, onClick, V2(x, y), V2(18.0f, 18.0f));
            clickable->set_preserveAspect(true);
            AddHoverHint(clickable->get_gameObject().ptr(), hint);
        };

        button(Base64ToSprite(Settings), -35.0f, 20.0f, "Global Mod Settings", [root]() {
            BSML::ModalView* modal = CreateModal(root, V2(76.0f, 28.0f), nullptr, true);
            GameObject* list = CreateScrollableModalContainer(modal);

            CreateToggle(list->get_transform(), "Enabled", Config::GetBool("Enabled"), [](bool b) {
                Config::SetBool("Enabled", b);
                if (b) Presenters::SpawnInMenu();
                else Presenters::DespawnAll();
            });
            CreateToggle(list->get_transform(), "Animate Images", Config::GetBool("AnimateImages"),
                [](bool b) { Config::SetBool("AnimateImages", b); });
            CreateToggle(list->get_transform(), "Ignore No Text and HUDs", Config::GetBool("IgnoreNoTextAndHud"),
                [](bool b) { Config::SetBool("IgnoreNoTextAndHud", b); });

            modal->Show();
        });

        button(Base64ToSprite(Reset), -35.0f, 0.0f, "Reset All Config Data", []() { Config::Reset(); });

        button(help, -35.0f, -20.0f, "Help and Tutorial", [help, root]() {
            CreateInfoModal(help, "ImageFactory allows you to place custom images throughout your\ngame. Everything has been designed to be easy for the user to "
                "use\nand customize. To learn more about how to use this mod, you can\nwatch this for how to use it.",
                root, "Help and FAQ", "Youtube Link", "https://www.youtube.com/watch?v=biKDA6Fm5lI");
        });

        button(optimus, 35.0f, -20.0f, "The mod creator!", [optimus, root]() {
            CreateInfoModal(optimus, "sum random guy named optimus ported this mod to quest", root,
                "Optimus", "Github Link", "https://github.com/OptimusChen");
        });

        button(bandoot, 35.0f, 0.0f, "The mod commissioner!", [bandoot, root]() {
            CreateInfoModal(bandoot, "Bandoot commissioned for the original PC ImageFactory mod to\nbe made, go check him out!", root,
                "Bandoot", "Twitch Link", "https://www.twitch.tv/bandoot");
        });

        button(github, 35.0f, 20.0f, "View the Github Page!", [github, root]() {
            CreateInfoModal(github, "ImageFactory is open source! You can view it on GitHub. Have a\nbug report or a feature request? Submit an issue on GitHub.",
                root, "Github", "Github Link", "https://github.com/OptimusChen/ImageFactory-Quest");
        });
    }

    // ---------- new image list ----------
    void ImageCreationViewController::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
        if (!firstActivation) return;
        get_gameObject()->AddComponent<Touchable*>();
        CreateHeader(CreateHorizontalLayoutGroup(get_transform())->get_transform(), "New Image");
        GameObject* container = CreateList(get_transform());
        StartRoutine(SetupListElements(container->get_transform()));
    }

    custom_types::Helpers::Coroutine ImageCreationViewController::SetupListElements(Transform* list) {
        std::vector<std::string> images = Utils::GetFiles(IMAGE_FOLDER);
        loadingControl = CreateLoadingControl(get_transform());
        list->get_gameObject()->SetActive(false);

        for (std::size_t i = 0; i < images.size(); i++) {
            auto start = std::chrono::steady_clock::now();
            std::string image = images[i];

            HorizontalLayoutGroup* bar = CreateHorizontalLayoutGroup(list);
            bar->set_childControlWidth(false);
            LayoutElement* barElement = GetOrAdd<LayoutElement*>(bar->get_gameObject());
            barElement->set_minHeight(10.0f);
            barElement->set_minWidth(20.0f);

            UnityEngine::Sprite* sprite = Utils::IsGif(image) ? nullptr : FileToSprite(image);
            if (sprite) Object::DontDestroyOnLoad(sprite);

            HMUI::ImageView* img = CreateImage(barElement->get_transform(), sprite, V2(2.0f, 0.0f), V2(10.0f, 2.0f));
            SetPreferredSize(img->get_gameObject(), 10.0f, 2.0f);

            if (Utils::IsGif(image)) {
                Utils::SetFirstFrame(img, image);
                co_yield Wait(0.5f);
            }

            std::error_code error;
            long fileSize = static_cast<long>(std::filesystem::file_size(image, error));
            long loadTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

            CreateText(barElement->get_transform(), Utils::FileName(image), TMPro::FontStyles::Italic);
            barElement->set_minWidth(1.0f);

            Button* button = CreateUIButton(barElement->get_transform(), "", V2(0.0f, 0.0f), V2(10.0f, 10.0f),
                [this, img, image, fileSize, loadTime]() {
                    BSML::ModalView* modal = CreateModal(get_transform(), V2(70.0f, 50.0f), nullptr, true);
                    CreateScrollableModalContainer(modal);

                    UnityEngine::Sprite* shown = img->get_sprite();
                    HMUI::ImageView* preview = CreateImage(modal->get_transform(), shown, V2(-18.0f, 8.0f), V2(30.0f, 30.0f));

                    auto info = [modal](std::string const& value, float y) {
                        CreateText(modal->get_transform(), value, V2(30.0f, y))->set_fontSize(5.0f);
                    };
                    info(Utils::IsGif(image) ? "Animated: Yes" : "Animated: No", 17.0f);
                    if (shown) {
                        info("Width: " + std::to_string(static_cast<int>(std::ceil(shown->get_textureRect().get_width()))) + "px", 11.0f);
                        info("Height: " + std::to_string(static_cast<int>(std::ceil(shown->get_textureRect().get_height()))) + "px", 5.0f);
                    }

                    long divisor = fileSize > 1000000 ? 1000000 : (fileSize > 1000 ? 1000 : 1);
                    std::string unit = fileSize > 1000000 ? "MB" : (fileSize > 1000 ? "KB" : "bytes");
                    info("File Size: " + std::to_string(fileSize / divisor) + " " + unit, -1.0f);
                    info("Load Time: " + std::to_string(loadTime) + " ms", -7.0f);

                    Button* create = CreateUIButton(modal->get_transform(), "CREATE", V2(14.0f, -17.0f), V2(30.0f, 10.0f), [image]() {
                        auto flow = Object::FindObjectOfType<ImageFactoryFlowCoordinator*>();
                        if (flow) flow->CreateImage(image);
                    });
                    CreateUIButton(modal->get_transform(), "CANCEL", V2(-18.0f, -17.0f), V2(30.0f, 10.0f), [modal]() { modal->Hide(); });

                    if (Utils::IsGif(image)) {
                        create->set_interactable(false);
                        BSML::Utilities::SetImage(preview, "file://" + image, false, BSML::Utilities::ScaleOptions(),
                            [create]() { create->set_interactable(true); });
                    }

                    modal->Show();
                });
            CenteredText(button, "+");

            co_yield Wait(0.1f);
            if (loadingControl)
                loadingControl->_loadingText->set_text("Loading Images... (" + std::to_string(i + 1) + "/" + std::to_string(images.size()) + ")");
        }

        co_yield Wait(0.5f);
        list->get_gameObject()->SetActive(true);

        if (!loadingControl) co_return;
        if (images.empty()) {
            loadingControl->_refreshText->get_gameObject()->SetActive(true);
            loadingControl->ShowText("No images found in folder!\n/sdCard/ModData/com.beatgames/Mods/ImageFactory/Images/", true);
        } else {
            loadingControl->Hide();
        }
    }

    // ---------- saved image list ----------
    void ImageEditingViewController::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
        if (!firstActivation) {
            if (loadingControl) loadingControl->get_gameObject()->SetActive(false);
            return;
        }
        get_gameObject()->AddComponent<Touchable*>();
        CreateHeader(CreateHorizontalLayoutGroup(get_transform())->get_transform(), "New Image");
        container = CreateList(get_transform());
        StartRoutine(SetupListElements(container->get_transform()));
    }

    custom_types::Helpers::Coroutine ImageEditingViewController::SetupListElements(Transform* list) {
        loadingControl = CreateLoadingControl(get_transform());
        list->get_gameObject()->SetActive(false);

        auto split = Utils::Split(Config::SavedImages(), '/');
        for (std::size_t i = 0; i < split.size(); i++) {
            if (!split[i].empty()) CreateListElement(list, nullptr, split[i]);
            if (loadingControl)
                loadingControl->_loadingText->set_text("Loading Images... (" + std::to_string(i) + "/" + std::to_string(split.size() - 1) + ")");
            co_yield Wait(0.4f);
        }

        co_yield Wait(0.15f);

        if (loadingControl) {
            if (elems.empty()) {
                loadingControl->_refreshText->get_gameObject()->SetActive(true);
                loadingControl->ShowText("No Images Found in Config!", false);
            } else {
                loadingControl->Hide();
            }
        }
        list->get_gameObject()->SetActive(true);
    }

    void ImageEditingViewController::Refresh(IFImage* image) {
        CreateListElement(container->get_transform(), image, image->internalName);
    }

    void ImageEditingViewController::CreateListElement(Transform* list, IFImage* ifimage, std::string fileName) {
        std::string path, name;
        bool enabled;

        if (ifimage) {
            path = ifimage->path;
            enabled = ifimage->enabled;
            name = ifimage->name;
        } else {
            auto& doc = getConfig().config;
            if (!doc.HasMember(fileName.c_str())) return;
            auto& value = doc[fileName.c_str()];
            path = value["path"].GetString();
            name = value["name"].GetString();
            enabled = value["enabled"].GetBool();
        }

        HorizontalLayoutGroup* bar = CreateHorizontalLayoutGroup(list);
        bar->set_childControlWidth(false);
        LayoutElement* barElement = GetOrAdd<LayoutElement*>(bar->get_gameObject());
        barElement->set_minHeight(10.0f);
        barElement->set_minWidth(20.0f);

        UnityEngine::Sprite* sprite = Utils::IsGif(path) ? nullptr : FileToSprite(path);
        HMUI::ImageView* image = CreateImage(barElement->get_transform(), sprite, V2(2.0f, 0.0f), V2(10.0f, 2.0f));
        SetPreferredSize(image->get_gameObject(), 10.0f, 2.0f);
        if (Utils::IsGif(path)) Utils::SetFirstFrame(image, path);

        HMUI::CurvedTextMeshPro* text = CreateText(barElement->get_transform(), name, TMPro::FontStyles::Italic);
        text->set_color(enabled ? Color(0, 1, 0, 1) : Color(1, 0, 0, 1));

        barElement->set_minWidth(1.0f);
        barElement->set_minHeight(1.0f);

        GameObject* row = bar->get_gameObject();

        Button* deleteButton = CreateUIButton(barElement->get_transform(), "", V2(0.0f, 0.0f), V2(12.0f, 9.0f), [row, fileName]() {
            for (auto const& [saved, option] : Presenters::MAP) {
                if (saved->internalName == fileName) {
                    Config::Delete(saved, true);
                    row->SetActive(false);
                    break;
                }
            }
        });
        HMUI::CurvedTextMeshPro* deleteText = CreateText(deleteButton->get_transform(), "X");
        deleteText->set_alignment(TMPro::TextAlignmentOptions::Center);
        deleteText->set_color(Color(1, 0, 0, 1));

        Button* editButton = CreateUIButton(barElement->get_transform(), "", V2(0.0f, 0.0f), V2(12.0f, 9.0f), [text, fileName]() {
            for (auto const& [saved, option] : Presenters::MAP) {
                if (saved->internalName == fileName) {
                    auto flow = Object::FindObjectOfType<ImageFactoryFlowCoordinator*>();
                    if (flow) flow->EditImage(saved, text);
                    break;
                }
            }
        });
        CenteredText(editButton, "<-");

        row->SetActive(true);
        elems.push_back(row);
    }

    void ImageEditingViewController::ClearList() {
        for (auto row : elems) row->SetActive(false);
    }

    // ---------- create / edit page ----------
    void ImageCreatorViewController::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
        if (!firstActivation || !image) return;
        get_gameObject()->AddComponent<Touchable*>();

        if (editing) image->Spawn();
        image->Refresh(true);

        VerticalLayoutGroup* vertical = CreateVerticalLayoutGroup(get_transform());
        SetFits(vertical->get_gameObject());

        HorizontalLayoutGroup* horizontal = CreateHorizontalLayoutGroup(vertical->get_transform());
        SetFits(horizontal->get_gameObject());
        SetPreferredSize(horizontal->get_gameObject(), 90, 8);

        CreateStringSetting(horizontal->get_transform(), "Name", image->name,
            [this](StringW s) { image->name = static_cast<std::string>(s); });

        VerticalLayoutGroup* settings = CreateVerticalLayoutGroup(vertical->get_transform());
        SetFits(settings->get_gameObject());

        CreateToggle(settings->get_transform(), "Enabled", image->enabled, [this](bool b) {
            image->enabled = b;
            image->Refresh(true);
        });
        CreateIncrementSetting(settings->get_transform(), "Scale X", 2, 0.1f, image->scaleX, [this](float f) {
            image->scaleX = f;
            image->Refresh(true);
        });
        CreateIncrementSetting(settings->get_transform(), "Scale Y", 2, 0.1f, image->scaleY, [this](float f) {
            image->scaleY = f;
            image->Refresh(true);
        });

        VerticalLayoutGroup* optionsLayout = CreateVerticalLayoutGroup(vertical->get_transform());
        optionsLayout->set_padding(RectOffset::New_ctor(-2, -20, -2, -2));
        optionsLayout->set_childAlignment(TextAnchor::MiddleCenter);
        SetFits(optionsLayout->get_gameObject());
        SetPreferredSize(optionsLayout->get_gameObject(), 90, 34);

        BSML::Backgroundable* background = optionsLayout->get_gameObject()->AddComponent<BSML::Backgroundable*>();
        background->ApplyBackground("round-rect-panel");
        background->ApplyAlpha(0.8f);

        VerticalLayoutGroup* list = CreateVerticalLayoutGroup(get_transform());
        list->get_rectTransform()->set_anchoredPosition(V2(0.0f, -20.0f));
        list->set_spacing(2.0f);
        list->set_childForceExpandHeight(false);
        SetFits(list->get_gameObject());
        SetPreferredSize(list->get_gameObject(), 85, 40);

        Transform* listTransform = list->get_transform();
        std::vector<std::string_view> names(Presenters::ALL.begin(), Presenters::ALL.end());
        CreateDropdown(listTransform, "Presentation Options", image->presentationoption, std::span<std::string_view>(names),
            [this, listTransform](StringW s) {
                image->presentationoption = static_cast<std::string>(s);
                ResetOptions(listTransform);
            });
        options = Presenters::GetUIElements(listTransform, image);

        auto found = Object::FindObjectOfType<ImageFactoryFlowCoordinator*>();
        if (!found) return;
        ImageFactoryFlowCoordinator* flow = found.ptr();

        Button* cancel = CreateUIButton(get_transform(), "", V2(-22.0f, -38.0f), V2(40.0f, 8.0f), [flow]() { flow->ResetViews(); });
        CenteredText(cancel, "CANCEL");

        Button* save = CreateUIButton(get_transform(), "", V2(22.0f, -38.0f), V2(40.0f, 8.0f), [this, flow]() {
            Transform* transform = image->screen->get_transform();
            Vector3 position = transform->get_localPosition();
            Vector3 angles = transform->get_rotation().get_eulerAngles();

            image->x = position.x;
            image->y = position.y;
            image->z = position.z;
            image->angleX = angles.x;
            image->angleY = angles.y;
            image->angleZ = angles.z;

            if (editing) Config::Update(image);
            else Config::Add(image);

            Presenters::Parse(image, image->presentationoption);
            hasSaved = true;

            image->Refresh(false);
            image->Despawn();

            if (!editing) flow->imageEditingViewController->Refresh(image);

            if (text) {
                text->set_text(image->name);
                text->set_color(image->enabled ? Color(0, 1, 0, 1) : Color(1, 0, 0, 1));
            }

            flow->ResetViews();
        });
        CenteredText(save, "SAVE");
    }

    void ImageCreatorViewController::DidDeactivate(bool removedFromHierarchy, bool screenSystemEnabling) {
        if (image) {
            if (editing) {
                image->Despawn();
                image->Refresh(false);
                image->Despawn();
                image->Spawn();
                Presenters::Parse(image, image->presentationoption);
                hasSaved = true;
            }

            if (!hasSaved) {
                Presenters::ClearInfo(image);
                image->Remove();
                Object::Destroy(image);
                image = nullptr;
            }
        }

        Presenters::SpawnInMenu();
    }

    void ImageCreatorViewController::ResetOptions(Transform* list) {
        for (auto option : options) Object::Destroy(option);
        options = Presenters::GetUIElements(list, image);
    }

    void ImageCreatorViewController::Initialize(std::string path) {
        GameObject* object = GameObject::New_ctor(StringW(path));
        Object::DontDestroyOnLoad(object);
        image = object->AddComponent<IFImage*>();
        image->Setup(Utils::IsGif(path) ? nullptr : FileToSprite(path), path);

        editing = false;
        hasSaved = false;
    }

    void ImageCreatorViewController::InitializeEditor(IFImage* existing, TMPro::TextMeshProUGUI* label) {
        image = existing;
        text = label;
        image->Spawn();
        editing = true;
        hasSaved = false;
    }

    // ---------- menu ----------
    void ImageFactoryFlowCoordinator::DidActivate(bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
        if (!firstActivation) return;
        SetTitle("IMAGEFACTORY", ViewController::AnimationType::In);
        set_showBackButton(true);

        imageCreationViewController = BSML::Helpers::CreateViewController<ImageCreationViewController*>();
        imageEditingViewController = BSML::Helpers::CreateViewController<ImageEditingViewController*>();
        imageFactoryViewController = BSML::Helpers::CreateViewController<ImageFactoryViewController*>();

        ProvideInitialViewControllers(imageFactoryViewController, imageCreationViewController, imageEditingViewController, nullptr, nullptr);
    }

    void ImageFactoryFlowCoordinator::OpenCreator(ImageCreatorViewController* viewController) {
        Presenters::DespawnAll();
        SetLeftScreenViewController(BSML::Helpers::CreateViewController<HMUI::ViewController*>(), ViewController::AnimationType::In);
        SetRightScreenViewController(BSML::Helpers::CreateViewController<HMUI::ViewController*>(), ViewController::AnimationType::In);
        ReplaceTopViewController(viewController, this, this, nullptr, ViewController::AnimationType::In, ViewController::AnimationDirection::Horizontal);
    }

    void ImageFactoryFlowCoordinator::CreateImage(std::string path) {
        auto viewController = BSML::Helpers::CreateViewController<ImageCreatorViewController*>();
        viewController->Initialize(path);
        OpenCreator(viewController);
    }

    void ImageFactoryFlowCoordinator::EditImage(IFImage* image, TMPro::TextMeshProUGUI* text) {
        auto viewController = BSML::Helpers::CreateViewController<ImageCreatorViewController*>();
        viewController->InitializeEditor(image, text);
        OpenCreator(viewController);
    }

    void ImageFactoryFlowCoordinator::ResetViews() {
        ReplaceTopViewController(imageFactoryViewController, this, this, nullptr, ViewController::AnimationType::In, ViewController::AnimationDirection::Horizontal);
        SetLeftScreenViewController(imageCreationViewController, ViewController::AnimationType::In);
        SetRightScreenViewController(imageEditingViewController, ViewController::AnimationType::In);
    }

    void ImageFactoryFlowCoordinator::BackButtonWasPressed(ViewController* topViewController) {
        _parentFlowCoordinator->DismissFlowCoordinator(this, ViewController::AnimationDirection::Horizontal, nullptr, false);
    }
}
