#include "save.h"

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
//   gamesStarted 2
//   upgrades.tezba 3
//
// Klíče nesmí obsahovat mezery.

namespace
{
const char* const SAVE_HEADER = "hra-staveni-zakladny-save";
const int SAVE_VERSION = 1;

class Writer
{
public:
  explicit Writer(std::ostream& out) : out(out) {}

  void field(const char* name, int64_t value) { this->out << name << ' ' << value << '\n'; }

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

std::string currentTimeText()
{
  std::time_t now = std::time(nullptr);
  std::tm local{};
#ifdef _WIN32
  localtime_s(&local, &now);
#else
  localtime_r(&now, &local);
#endif
  char buffer[64];
  std::strftime(buffer, sizeof(buffer), "%d. %m. %Y %H:%M:%S", &local);
  return buffer;
}
} // namespace

std::filesystem::path getSavePath()
{
  std::filesystem::path base;
#ifdef _WIN32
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
  return base / "HraStaveniZakladny" / "save.txt";
}

bool saveGame(const GameState& state, std::string& savedAt)
{
  const std::filesystem::path path = getSavePath();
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

bool loadGame(GameState& state, std::string& savedAt)
{
  std::ifstream in(getSavePath(), std::ios::binary);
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

  std::unordered_map<std::string, std::string> lines;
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

  GameState loaded;
  Reader reader(lines);
  loaded.serialize(reader);
  state = std::move(loaded);

  auto it = lines.find("savedAt");
  savedAt = it != lines.end() ? it->second : std::string();
  return true;
}
