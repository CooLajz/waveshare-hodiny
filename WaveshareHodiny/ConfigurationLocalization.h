#pragma once

#include <Arduino.h>

const char CONFIGURATION_LOCALIZATION_JS[] PROGMEM = R"JS(
(() => {
  const en = {
    "Budík":"Alarm",
    "Budíky zapnuté":"Alarms enabled",
    "Zapnutí a vypnutí se ukládá ihned.":"Enabling and disabling is saved immediately.",
    "Neplatný stav budíku.":"Invalid alarm state.",
    "Stav budíku se nepodařilo uložit.":"The alarm state could not be saved.",
    "Přidat budík":"Add alarm",
    "Čas budíku":"Alarm time",
    "Vyberte alespoň jeden den.":"Select at least one day.",
    "Nastavte čas a dny opakování. Budík zastavíte ťuknutím na displej. Bez zásahu se vypne po 10 minutách.":"Set the time and repeat days. Tap the display to stop the alarm. It stops automatically after 10 minutes.",
    "Časy platí v časovém pásmu hodin. Změny potvrďte tlačítkem Uložit.":"Times use the clock time zone. Confirm changes with Save.",
    "Po":"Mon",
    "Út":"Tue",
    "St":"Wed",
    "Čt":"Thu",
    "Pá":"Fri",
    "So":"Sat",
    "Ne":"Sun",
    "Zapnuto":"On",
    "Odstranit":"Remove",

    "Načítám obrázek…":"Loading image…",
    "Nahrávání pozadí do hodin":"Uploading background to clock",
    "Během přenosu a ukládání se displej hodin dočasně deaktivuje a zůstane černý. Po dokončení se automaticky znovu aktivuje.":"During transfer and saving, the clock display temporarily turns off and stays black. It automatically turns on again when finished.",
    "Ukládám obrázek do hodin…":"Saving image to clock\u2026",
    "Obnovuji displej…":"Restoring display\u2026",
    "Hotovo. Displej se vrací do původního stavu.":"Done. The display is returning to its previous state.",
    "Obnovení displeje se nepodařilo potvrdit. Zkontrolujte hodiny.":"Display recovery could not be confirmed. Check the clock.",
    "Přenos byl ukončen. Hodiny obnoví displej automaticky.":"The transfer has ended. The clock will restore its display automatically.",

    "Vzdálenost stínu":"Shadow distance",
    "Mohutnost stínu":"Shadow spread",
    "Rozšíří obrys stínu do všech stran, bez změny vzdálenosti.":"Expands the shadow outline in every direction without changing its distance.",
    "Větší odsazení stínu zvýrazní vystoupení prvků nad obrázkem.":"A larger shadow offset makes elements stand out above the image.",
    "Barva oblouku a čar":"Arc and divider color",
    "Barva podkladu":"Background color","Použije se bez obrázku. Výchozí namodralá barva: #000A14.":"Used without an image. Default bluish color: #000A14.",
    "Pouze hodiny":"Clock only","Skryje údaje a ikony. Aktualizace dat pokračuje, animace počasí se pozastaví.":"Hide data and icons. Data updates continue; weather animation is paused.",
    "Obrázek na pozadí":"Background image",
    "Společné pozadí pro analogový a digitální ciferník. V červeném nočním režimu se úplně skryje.":"Shared background for analog and digital faces. Hidden completely in red night mode.",
    "Posunutím obrázku upravte výřez pro kulatý displej 480 × 480. Náhled slouží pouze pro přiblížení a výřez; viditelnost a stíny sledujte přímo na hodinách.":"Drag to crop for the round 480 × 480 display. This preview is only for zoom and crop; check visibility and shadows directly on the clock.",
    "Vybrat obrázek":"Choose image",
    "Přiblížení":"Zoom",
    "Viditelnost obrázku":"Image visibility",
    "Síla stínu prvků":"Element shadow strength",
    "0 % vypne stíny textů, ikon a ručiček.":"0% disables text, icon and hand shadows.",
    "Použít pozadí":"Enable background",
    "Analogový":"Analog",
    "Nahrát pozadí do hodin":"Upload background to clock",
    "Odstranit obrázek":"Remove image",
    "Po puštění posuvníku se viditelnost a stíny zobrazí na hodinách s již nahraným obrázkem. Nastavení potvrďte tlačítkem Uložit nastavení. Nový výřez nahrajte tlačítkem Nahrát pozadí do hodin.":"Release a slider to preview visibility and shadows on the clock using the uploaded image. Confirm settings with Save settings. Upload a new crop with Upload background to clock.",
    "Náhled na hodinách je dočasný a používá již nahraný obrázek. Nastavení potvrďte tlačítkem Uložit nastavení.":"The clock preview is temporary and uses the uploaded image. Confirm the settings with Save settings.",
    "Záloha obsahuje obrázek i nastavení pozadí, také při vypnutém pozadí.":"Backups include the image and background settings, even when the background is disabled.",
    "Obrázek se nepodařilo načíst.":"Could not load the image.",
    "Neplatná velikost obrázku.":"Invalid image size.",
    "Vyberte JPG, PNG nebo WebP do 20 MB.":"Choose a JPG, PNG or WebP up to 20 MB.",
    "Výřez je připravený. Změny potvrďte tlačítkem Nahrát pozadí do hodin.":"Crop ready. Confirm changes with Save background.",
    "Odstranit uložený obrázek pozadí?":"Remove the saved background image?",
    "Připravuji nahrávání…":"Preparing upload…",
    "Nahrávám obrázek…":"Uploading image…",
    "Obrázek byl odstraněn.":"Image removed.",
    "Pozadí bylo uloženo do hodin.":"Background saved to the clock.",

    "Notifikace na displeji":"Display notification",
    "Titulek":"Title",
    "Text zprávy":"Message",
    "Nový řádek vložíte klávesou Enter.":"Press Enter to insert a line break.",
    "Barva textu":"Text color",
    "Doba zobrazení (s)":"Display duration (s)",
    "0 = do klepnutí na displej.":"0 = until the display is tapped.",
    "Délka pípnutí (ms)":"Beep duration (ms)",
    "0 = bez zvuku.":"0 = silent.",
    "Test":"Test",
    "URL pro notifikaci (POST)":"Notification URL (POST)",
    "Kopírovat URL":"Copy URL",
    "JSON požadavku":"Request JSON",
    "Kopírovat JSON":"Copy JSON",
    "Odešlete metodou POST s Content-Type: application/json. URL obsahuje ovládací secret.":"Send a POST with Content-Type: application/json. The URL contains the control secret.",
    "URL ovládacího API není dostupná. Obnovte stránku.":"The control API URL is unavailable. Reload the page.",
    "Odesílám notifikaci…":"Sending notification…",
    "Notifikaci se nepodařilo odeslat.":"Could not send the notification.",
    "Notifikace byla odeslána do hodin.":"Notification sent to the clock.",
    "Odeslání nebylo potvrzeno. Zkontrolujte displej před dalším pokusem.":"Delivery was not confirmed. Check the display before retrying.",
    "Zkopírováno.":"Copied.",
    "Text je označený. Zkopírujte jej ručně.":"The text is selected. Copy it manually.",
    "Předpověď":"Forecast",
    "Přednostní entita teploty z HA":"Preferred HA temperature entity",
    "Hodinová předpověď pochází z Open-Meteo pro vybranou polohu. Aktuální počasí používá aktivní HA weather, jinak Open-Meteo.":"Hourly forecasts use Open-Meteo for the selected location. Current conditions use active HA weather, otherwise Open-Meteo.",
    "Volitelné. Tato teplota má přednost před HA weather. Při nedostupnosti se použije HA weather, poté Open-Meteo. Podporované jednotky: °C, °F a K. Hodnoty ostatních polí se nepoužívají.":"Optional. This temperature takes priority over HA weather. If unavailable, HA weather is used, then Open-Meteo. Supported units: °C, °F and K. Other display fields are never used.",
    "Teplotní entita předpovědi musí být sensor entita.":"The forecast temperature entity must be a sensor entity.",
    "Hodinová předpověď":"Hourly forecast",
    "Secret je uložený v zařízení a je součástí šifrované kompletní zálohy.":"The secret is stored on the device and included in the encrypted full backup.",
    "Kompletní nastavení včetně přístupových údajů a uloženého obrázku. Bez nastavení Wi-Fi. Při obnově obrázku se displej dočasně vypne.":"Complete settings including credentials and the saved image. Wi-Fi is excluded. The display temporarily turns off while restoring the image.",
    "Šifrovaná záloha obsahuje přístupové údaje. Wi-Fi zůstává beze změny.":"Encrypted backups include credentials. Wi-Fi remains unchanged.",
    "Přetáhněte soubor sem nebo vyberte soubor":"Drop a file here or choose a file",
    "Obnovuji obrázek. Displej je dočasně vypnutý.":"Restoring the image. The display is temporarily off.",
    "Zálohuji obrázek…":"Backing up the image…",
    "Ověřuji zálohu…":"Verifying the backup…",
    "Dokončuji zálohu…":"Finalizing the backup…",
    "Přenos zálohy byl přerušen. Spusťte obnovu znovu.":"Backup transfer was interrupted. Start the restore again.",
    "Heslo zálohy":"Backup password",
    "Potvrzení hesla":"Confirm password",
    "Alespoň 8 znaků. Heslo si uschovejte, bez něj zálohu nelze obnovit.":"At least 8 characters. Keep the password: the backup cannot be restored without it.",
    "Zobrazit heslo":"Show password",
    "Průběh operace":"Operation progress",
    "Zrušit":"Cancel",
    "Zavřít":"Close",
    "Exportovat":"Export",
    "Importovat":"Import",
    "Otevřít nastavení":"Open settings",
    "Heslo zálohy musí mít 8 až 128 znaků a nejvýše 256 bajtů.":"The backup password must contain 8–128 characters and at most 256 bytes.",
    "Identifikátor uložení není platný.":"The save identifier is invalid.",
    "Nesprávné heslo nebo poškozená záloha.":"Incorrect password or corrupted backup.",
    "Obnovu se nepodařilo uložit. Původní nastavení zůstalo zachované.":"The restore could not be saved. The original settings were preserved.",
    "Operace nebyla nalezena. Výsledek obnovy zatím není potvrzen.":"Operation not found. The restore result has not been confirmed.",
    "Pro zálohu není dostatek paměti.":"There is not enough memory for the backup.",
    "Schéma zálohy není podporované. Použijte kompatibilní firmware.":"The backup schema is not supported. Use compatible firmware.",
    "Struktura zálohy není platná nebo obsahuje nepodporované položky.":"The backup structure is invalid or contains unsupported fields.",
    "Záloha obsahuje neplatné nastavení. Nic nebylo změněno.":"The backup contains invalid settings. Nothing was changed.",
    "V záloze s obrázkem chybí nastavení pozadí.":"The backup contains an image but is missing its background settings.",
    "Záznam nastavení pozadí v záloze je neplatný.":"The backup contains invalid background settings.",
    "Přítomnost obrázku neodpovídá nastavení pozadí v záloze.":"The image does not match the background settings in the backup.",
    "Připravený obrázek se nepodařilo přečíst.":"The staged image could not be read.",
    "Kontrolní součet připraveného obrázku nesouhlasí.":"The checksum of the staged image does not match.",
    "Nastavení pozadí se nepodařilo připravit k uložení.":"The background settings could not be staged for saving.",
    "Zálohování nebo obnova právě probíhá.":"A backup or restore is in progress.",
    "Zálohu se nepodařilo připravit. Nic nebylo změněno.":"The backup could not be prepared. Nothing was changed.",
    "Šifrování zálohy se nepodařilo.":"Backup encryption failed.",
    "Aktuální firmware":"Current firmware",
    "Firmware zálohy":"Backup firmware",
    "Schéma konfigurace":"Configuration schema",
    "Vytvořeno":"Created",
    "Čas nebyl synchronizovaný":"Clock was not synchronized",
    "Dešifruji a kontroluji zálohu…":"Decrypting and validating the backup…",
    "Exportuje se uložené nastavení. Neuložené změny nejprve uložte.":"The stored settings will be exported. Save any pending changes first.",
    "Formát zálohy není podporovaný.":"The backup format is not supported.",
    "Hlavička je čitelná. Pravost a celý obsah ověří hodiny pomocí hesla.":"The header is readable. The clock will verify its authenticity and all contents using the password.",
    "Nahrávám zálohu…":"Uploading the backup…",
    "Nastavení je uložené. Čekám na restart a ověření obnovy…":"Settings are saved. Waiting for restart and restore verification…",
    "Obnova je dokončená a ověřená po restartu. Wi-Fi zůstala beze změny.":"Restore completed and verified after restart. Wi-Fi was not changed.",
    "Obnova je ověřená. Web byl podle zálohy vypnut; povolte jej na displeji hodin.":"Restore verified. The backup disabled web access; enable it on the clock display.",
    "Ověřuji výsledek předchozí operace…":"Checking the result of the previous operation…",
    "Prohlížeč nepodporuje bezpečný identifikátor operace.":"This browser does not support secure operation identifiers.",
    "Připravuji šifrovanou zálohu…":"Preparing the encrypted backup…",
    "Soubor se zkontroluje před změnou nastavení.":"The file will be validated before any settings change.",
    "Starší nešifrovaná záloha: neobsahuje přístupové údaje. Po obnově může být nutné je doplnit.":"Legacy unencrypted backup: credentials are not included. You may need to enter them after restoring.",
    "Starší záloha byla obnovena. Přístupové údaje případně doplňte v nastavení.":"Legacy backup restored. Enter any missing credentials in settings.",
    "Ukládání právě probíhá.":"Settings are being saved.",
    "Uložení nebylo potvrzeno. Zadané hodnoty zůstávají ve formuláři.":"Saving was not confirmed. Your entered values remain in the form.",
    "Výsledek operace zatím není potvrzen. Obnovte stránku pro opětovné ověření; import neopakujte.":"The operation result is not confirmed yet. Reload the page to check again; do not repeat the import.",
    "Záloha je připravená. Export můžete zopakovat pro nové stažení.":"The backup is ready. You can repeat the export to download a new copy.",
    "Šifrovaná záloha byla exportována. Heslo si uschovejte odděleně.":"Encrypted backup exported. Store its password separately.",
    "Šifruji zálohu…":"Encrypting the backup…",
    "Nastavení není platné nebo je úložiště zaneprázdněné.":"Settings are invalid or storage is busy.",
    "Nastavení se nepodařilo uložit. Původní nastavení zůstalo zachované.":"Settings could not be saved. The original settings were preserved.",
    "Původní nastavení nelze bezpečně načíst.":"The original settings cannot be loaded safely.",
    "Formulář obsahuje příliš dlouhé nebo neplatné pole.":"The form contains an oversized or invalid field.",
    "Záloha pochází z novějšího firmware. Obnova je možná pouze při podporovaném schématu.":"This backup was created by newer firmware. Restore is possible only with a supported schema.",
    "Formát času":"Time format",
    "24 hodin":"24-hour",
    "12 hodin (AM/PM)":"12-hour (AM/PM)",
    "Vzhled displeje":"Display appearance","Jednotky počasí":"Weather units","Metrické":"Metric","Americké (US)":"US customary","Neměnit jednotky":"Keep existing units","Neměnit jednotky (°C)":"Keep existing units (°C)","Neměnit jednotky (°F)":"Keep existing units (°F)",
    "Desetinný oddělovač":"Decimal separator","Automaticky podle jazyka":"Automatic by language","Čárka (23,5)":"Comma (23,5)","Tečka (23.5)":"Dot (23.5)",
    "Profil jednotek nebo desetinný oddělovač není platný.":"Invalid unit profile or decimal separator.",
    "Název entity z Home Assistantu":"Home Assistant entity name","Podle entity":"From the entity",
    "Ikona počasí":"Weather icon",
    "Formát data LCD":"LCD date format",
    "Varianty bez úvodních nul zachovají prázdné pozice a podkres číslic.":"Formats without leading zeros retain blank positions and inactive segments.",
    "Pevné pozice dne":"Fixed weekday positions",
    "Podkladový rastr počasí":"Weather background grid",
    "Počet míst LCD":"LCD digit positions",
    "Číslice před desetinným oddělovačem. Mínus využije volnou pozici, jinak se zobrazí před číslem. Prázdná místa zůstanou zhasnutá.":"Digits before the decimal separator. Minus uses a free position, or appears before the number when all positions are occupied. Empty positions remain unlit.",
    "Barva pozadí LCD":"LCD background color",
    "Barva popředí LCD":"LCD foreground color",
    "Levá hodnota LCD":"Left LCD value",
    "Pravá hodnota LCD":"Right LCD value",
    "Počet míst vlevo":"Left digit slots",
    "Počet míst vpravo":"Right digit slots",
    "Spodní A":"Bottom A",
    "Spodní ukazatel LCD":"LCD bottom indicator",
    "Počet dílků ukazatele":"Indicator segment count",
    "Minimum ukazatele":"Indicator minimum",
    "Maximum ukazatele":"Indicator maximum",
    "Maximum musí být větší než minimum.":"Maximum must be greater than minimum.",
    "Dílky ukazují zaplnění rozsahu. Pod ukazatelem je název s jednotkou, bez aktuálního čísla.":"Segments show the filled range. The name and unit appear below, without the current number.",
    "Spodní B":"Bottom B",
    "Intenzita podkresu LCD":"LCD inactive segment intensity",
    "Animované přechody obrazovek a ciferníků":"Animated screen and clock face transitions",
    "Plynulý posun při přepínání ciferníků a při ručním i automatickém přepínání hodin a meteoradaru.":"Smooth slide when switching clock faces and during manual or automatic clock/radar switching.",
    "Příklad:":"Example:",
    "Barva monochromatické ikony":"Monochrome icon color","Společná pro digitální i analogové hodiny.":"Shared by digital and analog clocks.","Barva ikony místnosti":"Room icon color","Použije se pro ikony jiné než počasí.":"Used for icons other than weather.",
    "Uložit změny":"Save changes","Načítám konfiguraci…":"Loading configuration…","Čekám na aktuální nastavení zařízení.":"Waiting for the current device settings.","Zkusit znovu":"Try again",
    "Nastavení hodin":"Clock settings","Obecné":"General","Místnosti":"Rooms","Hodnoty":"Values","Počasí":"Weather","Meteoradar":"Radar","Displej":"Display","Systém":"System",
    "Zdroj dat":"Data source","Zdroj hodnot na dashboardu":"Dashboard data source","Open-Meteo s TMEP.cz":"Open-Meteo with TMEP.cz","Open-Meteo a TMEP.cz":"Open-Meteo and TMEP.cz","Detail Open-Meteo":"Open-Meteo detail","Detail TMEP.cz":"TMEP.cz detail","Open-Meteo funguje bez účtu. Volitelně k němu lze přidat vlastní čidla TMEP.cz.":"Open-Meteo works without an account. Your own TMEP.cz sensors can be added optionally.",
    "Exportní URL":"Export URL","Vložte celý exportní odkaz z TMEP.cz":"Paste the complete TMEP.cz export URL","Exportní URL zatím není uložená":"No export URL has been stored yet","Exportní URL je uložená":"The export URL is stored","Uložená exportní URL je funkční":"The stored export URL is working","Vložte pouze při změně":"Paste only to replace it","Ověřit a načíst čidla":"Verify and load sensors","Odebrat TMEP.cz":"Remove TMEP.cz","Odebírám TMEP.cz…":"Removing TMEP.cz…","Opravdu odebrat TMEP.cz a smazat uloženou exportní URL?":"Remove TMEP.cz and delete the stored export URL?","TMEP.cz bylo odebráno. Pozice používají výchozí hodnoty Open-Meteo.":"TMEP.cz was removed. The slots now use the default Open-Meteo values.","Vložte URL ze sekce „Rozšířený JSON – se všemi čidly“. Po ověření se hodnoty TMEP objeví přímo ve výběrech hodnot počasí.":"Paste the URL from the ‘Extended JSON – with all sensors’ section. After verification, TMEP values appear directly in the weather value selectors.","Načítám čidla TMEP…":"Loading TMEP sensors…","uložená hodnota":"saved value","Napětí":"Voltage","Hodnota 1":"Value 1","Hodnota 2":"Value 2","Hodnota 3":"Value 3","Záloha byla exportována bez Home Assistant tokenu, exportní URL TMEP.cz, hesla webu a secretu ovládacího API.":"The backup was exported without the Home Assistant token, TMEP.cz export URL, web password or control API secret.",
    "Adresa Home Assistantu":"Home Assistant URL","Zadejte nový token":"Enter a new token","Token zatím není uložen":"No token has been stored yet","Otestovat připojení":"Test connection","Ověření zkontroluje adresu a token. ID entit zadejte ručně; token se po uložení už nezobrazí.":"The test checks the URL and token. Enter entity IDs manually; the token is not displayed after saving.",
    "Poloha zařízení":"Device location","Letní čas se přepíná automaticky podle polohy.":"Daylight saving time changes automatically according to the location.","Časové pásmo:":"Time zone:","Zjišťuje se podle polohy…":"Resolving from the location…","Časové pásmo není podporované. Vyhledejte polohu znovu.":"The time zone is not supported. Search for the location again.","Město":"City","Poloha určuje časové pásmo hodin, střed meteoradaru a při použití Open-Meteo také místo pro počasí.":"The location determines the clock time zone, radar center and, when using Open-Meteo, the weather location.","Vyhledat město":"Search city","Výchozí lokalita: Brno, Česko":"Default location: Brno, Czechia",
    "Entita počasí":"Weather entity","Používá se pro ikonu počasí u obou horních hodnot.":"Used for the weather icon for both top values.","Provedení ikon počasí":"Weather icon style","Statické monochromatické ikony":"Static monochrome icons","Animované Flat":"Animated Flat","Animované Line":"Animated Line","Animované monochromatické":"Animated monochrome","Statické ikony jsou uložené přímo ve firmware. V nočním režimu se pro animované ikony vždy použije Monochrome.":"Static icons are stored in the firmware. Animated icons always use Monochrome in night mode.","Prohlédnout tento styl":"View this style",
    "Výběr meteoradaru":"Radar selection",
    "Automaticky podle polohy":"Automatic by location",
    "ČHMÚ – Česko":"CHMI – Czechia",
    "V automatickém režimu se radar mimo Česko, Slovensko a Polsko nezobrazuje. Vyberte některý ze tří radarů.":"In automatic mode the radar is hidden outside Czechia, Slovakia and Poland. Select one of the three radars to display it.",
    "Hodiny meteoradar nezobrazují ani nestahují snímky na pozadí.":"The clock hides the radar and stops downloading frames in the background.",
    "Poloha pro počasí se nezmění. Pokud město leží mimo mapu radaru, přiblížení se zaměří na střed vybrané země.":"Your weather location stays the same. If your city is outside the radar map, zoomed views use the center of the selected country.",
    "Výběr radaru a rozsah se projeví po uložení změn.":"Save changes to apply the selected radar and range.",
    "Výběr meteoradaru není platný.":"Invalid radar selection.",
    "Meteoradar není aktivní. Vyberte radar a uložte změny.":"Radar is inactive. Select a radar and save changes.",
    "IMGW – Polsko":"IMGW – Poland",
    "Česká":"Czech",
    "Slovenská":"Slovak",
    "Polská":"Polish",
    "Legenda na displeji":"Legend on display",
    "Vlevo (svisle)":"Left (vertical)",
    "Vpravo (svisle)":"Right (vertical)",
    "Vypnutá":"Off",
    "Dole (vodorovně)":"Bottom (horizontal)",
    "Automaticky":"Automatic",
    "Automatická škála odpovídá zvolenému radaru. Při přímém načítání PNG z ČHMÚ se vždy použijí české barvy.":"Automatic uses the selected radar’s colors. Direct PNG downloads from CHMI always use the Czech scale.",
    "Barevná škála nebo umístění legendy není platné.":"Invalid radar color scale or legend position.",
    "Varianta snímku IMGW":"IMGW radar product",
    "CMAX – maximální odrazivost":"CMAX – maximum reflectivity",
    "SRI – srážky u země":"SRI – surface precipitation",
    "CMAX ukazuje nejsilnější odraz v celém sloupci. SRI odhaduje intenzitu srážek u země. Obě varianty poskytuje IMGW-PIB. Dostupných je nejvýše 10 snímků.":"CMAX shows the strongest echo in the entire column. SRI estimates precipitation intensity near the ground. IMGW-PIB provides both products. Up to 10 frames are available.",
    "Původ a zpracování dat IMGW":"IMGW source and data processing",
    "Šrafovat oblasti bez dat":"Hatch areas without data",
    "Zapnutím zvýrazníte místa bez radarových dat šedými čarami. Jinak zůstanou černá.":"Enable gray hatching to highlight areas without radar data. Otherwise they stay black.",
    "Nastavení šrafování meteoradaru není platné.":"Invalid radar hatching setting.",
    "Nový snímek se kontroluje každých 5 minut.":"The clock checks for a new frame every 5 minutes.",
    "Meteoradar":"Precipitation radar","SHMÚ – Slovensko":"SHMU – Slovakia","Radarová data SHMÚ (CC BY 4.0) poskytuje server Nebovidy Radar. Dostupných je nejvýše 10 snímků.":"SHMU radar data (CC BY 4.0) is served by Nebovidy Radar. Up to 10 frames are available.","Načítání radarových dat":"Radar data retrieval","Další pokus o vlastní server":"Next attempt to use our server","Přímo ČHMÚ":"Directly from CHMI","Vlastní server":"Our server","Při příští aktualizaci":"On next refresh","Meteoradar ČHMÚ":"CHMI precipitation radar","Rozsah meteoradaru":"Radar range","ČR":"Czechia","Právě zobrazený rozsah":"Currently displayed range","Uložený výchozí rozsah":"Saved default range","Načítám stav rozsahu…":"Loading range status…","Počet snímků":"Frame count","1 = statický snímek, 2 až 15 = animace (Slovensko a Polsko nejvýše 10).":"1 = static image, 2–15 = animation (Slovakia and Poland: at most 10).","Pauza animace":"Animation pause","0 = bez pauzy, maximálně 30 sekund.":"0 = no pause, maximum 30 seconds.","Viditelnost mapy":"Map opacity","0 % mapu skryje, radarové srážky zůstanou viditelné.":"0% hides the map while radar precipitation remains visible.","Zdroj a obnovování":"Source and refresh",
    "Hodnota vlevo":"Left value","Hodnota vpravo":"Right value","Název":"Name","Barva ikony":"Icon color","Ikona":"Icon","Domeček":"Home","Sedačka":"Sofa","Postel":"Bed","Kuchyně":"Kitchen","Bez ikony":"No icon",
    "Měřená hodnota A":"Measured value A","Měřená hodnota B":"Measured value B","Předvolba":"Preset","Vlastní":"Custom","Entita":"Entity","Typ":"Type","Home Assistant entita":"Home Assistant entity","Vlastní název":"Custom name","Suffix":"Suffix","Jednotka":"Unit","Desetinná místa":"Decimal places","Barevná škála":"Color scale","Přidat barvu":"Add color","+ Přidat barvu":"+ Add color","Maximálně 10 bodů. Mezi body se barvy plynule prolínají.":"Up to 10 points. Colors blend smoothly between points.","Hodnota":"Value","Barva":"Color",
    "Jas a režim DEN/NOC":"Brightness and DAY/NIGHT mode","Denní jas":"Day brightness","Noční jas":"Night brightness","Automatický režim":"Automatic mode","Automaticky den/noc":"Automatic day/night","Podle východu a západu slunce pro zvolené město":"Based on sunrise and sunset for the selected city","Podle vybrané entity slunce":"Based on the selected sun entity","Vzhled v noci":"Night appearance","Vzhled nočního režimu":"Night mode appearance","Červený noční vzhled":"Red night appearance","Červený displej":"Red display","Pouze snížit jas":"Brightness only","Platí pro automatické i ruční přepínání denního a nočního režimu.":"Applies to both automatic and manual day/night switching.","SUN entita":"Sun entity","Entita světla":"Light entity","Entita světla nebo skupiny (volitelné)":"Light or group entity (optional)","V nočním čase stav ON dočasně použije denní režim; OFF vrátí noční režim.":"At night, ON temporarily uses day mode; OFF returns to night mode.","Posun východu slunce":"Sunrise offset","Posun západu slunce":"Sunset offset","Offset ráno":"Morning offset","Offset večer":"Evening offset","− dříve, + později":"− earlier, + later","Časy přechodů zatím nejsou načtené.":"Transition times have not been loaded yet.",
    "Typ hodin":"Clock type","Digitální":"Digital","Analogové":"Analog","Digitální ciferník":"Digital clock face","Analogový ciferník":"Analog clock face","Tón ciferníku":"Dial tone","Tón analogového ciferníku":"Analog dial tone","Určuje zářivý tón ciferníku.":"Sets the luminous tone of the dial.","Barva ručiček":"Hand color","Plné ručičky použijí barevný nádech, obrysové přímo vybranou barvu.":"Filled hands use a tinted layered appearance; outline hands use the selected color directly.","Platí pouze pro analogový ciferník.":"Applies only to the analog clock face.","Kliknutí vzhled okamžitě ukáže na displeji. Do paměti se uloží až tlačítkem Uložit.":"Selecting a style previews it on the display immediately. It is stored only after pressing Save.","Přepínám vzhled na displeji…":"Switching the display style…","Náhled je aktivní pouze do restartu. Uloží se až tlačítkem Uložit.":"The preview remains active only until restart. It is stored after pressing Save.",
    "Barva značek":"Marker color","Samostatná barva značek 12/3/6/9.":"Independent color for the 12/3/6/9 markers.","Značky 12/3/6/9":"Markers at 12/3/6/9","Zobrazovat značky 12/3/6/9":"Show markers at 12/3/6/9","Zvýrazní hlavní čtvrtiny ciferníku samostatnou vrstvou.":"Highlights the four cardinal positions with a separate layer.","Tónované výplně ciferníku":"Tinted dial fills","Tónované výplně ručiček":"Tinted hand fills","Světlé značky ciferníku použijí zesvětlený tón ciferníku. Vypnuto zachová bílé výplně.":"Use a lighter dial tone for the dial markers. Disabled preserves white fills.","Plné ručičky použijí zesvětlenou barvu ručiček. Vypnuto zachová bílé výplně; obrysové ručičky se nemění.":"Use a lighter hand color for filled hands. Disabled preserves white fills; outline hands are unchanged.","Tónovat světlé části ciferníku a ručiček":"Tint dial and hand highlights","Světlé části ciferníku a plných ručiček použijí zesvětlenou zvolenou barvu. Vypnuto zachová původní bílé výplně.":"Use a lighter shade of the selected colors for dial and filled-hand highlights. Keep disabled for the original white fills.","Obrysové ručičky":"Outline hands","Zobrazovat ručičky bez výplně":"Show hands without fill","Ponechá zářivé obrysy a hodnoty pod středem ručiček zůstanou čitelnější.":"Keeps luminous outlines so values beneath the center of the hands remain easier to read.","Jednotná barva hodnot":"Unified value color","Použít tón ciferníku pro všechny analogové hodnoty":"Use the dial tone for all analog values","Datum, počasí a všechny hodnoty použijí tón ciferníku.":"Date, weather and all values use the dial tone.","Hodnoty nad ručičkami":"Values above hands","Zobrazovat analogové hodnoty nad ručičkami":"Show analog values above the hands","Text zůstane čitelný nad ručičkami díky jemnému černému obrysu.":"Text remains readable above the hands thanks to a subtle black outline.","Přepínám pořadí hodnot a ručiček…":"Switching the value and hand layers…",
    "Hodiny a datum":"Clock and date","Vzhled hodin":"Clock appearance","Vzhled digitálních hodin":"Digital clock appearance","Font hodin":"Clock font","Změna se projeví ihned. Trvale ji uloží tlačítko Uložit.":"Changes apply immediately. Use Save to keep them permanently.",
    "Změna se projeví po uložení bez restartu.":"The change takes effect after saving without a restart.","Barva hodin":"Clock color","Efekt dvojtečky":"Colon effect","Dvojtečka hodin":"Clock colon","Bez efektu":"No effect","Neblikat":"Steady","Blikání":"Blink","Blikat":"Blink","Plynulé stmívání":"Smooth fade","Pohasínat":"Fade","Blikání je bez přechodu, pohasínání je plynulé.":"Blinking is immediate; fading is smooth.","Zobrazit úvodní nulu":"Show leading zero","Úvodní nula hodiny":"Leading hour zero","Například 08:15 místo 8:15.":"For example, 08:15 instead of 8:15.","Formát data":"Date format","Čtvrtek, 20. srpna":"Thursday, August 20","20. srpna 2026":"August 20, 2026","Čtvrtek, 20. srpna 2026":"Thursday, August 20, 2026","Nezobrazovat datum":"Hide date","Barva data":"Date color","Skrýt datum":"Hide date",
    "Vteřiny":"Seconds","Efekt vteřin":"Seconds effect","Vypnuto":"Off","Klasické tečky":"Classic dots","Plynulá čára":"Smooth line","Kometa":"Comet","Vteřiny lze přepnout také přímo na hodinách.":"Seconds can also be changed directly on the clock.","Pozadí vteřin":"Seconds background","Aktivní vteřina":"Active second","Velikost pozadí":"Background size","Velikost aktivní":"Active size","Jas pozadí":"Background brightness","0 = pozadí vypnuto, 255 = maximální jas":"0 = background off, 255 = maximum brightness","Jas aktivní":"Active brightness","Velikost tečky":"Dot size","Barva pozadí":"Background color","Barva aktivní":"Active color","Uložit nastavení":"Save settings",
    "Automatické střídání hodin a radaru":"Automatic clock and radar rotation","Automatické střídání obrazovek":"Automatic screen rotation","Automaticky střídat obrazovky":"Rotate screens automatically","Předpověď zobrazit":"Show forecast for","Počet sekund. 0 = vynechat při automatickém střídání.":"Duration in seconds. 0 = skip during automatic rotation.","Střídá hodiny, předpověď a meteoradar. Hodnota 0 danou obrazovku vynechá. Pokud jsou všechny hodnoty 0, střídání je neaktivní.":"Rotates the clock, forecast and radar. Set a duration to 0 to skip that screen. If all durations are 0, rotation is inactive.","Časy automatického střídání musí být od 0 do 3600 sekund. Nula obrazovku vynechá.":"Rotation durations must be between 0 and 3600 seconds. Zero skips the screen.","Automaticky střídat":"Rotate automatically","Automaticky střídat hodiny a meteoradar":"Automatically rotate the clock and radar","Po zapnutí se hodiny a meteoradar střídají v samostatně nastavených intervalech.":"When enabled, the clock and radar rotate using independently configured intervals.","Hodiny zobrazit":"Show clock for","Radar zobrazit":"Show radar for","Meteoradar zobrazit":"Show radar for","Počet sekund, po které zůstanou zobrazené hodiny.":"Number of seconds the clock remains visible.","Počet sekund, po které zůstane zobrazený radar.":"Number of seconds the radar remains visible.","Minimální počet sekund. Rozběhnutá animace se vždy dokončí včetně koncové pauzy.":"Minimum number of seconds. A running animation always completes, including its final pause.",
    "Firmware":"Firmware","Aktuální verze":"Current version","Verze na serveru":"Server version","Nezkontrolováno":"Not checked","Automatická aktualizace":"Automatic update","Čas aktualizace":"Update time","Místní čas zařízení":"Device local time","Čas aktualizace musí být ve formátu HH:MM (00:00–23:59).":"Update time must use HH:MM (00:00–23:59).","Zkontrolovat":"Check","Aktualizovat":"Update","Načítám stav firmware…":"Loading firmware status…",
    "Webový server a API":"Web server and API","Jazyk zařízení":"Device language","Výchozím jazykem projektu je čeština.":"The project language defaults to Czech.","Čeština":"Čeština","Webový server":"Web server","Zapnout na 10 minut":"Enable for 10 minutes","Vždy zapnutý":"Always on","Vypnutý":"Off","Při vypnutí jej lze znovu povolit na displeji hodin.":"When disabled, it can be enabled again on the clock display.","Ovládací API":"Control API","Secret je uložený v zařízení a není součástí exportované zálohy.":"The secret is stored on the device and is not included in exported backups.",
    "Heslo webového nastavení":"Web configuration password","— bez hesla":"— no password","Heslo se ukládá bezpečně v zařízení a není součástí zálohy.":"The password is securely stored on the device and is not included in backups.","Nastavit":"Set","Změnit":"Change","Vymazat":"Remove","Waveshare Hodiny":"Clock","Přihlášení · Waveshare Hodiny":"Sign in · Clock","Nastavení je chráněné heslem.":"The configuration is password protected.","Heslo":"Password","Přihlásit":"Sign in","Přihlašuji…":"Signing in…","Přihlášení se nezdařilo":"Sign-in failed",
    "Zařízení":"Device","Záloha neobsahuje Home Assistant token. Restart nevymaže uložené nastavení.":"The backup does not contain the Home Assistant token. Restarting does not erase saved settings.","Exportovat zálohu":"Export backup","Importovat zálohu":"Import backup","Restartovat zařízení":"Restart device",
    "Otevřít diagnostiku zařízení v novém panelu":"Open device diagnostics in a new tab","Diagnostika zařízení":"Device diagnostics","Podrobné údaje o hardwaru, síti a běhu systému":"Detailed hardware, network and runtime information","Volná RAM":"Free RAM","Volná PSRAM":"Free PSRAM","Konfigurace je načtená a beze změn.":"Configuration loaded with no changes.","Máte neuložené změny.":"You have unsaved changes.","Waveshare Hodiny – diagnostika":"Clock – diagnostics","Diagnostika zařízení pouze pro čtení":"Read-only device diagnostics","Zařízení je připojeno":"Device connected","Verze":"Version","Stav aktualizace":"Update status","Poslední restart":"Last restart","Hardware":"Hardware","Model desky":"Board model","Řadič dotyku":"Touch controller","Čip":"Chip","Frekvence displeje":"Display frequency","Síť":"Network","IP adresa":"IP address","MAC adresa":"MAC address","Paměť":"Memory","Interní volná":"Internal free","Největší blok":"Largest block","Minimum od startu":"Minimum since boot","PSRAM volná":"PSRAM free","Načítání radarových dat":"Radar data retrieval","Další pokus o vlastní server":"Next attempt to use our server","Přímo ČHMÚ":"Directly from CHMI","Vlastní server":"Our server","Při příští aktualizaci":"On next refresh","Meteoradar ČHMÚ":"CHMI precipitation radar","Lokalita":"Location","GPS souřadnice":"GPS coordinates","Dostupnost":"Availability","Rozsah":"Range","Připravené snímky":"Prepared frames","Časy snímků":"Frame times","Poslední úspěšná aktualizace":"Last successful refresh","Další kontrola":"Next check","Radarová obrazovka":"Radar screen","Stav":"State","Poslední odpověď radaru":"Last radar response","Home Assistant a DEN/NOC":"Home Assistant and DAY/NIGHT","Poslední výsledek":"Last result","Úspěšné / chybné požadavky":"Successful / failed requests","Poslední dokončení":"Last completion","Detail":"Detail","Stav SUN":"Sun state","Stav světla nebo skupiny":"Light or group state","Aktuální režim displeje":"Current display mode","Tato diagnostika je pouze pro čtení. Nastavení zařízení ani uložené hodnoty nemění.":"These diagnostics are read-only. They do not change device settings or stored values.","Údaje se automaticky obnovují každých 5 sekund.":"Data refreshes automatically every 5 seconds.","Čekám na první načtení…":"Waiting for the first refresh…","Připojeno":"Connected","Odpojeno":"Disconnected","V pořádku":"OK","Chyba":"Error","Dosud neproběhlo":"Not run yet","Vypnutý mimo ČR a SK":"Disabled outside Czechia and Slovakia","Celá země":"Whole country","Dosud nejsou připravené":"Not prepared yet","Dosud neproběhla":"Not run yet","Vypnuto":"Disabled","Právě probíhá":"In progress","Při příštím otevření":"On next opening","Čeká na naplánování":"Waiting to be scheduled","Zobrazená":"Visible","Skrytá":"Hidden","Nedostupný pro zvolenou zemi":"Unavailable for the selected country","Načítání":"Loading","Příprava animace":"Preparing animation","Připraveno":"Ready","Čeká na první otevření":"Waiting for first opening","Dosud bez požadavku":"No request yet","Nad horizontem / den":"Above horizon / day","Pod horizontem / noc":"Below horizon / night","Není načten":"Not loaded","Není načteno":"Not loaded","Noční":"Night","Denní":"Day","Zařízení neodpovídá":"Device is not responding","Neznámý":"Unknown","Zapnutí napájení":"Power-on reset","Externí reset":"External reset","Softwarový restart":"Software restart","Pád systému":"System crash","Watchdog přerušení":"Interrupt watchdog","Watchdog úlohy":"Task watchdog","Jiný watchdog":"Other watchdog","Probuzení z deep sleep":"Deep-sleep wake-up","Pokles napájení":"Brownout reset","Reset SDIO":"SDIO reset","Reset USB":"USB reset","Reset JTAG":"JTAG reset","Chyba eFuse":"eFuse error","Výpadek napájení":"Power failure","Zablokování CPU":"CPU lockup",
    "Token je uložen":"Token is stored","Token není součástí zálohy":"The token is not included in backups","Zadejte pouze při změně":"Enter only to replace it","Zadejte token":"Enter token","Zadejte nové heslo":"Enter a new password","6–20 znaků":"6–20 characters","— chráněné heslem":"— password protected","Secret se nepodařilo načíst":"The secret could not be loaded","Nedostupné":"Unavailable","Heslo bylo bezpečně uloženo.":"The password was saved securely.","Ochrana heslem byla vypnutá.":"Password protection was disabled.","Odstraňuji ochranu…":"Removing protection…","Ukládám heslo…":"Saving password…","Opravdu odstranit heslo webového nastavení?":"Remove the web configuration password?","Odstranit barevný bod":"Remove color point",
    "Konfiguraci se nepodařilo načíst":"Configuration could not be loaded","Město nebylo nalezeno.":"City not found.","Geokódovací služba nyní není dostupná.":"The geocoding service is currently unavailable.","Vyberte správnou lokalitu ze seznamu.":"Select the correct location from the list.","Po změně názvu město znovu vyhledejte.":"Search for the city again after changing its name.","Vyhledávám město…":"Searching for city…","Ověřuji spojení…":"Testing connection…","Spojení s Home Assistantem je v pořádku.":"The Home Assistant connection is working.","Ukládám…":"Saving…","Nastavení bylo úspěšně uloženo.":"The configuration was saved successfully.","Nastavení bylo uloženo a webový server byl vypnut. Znovu jej můžete povolit na displeji hodin.":"The configuration was saved and the web server was disabled. It can be enabled again on the clock display.","Nastavení bylo uloženo. Kontrolní načtení se dočasně nepodařilo; stránku můžete obnovit.":"The configuration was saved, but the verification reload temporarily failed. You can reload the page.","Zařízení se restartuje…":"The device is restarting…","Opravdu restartovat zařízení? Uložené nastavení zůstane zachováno.":"Restart the device? Saved settings will be preserved.","Nainstalovat novou verzi firmware a restartovat zařízení?":"Install the new firmware version and restart the device?","Soubor není platná záloha Waveshare Hodiny":"The file is not a valid Waveshare Hodiny backup","Soubor zálohy je příliš velký":"The backup file is too large","Záloha byla načtena, ukládám nastavení…":"Backup loaded; saving configuration…","Záloha byla exportována bez Home Assistant tokenu, hesla webu a secretu ovládacího API.":"The backup was exported without the Home Assistant token, web password or control API secret.",
    "Vlhkost":"Humidity","Tlak":"Pressure","Osvětlení":"Illuminance","SVĚTLO":"LIGHT","Hlučnost":"Noise","Baterie":"Battery","Teplota":"Temperature","Pocitová teplota":"Feels like","Relativní vlhkost":"Relative humidity","Atmosférický tlak":"Sea-level pressure","Povrchový tlak":"Surface pressure","Rychlost větru":"Wind speed","Nárazy větru":"Wind gusts","Směr větru":"Wind direction","Srážky":"Precipitation","Déšť":"Rain","Přeháňky":"Showers","Sněžení":"Snowfall","Oblačnost":"Cloud cover","Vlevo nahoře":"Top left","Vpravo nahoře":"Top right","Hodnota A":"Value A","Hodnota B":"Value B",
    "Nastavení hodnoty TMEP není platné.":"The TMEP value configuration is invalid.","Počet desetinných míst musí být od 0 do 2.":"The number of decimal places must be between 0 and 2.","Exportní URL TMEP není platná.":"The TMEP export URL is invalid.","Zadejte exportní URL TMEP.":"Enter the TMEP export URL.","Exportní URL TMEP není uložená.":"The TMEP export URL is not stored.","Hodnoty TMEP zatím nejsou načtené.":"TMEP values have not been loaded yet.","TMEP.cz už není nastavené.":"TMEP.cz is not configured.","TMEP.cz se nepodařilo odebrat z paměti.":"TMEP.cz could not be removed from storage.","TMEP.cz nyní není dostupný.":"TMEP.cz is currently unavailable.","TMEP export je příliš velký.":"TMEP export is too large.","Pro TMEP export není dostatek paměti.":"There is not enough memory for the TMEP export.","Katalog TMEP nyní není dostupný.":"The TMEP catalog is currently unavailable.","Pro katalog TMEP není dostatek PSRAM.":"There is not enough PSRAM for the TMEP catalog.","TMEP vrátil prázdnou odpověď.":"TMEP returned an empty response.","TMEP odmítl exportní klíč nebo nevrátil JSON.":"TMEP rejected the export key or did not return JSON.","TMEP export neobsahuje žádná čidla.":"The TMEP export does not contain any sensors.","TMEP vrátil neplatný JSON export.":"TMEP returned an invalid JSON export.","TMEP vrátil neplatný záznam čidla.":"TMEP returned an invalid sensor record.","Za TMEP JSONem jsou neočekávaná data.":"Unexpected data follows the TMEP JSON.","Export neobsahuje všechny vybrané hodnoty.":"The export does not contain all selected values.",
    "Stahuji a ověřuji nový firmware…":"Downloading and verifying new firmware…","Čekám na dokončení jiné síťové operace…":"Waiting for another network operation to finish…","Kontrolu se nepodařilo spustit, protože síť byla příliš dlouho vytížená. Zkuste ji prosím zopakovat.":"The update check could not start because the network remained busy for too long. Please try again.","Aktualizaci se nepodařilo spustit, protože síť byla příliš dlouho vytížená. Zkuste ji prosím zopakovat.":"The update could not start because the network remained busy for too long. Please try again.","Nepodařilo se otevřít OTA adresu.":"The OTA URL could not be opened.","Velikost OTA obrazu neodpovídá metadatům.":"The OTA image size does not match its metadata.","OTA obraz se nevejde do neaktivního slotu.":"The OTA image does not fit in the inactive slot.","Stažení OTA obrazu nebylo dokončeno.":"The OTA image download did not complete.","Kontrolní SHA-256 OTA obrazu nesouhlasí.":"The OTA image SHA-256 does not match.","OTA obraz se nepodařilo aktivovat.":"The OTA image could not be activated.","Aktualizace je ověřená, zařízení se restartuje…":"The update is verified; the device is restarting…","Zařízení není připojené k Wi-Fi.":"The device is not connected to Wi-Fi.","Server aktualizací není v buildu nakonfigurovaný.":"The update server is not configured in this build.","Čas ještě není synchronizovaný pro bezpečné HTTPS.":"Time is not synchronized yet for secure HTTPS.","Nepodařilo se otevřít server aktualizací.":"The update server could not be opened.","Server zatím nemá OTA metadata pro tento projekt.":"The server has no OTA metadata for this project yet.","OTA metadata ze serveru nejsou platná.":"The OTA metadata from the server is invalid.","OTA obraz neleží na povoleném serveru.":"The OTA image is not hosted on the allowed server.","Používáte aktuální verzi firmware.":"The firmware is up to date.","Na serveru je dostupná novější verze.":"A newer version is available.","Novější release je dostupný; development se aktualizuje kabelem.":"A newer release is available; development builds are updated over USB.","Aktualizace zatím nebyla zkontrolována.":"Updates have not been checked yet.","Development build se nadále nahrává přes USB.":"Development builds continue to be uploaded over USB.","OTA úlohu se nepodařilo spustit.":"The OTA task could not be started.",
    "Neplatná odpověď zařízení":"Invalid device response","Požadavek se nezdařil":"The request failed","Jazyk není platný.":"The language is invalid.","Zdroj dat není platný.":"The data source is invalid.","Nejprve vyhledejte platnou polohu zařízení.":"Search for a valid device location first.","Rozsah meteoradaru není platný.":"The radar range is invalid.","Varianta snímku ČHMÚ":"CHMI product","ČHMÚ – MAX Z (původní)":"CHMI – MAX Z (original)","ČHMÚ – MAX Z s maskou":"CHMI – masked MAX Z","Maska zesvětluje oblasti, kde srážky pravděpodobně nedopadají na zem. Jde o odhad, nikoli měření srážek u země.":"The mask lightens areas where precipitation probably does not reach the ground. This is an estimate, not a measurement of surface precipitation.","Zdroj meteoradaru není platný.":"The radar source is invalid.","Počet snímků meteoradaru musí být od 1 do 15.":"The radar frame count must be between 1 and 15.","Viditelnost mapy meteoradaru musí být od 0 do 100 %.":"Radar map opacity must be between 0 and 100%.","Pauza animace meteoradaru musí být od 0 do 30 sekund.":"The radar animation pause must be between 0 and 30 seconds.","Časy automatického střídání musí být od 10 do 3600 sekund.":"Automatic rotation times must be between 10 and 3600 seconds.","Nastavení pozice Open-Meteo není platné.":"The Open-Meteo slot configuration is invalid.","Režim webového serveru není platný.":"The web server mode is invalid.","Adresa Home Assistantu musí začínat http:// nebo https://.":"The Home Assistant URL must start with http:// or https://.","Pro automatický režim DEN/NOC musí být vyplněna SUN entita.":"A sun entity is required for automatic DAY/NIGHT mode.","Styl animovaných ikon počasí není platný.":"The animated weather icon style is invalid.","Barva místnosti není platná.":"The room color is invalid.","Barevná škála musí obsahovat 1 až 10 platných bodů bez duplicitních hodnot.":"The color scale must contain 1–10 valid points without duplicate values.","Vzhled nočního režimu není platný.":"The night appearance is invalid.","Efekt dvojtečky hodin není platný.":"The clock colon effect is invalid.","Font hodin není platný.":"The clock font is invalid.","Formát data není platný.":"The date format is invalid.","Barva hodin, data nebo ikon není platná.":"The clock, date or icon color is invalid.","Efekt zobrazení vteřin není platný.":"The seconds effect is invalid.","Barva pozadí vteřin není platná.":"The seconds background color is invalid.","Barva aktivních vteřin není platná.":"The active seconds color is invalid.","Typ nebo tón hodin není platný.":"The clock type or tone is invalid.","Nastavení se nepodařilo uložit do paměti.":"The configuration could not be saved.","Vzhled hodin se nepodařilo uložit do paměti.":"The clock appearance could not be saved.","Náhled vzhledu hodin se nepodařilo změnit.":"The clock appearance preview could not be changed.","Režim webového serveru se nepodařilo uložit.":"The web server mode could not be saved.","Rozsah meteoradaru se nepodařilo změnit.":"The radar range could not be changed.","Zadejte název města.":"Enter a city name.","Síť je právě vytížená jinou operací.":"The network is busy with another operation.","Doplňte adresu Home Assistantu a token.":"Enter the Home Assistant URL and token.","Home Assistant odmítl token.":"Home Assistant rejected the token.","Home Assistant není dostupný na zadané adrese.":"Home Assistant is not available at the specified URL.","Kontrola nebo aktualizace už probíhá.":"An update check or installation is already in progress.","Development build se aktualizuje pouze přes USB.":"Development builds can only be updated over USB.","Heslo musí mít 6 až 20 znaků.":"The password must contain 6–20 characters.","Heslo není správné.":"The password is incorrect.","Příliš mnoho pokusů. Zkuste to za chvíli znovu.":"Too many attempts. Try again later."
  };
  const sources = new WeakMap();
  const attributes = new WeakMap();
  const originalTitle = document.title;
  let language = "cs";

  function translated(value) {
    if (language !== "en") return value;
    if (en[value]) return en[value];
    let match = value.match(/^Vybraná lokalita: (.+)$/);
    if (match) return `Selected location: ${match[1]}`;
    match = value.match(/^Přepínám meteoradar na (.+)…$/);
    if (match) return `Switching radar to ${match[1]}…`;
    match = value.match(/^Rozsah (.+) je právě zobrazený i uložený\.$/);
    if (match) return `Range ${match[1]} is currently displayed and saved.`;
    match = value.match(/^Právě se zobrazuje (.+)\. Uložený výchozí rozsah je (.+)\.$/);
    if (match) return `Currently displaying ${match[1]}. The saved default range is ${match[2]}.`;
    match = value.match(/^Denní režim od (.+) · Noční režim od (.+)$/);
    if (match) return `Day mode from ${match[1]} · Night mode from ${match[2]}`;
    match = value.match(/^Server nevydal aplikační OTA obraz: (.+)\.$/);
    if (match) return `The server did not provide an application OTA image: ${match[1]}.`;
    match = value.match(/^Aktualizováno (.+)$/);
    if (match) return `Updated ${match[1]}`;
    match = value.match(/^Načteno čidel: (\d+)( · seznam byl omezen)?\. Hodnoty TMEP jsou dostupné ve výběrech níže\.$/);
    if (match) return `Sensors loaded: ${match[1]}${match[2] ? " · the list was limited" : ""}. TMEP values are available in the selectors below.`;
    match = value.match(/^Načteno čidel: (\d+)( \(seznam zkrácen\))?$/);
    if (match) return `Sensors loaded: ${match[1]}${match[2] ? " (list truncated)" : ""}`;
    match = value.match(/^Kód (.+)$/);
    if (match) return `Code ${match[1]}`;
    match = value.match(/^Chyba (.+)$/);
    if (match) return `Error ${match[1]}`;
    match = value.match(/^(.+) zpět$/);
    if (match) return `${match[1]} ago`;
    match = value.match(/^za (.+)$/);
    if (match) return `in ${match[1]}`;
    return value;
  }

  function translateTextNode(node, refreshSource = false) {
    if (refreshSource || !sources.has(node)) sources.set(node, node.nodeValue);
    const source = sources.get(node);
    const trimmed = source.trim();
    if (!trimmed) return;
    const result = source.match(/^\s*/)[0] + translated(trimmed) + source.match(/\s*$/)[0];
    if (node.nodeValue !== result) node.nodeValue = result;
  }

  function apply(root = document.body) {
    document.documentElement.lang = language;
    document.title = language === "en" ? (en[originalTitle] || originalTitle) : originalTitle;
    const walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT);
    for (let node = walker.nextNode(); node; node = walker.nextNode()) {
      if (!node.parentElement?.closest("script,style")) translateTextNode(node);
    }
    root.querySelectorAll?.("[placeholder],[title],[aria-label]").forEach((element) => {
      if (!attributes.has(element)) attributes.set(element, Object.fromEntries(["placeholder","title","aria-label"].filter((name) => element.hasAttribute(name)).map((name) => [name, element.getAttribute(name)])));
      Object.entries(attributes.get(element)).forEach(([name, source]) => element.setAttribute(name, translated(source)));
    });
  }

  const observer = new MutationObserver((mutations) => {
    if (language !== "en") return;
    mutations.forEach((mutation) => {
      if (mutation.type === "characterData") {
        const expected = sources.has(mutation.target) ? translated(sources.get(mutation.target).trim()) : null;
        if (mutation.target.nodeValue.trim() !== expected) translateTextNode(mutation.target, true);
      } else mutation.addedNodes.forEach((node) => { if (node.nodeType === Node.ELEMENT_NODE) apply(node); else if (node.nodeType === Node.TEXT_NODE) translateTextNode(node, true); });
    });
  });
  observer.observe(document.documentElement, {subtree:true,childList:true,characterData:true});
  window.clockUiTranslate = translated;
  window.clockUiSetLanguage = (value) => { language = value === "en" ? "en" : "cs"; apply(); };
})();
)JS";
