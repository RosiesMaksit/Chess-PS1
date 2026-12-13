#include <scenes/MenuScene.hpp>
#include <game.hpp>
#include <render.hpp>
#include <geometry.hpp>
#include <registry/registry.hpp>

#include <pad.hpp>
#include <sound.hpp>
#include <parser.hpp>
#include <storage.hpp>

MenuScene::MenuScene() : Scene() {
    selected_item = 0;
    can_navigate = 1;
}

int MenuScene::Initialize() {
    if (Scene::Initialize()) return -1;

    ids[0] = Registry::CreateEntity();
    ids[1] = Registry::CreateEntity();

    // Первый пункт меню (Старт)
    Registry::SetPosition(ids[0], 100, 80, 155);
    Registry::SetSize(ids[0], 120, 20);
    Registry::SetColor(ids[0], 200, 200, 0);
    Registry::SetGeometryType(ids[0], PRIMITIVE);
    Registry::SetBasicFlag(ids[0], ACTIVE | VISIBLE);

    // Второй пункт меню (Выход)
    Registry::SetPosition(ids[1], 100, 110, 155);
    Registry::SetSize(ids[1], 120, 20);
    Registry::SetColor(ids[1], 64, 64, 64);
    Registry::SetGeometryType(ids[1], PRIMITIVE);
    Registry::SetBasicFlag(ids[1], ACTIVE | VISIBLE);

    return 0;
}

void MenuScene::Update() {
    if (Pad::pad[0] & PAD_UP) {
        if (can_navigate && selected_item > 0) {
            selected_item--;
            can_navigate = 0;
        }
    } else if (Pad::pad[0] & PAD_DOWN) {
        if (can_navigate && selected_item < 1) {
            selected_item++;
            can_navigate = 0;
        }
    } else if (!(Pad::pad[0] & (PAD_UP | PAD_DOWN))) {
        can_navigate = 1;
    }

    if (selected_item == 0) {
        Registry::SetColor(ids[0], 155, 109, 128);
        Registry::SetColor(ids[1], 64, 64, 64);
    } else {
        Registry::SetColor(ids[0], 64, 64, 64);
        Registry::SetColor(ids[1], 200, 200, 0);
    }

    if (Pad::pad[0] & PAD_START) {
        if (selected_item == 0) {
            Game::SetScene("CHESS.SCN", 1, 1);
        } else if (selected_item == 1) {
            // Действие на второй пункт
        }
    }
}

void MenuScene::Shutdown() {
    Registry::Clear();
    Render::ClearTextures();
    Geometry::ClearMeshes();
}
