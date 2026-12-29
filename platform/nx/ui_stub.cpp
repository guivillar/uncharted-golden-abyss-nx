/* the Windows launcher's pages are not built for the Switch: the in-game menu closes at once */
#include "launcher_game.h"
void launcher_game_init(SDL_GPUDevice *, void (*)(const char *)) {}
void launcher_game_open() {}
int launcher_game_frame(int, int) { return 1; }
bool launcher_game_event(const SDL_Event *) { return false; }
