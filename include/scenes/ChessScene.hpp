#ifndef CHESSSCENE
#define CHESSSCENE

#include <scene.hpp>

enum {
    PAWN = 1,
    KING = 2,
    QUEEN = 3,
    HORSE = 4,
    KNIGHT = 5,
    ROOK = 6,
};

enum {
    BLACK = 0,
    WHITE = 1
};

typedef struct {
    uint16_t id;
    uint8_t x;
    uint8_t y;
    uint8_t c;
    uint8_t type;
} Piece;

typedef struct {
    Piece king;
    Piece queen;
    Piece horse[2];
    Piece knight[2];
    Piece rook[2];
    Piece pawn[8];
} Figures;

typedef struct {
    uint8_t x;
    uint8_t y;
} Cursor;

class ChessScene : public Scene {
    Figures figures[2];
    Cursor cursor[2];
    Piece* board[8][8];
    Piece* curPiece;

    uint8_t texture;
    uint8_t curcur;
    uint8_t btn_pressed;
    uint8_t turn;
    uint8_t gameOver;
    uint16_t end_timer;
    uint16_t banner_id;
    uint16_t banner_inner_id;

    void add_fig(Piece* p, uint8_t x, uint8_t y, uint8_t team, uint8_t type, uint8_t u);
    bool checkMoveRaw(Piece* p, int tx, int ty);
    bool kingAttacked(uint8_t team);
    bool tryStep(Piece* p, int tx, int ty);
    bool hasMoves(uint8_t team);
    void doMove(int cx, int cy);

public:
    int Initialize() override;
    void Update() override;
    void Shutdown() override;
};

#endif
