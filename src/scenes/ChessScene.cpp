#include <scenes/ChessScene.hpp>

#include <pad.hpp>
#include <game.hpp>
#include <render.hpp>
#include <geometry.hpp>
#include <scene.hpp>
#include <registry/registry.hpp>
#include <parser.hpp>
#include <storage.hpp>

#define CELL 28

static const int8_t dirs[16][2] = {
    {1,0}, {-1,0}, {0,1}, {0,-1},
    {1,1}, {1,-1}, {-1,1}, {-1,-1},
    {2,1}, {2,-1}, {-2,1}, {-2,-1}, {1,2}, {1,-2}, {-1,2}, {-1,-2}
};

void ChessScene::add_fig(Piece* p, uint8_t x, uint8_t y, uint8_t team, uint8_t type, uint8_t u) {
    board[x][y] = p;
    p->id = Registry::CreateEntity();
    p->x = x;
    p->y = y;
    p->c = team;
    p->type = type;

    Registry::SetPosition(p->id, x * CELL + 2, y * CELL + 2, 32);
    Registry::SetSize(p->id, CELL - 4, CELL - 4);
    if (team == WHITE) {
        Registry::SetColor(p->id, 250, 240, 220);
    } else {
        Registry::SetColor(p->id, 55, 60, 72);
    }
    Registry::SetTextureID(p->id, texture, u, 0, 8, 8);
    Registry::SetGeometryType(p->id, SPRITE);
    Registry::SetBasicFlag(p->id, ACTIVE | VISIBLE);
}

int ChessScene::Initialize() {
    if (Scene::Initialize()) return -1;

    Parser::ReadFile("CHESS.TIM");

    camera.Pos2D.x = -48;
    camera.Pos2D.y = -8;

    cursor[0].x = 4; cursor[0].y = 6;
    cursor[1].x = 3; cursor[1].y = 1;

    curcur = 0;
    btn_pressed = 1;
    turn = WHITE;
    gameOver = 0;
    end_timer = 0;
    curPiece = nullptr;

    uint16_t bg = Registry::CreateEntity();
    Registry::SetPosition(bg, -48, -8, 120);
    Registry::SetSize(bg, 320, 240);
    Registry::SetColor(bg, 26, 32, 44);
    Registry::SetGeometryType(bg, PRIMITIVE);
    Registry::SetBasicFlag(bg, ACTIVE | VISIBLE);

    uint16_t frame = Registry::CreateEntity();
    Registry::SetPosition(frame, -6, -6, 80);
    Registry::SetSize(frame, CELL * 8 + 12, CELL * 8 + 12);
    Registry::SetColor(frame, 88, 54, 34);
    Registry::SetGeometryType(frame, PRIMITIVE);
    Registry::SetBasicFlag(frame, ACTIVE | VISIBLE);

    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            board[x][y] = nullptr;
            uint16_t id = Registry::CreateEntity();
            Registry::SetPosition(id, x * CELL, y * CELL, 64);
            Registry::SetSize(id, CELL, CELL);
            if (((x + y) & 1) == 0) {
                Registry::SetColor(id, 232, 212, 180);
            } else {
                Registry::SetColor(id, 156, 102, 68);
            }
            Registry::SetGeometryType(id, PRIMITIVE);
            Registry::SetBasicFlag(id, ACTIVE | VISIBLE);
        }
    }

    Parser::CheckRead(0);
    texture = Render::LoadTexture(Parser::LoadFile(), -1, -1);

    uint8_t row_t[8] = { ROOK, KNIGHT, HORSE, QUEEN, KING, HORSE, KNIGHT, ROOK };
    uint8_t row_u[8] = { 40, 32, 24, 16, 8, 24, 32, 40 };

    for (int t = 0; t < 2; t++) {
        uint8_t y1 = (t == 0) ? 0 : 7;
        uint8_t y2 = (t == 0) ? 1 : 6;
        int h_i = 0, k_i = 0, r_i = 0;

        for (int x = 0; x < 8; x++) {
            add_fig(&figures[t].pawn[x], x, y2, t, PAWN, 0);

            Piece* ptr = nullptr;
            if (row_t[x] == ROOK) ptr = &figures[t].rook[r_i++];
            else if (row_t[x] == KNIGHT) ptr = &figures[t].knight[k_i++];
            else if (row_t[x] == HORSE) ptr = &figures[t].horse[h_i++];
            else if (row_t[x] == QUEEN) ptr = &figures[t].queen;
            else ptr = &figures[t].king;

            add_fig(ptr, x, y1, t, row_t[x], row_u[x]);
        }
    }

    banner_id = Registry::CreateEntity();
    Registry::SetPosition(banner_id, 255 * CELL, 255 * CELL, 10);
    Registry::SetSize(banner_id, 176, 52);
    Registry::SetColor(banner_id, 240, 190, 50);
    Registry::SetGeometryType(banner_id, PRIMITIVE);

    banner_inner_id = Registry::CreateEntity();
    Registry::SetPosition(banner_inner_id, 255 * CELL, 255 * CELL, 8);
    Registry::SetSize(banner_inner_id, 168, 44);
    Registry::SetColor(banner_inner_id, 22, 26, 36);
    Registry::SetGeometryType(banner_inner_id, PRIMITIVE);

    return 0;
}

bool ChessScene::checkMoveRaw(Piece* p, int tx, int ty) {
    if (tx < 0 || tx > 7 || ty < 0 || ty > 7) return false;
    Piece* trg = board[tx][ty];
    if (trg != nullptr && trg->c == p->c) return false;

    int dx = tx - p->x;
    int dy = ty - p->y;

    if (p->type == PAWN) {
        int dir = (p->c == BLACK) ? 1 : -1;
        int sy = (p->c == BLACK) ? 1 : 6;
        if (dx == 0 && trg == nullptr) {
            if (dy == dir) return true;
            if (dy == dir * 2 && p->y == sy && board[tx][p->y + dir] == nullptr) return true;
        }
        if ((dx == 1 || dx == -1) && dy == dir && trg != nullptr) return true;
        return false;
    }

    int st = 0, cnt = 8, slide = 0;
    if (p->type == QUEEN) { slide = 1; }
    else if (p->type == HORSE) { st = 8; cnt = 8; slide = 0; }
    else if (p->type == KNIGHT) { st = 4; cnt = 4; slide = 1; }
    else if (p->type == ROOK) { st = 0; cnt = 4; slide = 1; }

    for (int i = 0; i < cnt; i++) {
        int vx = dirs[st + i][0];
        int vy = dirs[st + i][1];
        int nx = p->x + vx;
        int ny = p->y + vy;

        while (nx >= 0 && nx < 8 && ny >= 0 && ny < 8) {
            if (nx == tx && ny == ty) return true;
            if (!slide || board[nx][ny] != nullptr) break;
            nx += vx;
            ny += vy;
        }
    }
    return false;
}

bool ChessScene::kingAttacked(uint8_t team) {
    Piece* k = &figures[team].king;
    Piece* opp = (Piece*)&figures[team ^ 1];
    for (int i = 0; i < 16; i++) {
        if (opp[i].x != 255 && checkMoveRaw(&opp[i], k->x, k->y)) return true;
    }
    return false;
}

bool ChessScene::tryStep(Piece* p, int tx, int ty) {
    if (!checkMoveRaw(p, tx, ty)) return false;

    uint8_t old_x = p->x;
    uint8_t old_y = p->y;
    Piece* dead = board[tx][ty];

    board[old_x][old_y] = nullptr;
    board[tx][ty] = p;
    p->x = tx;
    p->y = ty;
    if (dead != nullptr) dead->x = 255;

    bool bad = kingAttacked(p->c);

    p->x = old_x;
    p->y = old_y;
    board[old_x][old_y] = p;
    board[tx][ty] = dead;
    if (dead != nullptr) dead->x = tx;

    return !bad;
}

bool ChessScene::hasMoves(uint8_t team) {
    Piece* arr = (Piece*)&figures[team];
    for (int i = 0; i < 16; i++) {
        if (arr[i].x == 255) continue;
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                if (tryStep(&arr[i], x, y)) return true;
            }
        }
    }
    return false;
}

void ChessScene::doMove(int cx, int cy) {
    if (tryStep(curPiece, cx, cy)) {
        Piece* dead = board[cx][cy];
        if (dead != nullptr) {
            Registry::SetPosition(dead->id, 255 * CELL, 255 * CELL, 32);
            dead->x = 255;
        }

        board[curPiece->x][curPiece->y] = nullptr;
        curPiece->x = cx;
        curPiece->y = cy;
        board[cx][cy] = curPiece;
        Registry::SetPosition(curPiece->id, cx * CELL + 2, cy * CELL + 2, 32);

        if (curPiece->type == PAWN && (cy == 0 || cy == 7)) {
            curPiece->type = QUEEN;
            Registry::SetTextureID(curPiece->id, texture, 16, 0, 8, 8);
        }

        turn ^= 1;

        if (!hasMoves(turn)) {
            gameOver = kingAttacked(turn) ? 1 : 2;
            end_timer = 0;
            Registry::SetPosition(banner_id, 24, 86, 10);
            Registry::SetPosition(banner_inner_id, 28, 90, 8);
        }
    }
    curPiece = nullptr;
}

void ChessScene::Update() {
    int ox = camera.Pos2D.x;
    int oy = camera.Pos2D.y;

    Render::DrawSystemRect(
        (turn == WHITE ? 228 : -44) - ox,
        (turn == WHITE ? 204 : 4) - oy,
        16, 16,
        turn == WHITE ? 250 : 60,
        turn == WHITE ? 240 : 65,
        turn == WHITE ? 220 : 80,
        false, 0
    );

    if (kingAttacked(turn)) {
        Piece* k = &figures[turn].king;
        Render::DrawSystemRect(k->x * CELL - ox, k->y * CELL - oy, CELL, CELL, 0, 180, 180, true, (ABR_2 >> 6));
    }

    if (gameOver != 0) {
        end_timer++;
        uint8_t fl = (end_timer / 15) & 1;

        if (gameOver == 1) {
            uint8_t win = turn ^ 1;
            if (win == WHITE) {
                Registry::SetColor(banner_id, fl ? 255 : 180, fl ? 215 : 130, 40);
                Render::DrawSystemRect(104 - ox, 96 - oy, 16, 16, 250, 240, 220, false, 0);
            } else {
                Registry::SetColor(banner_id, fl ? 180 : 100, fl ? 80 : 40, fl ? 240 : 150);
                Render::DrawSystemRect(104 - ox, 96 - oy, 16, 16, 55, 60, 72, false, 0);
            }
            Piece* k = &figures[turn].king;
            Render::DrawSystemRect(k->x * CELL - ox - 2, k->y * CELL - oy - 2, CELL + 4, CELL + 4, 0, 210, 210, true, (ABR_2 >> 6));
        } else {
            Registry::SetColor(banner_id, fl ? 150 : 90, fl ? 170 : 110, fl ? 190 : 130);
            Render::DrawSystemRect(94 - ox, 96 - oy, 14, 14, 250, 240, 220, false, 0);
            Render::DrawSystemRect(116 - ox, 96 - oy, 14, 14, 55, 60, 72, false, 0);
        }

        if (fl) {
            Render::DrawSystemRect(108 - ox, 118 - oy, 8, 8, 90, 140, 240, false, 0);
        }

        if (!btn_pressed && Pad::pad[0]) {
            if (Pad::pad[0] & (PAD_CROSS | PAD_START)) {
                Game::SetScene("CHESS.SCN", 1, 1);
                return;
            }
            if (Pad::pad[0] & PAD_TRIANGLE) {
                Game::SetScene("MENU.SCN", 0, 0);
                return;
            }
            btn_pressed = 1;
        } else if (!Pad::pad[0]) {
            btn_pressed = 0;
        }
        return;
    }


    if (curPiece != nullptr) {
        Render::DrawSystemRect(curPiece->x * CELL - ox, curPiece->y * CELL - oy, CELL, CELL, 0, 50, 190, true, (ABR_2 >> 6));
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                if (tryStep(curPiece, x, y)) {
                    if (board[x][y] != nullptr) {
                        Render::DrawSystemRect(x * CELL - ox + 2, y * CELL - oy + 2, CELL - 4, CELL - 4, 0, 170, 170, true, (ABR_2 >> 6));
                    } else {
                        Render::DrawSystemRect(x * CELL - ox + 8, y * CELL - oy + 8, CELL - 16, CELL - 16, 160, 0, 160, true, (ABR_2 >> 6));
                    }
                }
            }
        }
    }

    Render::DrawSystemRect(
        cursor[curcur].x * CELL - ox,
        cursor[curcur].y * CELL - oy,
        CELL, CELL, 50, 20, 110, true, (ABR_2 >> 6)
    );

	if (!btn_pressed && Pad::pad[0]) {
		if ((Pad::pad[0] & PAD_UP) && cursor[curcur].y > 0) cursor[curcur].y--;
		if ((Pad::pad[0] & PAD_DOWN) && cursor[curcur].y < 7) cursor[curcur].y++;
		if ((Pad::pad[0] & PAD_LEFT) && cursor[curcur].x > 0) cursor[curcur].x--;
		if ((Pad::pad[0] & PAD_RIGHT) && cursor[curcur].x < 7) cursor[curcur].x++;
		if (Pad::pad[0] & PAD_CROSS) {
		Piece* trg = board[cursor[curcur].x][cursor[curcur].y];
		if (curPiece == nullptr) {
			if (trg != nullptr && trg->c == turn) curPiece = trg;
        } else {
			if (trg != nullptr && trg->c == curPiece->c) curPiece = trg;
			else doMove(cursor[curcur].x, cursor[curcur].y);
        }
    }
    if (Pad::pad[0] & PAD_CIRCLE) {
        curPiece = nullptr;
    }
    btn_pressed = 1;
    } else if (!Pad::pad[0]) {
        btn_pressed = 0;
    }
}

void ChessScene::Shutdown() {
    Registry::Clear();
    Render::ClearTextures();
    Geometry::ClearMeshes();
}