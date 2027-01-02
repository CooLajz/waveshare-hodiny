# Oznámení o komponentách třetích stran

Na původní kód projektu se vztahuje licence MIT uvedená v kořeni repozitáře.
Následující komponenty a podklady si zachovávají vlastní licence a autorská
oznámení.

## Běhové a sestavovací závislosti

| Komponenta | Verze použitá v projektu | Licence | Zdroj |
| --- | --- | --- | --- |
| Arduino core pro ESP32 | 3.0.7 | LGPL-2.1 | https://github.com/espressif/arduino-esp32 |
| LVGL | 8.3.10 | MIT | https://github.com/lvgl/lvgl |
| PNGdec | 1.0.1 | Apache-2.0 | https://github.com/bitbank2/PNGdec |
| Improv Wi-Fi C++ SDK | revize `17898613a1c17062ca5af295ceb639b16b4930bf` | Apache-2.0 | https://github.com/improv-wifi/sdk-cpp |
| ESP Web Tools | 10.4.0 | Apache-2.0 | https://github.com/esphome/esp-web-tools |

Zdrojové soubory Improv Wi-Fi vložené v `WaveshareHodiny/improv.cpp` a
`WaveshareHodiny/improv.h` jsou odvozené z výše uvedeného původního C++ SDK.

Minifikovaný prohlížečový balíček ESP Web Tools používaný instalátorem na
GitHub Pages je hostovaný přímo v `docs/vendor/esp-web-tools/`. Jeho původní
licence Apache-2.0 je zachována v `docs/vendor/esp-web-tools/LICENSE`.

## MeteoPlaneRadar od Chiptron.cz

Část implementace meteoradaru a mapových podkladů byla převzata a upravena z
projektu MeteoPlaneRadar s otevřeným zdrojovým kódem:

- autor: Petr / Chiptron.cz,
- zdroj: https://github.com/petus/MeteoPlaneRadar,
- web autora: https://chiptron.cz/,
- licence: MIT.

Copyright (c) 2026 Petr / chiptron.cz

Na převzaté a odvozené části se vztahují podmínky MIT licence. Její úplné
znění je součástí souboru `LICENSE` v kořeni tohoto repozitáře. Děkuji
autorovi za zveřejnění zdrojového kódu a inspiraci pro integraci radaru ČHMÚ.

Implementace automatického rozpoznávání desek 2.1/2.8C byla porovnána také
s ovladači tohoto projektu, zejména z hlediska pořadí detekce CST820/GT911,
resetu dotyku a odlišného vertikálního časování panelů.

## Hardwarové podklady Waveshare

Inicializační sekvence panelu ST7701 pro model 2.8C v
`WaveshareHodiny/Display_ST7701Profiles.h` vychází z oficiálního Arduino příkladu
výrobce. Zapojení a registry GT911 byly ověřeny proti stejným podkladům:

- [Dokumentace ESP32-S3-Touch-LCD-2.8C](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8C),
- [Ukázkový projekt výrobce](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8C/ESP32-S3-Touch-LCD-2.8C-Demo.zip).

## Meteorologická data ČHMÚ

Meteoradar používá radarový kompozit MAX_Z poskytovaný Českým
hydrometeorologickým ústavem. Data nejsou součástí licence zdrojového kódu a
vyžadují uvedení zdroje.

Zdroje:
- https://opendata.chmi.cz/meteorology/weather/radar/composite/maxz/hdf5/
- https://opendata.chmi.cz/meteorology/weather/radar/composite/pseudocappi2km/hdf5/
- https://opendata.chmi.cz/meteorology/weather/radar/scl/scl-dbz-mmh.png
- https://opendata.chmi.cz/meteorology/weather/radar/composite/maxz/png/
- https://opendata.chmi.cz/meteorology/weather/radar/composite/maxz/png_masked/

## Radarové kompozity Slovenska a Polska

Slovenský ZMAX poskytuje SHMÚ pod licencí [CC BY 4.0](https://opendata.shmu.sk/README.txt).
Polské produkty [POLRAD CMAX](https://danepubliczne.imgw.pl/pl/datastore?product=HVD_COMPO_CMAX_250.comp.cmax)
a [POLRAD SRI](https://danepubliczne.imgw.pl/pl/datastore?product=HVD_COMPO_SRI.comp.sri) pocházejí z veřejných dat IMGW-PIB.
Server převádí měření do společné projekce. Hodiny přiřazují barvy podle
legend ČHMÚ, [SHMÚ](https://www.shmu.sk/img/radary/data.cmax.png)
a IMGW-PIB POLCOMP CMAX a SRI. Odstíny jsou převedeny do RGB565.

Źródłem pochodzenia danych jest Instytut Meteorologii i Gospodarki Wodnej – Państwowy Instytut Badawczy. Dane Instytutu Meteorologii i Gospodarki Wodnej – Państwowego Instytutu Badawczego zostały przetworzone.

## Mapový podklad meteoradaru

Obrys České republiky vychází z volně použitelných dat Natural Earth 1:10m,
zjednodušených v projektu MeteoPlaneRadar. Obrysy Slovenska a Polska vznikly
zjednodušením hranic Natural Earth 1:10m v generátorech projektu. Souřadnice a
názvy měst pocházejí z GeoNames pod licencí [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Generátory vybírají města a upravují názvy a zkratky pro rozlišení displeje.

Zdroje: https://www.naturalearthdata.com/ · https://www.geonames.org/ ·
https://github.com/petus/MeteoPlaneRadar

## Písma a ikony

| Podklad | Licence | Zdroj |
| --- | --- | --- |
| Montserrat | SIL Open Font License 1.1 | https://github.com/JulietaUla/Montserrat |
| Barlow | SIL Open Font License 1.1 | https://github.com/jpt/barlow |
| Liberation Sans | SIL Open Font License 1.1 | https://github.com/liberationfonts/liberation-fonts |
| DSEG | SIL Open Font License 1.1 | https://github.com/keshikan/DSEG |
| Doto | SIL Open Font License 1.1 | https://github.com/google/fonts/tree/main/ofl/doto |
| Font Awesome Free | ikony: CC BY 4.0; písma: SIL OFL 1.1; kód: MIT | https://fontawesome.com/license/free |

Vygenerovaná data písem LVGL v `ClockCzechFont*.c` používají znaky písma
Montserrat. Volitelná písma hodin používají znaky vygenerované z Barlow Bold
1.408, Liberation Sans Bold 2.1.5, DSEG7 Modern Bold 0.46 a Doto Bold. Přesné
zdrojové soubory písem a jejich licence jsou uložené v `assets/fonts/`.
`ClockNotificationFont22.c` a `ClockNotificationFont30.c` používají Liberation
Sans Bold z `assets/fonts/liberation-sans/` (SIL OFL 1.1).
`ClockIconsFont42.c` používá vybrané znaky Font Awesome Free.

## Meteocons

Ikony počasí vložené ve firmware jsou odvozené z Meteocons ve verzi
`3.0.0-next.10` od Base Miliuse.

Všech 45 animovaných obrázků GIF publikovaných v
`docs/assets/weather-icons/` je vygenerováno ze stejného původního balíčku.
Jejich licence MIT je zachována také vedle publikovaných podkladů v
`docs/assets/weather-icons/LICENSE.txt`.

Zdroj: https://github.com/basmilius/weather-icons

### Původní znění licence MIT

Následující právně závazné znění licence je záměrně ponecháno v původní
angličtině:

MIT License

Copyright (c) 2020-2024 Bas Milius

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
