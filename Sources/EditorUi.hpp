#pragma once
#include "CameraController.hpp"
#include "FileDialog.hpp"
#include "Gizmos.hpp"
#include "Maths/Ray.hpp"
#include "imgui.h"
#include <Engine.hpp>
#include <Renderer/DebugRenderer.hpp>

enum class EditableValueType
{
    None = 0,
    String,
    Float,
    Int,
    UInt,
    Vec2,
    Vec3,
    Vec4,
    IVec2,
    IVec3,
    IVec4,
    UVec2,
    UVec3,
    UVec4,
};

struct EditableValue
{
    union {
        std::string *str;
        float *floatValue;
        int *intValue;
        uint32_t *uintValue;
    };

    EditableValue() : label(""), str(nullptr), type(EditableValueType::None) {}
    EditableValue(std::string_view label, std::string &str) : label(label), str(&str), type(EditableValueType::String) {}
    EditableValue(std::string_view label, float &value) : label(label), floatValue(&value), type(EditableValueType::Float) {}
    EditableValue(std::string_view label, int &value) : label(label), intValue(&value), type(EditableValueType::Int) {}
    EditableValue(std::string_view label, uint32_t &value) : label(label), uintValue(&value), type(EditableValueType::UInt) {}
    EditableValue(std::string_view label, glm::vec2 &value) : label(label), floatValue(&value.x), type(EditableValueType::Vec2) {}
    EditableValue(std::string_view label, glm::vec3 &value) : label(label), floatValue(&value.x), type(EditableValueType::Vec3) {}
    EditableValue(std::string_view label, glm::vec4 &value) : label(label), floatValue(&value.x), type(EditableValueType::Vec4) {}
    EditableValue(std::string_view label, glm::ivec2 &value) : label(label), intValue(&value.x), type(EditableValueType::IVec2) {}
    EditableValue(std::string_view label, glm::ivec3 &value) : label(label), intValue(&value.x), type(EditableValueType::IVec3) {}
    EditableValue(std::string_view label, glm::ivec4 &value) : label(label), intValue(&value.x), type(EditableValueType::IVec4) {}
    EditableValue(std::string_view label, glm::uvec2 &value) : label(label), uintValue(&value.x), type(EditableValueType::UVec2) {}
    EditableValue(std::string_view label, glm::uvec3 &value) : label(label), uintValue(&value.x), type(EditableValueType::UVec3) {}
    EditableValue(std::string_view label, glm::uvec4 &value) : label(label), uintValue(&value.x), type(EditableValueType::UVec4) {}

    EditableValueType type;

    std::string label;
};

class EditorUI
{
public:
    void Initialize(const Window &window, const Surface &surface);

    void SetScene(Scene &scene);
    void OnRender(Camera &camera, CameraController &controller);
    void Terminate();
    void AddImages(const Image &image);

    void OnGameRender();

    void SetSelectedEntity(Entity entity);
    Entity GetSelectedEntity() const;
    void Present(const Surface &surface);
    const glm::vec2 &GetGameViewMousePos();

    template <typename T>
    void AddEditableValue(std::string_view label, T &type)
    {
        mEditableValues.try_emplace(label.data(), label, type);
    }
    float mTmin = -1;
    Ray ray;

private:
    glm::vec2 mGameViewMousePos;

    void MainMenuBar();

    std::shared_ptr<Gizmos> mGizmos;

    // Panels
    void EntityPanel();
    void PropertyPanel();
    void ValuePanel(Camera &camera);
    void GameViewPanel(Camera &camera, CameraController &controller);
    void StyleEditorPanel();

    void ImageImporterPanel();
    void ModelImporterPanel();

    // Component Editor
    void TransformController();
    void MeshRendererController();
    void LightController();
    void EntityMetadataController();
    void TextComponentController();

    void MaterialEditor();

    void SetColor(const ImGuiStyle &style);

    void Button(std::string_view label, const std::function<void()> &onClick);
    void MenuItem(std::string_view label, const std::function<void()> &callback);

    glm::vec3 DragFloat3(std::string_view name, const glm::vec3 &initialValue, float speed = 1.f);
    void DragFloat3(std::string_view name, glm::vec3 &value, float speed = 1.f);
    float DragFloat(std::string_view name, float initialValue, float speed = 1.f);
    glm::vec3 ColorEdit3(std::string_view name, const glm::vec3 &initialValue);

    void TextureSelector(std::string_view label, std::string &textureId);
    void FontSelector(std::string_view label, std::string &fontId);

    void ShaderImporter(bool &opened);

private:
    ImFont *mIconFont = nullptr;

    ImGuiStyle mButtonStyle;

    ImGuiStyle mEditingStyle;
    VkDescriptorSet mGameViewTexture;
    std::string mEntityName;
    Scene *mScene;
    Entity mSelectedEntity;

    bool mDisableCursor = false;

    FileDialog mFileDialog;

    std::vector<std::pair<VkImageView, glm::uvec2>> mViewImages;
    int mImageIndex = 0;

    ShaderPath mShaderPath;

    bool mEnableShaderImporter = false;
    bool mEnableImageImporter = false;
    bool mEnableModelImporter = false;
    bool mEnableMaterialEditor = false;

    std::unordered_map<std::string, EditableValue> mEditableValues;
};
