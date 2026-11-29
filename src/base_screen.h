#pragma once

#include "game_state.h"

// Obrazovka „Tvoje základna“ v hlavním menu: za celkové výdělky se tu kupují
// další políčka na stavění (rozšíření plochy kolem domečku).

enum class BaseScreenResult
{
  None,
  Back,
  Purchased,  // něco se koupilo (je potřeba uložit)
};

BaseScreenResult drawBaseScreen(GameState& state);
