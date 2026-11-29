#pragma once

#include <string>
#include <vector>

#include "save.h"

// Obrazovky před hlavním menu: úvod (Vytvořit hru / Načíst hru / Konec),
// zadání jména nové hry, seznam uložených her a potvrzení smazání.

enum class StartAction
{
  None,
  NewGame,
  LoadGame,
  Quit,
};

StartAction drawStartScreen();

inline constexpr int MAX_NAME_LENGTH = 20;  // znaků

enum class NewGameResult
{
  None,
  Create,
  Back,
};

// `name` se upravuje podle toho, co hráč píše.
NewGameResult drawNewGameScreen(std::string& name);

enum class LoadAction
{
  None,
  Load,    // `index` = která hra
  Delete,  // `index` = která hra (klik na popelnici)
  Back,
};

struct LoadScreenState
{
  float scroll = 0.0f;
  int index = -1;
  bool inputEnabled = true;  // pod otevřeným dialogem nereaguje
};

LoadAction drawLoadScreen(const std::vector<SaveSlot>& slots, LoadScreenState& ui);

enum class ConfirmResult
{
  None,
  Yes,
  No,
};

ConfirmResult drawConfirmDelete(const std::string& name);
