#include <game.hpp>
#include <render.hpp>
#include <geometry.hpp>
#include <pad.hpp>
#include <registry/registry.hpp>
#include <scene.hpp>
#include <parser.hpp>
#include <fx.hpp>


Scene*      Fx::prevScene;
Scene*      Fx::nextScene;
const char* Fx::nameScene;

int         Fx::countFrame;
int         Fx::maxFrame;
uint8_t     Fx::typeFx;
uint8_t     Fx::typeFxIn;
uint8_t     Fx::typeFxOut;
bool        Fx::isActive;

int Fx::Initialize() {
    prevScene = nullptr;
    nextScene = nullptr;
    countFrame = 0;
    maxFrame = 0;
    typeFx = 255;
    isActive = false;
    return 0;
}

void Fx::SetFrame(uint16_t set_frame) {
    maxFrame = set_frame;
}

void Fx::StartFX(Scene* ps, const char* ns, uint8_t in, uint8_t out) {
    prevScene = ps;
    nameScene = ns;
    typeFxIn = in;
    typeFxOut = out;
    countFrame = 0;

    Update();

}

void Fx::Update() {
    Parser::ReadFile(nameScene);
    typeFx = typeFxIn;

    for (; countFrame < maxFrame / 2; countFrame++) {
        Game::currentScene->Update();
        Registry::UpdateThinks();
        Run[typeFx]();
        Geometry::Update();
        Render::Present();
    }

    CdControlF(CdlStop, nullptr);
    prevScene = nullptr;

    Game::currentScene->Shutdown();

    Parser::CheckRead(0);
    uint32_t* buffer_scn = Parser::LoadFile();
    uint16_t size_scn = Parser::GetSizeFile();

    uint32_t* target_ram_address = (uint32_t*)0x800C0000;
    memcpy(target_ram_address, buffer_scn, size_scn);
    FlushCache();

    typedef Scene* (*StartOverlayFunc)(void*, uint32_t);
    StartOverlayFunc startScene = (StartOverlayFunc)0x800C0000;

    uint32_t current_engine_gp;
    __asm__ __volatile__("move %0, $gp" : "=r"(current_engine_gp));

    uint32_t code_size_aligned = (size_scn + 3) & ~3;
    void* object_ram_alloc = (void*)(0x800C0000 + code_size_aligned);

    nextScene = startScene(object_ram_alloc, current_engine_gp);
    nextScene->Initialize();

    Game::currentScene = nextScene;

    // Новая камера целиком
    Render::SetCamera(&nextScene->camera);
    Geometry::SetCamera(&nextScene->camera);

    typeFx = typeFxOut;
    for (; countFrame < maxFrame; countFrame++) {
		Run[typeFx]();
        Game::currentScene->Update();
        Registry::UpdateThinks();
        Geometry::Update();
        Render::Present();
    }
}

void Fx::Fade() {
    uint16_t phase = maxFrame / 3;
    uint8_t val = 255;

    if (countFrame < phase) {
        val = (255 * countFrame) / phase;
    } else if (countFrame > phase * 2) {
        val = (255 * (maxFrame - countFrame)) / phase;
    }

    // ABR_2 >> 6 == 2 (вычитание)
    Render::DrawSystemRect(0, 0, WIDTH, HEIGHT, val, val, val, true, (ABR_2 >> 6));
}

void Fx::Swipe() {
    uint16_t phase = maxFrame / 3;
    int16_t x = 0;

    if (countFrame < phase) {
        x = -WIDTH + (WIDTH * countFrame) / phase;
    } else if (countFrame > phase * 2) {
        uint16_t outFrame = countFrame - (phase * 2);
        x = (WIDTH * outFrame) / phase;
    }

    Render::DrawSystemRect(x, 0, WIDTH, HEIGHT, 0, 0, 0, false, 0);
}

void Fx::Chessboard() {
    constexpr uint8_t countX = 8;
    constexpr uint8_t countY = 6;
    constexpr uint16_t maxW = WIDTH / countX;
    constexpr uint16_t maxH = HEIGHT / countY;

    uint16_t curW = maxW;
    uint16_t curH = maxH;
    uint16_t phase = maxFrame / 3;

    if (countFrame < phase) {
        curW = maxW * countFrame / phase;
        curH = maxH * countFrame / phase;
    } else if (countFrame >= phase * 2) {
        curW = maxW * (maxFrame - countFrame) / phase;
        curH = maxH * (maxFrame - countFrame) / phase;
    }

    for (uint8_t gy = 0; gy < countY; gy++) {
        for (uint8_t gx = 0; gx < countX; gx++) {
            uint8_t r = ((gx + gy) & 1) ? 255 : 76;
            uint8_t g = ((gx + gy) & 1) ? 222 : 205;
            uint8_t b = ((gx + gy) & 1) ? 77  : 153;

            int16_t px = (gx * maxW) + ((maxW - curW) / 2);
            int16_t py = (gy * maxH) + ((maxH - curH) / 2);

            Render::DrawSystemRect(px, py, curW, curH, r, g, b, false, 0);
        }
    }
}

void Fx::ChessSwipe() {
    constexpr uint8_t countX = 8;
    constexpr uint8_t countY = 6;
    constexpr uint16_t maxW = WIDTH / countX;
    constexpr uint16_t maxH = HEIGHT / countY;
    constexpr uint16_t dist = (countX - 1) + (countY - 1);

    uint16_t phase = maxFrame / 3;
    uint16_t stepTime = (phase * 77) >> 8;
    if (stepTime == 0) stepTime = 1;

    for (uint8_t gy = 0; gy < countY; gy++) {
        for (uint8_t gx = 0; gx < countX; gx++) {
            uint16_t delay = (gx + gy) * ((phase * 179) >> 8) / dist;
            uint16_t curW = maxW;
            uint16_t curH = maxH;

            if (countFrame < phase) {
                if (countFrame <= delay) {
                    curW = 0;
                    curH = 0;
                } else {
                    uint16_t frame = countFrame - delay;
                    curW = MIN(maxW, (maxW * frame) / stepTime);
                    curH = MIN(maxH, (maxH * frame) / stepTime);
                }
            } else if (countFrame >= phase * 2) {
                if (countFrame > (phase * 2) + delay) {
                    uint16_t frame = countFrame - delay - (phase * 2);
                    uint16_t lostW = (maxW * frame) / stepTime;
                    uint16_t lostH = (maxH * frame) / stepTime;
                    curW = (maxW > lostW) ? (maxW - lostW) : 0;
                    curH = (maxH > lostH) ? (maxH - lostH) : 0;
                }
            }

            if (curW == 0 || curH == 0) continue;

            uint8_t r = ((gx + gy) & 1) ? 255 : 76;
            uint8_t g = ((gx + gy) & 1) ? 222 : 205;
            uint8_t b = ((gx + gy) & 1) ? 77  : 153;

            int16_t px = (gx * maxW) + ((maxW - curW) / 2);
            int16_t py = (gy * maxH) + ((maxH - curH) / 2);

            Render::DrawSystemRect(px, py, curW, curH, r, g, b, false, 0);
        }
    }
}


void (*Fx::Run[])() = {
    &Fx::Fade,
    &Fx::Swipe,
    &Fx::Chessboard,
    &Fx::ChessSwipe
};