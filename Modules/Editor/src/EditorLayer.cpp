#include "EditorLayer.h"

#include "Graphics.h"
#include "IOUtils.h"
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <random>
#include <sstream>

namespace Editor
{

    EditorLayer::EditorLayer(Application &app)
        : Application::Layer(app), contentRootDirectory(IO::WorkingDirectory() / "content"),
          graphicsHost(Graphics::GraphicsHost()) { }

    Int32 EditorLayer::OnStart()
    {
        using namespace Graphics;

        LOG_INFO("Starting editor layer...\n");

        Graphics::GraphicsHost::Config windowConfig{1920, 1080, "Bloop Core Engine", true};
        InputCallbacks inputCallbacks{[&](const Input::KeyCode key, const Input::KeyAction action)
            {
                if (!imguiHost.WantsKeyboardInput())
                    inputHandler.OnKeyStateChanged(key, action);
            },
            [&](const Input::MouseKeyCode button, const Input::KeyAction action)
            {
                if (!imguiHost.WantsMouseInput())
                    inputHandler.OnKeyStateChanged(button, action);
            }};

        if (!graphicsHost.Initialize(std::move(windowConfig), std::move(inputCallbacks)))
        {
            LOG_ERROR("Failed to initialize window for editor layer.\n");
            return EXIT_FAILURE;
        }

        if (!imguiHost.Initialize(graphicsHost.GetWindow()))
        {
            LOG_ERROR("Failed to initialize ImGui for editor layer.\n");
            return EXIT_FAILURE;
        }

        BindInput();
        StartLoadingAssets();
        LoadScene();

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);

        return EXIT_SUCCESS;
    }

    Int32 EditorLayer::OnTick(const Application::Time &time)
    {
        LOG_SCOPE;

        graphicsHost.PollEvents();
        if (graphicsHost.ShouldClose())
        {
            GetApplication().RequestStop();
            return EXIT_SUCCESS;
        }

        assetManager.PollPendingResources();

        if (Update(time) != EXIT_SUCCESS || DrawScene() != EXIT_SUCCESS)
        {
            GetApplication().RequestStop();
            return EXIT_FAILURE;
        }

        return EXIT_SUCCESS;
    }

    void EditorLayer::OnStop(const Int32 exitCode)
    {
        LOG_SCOPE;
        imguiHost.Shutdown();
        graphicsHost.Shutdown();
    }

    void EditorLayer::BindInput()
    {
        LOG_SCOPE;
        LOG_INFO("Binding input callbacks for editor layer.\n");

        inputHandler.BindKey(
            [&](const Input::InputCode &key, const Input::KeyAction &action)
            {
                if (action != Input::KeyAction::Pressed)
                    return;

                GetApplication().RequestStop();
            },
            Input::KeyCode::Escape);
    }

    void EditorLayer::StartLoadingAssets()
    {
        using namespace Graphics;

        LOG_SCOPE;
        LOG_INFO("Loading assets from '%s'...\n", contentRootDirectory.string().c_str());

        assetManager.EnqueueAssetLoad<Shader>(IO::Path::FromRelative("shaders", contentRootDirectory),
            [&]
            {
                LOG_SCOPE;
                LOG_INFO("Shaders finished loading.\n");
                activeShader = assetManager.GetResourceByName<Shader>("default_lit");
            });
        assetManager.EnqueueAssetLoad<Mesh>(IO::Path::FromRelative("models", contentRootDirectory),
            [&]
            {
                LOG_SCOPE;
                LOG_INFO("Models finished loading.\n");
            });
        assetManager.EnqueueAssetLoad<Texture2D>(IO::Path::FromRelative("textures", contentRootDirectory),
            [&]
            {
                LOG_SCOPE;
                LOG_INFO("Textures finished loading.\n");
            });
    }

    void EditorLayer::LoadScene()
    {
        using namespace Engine::ECS::Archetypes;

        ComponentRegistry::RegisterSeveral<Transform, MeshRenderComp>();

        vpCameras[0].transform.position = Vec3f{0.f, 0.f, -5.f};

        const EntityHandle object = world.Create();
        world.Add(object, Transform{}, MeshRenderComp{});
    }

    Int32 EditorLayer::Update(const Application::Time &time)
    {
        return EXIT_SUCCESS;
    }

    Int32 EditorLayer::DrawScene()
    {
        using namespace Engine::ECS::Archetypes;

        LOG_SCOPE;

        if (activeShader != nullptr)
        {
            activeShader->Use();

            graphicsHost.RenderViewports(vpCameras.size(),
                [&](const Graphics::GraphicsHost::Viewport &viewport)
                {
                    world.ForEach<Transform, MeshRenderComp>(
                        [&](const EntityHandle &entity, Transform &transform, MeshRenderComp &mesh)
                        {
                            Graphics::Mesh *meshResource =
                                assetManager.GetResourceByName<Graphics::Mesh>(std::string(mesh.mesh));
                            Graphics::Texture2D *textureResource =
                                assetManager.GetResourceByName<Graphics::Texture2D>(std::string(mesh.texture));
                            if (meshResource == nullptr || textureResource == nullptr)
                                return;

                            const ViewportCamera &viewportCamera = vpCameras[viewport.index];
                            textureResource->Bind();
                            activeShader->SetUniformValue("modelMatrix", transform.GetTransformMatrix());
                            activeShader->SetUniformValue("viewMatrix", viewportCamera.transform.GetLookMatrix());
                            activeShader->SetUniformValue(
                                "projectionMatrix", viewportCamera.camera.ProjectionMatrix(viewport.aspectRatio));
                            meshResource->Draw();
                        });
                });
        }

        if (DrawGUI() != EXIT_SUCCESS)
            return EXIT_FAILURE;

        Int32 framebufferWidth = 0, framebufferHeight = 0;
        if (graphicsHost.GetFrameBufferSize(framebufferWidth, framebufferHeight))
            glViewport(0, 0, framebufferWidth, framebufferHeight);

        graphicsHost.PresentFrame();
        return EXIT_SUCCESS;
    }

    Int32 EditorLayer::DrawGUI()
    {
        if (!imguiHost.BeginFrame())
            return EXIT_FAILURE;

        BeginDockspace();
        const auto aliveEntities = world.GetAliveEntities();
        logWindow.Draw();
        entityInspectorWindow.Draw(world, aliveEntities);

        return imguiHost.Render() ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    EditorLayer::~EditorLayer()
    {
    }

} // namespace Editor