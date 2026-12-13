#include <scenes/LoadingScene.hpp>

#include <pad.hpp>
#include <game.hpp>
#include <render.hpp>
#include <geometry.hpp>
#include <registry/registry.hpp>
#include <fx.hpp>
#include <parser.hpp>
#include <storage.hpp>

LoadingScene::LoadingScene() : Scene() {}

int LoadingScene::Initialize() {
    if (Scene::Initialize()) return -1;
    Parser::ReadFile("LOADING");
    fps = 0;

    uint16_t logo_id = Registry::CreateEntity();
    Registry::SetPosition(logo_id, 96, 106, 4);
    Registry::SetSize(logo_id, 128, 28);
    Registry::SetGeometryType(logo_id, SPRITE);
    Registry::SetBasicFlag(logo_id, ACTIVE | VISIBLE);

    uint16_t bg_id = Registry::CreateEntity();
    Registry::SetPosition(bg_id, 0, 0, 5);
    Registry::SetSize(bg_id, WIDTH, HEIGHT);
    Registry::SetColor(bg_id, 0, 0, 0);
    Registry::SetGeometryType(bg_id, PRIMITIVE);
    Registry::SetBasicFlag(bg_id, ACTIVE | VISIBLE);

    Parser::CheckRead(0);
    uint32_t* load = Parser::LoadFile();

    uint16_t tex_id = Render::LoadTexture(load);
    Registry::SetTextureID(logo_id, tex_id, 0, 0, 128, 28);

    return 0;
}

void LoadingScene::Update() {
    fps++;

    if (fps > 150) { // почему нет?
        Game::SetScene("MENU.SCN", 0, 0);
    }
}

void LoadingScene::Shutdown() {
    Registry::Clear();
    Render::ClearTextures();
    Geometry::ClearMeshes();
}
