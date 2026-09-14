#include "CameraController.hpp"
#include "EditorUi.hpp"
#include "Renderer/DebugRenderer.hpp"
#include "Vendor/json/single_include/nlohmann/json.hpp"
#include <Engine.hpp>
#include <filesystem>
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>

// hello world

#define BindCommandCallback(callback) \
    std::bind(&callback, this, std::placeholders::_1)

#define ENABLE_EDITOR 1
#define IMPORT_MODELS 0

#define ENABLE_EXPORT 1
#define ENABLE_IMPORT 1

#define EDITOR_LOAD_STATE 1
#define EDITOR_SAVE_STATE 1

class Editor : public Application
{

    Surface mSurface;
    CameraController mController;
    Scene mScene;
#if ENABLE_EDITOR
    EditorUI mEditorUi;
#endif

    std::string mIdShader;
    std::shared_ptr<Mesh> mBillboard = std::make_shared<Mesh>();

    TextRenderer mTextRenderer;

    void OnInitialize() override
    {
        Renderer &renderer = Application::GetInstance()->GetRenderer();

        int scale = 240;
        RendererSpecification spec = GetRendererSpecification();
        spec.deviceType = DeviceType::Dedicated;
        SetRendererSpecification(spec);
        renderer.SetSampleCount(SampleCount::Four);
        renderer.SetResolution({1920, 1080});
    }

    void OnStart() override
    {
        Renderer &renderer = Application::GetInstance()->GetRenderer();

        mScene.GetCamera().SetFov(90.f);
        mController.SetSensitivity(0.1f);
        mController.SetCamera(mScene.GetCamera(), GetWindow());

        mSurface = renderer.CreateSurface(GetWindow());
        GetWindow().SetTitle("Editor");
        GetWindow().SetFullscreen(false);

        Light::Initialize();
        mTextRenderer.Initialize();

#if ENABLE_IMPORT
        if (std::filesystem::exists("test.json"))
        {
            SceneSerializer serializer;
            serializer.Import("test.json", mScene);
        }
#endif

#if EDITOR_LOAD_STATE
        if (std::filesystem::exists("editor.json"))
        {
            std::ifstream input("editor.json");
            nlohmann::json json = nlohmann::json::parse(input);

            if (json.contains("cameraPosition"))
            {
                mScene.GetCamera().SetPosition({json["cameraPosition"][0], json["cameraPosition"][1], json["cameraPosition"][2]});
            }
        }
#endif

#if IMPORT_MODELS
        mScene.GetResourceManager().GetFontManager().Load("Fonts/GoogleSans-Regular.ttf", "MainFont");
        mScene.GetResourceManager().GetShaderManager().Load("pbr", "Shaders/physical.vert.spv", "Shaders/physical.frag.spv");
        std::shared_ptr<ModelImporter> modelImporter = std::make_shared<GLTFImporter>();
        modelImporter->Import("./Models/Cube/Cube.gltf", mScene);
        modelImporter->Import("./Models/Room/room.gltf", mScene);
#endif
        if (!mScene.GetResourceManager().GetShaderManager().Has("pbr"))
        {
            ShaderConfig config = GetRenderer().GetSceneShaderConfig();
            mScene.GetResourceManager().GetShaderManager().Load("pbr", "Shaders/physical.vert.spv", "Shaders/physical.frag.spv", config);
        }

#if ENABLE_EDITOR
        mEditorUi.Initialize(GetWindow(), mSurface);
        mEditorUi.SetScene(mScene);
#endif

        Application::GetInstance()->GetDebugRenderer().Initialize();
        Application::GetInstance()->GetDebugRenderer().Enable(true);

        mScene.GetResourceManager().GetTextureManager().SetTextureDescriptor(renderer.GetTextureDescriptor());
    }

    void OnWindowResize(const glm::uvec2 &size) override
    {
        Renderer &renderer = Application::GetInstance()->GetRenderer();
        renderer.ResizeSurface(mSurface, ImageFormat::BGRA8);
    }

    void OnMouseButtonPress(MouseButton button) override
    {
    }

    void OnKeyPress(Key key) override
    {
        if (key == Key::Escape)
        {
            Close();
        }
        if (key == Key::J)
        {
            Application::GetInstance()->GetDebugRenderer().Enable(!Application::GetInstance()->GetDebugRenderer().IsEnabled());
        }
        if (key == Key::F11)
        {
            GetWindow().SetFullscreen(true);
        }
    }

    void OnUpdate() override
    {
        Renderer &renderer = Application::GetInstance()->GetRenderer();

        mController.Update();
        mScene.GetCamera().Calculate();

        mTextRenderer.SetCamera(mScene.GetCamera());

        renderer.BeginLightPlacement();

        mScene.Each<Light>([&](Entity entity, Light &light) {
            const Transform &transform = entity.GetComponent<Transform>();
            light.SetPosition(transform.position);

            glm::vec3 direction = glm::vec3(0);

            float yaw = transform.rotation.x;
            float pitch = transform.rotation.y;

            direction.x = glm::sin(glm::radians(yaw)) * glm::cos(glm::radians(pitch));
            direction.y = glm::sin(glm::radians(pitch));
            direction.z = glm::cos(glm::radians(yaw)) * glm::cos(glm::radians(pitch));

            direction = glm::normalize(direction);

            light.SetDirection(direction);

            static glm::vec3 previousPos;
            static glm::vec3 previousFront;

            if (previousPos != mScene.GetCamera().GetPosition() || previousFront != mScene.GetCamera().GetFront())
            {
                light.SetCamera(mScene.GetCamera());
            }

            previousPos = mScene.GetCamera().GetPosition();
            previousFront = mScene.GetCamera().GetFront();
            light.GenerateShadowMap(renderer.GetRenderCommands());
            renderer.AddLight(light);
        });

        renderer.EndLightPlacement();

        renderer.BeginFrame(mScene.GetCamera());

        mScene.Each<MeshRendererComponent>([&](Entity entity, MeshRendererComponent &meshRenderer) {
            if (meshRenderer.material.size() != 0 && meshRenderer.mesh.size() != 0)
            {
                const Mesh &mesh = mScene.GetResourceManager().GetMeshManager().GetMesh(meshRenderer.mesh);
                const Material &material = mScene.GetResourceManager().GetMaterialManager().GetMaterial(meshRenderer.material);
                const Transform &transform = entity.GetComponent<Transform>();
                if (material.drawPriority == 1)
                {
                    renderer.Submit(mesh, material, transform, mScene.GetResourceManager().GetTextureManager(), mScene.GetResourceManager().GetShaderManager());
                }
            }
        });

        mScene.Each<MeshRendererComponent>([&](Entity entity, MeshRendererComponent &meshRenderer) {
            if (meshRenderer.material.size() != 0 && meshRenderer.mesh.size() != 0)
            {
                const Mesh &mesh = mScene.GetResourceManager().GetMeshManager().GetMesh(meshRenderer.mesh);
                const Material &material = mScene.GetResourceManager().GetMaterialManager().GetMaterial(meshRenderer.material);
                if (material.drawPriority == 0)
                {
                    renderer.Submit(mesh, material, entity.GetComponent<Transform>(), mScene.GetResourceManager().GetTextureManager(), mScene.GetResourceManager().GetShaderManager());
                }
            }
        });

        mEditorUi.OnGameRender();

        Application::GetInstance()->GetDebugRenderer().Flush();

        mScene.Each<TextComponent>([&](Entity entity, TextComponent &textComponent) {
            if (textComponent.font.size() != 0 && entity.HasComponent<Transform>())
            {
                mTextRenderer.DrawText(mScene.GetResourceManager().GetFontManager().GetFont(textComponent.font), textComponent.text, textComponent.spacing, textComponent.forgroundColor, textComponent.backgroundColor, entity.GetComponent<Transform>());
            }
        });

        mTextRenderer.Flush();

        renderer.EndFrame();

        RenderUI();

#if ENABLE_EDITOR
        mEditorUi.Present(mSurface);
#else
        DisableCursor();
        renderer.Present(mSurface);
#endif
    }

    void RenderUI()
    {
#if ENABLE_EDITOR
        mEditorUi.OnRender(mScene.GetCamera(), mController);
#endif
    }

    void OnEnd() override
    {

#if ENABLE_EXPORT
        SceneSerializer serializer;
        serializer.Export("test.json", mScene);
#endif

#if EDITOR_LOAD_STATE
        nlohmann::json json;
        json["cameraPosition"] = {mScene.GetCamera().GetPosition().x, mScene.GetCamera().GetPosition().y, mScene.GetCamera().GetPosition().z};

        std::ofstream output("editor.json");
        output << json;
        output.close();
#endif

        Light::Terminate();
        mTextRenderer.Terminate();
    }
};

CREATE_APPLICATION(Editor)
