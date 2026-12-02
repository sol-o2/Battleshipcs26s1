#ifndef RENDER_H
#define RENDER_H

#include "battleship.h"
#include "util.h"

bool render_stylesheet(StringBuffer *output);
bool render_interaction_script(StringBuffer *output);
bool render_deployment_page(
    const GameState *game,
    const char *notice,
    StringBuffer *output
);
bool render_placement_page(
    const GameState *game,
    const char *notice,
    StringBuffer *output
);
bool render_combat_page(
    const GameState *game,
    const char *notice,
    StringBuffer *output
);

#endif
