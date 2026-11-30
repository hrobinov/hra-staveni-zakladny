#pragma once

#include "game_state.h"

// Obrazovka „Typy zombíků“ v hlavním menu: vlastnosti zombíků, které hráč
// v této hře už viděl bojovat.

// Vrací true, když se hráč vrací do menu.
bool drawZombiesScreen(const GameState& state);
