#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "game_state.h"

// Uložené hry: každá hra má svůj soubor v %APPDATA%\HraStaveniZakladny\saves\.
// Každý uživatel Windows má tak své vlastní hry a nikdo nikomu nic nepřepíše.

struct SaveSlot
{
  std::filesystem::path path;
  std::string name;
  int64_t lastPlayed = 0;   // kdy se naposledy hrálo (sekundy od roku 1970)
  int64_t totalEarnings = 0;
  std::string savedAt;      // čas uložení jako text
};

std::filesystem::path getSavesDirectory();

// Všechny uložené hry, naposledy hraná první.
std::vector<SaveSlot> listSaves();

// Cesta pro novou hru (soubor ještě neexistuje).
std::filesystem::path newSavePath();

// Uloží celý stav do souboru. Při úspěchu vyplní savedAt (čas uložení jako text).
bool saveGame(const std::filesystem::path& path, const GameState& state, std::string& savedAt);

// Načte stav ze souboru. Když neexistuje nebo je poškozený, vrátí false.
bool loadGame(const std::filesystem::path& path, GameState& state, std::string& savedAt);

// Smaže uloženou hru (nedá se vrátit).
bool deleteSave(const std::filesystem::path& path);

// Aktuální čas pro GameState::lastPlayed.
int64_t currentUnixTime();

// „28. 11. 2026 14:30“
std::string formatUnixTime(int64_t seconds);
