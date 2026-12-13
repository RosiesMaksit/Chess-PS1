#include <pad.hpp>

uint8_t   Pad::pad_buff[2][34];
PADTYPE*  Pad::padtype[2];
PadButton Pad::bindings[STATES_MAX];
uint16_t  Pad::pad[2];

int Pad::Initialize() {
    InitPAD(pad_buff[0], 34, pad_buff[1], 34);
    StartPAD();
    ChangeClearPAD(0);

    padtype[0] = (PADTYPE *)pad_buff[0];
    padtype[1] = (PADTYPE *)pad_buff[1];

    return 0;
}

void Pad::Update() {
    pad[0] = (uint16_t)~padtype[0]->btn;
    pad[1] = (uint16_t)~padtype[1]->btn;
    /*
    states = 0;
    if (!pad->stat) for (int i = 1, x = 0; x < STATES_MAX; i = 1 << x, x++) {
        if (!(pad->btn & bindings[x])) states |= i;
    }
    */
}