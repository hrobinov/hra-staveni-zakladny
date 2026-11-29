#include "save.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>
#include <unordered_map>

// Formát souboru je obyčejný text, jeden údaj na řádek:
//
//   hra-staveni-zakladny-save 1
//   savedAt 28. 11. 2026 14:30:00
//   name Moje hra
//   gamesStarted 2
//   upgrades.domecek 2
//
// Klíče nesmí obsahovat mezery; text (jméno) může.

namespace
{
const char* const SAVE_HEADER = "hra-staveni-zakladny-save";
const int SAVE_VERSION = 1;

class Writer
{
public:
  explicit Writer(std::ostream& out) : out(out) {}

  void field(const char* name, int64_t value) { this->out << name << ' ' << value << '\n'; }
  void field(const char* name, const std::string& value) { this->out << name << ' ' << value << '\n'; }

  void field(const char* name, const std::map<std::string, int64_t>& values)
  {
    for (const auto& [key, value] : values)
      this->out << name << '.' << key << ' ' << value << '\n';
  }

private:
  std::ostream& out;
};

class Reader
{
public:
  explicit Reader(const std::unordered_map<std::string, std::string>& lines) : lines(lines) {}

  void field(const char* name, int64_t& value)
  {
    auto it = this->lines.find(name);
    if (it != this->lines.end())
      value = parse(it->second, value);
  }

  void field(const char* name, std::string& value)
  {
    auto it = this->lines.find(name);
    if (it != this->lines.end())
      value = it->second;
  }

  void field(const char* name, std::map<std::string, int64_t>& values)
  {
    const std::string prefix = std::string(name) + '.';
    for (const auto& [key, text] : this->lines)
      if (key.size() > prefix.size() && key.compare(0, prefix.size(), prefix) == 0)
        values[key.substr(prefix.size())] = parse(text, 0);
  }

private:
  static int64_t parse(const std::string& text, int64_t fallback)
  {
    char* end = nullptr;
    long long value = std::strtoll(text.c_str(), &end, 10);
    return end != text.c_str() ? value : fallback;
  }

  const std::unordered_map<std::string, std::string>& lines;
};

std::tm localTime(std::time_t time)
{
  std::tm local{};
#ifdef _WIN32
  localtime_s(&local, &time);
#else
  localtime_r(&time, &local);
#endif
  return local;
}

std::string currentTimeText()
{
  const std::tm local = localTime(std::time(nullptr));
  char buffer[64];
  std::strftime(buffer, sizeof(buffer), "%d. %m. %Y %H:%M:%S", &local);
  return buffer;
}

// Přečte soubor do mapy „klíč → hodnota“. Vrací false, když to není uložená hra.
bool readLines(const std::filesystem::path& path, std::unordered_map<std::string, std::string>& lines)
{
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return false;

  std::string header;
  int version = 0;
  {
    std::string firstLine;
    std::getline(in, firstLine);
    std::istringstream headerStream(firstLine);
    headerStream >> header >> version;
  }
  if (header != SAVE_HEADER || version < 1)
    return false;

  std::string line;
  while (std::getline(in, line))
  {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const size_t space = line.find(' ');
    if (space == std::string::npos)
      continue;
    lines[line.substr(0, space)] = line.substr(space + 1);
  }
  return true;
}
} // namespace

std::filesystem::path getSavesDirectory()
{
  std::filesystem::path base;
#ifdef _WIN32
  // Pro testy: jiná složka s uloženými hrami.
  wchar_t* testDir = nullptr;
  size_t testLength = 0;
  if (_wdupenv_s(&testDir, &testLength, L"HRA_SAVES_DIR") == 0 && testDir)
  {
    std::filesystem::path dir = testDir;
    std::free(testDir);
    return dir;
  }
  wchar_t* appData = nullptr;
  size_t length = 0;
  if (_wdupenv_s(&appData, &length, L"APPDATA") == 0 && appData)
    base = appData;
  std::free(appData);
#else
  if (const char* home = std::getenv("HOME"))
    base = std::filesystem::path(home) / ".local" / "share";
#endif
  if (base.empty())
    base = std::filesystem::current_path();
  return base / "HraStaveniZakladny" / "saves";
}

std::vector<SaveSlot> listSaves()
{
  std::vector<SaveSlot> slots;
  std::error_code error;
  for (const auto& entry : std::filesystem::directory_iterator(getSavesDirectory(), error))
  {
    if (!entry.is_regular_file() || entry.path().extension() != ".txt")
      continue;
    std::unordered_map<std::string, std::string> lines;
    if (!readLines(entry.path(), lines))
      continue;
    GameState state;
    Reader reader(lines);
    state.serialize(reader);
    SaveSlot slot;
    slot.path = entry.path();
    slot.name = state.name.empty() ? entry.path().stem().string() : state.name;
    slot.lastPlayed = state.lastPlayed;
    slot.totalEarnings = state.totalEarnings;
    auto it = lines.find("savedAt");
    if (it != lines.end())
      slot.savedAt = it->second;
    slots.push_back(slot);
  }
  std::sort(slots.begin(), slots.end(), [](const SaveSlot& a, const SaveSlot& b) { return a.lastPlayed > b.lastPlayed; });
  return slots;
}

std::filesystem::path newSavePath()
{
  const std::filesystem::path dir = getSavesDirectory();
  for (int i = 1;; ++i)
  {
    const std::filesystem::path path = dir / ("hra-" + std::to_string(i) + ".txt");
    std::error_code error;
    if (!std::filesystem::exists(path, error))
      return path;
  }
}

bool saveGame(const std::filesystem::path& path, const GameState& state, std::string& savedAt)
{
  if (path.empty())
    return false;
  const std::filesystem::path tempPath = path.string() + ".tmp";
  const std::string time = currentTimeText();

  std::error_code error;
  std::filesystem::create_directories(path.parent_path(), error);

  {
    std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
    if (!out)
      return false;

    out << SAVE_HEADER << ' ' << SAVE_VERSION << '\n';
    out << "savedAt " << time << '\n';
    Writer writer(out);
    GameState copy = state; // serialize() je společné pro zápis i čtení, proto není const
    copy.serialize(writer);

    out.flush();
    if (!out)
      return false;
  }

  // Zápis přes dočasný soubor, aby se při pádu nepoškodila stará uložená hra.
  std::filesystem::rename(tempPath, path, error);
  if (error)
    return false;

  savedAt = time;
  return true;
}

bool loadGame(const std::filesystem::path& path, GameState& state, std::string& savedAt)
{
  std::unordered_map<std::string, std::string> lines;
  if (!readLines(path, lines))
    return false;

  GameState loaded;
  Reader reader(lines);
  loaded.serialize(reader);
  state = std::move(loaded);

  auto it = lines.find("savedAt");
  savedAt = it != lines.end() ? it->second : std::string();
  return true;
}

bool deleteSave(const std::filesystem::path& path)
{
  std::error_code error;
  return std::filesystem::remove(path, error) && !error;
}

int64_t currentUnixTime()
{
  return static_cast<int64_t>(std::time(nullptr));
}

std::string formatUnixTime(int64_t seconds)
{
  if (seconds <= 0)
    return "";
  const std::tm local = localTime(static_cast<std::time_t>(seconds));
  char buffer[64];
  std::strftime(buffer, sizeof(buffer), "%d. %m. %Y %H:%M", &local);
  return buffer;
}
