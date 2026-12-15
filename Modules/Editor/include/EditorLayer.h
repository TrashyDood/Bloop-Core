#pragma once

// Shared
#include "IOUtils.h"
#include "Shared.h"

// Engine
#include "Application.h"
#include "ECS.h"
#include "InputHandler.h"

// Graphics
#include "Graphics.h"
#include "ImGuiHost.h"
#include "Mesh.h"
#include "Shader.h"
#include "Texture2D.h"
#include "GraphicsHost.h"

#include "AssetResourceManager.h"
#include "EditorWindows.h"

#include <string_view>

namespace Editor
{

    struct Camera
    {
        float nearPlane = 0.1f, farPlane = 100.f, fov = 90.f;

        Mat4f ProjectionMatrix(const float aspect) const
        {
            return Graphics::GetMatrix_Perspective(fov, aspect, nearPlane, farPlane);
        }
    };

    struct Transform
    {
        Vec3f position = Vec3f::zero, scale = Vec3f::one;
        Quatf rotation = Quatf::identity;

        Mat4f GetTransformMatrix() const
        {
            return Mat4f::Transform(position, rotation, scale);
        }

        Mat4f GetLookMatrix() const
        {
            const Mat4f transform = GetTransformMatrix();
            return Mat4f::LookAt(
                position, position + transform.TransformVector(Vec3f::forward), transform.TransformVector(Vec3f::up));
        }

        void LookAt(const Vec3f &target = Vec3f::zero)
        {
            rotation = Quatf::LookAt(position, target, Vec3f::up);
        }
    };

    struct MeshRenderComp
    {
        std::string_view mesh = "bunny/bunny";
        std::string_view texture = "test";
    };

    struct ViewportCamera
    {
        Camera camera;
        Transform transform;
    };

    class EditorLayer : public Application::Layer
    {
    public:
        EditorLayer(Application &app);

        Int32 OnStart() override;
        Int32 OnTick(const Application::Time &time) override;
        void OnStop(const Int32 exitCode) override;

        ~EditorLayer();

    private:
        const std::filesystem::path contentRootDirectory;

        Graphics::GraphicsHost graphicsHost;
        Engine::InputHandler inputHandler;

        Graphics::Shader *activeShader = nullptr;

        AssetResourceManager assetManager;

        Graphics::ImGuiHost imguiHost;
        LogWindow logWindow;
        EntityInspectorWindow entityInspectorWindow;

        void BindInput();
        void StartLoadingAssets();
        void LoadScene();

        std::vector<ViewportCamera> vpCameras{1};

        Engine::ECS::Archetypes::World world;

        Int32 DrawScene();
        Int32 DrawGUI();
        Int32 Update(const Application::Time &time);
    };

} // namespace Editor