#pragma once

#include "game_state.h"

// Obrazovka „Vlny“ v hlavním menu: délka a počet zombíků u vln, které už hráč
// v této hře dohrál.

// Vrací true, když se hráč vrací do menu.
bool drawWavesScreen(const GameState& state);
