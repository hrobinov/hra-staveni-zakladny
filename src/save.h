#pragma once

#include <filesystem>
#include <string>

#include "game_state.h"

// Kam se ukládá: %APPDATA%\HraStaveniZakladny\save.txt
std::filesystem::path getSavePath();

// Uloží celý stav. Při úspěchu vyplní savedAt (čas uložení jako text).
bool saveGame(const GameState& state, std::string& savedAt);

// Načte stav. Když uložená hra neexistuje nebo je poškozená, vrátí false
// a stav nechá výchozí.
bool loadGame(GameState& state, std::string& savedAt);
