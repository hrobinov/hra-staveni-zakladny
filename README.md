# Stavění základny

Desktopová hra o stavění základny v C++ s knihovnou [raylib](https://www.raylib.com/).

## Spuštění

**VS Code:** otevři složku projektu a zmáčkni **F5**. Hra se sestaví a spustí s debuggerem.
Potřeba je Visual Studio s C++ (MSVC + CMake) a ve VS Code rozšíření *C/C++* (`ms-vscode.cpptools`).

**Ručně:**

```
.\scripts\build.ps1                  # Debug  -> build\Debug\hra-staveni-zakladny.exe
.\scripts\build.ps1 -Config Release  # Release (bez konzole) -> build\Release\hra-staveni-zakladny.exe
```

Při prvním sestavení CMake stáhne raylib 5.5 (ověřuje se kontrolním součtem).

**Visual Studio:** *File → Open → Folder…* a vybrat složku projektu (CMake projekt).

## Jak se hraje

Po **Začít hru** je uprostřed dřevěný domeček (základna, 5 životů) a kolem něj 8 políček na stavění.
Na začátku máš 3 zlaťáky a každé 3 sekundy přibude další.

Dole je lišta hrdinů: klikni na hrdinu (nebo klávesa 1, 2…) a pak klikáním stavíš. Kliknutím na
stejného hrdinu 1. úrovně ho rovnou vylepšíš na 2. úroveň. Pravé tlačítko nebo Esc výběr zruší.
Když nic vybrané nemáš, hrdiny můžeš myší přetahovat; když jednoho pustíš na stejného hrdinu stejné
úrovně, spojí se o úroveň výš.

| Hrdina | Cena ve hře | Zranění | Střílí | Dosah | Odemčení |
|---|---|---|---|---|---|
| Voják 1. / 2. / 3. úrovně (3 životy) | 3 zlaťáky | 1 / 1,9 / 1,9 | každé 2 s | 3 políčka | od začátku |
| Raketometník (2 životy) | 10 zlaťáků | 5 | každé 4 s | 2 políčka | menu Hrdinové za 50 výdělků |

Hrdinové střílí jen na svůj dosah do všech stran (i šikmo); dosah se ukáže, když najedeš myší na políčko. Nad každým hrdinou je vidět, kolik má životů z kolika.
Zombík má 5 životů, bouchá každé 2 s a ubírá 1 život.

**Tvoje základna** v menu: rozšíření plochy. Na mapce klikneš na políčko vedle své plochy (i šikmo) a koupíš ho za 50 výdělků; ve hře na něm pak můžeš stavět. Plochu jde zvětšovat donekonečna; kamera se ve hře zaměří na celou plochu tak, aby od nejvzdálenějšího políčka bylo vidět aspoň 5 políček do každé strany, a zombíci vylézají ze země kolem ní.

Mapu ve hře posuneš tažením myší po prázdném místě, prostředním tlačítkem nebo klávesami W A S D / šipkami; kolečko myši přibližuje a oddaluje, mezerník vrátí pohled na střed.
Po 10 s přípravy přijde 5 vln, zombíci se v každé rozloží rovnoměrně: 1. vlna 3 zombíci za 20 s, 2. vlna 10 za 30 s, 3. vlna 30 za 1 min, 4. vlna 50 za 1,5 min, 5. vlna 70 za 2 min. Když ubráníš poslední vlnu, vyhráváš; když domeček padne (životy má nad střechou, 5/5), prohráváš. Za každého zabitého
zombíka je 1 penízek do **celkových výdělků** (ukládají se, ukazují se v hlavním menu a utrácí se
v obchodě Hrdinové). Esc = pauza.

Pravidla (ceny, životy, rychlosti, hrdinové) jsou na začátku `src/game.h`.

## Struktura

- `src/main.cpp`: hlavní smyčka a hlavní menu
- `src/game.h`, `src/game.cpp`: hra (pravidla a simulace)
- `src/game_draw.cpp`: kreslení hry a ovládání myší
- `src/hero_shop.h`, `src/hero_shop.cpp`: obchod Hrdinové v menu
- `src/base_screen.h`, `src/base_screen.cpp`: Tvoje základna (rozšíření plochy)
- `src/base_area.cpp`: plocha na stavění (8 políček + koupená)
- `src/gui.h`, `src/gui.cpp`: vzhled (panely, tlačítka, fonty)
- `src/game_state.h`: celý stav hry, který se ukládá
- `src/save.h`, `src/save.cpp`: ukládání a načítání

## Ukládání

Tlačítko **Konec** uloží celý stav hry (vylepšení, budovy, hrdinové, suroviny...)
do `%APPDATA%\HraStaveniZakladny\save.txt` a hru zavře. Uloží se i při zavření okna křížkem.
Při dalším spuštění se stav automaticky načte.

Nové věci k ukládání se přidávají do `GameState` v `src/game_state.h`:
do jedné z map (např. `upgrades["tezba"] = 3`), nebo jako nové pole, které se zapíše do `serialize()`.

## Vývojářské pomůcky

`hra-staveni-zakladny.exe --screenshot menu.png` vykreslí jeden snímek do obrázku a skončí (nic neukládá).

`hra-staveni-zakladny.exe --screenshot hra.png --play 60 --auto-soldiers --auto-merge` navíc spustí hru,
odsimuluje 60 sekund (s `--auto-soldiers` kupuje vojáky, kdykoli je na ně zlato, s `--auto-merge` spojuje
vojáky, když jsou políčka plná, s `--auto-rockets` kupuje raketometníky), vypíše výsledek a vykreslí poslední snímek.
`--shop` / `--base` místo menu vykreslí obchod Hrdinové / Tvoje základna, `--extra-tiles N` přidá (jen v paměti) N políček navíc.
