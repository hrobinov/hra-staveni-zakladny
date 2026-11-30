# Stavění základny

Desktopová hra o stavění základny v C++ s knihovnou [raylib](https://www.raylib.com/).

## Stažení pro hráče

Hotovou hru pro Windows najdeš na GitHubu v sekci **Releases** (soubor `StaveniZakladny-windows.zip`): rozbal ho a spusť `StaveniZakladny.exe`. Nic dalšího se instalovat nemusí. Nové sestavení se vydá samo při každém pushnutí na `master` (`.github/workflows/release.yml`). Uložený postup má každý hráč zvlášť ve své složce `%APPDATA%\HraStaveniZakladny`, takže začíná od nuly a nikomu se nepřepíše.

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

Po spuštění je úvodní obrazovka: **Vytvořit hru** (zadáš jméno, nejvýš 20 znaků), **Načíst hru** (seznam uložených her, naposledy hraná nahoře; popelnice vpravo hru po potvrzení smaže) a **Konec**. Každá hra má svůj postup. Konec v hlavním menu hru uloží a vrátí tě na úvodní obrazovku.


Po **Začít hru** je uprostřed domeček (základna; bez vylepšení jen chudé týpí s 5 životy) a kolem něj 8 políček na stavění.
Na začátku máš 3 zlaťáky (víc s vylepšením Startovní zlato) a každé 3 sekundy přibude další.

**Dlouhodobá vylepšení** v menu platí v každé další hře. Zatím je tam **Startovní zlato**: za 20 výdělků začínáš s 5 zlaťáky, pak za 50 s 10 a nakonec za 200 s 15 zlaťáky. Za 400 výdělků je **2× rychleji**: ve hře pak vpravo od lišty hrdinů přibude tlačítko **2×**, které všechno (i zombíky) zrychlí na dvojnásobek; dalším kliknutím zase normální rychlost.

Dole je lišta hrdinů: klikni na hrdinu (nebo klávesa 1, 2…) a pak klikáním stavíš. Kliknutím na
stejného hrdinu 1. úrovně ho rovnou vylepšíš na 2. úroveň. Pravé tlačítko nebo Esc výběr zruší.
Když nic vybrané nemáš, hrdiny můžeš myší přetahovat; když jednoho pustíš na stejného hrdinu stejné
úrovně, spojí se o úroveň výš.

**Prodej:** pravým tlačítkem na hrdinu nebo budovu (domeček prodat nejde) se hra zastaví a zeptá se
„Chceš to opravdu prodat?“. **Ano** (nebo Enter) prodá za polovinu toho, co to stálo, zaokrouhleno dolů
(voják 1. úrovně 1, 2. úrovně 3, 3. úrovně 6, raketometník 5, sniper 3, vydělávárna 7 zlaťáků);
**Ne** (nebo Esc) nic neudělá a hraje se dál.

**Na koho hrdina střílí:** ve stejném okně (pravé tlačítko na hrdinovi) jsou nahoře dvě tlačítka –
**Nejbližší** (zaměřovač, výchozí) a **Nejnebezpečnější** (červený vykřičník; střílí na zombíka, který
nejvíc zraňuje za sekundu: velký, pak malá svině, pak základní, při shodě na bližšího). Hrdina, který
střílí na nejnebezpečnějšího, má u sebe červený vykřičník. Pravé tlačítko na hrdinovi **v liště** nastaví,
na koho budou střílet nově postavení (ikonka je v liště vlevo nahoře). Když spojíš dva hrdiny, nechá
si nastavení ten, na kterého jsi druhého pustil (při stavění rovnou na hrdinu ten, co už stál).

**Stavět rovnou 2. úroveň:** v obchodě Hrdinové si u vojáka a raketometníka (ti se dají spojovat) můžeš
za 1000 výdělků koupit, že je ve hře postavíš rovnou ve 2. úrovni. Stojí pak tolik co dva dohromady:
voják 2. úrovně 6 zlaťáků, raketometník 2. úrovně 20. Kterou úroveň stavět, vybereš pravým tlačítkem
na hrdinovi v liště (ve stejném okně jako na koho střílí). Postavený na hrdinu stejné úrovně z něj rovnou
udělá o úroveň vyššího.

| Hrdina | Cena ve hře | Zranění | Střílí | Dosah | Odemčení |
|---|---|---|---|---|---|
| Voják 1. / 2. / 3. úrovně (3 / 5 / 8 životů) | 3 zlaťáky | 1 / 1,9 / 2,8 | každé 2 s | 3 políčka | od začátku |
| Raketometník 1. / 2. / 3. úrovně (2 / 3 / 5 životů; hnědý / stříbrný / černý se zlatem) | 10 zlaťáků | 5 / 7 / 10 | každé 4 / 3,5 / 3 s | 2 políčka | menu Hrdinové za 50 výdělků |
| Sniper (2 životy) | 7 zlaťáků | 2 | každé 3 s | 5 políček | menu Hrdinové za 50 výdělků |

**Budovy** v menu: vylepšení domečku – bez vylepšení **týpí** (5 životů, 1 zlaťák každé 3 s), za 30 výdělků **srub** (10 životů, 2 zlaťáky každých 5 s), za dalších 500 **kamenný dům** (20 životů, 3 zlaťáky každých 5 s) – a odemčení budov. Když už máš základní vydělávárnu, dá se tam za 600 výdělků koupit **lepší vydělávárna** (2. úroveň: ve hře 70 zlaťáků, 5 životů, 2 zlaťáky každých 5 s, červená střecha). Pravým tlačítkem na vydělávárnu v liště si pak vybereš, kterou úroveň stavět (v liště je úroveň v kolečku na obrázku). Základní vydělávárna se odemyká za 100 výdělků; ve hře je pak v liště nad hrdiny (klávesa Q), staví se stejně jako hrdinové, jen nejde přesouvat ani spojovat. Stojí 15 zlaťáků, má 3 životy a každých 5 s vydělá 1 zlaťák. Dlouhodobá vydělávárna se odemyká za 200 výdělků (ve hře klávesa E), stojí 30 zlaťáků, má 3 životy a každé 3 s vydělá 1 **výdělek** (fialová mince) – ten jde rovnou do celkových výdělků na vylepšení v menu, ve hře zlato nedává. Zombíci na budovy útočí; po najetí myší na budovu i na domeček se ukážou všechny vlastnosti.

Hrdinové střílí jen na svůj dosah do všech stran (i šikmo); dosah se ukáže, když najedeš myší na políčko. Nad každým hrdinou je vidět, kolik má životů z kolika.
Zombík má 5 životů, bouchá každé 2 s a ubírá 1 život.

**Vlny** v menu: délka a počet zombíků u vln, které jsi v té hře už dohrál (přežil do konce).

**Typy zombíků** v menu: vlastnosti zombíků, které jsi už viděl bojovat (životy, zranění, jak často bouchají). Nad každým zombíkem ve hře je červená čárka s jeho životy, třeba „3,1/5“.

**Tvoje základna** v menu: rozšíření plochy. Na mapce klikneš na políčko vedle své plochy (i šikmo) a koupíš ho za 50 výdělků; ve hře na něm pak můžeš stavět. Plochu jde zvětšovat donekonečna; kamera se ve hře zaměří na celou plochu tak, aby od nejvzdálenějšího políčka bylo vidět aspoň 5 políček do každé strany, a zombíci vylézají ze země kolem ní.

Mapu ve hře posuneš tažením myší po prázdném místě, prostředním tlačítkem nebo klávesami W A S D / šipkami; kolečko myši přibližuje a oddaluje, mezerník vrátí pohled na střed.
Přijde 10 vln a před každou (i před první) je 10 s klidu na stavění; při začátku vlny se uprostřed ukáže velký nápis „N. vlna“. Zombíci se v každé vlně rozloží rovnoměrně: 1. vlna 3 zombíci za 20 s, 2. vlna 10 + 1 velký za 30 s, 3. vlna 30 + 5 velkých za 1 min, 4. vlna 50 + 20 velkých za 1,5 min, 5. vlna 70 + 30 velkých za 2 min. Od 6. vlny je každá vlna o 30 s delší, obyčejných zombíků je 2× víc, velkých o 20 víc a malých sviní o 20 víc: 6. vlna 140 + 50 velkých + 10 malých sviní za 2,5 min, 7. vlna 280 + 70 + 30 za 3 min, 8. vlna 560 + 90 + 50 za 3,5 min, 9. vlna 1120 + 110 + 70 za 4 min, 10. vlna 2240 + 130 + 90 za 4,5 min.

| Zombík | Životy | Zranění | Bouchá | Rychlost | Výdělky za zabití |
|---|---|---|---|---|---|
| Základní | 5 | 1 | každé 2 s | 0,6 políčka/s | 1 |
| Velký | 20 | 10 | každé 2 s | 0,3 políčka/s | 10 |
| Malá svině (černá s kápí, od 6. vlny) | 3 | 2 | každé 0,5 s | 2 políčka/s | 3 |

Když ubráníš poslední vlnu, vyhráváš; když domeček padne (životy má nad střechou, 5/5), prohráváš. Za každého zabitého
zombíka je 1 penízek do **celkových výdělků** (ukládají se, ukazují se v hlavním menu a utrácí se
v obchodě Hrdinové). Esc = pauza.

Pravidla (ceny, životy, rychlosti, hrdinové) jsou na začátku `src/game.h`.

## Struktura

- `src/main.cpp`: hlavní smyčka a hlavní menu
- `src/game.h`, `src/game.cpp`: hra (pravidla a simulace)
- `src/game_draw.cpp`: kreslení hry a ovládání myší
- `src/hero_shop.h`, `src/hero_shop.cpp`: obchod Hrdinové v menu
- `src/base_screen.h`, `src/base_screen.cpp`: Tvoje základna (rozšíření plochy)
- `src/buildings_shop.h`, `src/buildings_shop.cpp`: obchod Budovy (vylepšení domečku, odemčení budov)
- `src/upgrades_screen.h`, `src/upgrades_screen.cpp`: Dlouhodobá vylepšení (Startovní zlato)
- `src/waves_screen.h`, `src/waves_screen.cpp`: obrazovka Vlny (dohrané vlny)
- `src/zombies_screen.h`, `src/zombies_screen.cpp`: obrazovka Typy zombíků
- `src/start_screens.h`, `src/start_screens.cpp`: úvodní obrazovka, nová hra, načtení a smazání hry
- `src/base_area.cpp`: plocha na stavění (8 políček + koupená)
- `src/gui.h`, `src/gui.cpp`: vzhled (panely, tlačítka, fonty)
- `src/game_state.h`: celý stav hry, který se ukládá
- `src/save.h`, `src/save.cpp`: ukládání a načítání

## Ukládání

Každá hra se ukládá do vlastního souboru v `%APPDATA%\HraStaveniZakladny\saves\`. Tlačítko **Konec** v hlavním menu uloží celý stav hry (vylepšení, budovy, hrdinové, suroviny...)
do `%APPDATA%\HraStaveniZakladny\save.txt` a hru zavře. Uloží se i při zavření okna křížkem.
Při dalším spuštění se stav automaticky načte.

Nové věci k ukládání se přidávají do `GameState` v `src/game_state.h`:
do jedné z map (např. `upgrades["tezba"] = 3`), nebo jako nové pole, které se zapíše do `serialize()`.

## Vývojářské pomůcky

`hra-staveni-zakladny.exe --screenshot menu.png` vykreslí jeden snímek do obrázku a skončí (nic neukládá).

`hra-staveni-zakladny.exe --screenshot hra.png --play 60 --auto-soldiers --auto-merge` navíc spustí hru,
odsimuluje 60 sekund (s `--auto-soldiers` kupuje vojáky, kdykoli je na ně zlato, s `--auto-merge` spojuje
vojáky, když jsou políčka plná, s `--auto-rockets` kupuje raketometníky, s `--auto-earners` vydělávárny, s `--auto-long-earners` dlouhodobé vydělávárny), vypíše výsledek a vykreslí poslední snímek.
`--upgrades` vykreslí Dlouhodobá vylepšení, `--start-gold N` nastaví (jen v paměti) úroveň Startovního zlata 0–3.
`--unit-gallery` (s `--screenshot`) nakreslí všechny hrdiny ve všech úrovních vedle sebe, `--fast` zapne v simulaci rychlost 2×, `--slot-menu N` otevře nabídku z pravého tlačítka na liště (0–2 hrdina, 10 vydělávárna).
`--god` v simulaci nedovolí zombíkům zranit domeček (na zkoušku rychlosti s tisíci zombíků; vypíše řádky `RYCHLOST:` a `SNIMEK:`). `--zombies N` ukáže Typy zombíků s prvními N druhy, `--waves N` obrazovku Vlny s N dohranými vlnami.
`hra-staveni-zakladny.exe --selftest-units` vyzkouší spojování raketometníků, stavění rovnou 2. úrovně, cílení (nejbližší / nejnebezpečnější), lepší vydělávárnu, kamenný domeček, rychlost 2× a dlouhodobou vydělávárnu a vypíše výsledek (nic neukládá).
`--sell` pak otevře prodej prvního hrdiny / budovy, `--sell-now` ho rovnou prodá (vypíše řádek `PRODEJ:`).
`--shop` / `--base` místo menu vykreslí obchod Hrdinové / Tvoje základna, `--extra-tiles N` přidá (jen v paměti) N políček navíc.
