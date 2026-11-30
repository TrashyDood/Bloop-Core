#pragma once

// Shared
#include "Shared.h"
#include "IOUtils.h"

// Engine
#include "Application.h"
#include "InputHandler.h"
#include "ECS.h"

// Graphics
#include "Graphics.h"
#include "Shader.h"
#include "Mesh.h"
#include "Texture2D.h"
#include "Window.h"
#include "ImGuiUtils.h"

#include "AssetResourceManager.h"

struct CameraComp
{
    float nearPlane = 0.1f,
        farPlane = 100.f,
        fov = 90.f;

    Mat4f ProjectionMatrix(const float aspect) const
    {
        return Graphics::GetMatrix_Perspective(
            fov,
            aspect,
            nearPlane,
            farPlane);
    }
};

struct TransformComp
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

    void LookAt(const Vec3f &target = Vec3f::zero) { rotation = Quatf::LookAt(target, position, Vec3f::up); }
};

struct TransformMatrixComp { Mat4f value{1.f}; };

struct TextureComp { std::string textureName = "test"; };

struct MeshComp { std::string meshName = "bunny/bunny"; };

struct TagComp { std::string tag = "tag"; };

struct PlayerComp
{
    void UpdateMove(TransformComp &transformComp, const float deltaTime, Engine::InputHandler &input)
    {
        Vec3f moveInput{};
        input.GetAxis2(Input::KeyCode::D, Input::KeyCode::A,
            Input::KeyCode::W, Input::KeyCode::S,
            moveInput.x, moveInput.z);

        transformComp.position += moveInput * deltaTime * 5.f;
    }
};

class DemoSceneLayer : public Application::Layer
{
public:
    DemoSceneLayer(Application &app);

    Int32 OnStart() override;
    Int32 OnTick(const Application::Time &time) override;
    void OnStop(const Int32 exitCode) override;

    ~DemoSceneLayer();

private:
    const std::filesystem::path contentRootDirectory;

    Graphics::Window windowHost;
    Engine::InputHandler inputHandler;

    Graphics::Shader *activeShader = nullptr;
    Graphics::Texture2D *activeTexture = nullptr;

    AssetResourceManager assetManager;

    ImGuiUtils::Context imguiContext;
    ImGuiUtils::LogWindow logWindow;
    ImGuiUtils::SceneDiagnosticWindow sceneContextWindow {
        assetManager.ShaderNames(),
        assetManager.MeshNames(),
        assetManager.TextureNames()};

    void BindInput();
    void StartLoadingAssets();

    template <typename... TComponents>
    class SceneEntityType : public Engine::EntityArchetype<true, TagComp, TransformComp, TransformMatrixComp, TComponents...>
    {
    public:
        using Base = typename SceneEntityType::EntityArchetype;

        void UpdateTransformMatrices()
        {
            auto &transforms = Base::template GetInstances<TransformComp>();
            auto &matrices = Base::template GetInstances<TransformMatrixComp>();

            for (std::size_t entityId = 0; entityId < Base::Count(); ++entityId)
            {
                TransformComp *transform;
                TransformMatrixComp *matrix;
                if (Base::Get(entityId, transform, matrix))
                    matrix->value = transform->GetTransformMatrix();
            }
        }
    };

    SceneEntityType<PlayerComp, MeshComp> sceneObjects;
    SceneEntityType<CameraComp> sceneCameras;

    Int32 DrawScene(const Application::Time &time);
    Int32 DrawGUI(const Application::Time &time);
    Int32 Update(const Application::Time &time);
};