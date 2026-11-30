#pragma once

#include "game_state.h"

// Obrazovka „Dlouhodobá vylepšení“ v hlavním menu: za celkové výdělky se tu kupují
// vylepšení, která platí v každé další hře (třeba víc zlata na začátku).

enum class UpgradesScreenResult
{
  None,
  Back,
  Purchased,  // něco se koupilo (je potřeba uložit)
};

UpgradesScreenResult drawUpgradesScreen(GameState& state);
