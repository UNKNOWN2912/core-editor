#include "EditorUi.hpp"
#include "EntityComponentSystem/Component.hpp"
#include "Maths/Ray.hpp"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"
#include "misc/cpp/imgui_stdlib.h"
#include <filesystem>

const char *const imguiColorName[] =
    {
        "Text",
        "TextDisabled",
        "Window Background",
        "Child Background",
        "Popup Background",
        "Border",
        "BorderShadow",
        "Frame Background ",
        "Frame Background Hovered",
        "Frame Background Active",
        "Title Background ",
        "Title Background Active",
        "Title Background Collapsed",
        "MenuBar Background ",
        "Scrollbar Background ",
        "Scrollbar Grab ",
        "Scrollbar Grab Hovered",
        "Scrollbar Grab Active",
        "CheckMark",
        "CheckboxSelected Background ",
        "Slider Grab ",
        "Slider Grab Active",
        "Button",
        "Button Hovered",
        "Button Active",
        "Header",
        "Header Hovered",
        "Header Active",
        "Separator",
        "Separator Hovered",
        "Separator Active",
        "Resize Grip",
        "Resize Grip Hovered",
        "Resize Grip Active",
        "Input Text Cursor",
        "Tab Hovered",
        "Tab",
        "Tab Selected",
        "Tab Selected Overline",
        "Tab Dimmed",
        "Tab Dimmed Selected",
        "Tab Dimmed Selected Overline",
        "Docking Preview",
        "Docking Empty Background ",
        "Plot Lines",
        "Plot Lines Hovered",
        "Plot Histogram",
        "Plot Histogram Hovered",
        "Table Header Background ",
        "Table BorderStrong",
        "Table BorderLight",
        "Table Row Background ",
        "Table Row Background Alt",
        "Text Link",
        "Text Selected Background ",
        "Tree Lines",
        "Drag Drop Target",
        "Drag Drop Target Background ",
        "Unsaved Marker",
        "Nav Cursor",
        "Nav Windowing Highlight",
        "Nav Windowing Dim Background ",
        "Modal Window Dim Background ",
};

void EditorUI::Initialize(const Window &window, const Surface &surface)
{
    Renderer &renderer = Application::GetInstance()->GetRenderer();

    const Image &sceneImage = renderer.mSceneResolveAttachment;
    VkDescriptorPool descriptorPool = CreateDescriptorPool({
                                                               {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE},
                                                               {VK_DESCRIPTOR_TYPE_SAMPLER, IMGUI_IMPL_VULKAN_MINIMUM_SAMPLER_POOL_SIZE},
                                                           },
                                                           IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE + IMGUI_IMPL_VULKAN_MINIMUM_SAMPLER_POOL_SIZE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    if (std::filesystem::exists("style.bin"))
    {
        FILE *fp = fopen("style.bin", "rb");
        fread(mEditingStyle.Colors, sizeof(mEditingStyle.Colors), 1, fp);
        fclose(fp);

        mEditingStyle.FrameBorderSize = 1.f;
    }

    ImGui_ImplGlfw_InitForVulkan(window.GetNativeWindow(), true);
    ImGui_ImplVulkan_InitInfo initInfo =
        {
            .Instance = GraphicsContext::GetCurrentContext().GetInstance(),
            .PhysicalDevice = GraphicsContext::GetCurrentContext().GetPhysicalDevice(),
            .Device = GraphicsContext::GetCurrentContext().GetDevice(),
            .QueueFamily = GraphicsContext::GetCurrentContext().GetQueueIndices().graphics,
            .Queue = GraphicsContext::GetCurrentContext().GetQueues().graphics,
            .DescriptorPool = descriptorPool,
            .MinImageCount = surface.GetSwapchain().GetImageCount(),
            .ImageCount = surface.GetSwapchain().GetImageCount(),
            .PipelineInfoMain =
                {
                    .RenderPass = renderer.GetPresentRenderPass().GetHandle(),
                    .Subpass = 0,
                    .MSAASamples = VK_SAMPLE_COUNT_1_BIT,
                },
    };

    ImGui_ImplVulkan_Init(&initInfo);

    static const ImWchar range[] = {127, 255, 0};
    ImGuiIO &io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("./Fonts/GoogleSans-Regular+Icon.ttf", 20.0f);

    mGameViewTexture = ImGui_ImplVulkan_AddTexture(sceneImage.GetImageView().GetHandle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    mViewImages.emplace_back(sceneImage.GetImageView().GetHandle(), sceneImage.GetSize());
}

glm::vec3 EditorUI::DragFloat3(std::string_view name, const glm::vec3 &initialValue, float speed)
{
    glm::vec3 v = initialValue;
    ImGui::DragFloat3(name.data(), &v.x, speed);
    return v;
}

void EditorUI::DragFloat3(std::string_view name, glm::vec3 &value, float speed)
{
    ImGui::DragFloat3(name.data(), &value.x, speed);
}

float EditorUI::DragFloat(std::string_view name, float initialValue, float speed)
{
    float v = initialValue;
    ImGui::DragFloat(name.data(), &v, speed);
    return v;
}

glm::vec3 EditorUI::ColorEdit3(std::string_view name, const glm::vec3 &initialValue)
{
    glm::vec3 v = initialValue;
    ImGui::ColorEdit3(name.data(), &v.x);
    return v;
}

void EditorUI::TextureSelector(std::string_view label, std::string &textureId)
{
    ImGui::PushID(label.data());
    std::string textureName = "";
    if (mScene->GetResourceManager().GetTextureManager().HasTexture(textureId))
    {
        textureName = mScene->GetResourceManager().GetTextureManager().GetTexture(textureId).GetName();
    }

    if (ImGui::Button("Clear"))
    {
        textureId = "";
    }
    ImGui::SameLine();
    if (!ImGui::BeginCombo(label.data(), textureName.c_str()))
    {
        ImGui::PopID();
        return;
    }

    for (const auto &[id, texture] : mScene->GetResourceManager().GetTextureManager().GetMap())
    {
        if (ImGui::Selectable(id.data(), id == textureId))
        {
            textureId = id;
        }
    }

    ImGui::EndCombo();
    ImGui::PopID();
}

void EditorUI::FontSelector(std::string_view label, std::string &fontId)
{
    std::string fontName = "None";
    if (mScene->GetResourceManager().GetFontManager().HasFont(fontId))
    {
        fontName = mScene->GetResourceManager().GetFontManager().GetFont(fontId).GetFileName();
    }

    if (!ImGui::BeginCombo(label.data(), fontName.c_str()))
    {
        return;
    }

    for (const auto &[id, font] : mScene->GetResourceManager().GetFontManager().GetMap())
    {
        if (ImGui::Selectable(font.GetFileName().c_str(), id == fontId))
        {
            fontId = id;
        }
    }

    ImGui::EndCombo();
}

void EditorUI::ShaderImporter(bool &opened)
{
    if (!opened)
        return;

    Renderer &renderer = Application::GetInstance()->GetRenderer();

    ImGui::Begin("Shader importer", &opened);
    ImGui::InputText("Identifier", &mShaderPath.id);

    ImGui::PushID("vertex");

    Button("...", [&] {
        ImGui::GetStateStorage()->SetBool(ImGui::GetID("openVertexPath"), true);
    });

    if (ImGui::GetStateStorage()->GetBool(ImGui::GetID("openVertexPath")))
    {
        if (mFileDialog.OpenFile("Vertex Path", ".", mShaderPath.vertexPath, nullptr, {.iconFont = mIconFont}))
        {
            ImGui::GetStateStorage()->SetBool(ImGui::GetID("openVertexPath"), false);
        }
    }

    ImGui::SameLine();
    ImGui::InputText("vertex", &mShaderPath.vertexPath);
    ImGui::PopID();

    ImGui::PushID("fragment");

    Button("...", [&] {
        ImGui::GetStateStorage()->SetBool(ImGui::GetID("openFragmentPath"), true);
    });

    if (ImGui::GetStateStorage()->GetBool(ImGui::GetID("openFragmentPath")))
    {
        if (mFileDialog.OpenFile("Fragment Path", ".", mShaderPath.fragmentPath, nullptr, {.iconFont = mIconFont}))
        {
            ImGui::GetStateStorage()->SetBool(ImGui::GetID("openFragmentPath"), false);
        }
    }

    ImGui::SameLine();
    ImGui::InputText("fragment", &mShaderPath.fragmentPath);
    ImGui::PopID();

    Button("Import", [&] {
        mScene->GetResourceManager().GetShaderManager().Load(mShaderPath.id, mShaderPath.vertexPath, mShaderPath.fragmentPath, renderer.GetSceneShaderConfig());
        mShaderPath = {};
    });
    ImGui::SameLine();
    Button("Cancel", [&] {
        opened = false;
        mShaderPath = {};
    });

    ImGui::End();
}

void EditorUI::SetScene(Scene &scene)
{
    mScene = &scene;
}
void EditorUI::OnRender(Camera &camera, CameraController &controller)
{
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::DockSpaceOverViewport();

    ImGui::ShowDemoWindow();

    MainMenuBar();
    StyleEditorPanel();
    ValuePanel(camera);
    GameViewPanel(camera, controller);
    PropertyPanel();
    EntityPanel();
    ModelImporterPanel();
    ImageImporterPanel();
    ShaderImporter(mEnableShaderImporter);
    MaterialEditor();

    ImGui::Render();
}
void EditorUI::Terminate()
{
}
void EditorUI::EntityPanel()
{
    ImGui::Begin("Entities");

    if (ImGui::Button("Create entity"))
    {
        ImGui::OpenPopup("CreateEntity");
    }

    if (ImGui::BeginPopup("CreateEntity"))
    {
        ImGui::InputText("Name", &mEntityName);
        if (ImGui::Button("Create"))
        {
            Entity entity = mScene->CreateEntity(mEntityName);
            entity.AddComponent<Transform>();
        }
        ImGui::EndPopup();
    }

    mScene->Each<EntityMetadata>([&](Entity entity, EntityMetadata &metadata) {
        if (ImGui::Selectable(metadata.name.c_str(), mSelectedEntity.GetId() == entity.GetId()))
        {
            mSelectedEntity = entity;
        }
    });

    ImGui::End();
}
void EditorUI::PropertyPanel()
{
    ImGui::Begin("Properties");

    if (mSelectedEntity.IsValid())
    {
        if (ImGui::Button("Add component"))
        {
            ImGui::OpenPopup("AddComponent");
        }

        if (ImGui::BeginPopup("AddComponent"))
        {
            if (ImGui::Button("Mesh Renderer"))
            {
                mSelectedEntity.AddComponent<MeshRendererComponent>();
            }
            if (ImGui::Button("Light"))
            {
                mSelectedEntity.AddComponent<Light>();
            }
            if (ImGui::Button("Text"))
            {
                mSelectedEntity.AddComponent<TextComponent>();
            }
            ImGui::EndPopup();
        }

        Button("Delete", [&] {
            mScene->DestroyEntity(mSelectedEntity);
        });

        TransformController();
        MeshRendererController();
        LightController();
        EntityMetadataController();
        TextComponentController();
    }

    ImGui::End();
}

FileDialog dialog;

void EditorUI::ValuePanel(Camera &camera)
{
    Renderer &renderer = Application::GetInstance()->GetRenderer();

    ImGui::Begin("Value editor");

    int in = (int)renderer.GetInputInt();
    ImGui::SliderInt("renderer mode", &in, 0, 4);
    renderer.SetInputInt(in);

    ImGui::Text("Fps: %d", Application::GetInstance()->GetFps());

    ImGui::SeparatorText("Camera");
    camera.SetPosition(DragFloat3("Position", camera.GetPosition(), 0.01f));
    camera.SetFront(DragFloat3("Front", camera.GetFront(), 0.01f));

    ImGui::SeparatorText("Mouse Input test");

    std::string stringButtonState[] =
        {
            "None",
            "Pressed",
            "Released",
            "Repeat",
    };

    std::string CursorMode[] =
        {
            "None",
            "Normal",
            "Disable",
            "Hidden"};

    const Mouse &mouse = Application::GetInstance()->GetMouse();

    ImGui::Text("Left: %s", stringButtonState[(uint32_t)mouse.mLeftState].c_str());
    ImGui::Text("Right: %s", stringButtonState[(uint32_t)mouse.mRightState].c_str());
    ImGui::Text("Middle: %s", stringButtonState[(uint32_t)mouse.mMiddleState].c_str());

    ImGui::Text("Left Counter: %d", mouse.mLeftClickCounter);
    ImGui::Text("Right Counter: %d", mouse.mRightClickCounter);
    ImGui::Text("Middle Counter: %d", mouse.mMiddleClickCounter);

    ImGui::Text("Left Click: %d", mouse.mLeftClicked);
    ImGui::Text("Right Click: %d", mouse.mRightClicked);
    ImGui::Text("Middle Click: %d", mouse.mMiddleClicked);

    ImGui::Text("Left Immediate Click: %d", mouse.mLeftImmediateClicked);
    ImGui::Text("Right Immediate Click: %d", mouse.mRightImmediateClicked);
    ImGui::Text("Middle Immediate Click: %d", mouse.mMiddleImmediateClicked);

    ImGui::Text("Left Double Click: %d", mouse.mLeftDoubleClicked);
    ImGui::Text("Right Double Click: %d", mouse.mRightDoubleClicked);
    ImGui::Text("Middle Double Click: %d", mouse.mMiddleDoubleClicked);

    ImGui::Text("Cursor Pos: %f %f", mouse.mCursorPosition.x, mouse.mCursorPosition.y);
    ImGui::Text("Cursor Offset: %f %f", mouse.mCursorOffset.x, mouse.mCursorOffset.y);

    ImGui::Text("Left Dragging: %d", mouse.IsDragging(MouseButton::Left));
    ImGui::Text("Right Dragging: %d", mouse.IsDragging(MouseButton::Right));
    ImGui::Text("Middle Dragging: %d", mouse.IsDragging(MouseButton::Middle));

    ImGui::SeparatorText("Editable values");

    for (auto &[label, value] : mEditableValues)
    {
        switch (value.type)
        {
        case EditableValueType::None:
            break;
        case EditableValueType::String:
            ImGui::InputText(label.c_str(), value.str);
            break;
        case EditableValueType::Float:
            ImGui::DragFloat(label.c_str(), value.floatValue, 0.01f);
            break;
        case EditableValueType::Int:
            ImGui::DragInt(label.c_str(), value.intValue);
            break;
        case EditableValueType::Vec2:
            ImGui::DragFloat2(label.c_str(), value.floatValue, 0.01f);
            break;
        case EditableValueType::Vec3:
            ImGui::DragFloat3(label.c_str(), value.floatValue, 0.01f);
            break;
        case EditableValueType::Vec4:
            ImGui::DragFloat4(label.c_str(), value.floatValue, 0.01f);
            break;
        case EditableValueType::IVec2:
            ImGui::DragInt2(label.c_str(), value.intValue);
            break;
        case EditableValueType::IVec3:
            ImGui::DragInt3(label.c_str(), value.intValue);
            break;
        case EditableValueType::IVec4:
            ImGui::DragInt4(label.c_str(), value.intValue);
            break;
        case EditableValueType::UVec2:
            ImGui::DragInt(label.c_str(), value.intValue, 1.f, 0, INT32_MAX);
            break;
        case EditableValueType::UVec3:
            ImGui::DragInt(label.c_str(), value.intValue, 1.f, 0, INT32_MAX);
            break;
        case EditableValueType::UVec4:
            ImGui::DragInt(label.c_str(), value.intValue, 1.f, 0, INT32_MAX);
            break;
        case EditableValueType::UInt:
            ImGui::DragInt(label.c_str(), value.intValue);
            break;
        }
    }

    ImGui::End();
}

void EditorUI::ModelImporterPanel()
{
    if (!mEnableModelImporter)
        return;

    std::string filename;
    if (mFileDialog.OpenFile("Import Model", "", filename, &mEnableModelImporter, {.iconFont = mIconFont}))
    {
        std::shared_ptr<ModelImporter> importer = std::make_shared<AssimpImporter>();
        importer->Import(filename.c_str(), *mScene);
    }
}

ImVec2 glmVec2toImVec2(const glm::vec2 &value)
{
    return {value.x, value.y};
}

int count = 0;

glm::vec2 QuadraticBezierCurve(const glm::vec2 &p0, const glm::vec2 &p1, const glm::vec2 &p2, float t)
{
    glm::vec2 c = glm::mix(p0, p1, t);
    glm::vec2 d = glm::mix(p1, p2, t);

    glm::vec2 result = glm::mix(c, d, t);
    return result;
}

bool IsBetween(const glm::vec2 &value, const glm::vec2 &min, const glm::vec2 &max)
{
    return (min.x <= value.x && value.x <= max.x) && (min.y <= value.y && value.y <= max.y);
}

void EditorUI::GameViewPanel(Camera &camera, CameraController &controller)
{
    Mouse &mouse = Application::GetInstance()->GetMouse();
    ImGui::Begin("Game view");

    mGameViewMousePos.x = (ImGui::GetMousePos().x - ImGui::GetWindowPos().x) / ImGui::GetWindowSize().x;
    mGameViewMousePos.y = (ImGui::GetMousePos().y - ImGui::GetWindowPos().y) / ImGui::GetWindowSize().y;
    mGameViewMousePos = (mGameViewMousePos * 2.f) - 1.f;

    glm::vec4 worldPos = mScene->GetCamera().GetInverse() * glm::vec4(mGameViewMousePos, 1.f, 1.f);
    worldPos /= worldPos.w;

    if (mouse.IsClicked(MouseButton::Left, true) && IsBetween(mGameViewMousePos, glm::vec2(-1), glm::vec2(1)))
    {
        mTmin = FLT_MAX;
        Entity nearEntity;

        ray.origin = mScene->GetCamera().GetPosition();
        ray.direction = glm::normalize(glm::vec3(worldPos) - mScene->GetCamera().GetPosition());

        mScene->Each<MeshRendererComponent>([&](Entity entity, MeshRendererComponent &component) {
            if (mSelectedEntity == entity)
            {
                return;
            }

            const Mesh &mesh = mScene->GetResourceManager().GetMeshManager().GetMesh(component.mesh);
            glm::vec3 min = glm::vec3(0), max = glm::vec3(0);
            mesh.GetMinMax(entity.GetComponent<Transform>().GetMatrix(), min, max);
            float t = ray.AABBIntersection(min, max);

            if (t > 0 && t < mTmin)
            {
                mTmin = t;
                nearEntity = entity;
            }
        });

        mSelectedEntity = nearEntity;
        if (mSelectedEntity.IsValid())
            mGizmos = std::make_shared<TransformGizmos>(mSelectedEntity);
    }

    if (mGizmos != nullptr)
    {
        // mGizmos->SetMouse(worldPos, Application::GetInstance()->GetMouse());
    }

    ImVec2 size = ImGui::GetContentRegionAvail();
    float aspectRatio = size.x / size.y;
    ImGui::Image((ImTextureID)mGameViewTexture, size);

    camera.SetAspectRatio(aspectRatio);

    controller.EnableMouseControl(false);
    controller.EnableKeyboardControl(false);
    mouse.UnLockCursor();
    if (ImGui::IsItemHovered())
    {
        controller.EnableKeyboardControl(true);
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
        {
            controller.EnableMouseControl(true);
            mouse.SetCursorMode(CursorMode::Hidden);

            glm::vec2 center = {1920 / 2, 1080 / 2};

            center = glm::vec2(ImGui::GetWindowSize().x / 2, ImGui::GetWindowSize().y / 2);
            center += glm::vec2(ImGui::GetWindowPos().x / 2, ImGui::GetWindowPos().y / 2);
            center = glm::ivec2(center);

            mouse.LockCursor(mouse.GetPosition());
        }
        else
        {
            mouse.SetCursorMode(CursorMode::Normal);
        }
    }
    ImGui::End();
}

void EditorUI::StyleEditorPanel()
{
    ImGui::Begin("Style Editor");
    if (ImGui::Button("Save"))
    {
        FILE *fp = fopen("style.bin", "wb");
        fwrite(mEditingStyle.Colors, sizeof(mEditingStyle.Colors), 1, fp);
        fclose(fp);
    }
    ImGui::SameLine();
    if (ImGui::Button("Load"))
    {
        FILE *fp = fopen("style.bin", "rb");
        fread(mEditingStyle.Colors, sizeof(mEditingStyle.Colors), 1, fp);
        fclose(fp);
    }

    for (int i = 0; i < ImGuiCol_COUNT; i++)
    {
        ImGui::ColorEdit4(imguiColorName[i], &mEditingStyle.Colors[(ImGuiCol_)i].x);
    }

    SetColor(mEditingStyle);

    ImGui::End();
}

void EditorUI::ImageImporterPanel()
{
    if (!mEnableImageImporter)
        return;

    std::string filename;
    if (mFileDialog.OpenFile("Import Image", "", filename, &mEnableImageImporter, {.iconFont = mIconFont}))
    {
        mScene->GetResourceManager().GetTextureManager().LoadTexture(filename, filename);
    }
}

void EditorUI::TransformController()
{
    if (!mSelectedEntity.HasComponent<Transform>())
    {
        return;
    }

    ImGui::PushID("Transform");
    ImGui::SeparatorText("Transform");
    Transform &component = mSelectedEntity.GetComponent<Transform>();
    DragFloat3("position", component.position, 0.01f);
    DragFloat3("rotation", component.rotation, 0.01f);
    DragFloat3("scale", component.scale, 0.01f);
    ImGui::PopID();
}

void EditorUI::EntityMetadataController()
{
    if (!mSelectedEntity.HasComponent<EntityMetadata>())
    {
        return;
    }

    ImGui::SeparatorText("Entity metadata");
    ImGui::PushID("Entity metadata");

    EntityMetadata &component = mSelectedEntity.GetComponent<EntityMetadata>();
    ImGui::InputText("Name", &component.name);

    ImGui::PopID();
}

void EditorUI::TextComponentController()
{
    if (!mSelectedEntity.HasComponent<TextComponent>())
    {
        return;
    }

    ImGui::SeparatorText("Text");
    ImGui::PushID("Text");

    TextComponent &component = mSelectedEntity.GetComponent<TextComponent>();
    ImGui::InputText("Text", &component.text);
    component.spacing = DragFloat("Spacing", component.spacing, 0.01f);
    FontSelector("Font", component.font);
    ImGui::ColorEdit4("Forground", &component.forgroundColor.x);
    ImGui::ColorEdit4("Background", &component.backgroundColor.x);

    ImGui::PopID();
}

void EditorUI::MaterialEditor()
{
    // if (!ImGui::GetStateStorage()->GetBool(ImGui::GetID("EnableMaterialEditor")))
    //     return;

    ImGui::Begin("Material editor");
    static std::string preview = "None";

    if (ImGui::BeginCombo("Material", preview.c_str()))
    {
        for (const auto &[id, material] : mScene->GetResourceManager().GetMaterialManager().GetMap())
        {
            if (ImGui::Selectable(id.c_str(), preview == id))
            {
                preview = id;
            }
        }
        ImGui::EndCombo();
    }

    if (mScene->GetResourceManager().GetMaterialManager().HasMaterial(preview))
    {
        Material &material = mScene->GetResourceManager().GetMaterialManager().GetMaterial(preview);

        ImGui::InputText("Name", &material.name);

        ImGui::SliderFloat("Roughness", &material.roughnessFactor, 0.1f, 1.f);
        ImGui::SliderFloat("Metallic", &material.metallicFactor, 0.01f, 1.f);
        ImGui::ColorEdit4("Color", &material.colorFactor.x);

        TextureSelector("Albedo Texture", material.albedoTexture);
        TextureSelector("Roughness Texture", material.roughnessTexture);
        TextureSelector("Metallic Texture", material.metallicTexture);

        const char *cullModeString[] =
            {
                "None",
                "Front",
                "Back",
        };

        ImGui::Checkbox("Depth test", &material.enableDepthTest);
        ImGui::Checkbox("Depth write", &material.enableDepthWrite);

        if (ImGui::BeginCombo("Cull mode", cullModeString[(uint64_t)material.cullMode]))
        {
            for (int i = 0; i < 3; i++)
            {
                if (ImGui::Selectable(cullModeString[i], (uint64_t)material.cullMode == i))
                {
                    material.cullMode = (CullMode)i;
                }
            }
            ImGui::EndCombo();
        }

        ImGui::InputInt("Priority", &material.drawPriority);
    }
    else
    {
        static Material material;

        ImGui::InputText("Name", &material.name);

        if (ImGui::BeginCombo("Shader", material.shader.c_str()))
        {
            for (const auto &[id, shader] : mScene->GetResourceManager().GetShaderManager().GetMap())
            {
                if (ImGui::Selectable(id.c_str(), id == material.shader))
                {
                    material.shader = id;
                }
            }
            ImGui::EndCombo();
        }

        ImGui::SliderFloat("Roughness", &material.roughnessFactor, 0.1f, 1.f);
        ImGui::SliderFloat("Metallic", &material.metallicFactor, 0.01f, 1.f);
        ImGui::ColorEdit4("Color", &material.colorFactor.x);

        TextureSelector("Albedo Texture", material.albedoTexture);
        TextureSelector("Roughness Texture", material.roughnessTexture);
        TextureSelector("Metallic Texture", material.metallicTexture);

        const char *cullModeString[] =
            {
                "None",
                "Front",
                "Back",
        };

        if (ImGui::BeginCombo("Cull mode", cullModeString[(uint64_t)material.cullMode]))
        {
            for (int i = 0; i < 3; i++)
            {
                if (ImGui::Selectable(cullModeString[i], (uint64_t)material.cullMode == i))
                {
                    material.cullMode = (CullMode)i;
                }
            }
            ImGui::EndCombo();
        }

        ImGui::Checkbox("Depth test", &material.enableDepthTest);
        ImGui::Checkbox("Depth write", &material.enableDepthWrite);

        ImGui::InputInt("Priority", &material.drawPriority);

        Button("Create", [&] {
            mScene->GetResourceManager().GetMaterialManager().AddMaterial(material, material.name);
            material = Material();
        });
        ImGui::SameLine();
        Button("Cancel", [&] {
            material = Material();
        });
    }

    ImGui::End();
}

void EditorUI::MeshRendererController()
{
    if (!mSelectedEntity.HasComponent<MeshRendererComponent>())
    {
        return;
    }

    ImGui::PushID("MeshRendererComponent");
    MeshRendererComponent &component = mSelectedEntity.GetComponent<MeshRendererComponent>();
    ImGui::SeparatorText("Mesh Renderer");

    if (ImGui::BeginCombo("Material", component.material.c_str()))
    {
        for (const auto &[id, material] : mScene->GetResourceManager().GetMaterialManager().GetMap())
        {
            if (ImGui::Selectable(material.name.c_str(), id == component.material))
            {
                component.material = id;
            }
        }

        ImGui::EndCombo();
    }

    if (ImGui::BeginCombo("Mesh", component.mesh.c_str()))
    {
        for (const auto &[id, mesh] : mScene->GetResourceManager().GetMeshManager().GetMap())
        {
            if (ImGui::Selectable(mesh.GetName().c_str(), id == component.mesh))
            {
                component.mesh = id;
            }
        }

        ImGui::EndCombo();
    }

    if (mScene->GetResourceManager().GetMaterialManager().HasMaterial(component.material))
    {
        Material &cMaterial = mScene->GetResourceManager().GetMaterialManager().GetMaterial(component.material);

        ImGui::SeparatorText("Material");

        ImGui::InputText("Name", &cMaterial.name);

        ImGui::SliderFloat("Roughness", &cMaterial.roughnessFactor, 0.1f, 1.f);
        ImGui::SliderFloat("Metallic", &cMaterial.metallicFactor, 0.01f, 1.f);
        ImGui::ColorEdit4("Color", &cMaterial.colorFactor.x);

        TextureSelector("Albedo Texture", cMaterial.albedoTexture);
        TextureSelector("Roughness Texture", cMaterial.roughnessTexture);
        TextureSelector("Metallic Texture", cMaterial.metallicTexture);

        const char *cullModeString[] =
            {
                "None",
                "Front",
                "Back",
        };

        if (ImGui::BeginCombo("Cull mode", cullModeString[(uint64_t)cMaterial.cullMode]))
        {
            for (int i = 0; i < 3; i++)
            {
                if (ImGui::Selectable(cullModeString[i], (uint64_t)cMaterial.cullMode == i))
                {
                    cMaterial.cullMode = (CullMode)i;
                }
            }
            ImGui::EndCombo();
        }
    }

    ImGui::PopID();
}
void EditorUI::LightController()
{
    if (!mSelectedEntity.HasComponent<Light>())
    {
        return;
    }

    ImGui::PushID("Light");
    ImGui::SeparatorText("Light");
    Light &light = mSelectedEntity.GetComponent<Light>();

    const char *lightTypeStrings[] =
        {
            "Directional",
            "Point",
            "Spot",
    };

    light.SetColor(ColorEdit3("color", light.GetColor()));
    light.SetIntensity(DragFloat("intensity", light.GetIntensity(), 0.1f));

    if (ImGui::BeginCombo("type", lightTypeStrings[(uint32_t)light.GetType()]))
    {
        for (int i = 0; i < 3; i++)
        {
            if (ImGui::Selectable(lightTypeStrings[i], (i == (uint32_t)light.GetType())))
            {
                light.SetType((LightType)i);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopID();
}

void EditorUI::AddImages(const Image &image)
{
    mViewImages.emplace_back(image.GetImageView().GetHandle(), image.GetSize());
}

void EditorUI::OnGameRender()
{
    if (mGizmos != nullptr)
        mGizmos->Render();

    Application::GetInstance()->GetDebugRenderer().DrawCube(ray.GetPoint(mTmin), 0.1, glm::vec4(1));

    mScene->Each<MeshRendererComponent>([&](Entity entity, MeshRendererComponent &meshRenderer) {
        if (meshRenderer.material.size() != 0 && meshRenderer.mesh.size() != 0)
        {
            const Mesh &mesh = mScene->GetResourceManager().GetMeshManager().GetMesh(meshRenderer.mesh);
            const Material &material = mScene->GetResourceManager().GetMaterialManager().GetMaterial(meshRenderer.material);
            glm::vec3 min, max;
            mesh.GetMinMax(entity.GetComponent<Transform>().GetMatrix(), min, max);
            Application::GetInstance()->GetDebugRenderer().DrawCuboid(min, max, glm::vec4(1));
        }
    });
}

void EditorUI::SetSelectedEntity(Entity entity)
{
    mSelectedEntity = entity;
}

Entity EditorUI::GetSelectedEntity() const
{
    return mSelectedEntity;
}

void EditorUI::Present(const Surface &surface)
{
    Renderer &renderer = Application::GetInstance()->GetRenderer();

    uint32_t imageIndex = surface.GetSwapchain().GetNextImageIndex(renderer.mImageAcquiredSemaphore, {});
    if (imageIndex == UINT32_MAX)
    {
        return;
    }

    renderer.mPresentCommandBuffer.BeginRecording();
    renderer.mPresentRenderPass.CmdBeginRenderPass(renderer.mPresentCommandBuffer, surface.GetFrameBuffers()[imageIndex], surface.GetSwapchain().GetSize(), {{1, 1, 1, 1}});

    VkViewport viewport =
        {
            .width = (float)surface.GetSwapchain().GetSize().x,
            .height = (float)surface.GetSwapchain().GetSize().y,
            .minDepth = 0.f,
            .maxDepth = 1.f,
    };

    VkRect2D scissor = {
        .extent = {(uint32_t)viewport.width, (uint32_t)viewport.height},
    };

    VkDescriptorSet descriptorSets[] = {renderer.mPresentInputDescriptor.GetDescriptorSet()};
    vkCmdBindDescriptorSets(renderer.mPresentCommandBuffer.GetHandle(), VK_PIPELINE_BIND_POINT_GRAPHICS, renderer.mPresentShader.GetGraphicsPipeline().GetPipelineLayout(), 0, 1, descriptorSets, 0, nullptr);
    renderer.mPresentShader.GetGraphicsPipeline().CmdBindPipeline(renderer.mPresentCommandBuffer);

    vkCmdSetViewport(renderer.mPresentCommandBuffer.GetHandle(), 0, 1, &viewport);
    vkCmdSetScissor(renderer.mPresentCommandBuffer.GetHandle(), 0, 1, &scissor);
    vkCmdSetCullMode(renderer.mPresentCommandBuffer.GetHandle(), VK_CULL_MODE_NONE);
    vkCmdSetDepthTestEnable(renderer.mPresentCommandBuffer.GetHandle(), false);
    vkCmdSetDepthWriteEnable(renderer.mPresentCommandBuffer.GetHandle(), false);

    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), renderer.mPresentCommandBuffer.GetHandle());

    renderer.mPresentRenderPass.CmdEndRenderPass(renderer.mPresentCommandBuffer);
    renderer.mPresentCommandBuffer.EndRecording();

    renderer.mPresentCommandBuffer.QueueSubmit(GraphicsContext::GetCurrentContext().GetQueues().graphics, renderer.mImageAcquiredSemaphore, renderer.mSwapchainRenderFinished, PipelineStage::ColorAttachmentOutput);

    VkSwapchainKHR swapchain[] =
        {
            surface.GetSwapchain().GetHandle(),
    };
    VkSemaphore waitSemaphores[] =
        {
            renderer.mSwapchainRenderFinished.GetHandle(),
    };

    VkPresentInfoKHR presentInfo =
        {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = waitSemaphores,
            .swapchainCount = 1,
            .pSwapchains = swapchain,
            .pImageIndices = &imageIndex,
    };

    vkQueuePresentKHR(GraphicsContext::GetCurrentContext().GetQueues().graphics, &presentInfo);

    vkDeviceWaitIdle(GraphicsContext::GetCurrentContext().GetDevice());
}

const glm::vec2 &EditorUI::GetGameViewMousePos()
{
    return mGameViewMousePos;
}

void EditorUI::MainMenuBar()
{
    ImGui::BeginMainMenuBar();

    if (ImGui::BeginMenu("File"))
    {
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit"))
    {
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View"))
    {
        MenuItem("Material Editor", [&]() { ImGui::GetStateStorage()->SetBool(ImGui::GetID("EnableMaterialEditor"), true); });
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Assets"))
    {
        MenuItem("Import Model", [&]() { mEnableModelImporter = true; });
        MenuItem("Import Image", [&]() { mEnableImageImporter = true; });
        MenuItem("Import Shader", [&]() { mEnableShaderImporter = true; });
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void EditorUI::SetColor(const ImGuiStyle &style)
{
    ImGui::StyleColorsDark();
    ImGuiStyle &actual = ImGui::GetStyle();
    actual = style;

    for (int i = 0; i < ImGuiCol_COUNT; i++)
    {
        ImVec4 &col = actual.Colors[i];

        col.x = (col.x <= 0.04045f) ? (col.x / 12.92f) : powf((col.x + 0.055f) / 1.055f, 2.4f);
        col.y = (col.y <= 0.04045f) ? (col.y / 12.92f) : powf((col.y + 0.055f) / 1.055f, 2.4f);
        col.z = (col.z <= 0.04045f) ? (col.z / 12.92f) : powf((col.z + 0.055f) / 1.055f, 2.4f);
    }
}

void EditorUI::Button(std::string_view label, const std::function<void()> &onClick)
{
    if (ImGui::Button(label.data(), ImVec2(0, 0)))
    {
        onClick();
    }
}

void EditorUI::MenuItem(std::string_view label, const std::function<void()> &callback)
{
    if (ImGui::MenuItem(label.data()))
    {
        callback();
    }
}
