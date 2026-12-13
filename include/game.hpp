#ifndef GAME_HPP
#define GAME_HPP

#include <types.hpp>

class Scene;

class Game {
    friend class Fx;
    friend class Parser;
    static Scene* currentScene;
    static Scene* nextScene;

    static bool   is_fx;

    public:

    static int    Initialize();

    static void   Run();

    static void   SetScene(const char* scene, uint8_t intype, uint8_t outtype);
};

#endif