// The face laboratory (NovyLany --lab): a crowd of heads made and drawn by the very code the village uses, to look them over, change them and keep them. docs/FACES.md.
#pragma once

struct SDL_Window;

namespace lany {
class World;
// script: nothing for hands and mouse; else commands parted by ';' (see docs/FACES.md), after the last of which it closes.
int runLab(SDL_Window* win, World& world, const char* script);
}
