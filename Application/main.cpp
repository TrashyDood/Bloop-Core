#include "Shared.h"
#include "Graphics.h"
#include "Engine.h"
#include "Application.h"
#include "EditorLayer.h"

int main()
{
    using namespace Engine;
    using namespace Graphics;
    using namespace Input;

    Application app;
    app.SetRunningLayer<Editor::EditorLayer>();

    return app.Run();
}