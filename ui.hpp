#pragma once

#include "mod.hpp"

#define DECLARE_DID_ACTIVATE(base) \
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &base::DidActivate, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling)

DECLARE_CLASS_CODEGEN(ImageFactory::UI, ImageFactoryViewController, HMUI::ViewController) {
    DECLARE_DID_ACTIVATE(HMUI::ViewController);
};

DECLARE_CLASS_CODEGEN(ImageFactory::UI, ImageCreationViewController, HMUI::ViewController) {
    DECLARE_DID_ACTIVATE(HMUI::ViewController);
    DECLARE_INSTANCE_FIELD(GlobalNamespace::LoadingControl*, loadingControl);

    private:
        custom_types::Helpers::Coroutine SetupListElements(UnityEngine::Transform* list);
};

DECLARE_CLASS_CODEGEN(ImageFactory::UI, ImageEditingViewController, HMUI::ViewController) {
    DECLARE_DID_ACTIVATE(HMUI::ViewController);
    DECLARE_INSTANCE_FIELD(GlobalNamespace::LoadingControl*, loadingControl);
    DECLARE_INSTANCE_FIELD(UnityEngine::GameObject*, container);

    public:
        std::vector<UnityEngine::GameObject*> elems;
        void CreateListElement(UnityEngine::Transform* list, IFImage* ifimage, std::string fileName);
        void Refresh(IFImage* image);
        void ClearList();

    private:
        custom_types::Helpers::Coroutine SetupListElements(UnityEngine::Transform* list);
};

DECLARE_CLASS_CODEGEN(ImageFactory::UI, ImageCreatorViewController, HMUI::ViewController) {
    DECLARE_DID_ACTIVATE(HMUI::ViewController);
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidDeactivate, &HMUI::ViewController::DidDeactivate, bool removedFromHierarchy, bool screenSystemEnabling);
    DECLARE_INSTANCE_FIELD(ImageFactory::IFImage*, image);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, text);

    public:
        bool hasSaved, editing;
        std::vector<UnityEngine::GameObject*> options;
        void Initialize(std::string path);
        void InitializeEditor(ImageFactory::IFImage* image, TMPro::TextMeshProUGUI* text);
        void ResetOptions(UnityEngine::Transform* parent);
};

DECLARE_CLASS_CODEGEN(ImageFactory::UI, ImageFactoryFlowCoordinator, HMUI::FlowCoordinator) {
    DECLARE_DID_ACTIVATE(HMUI::FlowCoordinator);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController* topViewController);
    DECLARE_INSTANCE_FIELD(ImageFactory::UI::ImageCreationViewController*, imageCreationViewController);
    DECLARE_INSTANCE_FIELD(ImageFactory::UI::ImageEditingViewController*, imageEditingViewController);
    DECLARE_INSTANCE_FIELD(ImageFactory::UI::ImageFactoryViewController*, imageFactoryViewController);

    public:
        void CreateImage(std::string path);
        void EditImage(ImageFactory::IFImage* image, TMPro::TextMeshProUGUI* text);
        void ResetViews();

    private:
        void OpenCreator(ImageCreatorViewController* viewController);
};
