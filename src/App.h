// App.h - shared state and module interfaces (both members)
#pragma once
#include "Search.h"

struct Anim { float from = 0, to = 0, t = 1, dur = 0.3f; };      // glide of one queen between rows
enum Action { BASIC, DEVELOPED, RANDOM, CLEAR, RUN, EDIT, PREV, NEXT, PLAY, RESET, SLOWER, FASTER };
struct App {
    Board start{}, board{};          // the user's start board / the board shown now
    std::vector<Step> trace[2];      // recorded search: 0 = Basic, 1 = Developed
    int   algo = 0, index = 0;       // shown algorithm and step
    bool  ran = false, playing = false;
    float speed = 1, timer = 0;
    Anim  anim[N];
};
extern App app;

void doAction(Action a);             // main.cpp
namespace Scene {                    // Scene.cpp (Abood): 3D scene, camera, picking (mouse -> square)
    void init(); void draw(int w, int h); void orbit(float dYaw, float dPitch); void zoom(float factor);
    bool pick(int x, int y, int& col, int& row);
}
namespace Interface { void draw(int w, int h); int buttonAt(int x, int y, int w, int h); }   // Interface.cpp (Khattab)
void playSound(const char* name);    // Interface.cpp
