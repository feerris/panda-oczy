# Panda – animowane oczy (ESP32-S3 + 2× GC9A01)

Firmware do pandy z MakerWorld. Ma oczy kawaii z minami, panel WWW z hasłem do ustawiania wyglądu i sieci, aktualizację przez przeglądarkę oraz integrację z Home Assistantem przez MQTT (autodiscovery).

## 1. Podłączenie

![Schemat podłączenia](docs/podlaczenie.svg)

Oba ekrany są na wspólnej szynie SPI. Różnią się tylko pinem CS. Lewe i prawe oko liczone patrząc na pandę.

| Ekran      | ESP32-S3 Super Mini |
|------------|---------------------|
| VCC        | 5V (tak jak u autora modelu) |
| GND        | GND                 |
| SCL        | GPIO 12             |
| SDA        | GPIO 11             |
| DC         | GPIO 9 (oba ekrany) |
| RST        | GPIO 8 (oba ekrany) |
| CS lewe    | GPIO 10             |
| CS prawe   | GPIO 7              |

Piny zmienisz w `platformio.ini` (sekcja `build_flags`).

## 2. Wgranie

**Najprościej (bez instalowania czegokolwiek):** w zakładce **Actions** pobierz najnowsze Artifacts, otwórz w Chrome https://espressif.github.io/esptool-js/, kliknij **Connect**, wybierz port, ustaw adres **0x0**, wskaż plik `firmware-factory.bin` i kliknij **Program**. Jeśli włączysz GitHub Pages (Settings → Pages → Source: GitHub Actions), będziesz mieć też własną stronę z przyciskiem „Zainstaluj”.

**Z VS Code:**

1. Zainstaluj **VS Code** i rozszerzenie **PlatformIO IDE**.
2. Otwórz ten folder (File → Open Folder).
3. Podłącz płytkę przez USB-C i kliknij strzałkę **Upload** na dolnym pasku.
   Biblioteki pobiorą się same.
4. Jeśli płytka nie jest wykrywana: przytrzymaj **BOOT**, naciśnij i puść **RST**, puść **BOOT** i spróbuj jeszcze raz.

Konsolę (FPS, IP, błędy) otworzysz ikoną wtyczki na dolnym pasku (115200).

## 3. Pierwsze uruchomienie

1. Na ekranach pojawi się **„Wi-Fi: Panda-Setup”**.
2. Połącz telefon z siecią **Panda-Setup** i otwórz `192.168.4.1`, jeśli strona nie otworzy się sama.
3. Wybierz swoje Wi-Fi, wpisz hasło i **ustaw hasło do panelu**. Dane MQTT możesz wpisać od razu albo później w panelu.
4. Panda się połączy i pokaże swój adres.

Panel: **http://panda.local** (login `admin`, hasło z kroku 3). Jeśli `.local` nie działa, wpisz IP widoczne na ekranie.

## 4. Panel

- **Mina:** kliknięcie ustawia minę na stałe. Z zaznaczonym „Tylko na chwilę” mina wraca do poprzedniej po podanym czasie.
- **Styl oczu:** Kawaii, Kot (pionowa źrenica), Robot (pierścień LED) i Smok (ognista tęczówka z żarem). Po zmianie stylu kolor tęczówki ustawia się na domyślny dla danego stylu, a potem możesz go zmienić.
- **Wygląd:** kolory tęczówki, źrenicy, tła, serduszek i gwiazdek, rozmiary, częstotliwość mrugania, rozglądanie się, obrót każdego ekranu i mina po włączeniu. Zmiany widać od razu, a **Zapisz wygląd** zachowuje je po restarcie.
- **Sieć i Home Assistant:** ustawienia MQTT, nazwa w sieci i hasło do panelu.
- **Urządzenie:** aktualizacja firmware (plik `.pio/build/panda/firmware.bin`), restart, zmiana Wi-Fi i ustawienia fabryczne.

Przycisk **BOOT** na płytce:

- **krótko:** następna mina (do testów),
- **5 s:** kasuje Wi-Fi, a panda otwiera sieć Panda-Setup.

## 5. Home Assistant

Potrzebujesz brokera MQTT, np. dodatku **Mosquitto broker** w HA, oraz integracji MQTT. Utwórz w HA użytkownika dla pandy i wpisz jego dane w panelu.

Panda sama doda się jako urządzenie **Panda** z encjami:

- `select.panda_mina`: mina na stałe,
- `select.panda_styl_oczu`: styl oczu (`kawaii`, `kot`, `robot`, `smok`),
- `button.panda_mrugnij`: mrugnięcie,
- `button.panda_oczko`: puszczenie oczka,
- `sensor.panda_widoczna_mina`: aktualnie widoczna mina, łącznie z chwilowymi.

Dostępne miny: `normalna`, `szczesliwa`, `senna`, `zdziwiona`, `zla`, `smutna`, `serduszka`, `gwiazdki`, `spi`.

### Spojrzenie w stronę ruchu

Wyślij na temat `panda/spojrz` kierunek `lewo`, `prawo`, `gora`, `dol` albo `srodek` (patrząc na pandę). Możesz też wysłać JSON, np. `{"kierunek":"lewo","sekundy":4}` albo `{"x":-0.5,"y":0.2}`. Dzięki temu czujniki ruchu z alarmu mogą kierować wzrok pandy.

### Ikony zdarzeń

Na temat `panda/ikona` wyślij `drukarka`, `zmywarka`, `pralka`, `poczta`, `dzwonek`, `uwaga` albo `ok`, albo JSON `{"ikona":"pralka","sekundy":10}`. Ikona pokaże się zamiast oczu na podany czas. W HA jest do tego skrypt `script.panda_ikona`.

### Własny obrazek

Ikona `wlasna` pokazuje jednokolorowy obrazek 240×240 na czarnym tle. Obrazek nie jest częścią firmware: panda pobiera go z tematu `panda/obrazek` (wiadomość z flagą retain, do ok. 8 KB, format opisany w `src/obrazek.h`). Wynik wczytania jest w `panda/obrazek/state` (`ok` albo `blad`). Pusta wiadomość usuwa obrazek, a bez obrazka pokazuje się ikona triathlonu.

### Tryb świąteczny i postęp wydruku

- `switch.panda_tryb_swiateczny`: śnieg na oczach i co kilka minut choinka albo prezent.
- Temat `panda/postep` przyjmuje `0`–`100` (pierścień postępu wokół oka) albo `koniec` (pierścień znika). Bez nowych danych pierścień znika sam po 15 minutach.
- Nowe ikony: `choinka`, `prezent`, `fajerwerki`, `medal`, `rower` (animowany rower szosowy), `triathlon` (trzy dyscypliny na czarnym tle).

### Aktualizacje

Panda co 12 godzin sprawdza, czy na https://feerris.github.io/panda-oczy/ jest nowsza wersja. Gdy jest, w panelu pojawia się przycisk „Aktualizuj teraz”, a w HA encja `update.panda_firmware` pokazuje aktualizację tak samo jak przy innych urządzeniach.

### Charakter

Suwak „Charakter (wybryki)” w panelu ustawia, jak często panda robi coś sama z siebie: puszcza oczko, zerka w bok, zezuje albo mruży oczy z zaciekawienia, a przy minie sennej ziewa. 0 wyłącza wybryki.

### Skrypt do min chwilowych

```yaml
script:
  panda_mina:
    alias: "Panda – pokaż minę na chwilę"
    fields:
      mina:
        description: "normalna, szczesliwa, senna, zdziwiona, zla, smutna, serduszka, gwiazdki, spi"
        example: szczesliwa
      sekundy:
        example: 5
    sequence:
      - action: mqtt.publish
        data:
          topic: panda/zdarzenie
          payload: '{"mina":"{{ mina }}","sekundy":{{ sekundy | default(5) }}}'
```

### Przykładowe automatyzacje

Nazwy encji drukarki zależą od integracji Bambu Lab. Podmień `sensor.x2d_print_status` na swoją encję.

```yaml
automation:
  - alias: "Panda – wydruk skończony"
    triggers:
      - trigger: state
        entity_id: sensor.x2d_print_status
        to: finish
    actions:
      - action: script.panda_mina
        data: { mina: serduszka, sekundy: 20 }

  - alias: "Panda – błąd drukarki"
    triggers:
      - trigger: state
        entity_id: sensor.x2d_print_status
        to: failed
    actions:
      - action: script.panda_mina
        data: { mina: zdziwiona, sekundy: 30 }

  - alias: "Panda – noc"
    triggers:
      - trigger: time
        at: "23:00:00"
    actions:
      - action: select.select_option
        target: { entity_id: select.panda_mina }
        data: { option: spi }

  - alias: "Panda – dzień dobry"
    triggers:
      - trigger: time
        at: "07:00:00"
    actions:
      - action: select.select_option
        target: { entity_id: select.panda_mina }
        data: { option: normalna }
```

## 6. Gdy coś nie działa

- **Czarne ekrany:** sprawdź VCC/GND i przewody SCL, SDA i DC. Przy długich kabelkach zostaw `SPI_FREQUENCY=40000000`. Przy krótkich możesz podnieść do `80000000`, żeby animacja była płynniejsza.
- **Działa tylko jedno oko:** zamienione albo luźne przewody CS (GPIO 10 i 7).
- **Zamienione kolory (czerwony wygląda jak niebieski):** dodaj w `build_flags` linię `-DTFT_RGB_ORDER=TFT_BGR`.
- **Odwrócone kolory (negatyw):** dodaj `-DTFT_INVERSION_ON=1` albo `-DTFT_INVERSION_OFF=1`.
- **Oko obrócone:** ustaw obrót w panelu, zakładka „Wygląd”.
- **MQTT „brak połączenia”:** sprawdź IP brokera, użytkownika i hasło oraz to, czy w HA działa Mosquitto.

## 7. Gotowy firmware z GitHuba

Każda zmiana w repozytorium jest kompilowana automatycznie (zakładka **Actions**).

1. Otwórz najnowsze uruchomienie „Kompilacja firmware” z zielonym ✓.
2. Na dole, w sekcji **Artifacts**, pobierz `panda-firmware-…` i rozpakuj, żeby dostać plik `firmware.bin`.
3. W panelu pandy wybierz **Aktualizuj firmware** i wgraj ten plik.

Pierwsze wgranie musi przejść przez USB (PlatformIO → Upload). Kolejne aktualizacje możesz robić już tylko przez przeglądarkę.


## Tryb nocny i głaskanie (od 1.6.0)

- **Tryb nocny** – w ustawionych godzinach (domyślnie 23:00–6:00) panda zasypia, a po kilku sekundach ekrany gasną. Ikona zdarzenia, komenda z panelu albo dotyk budzi ją na chwilę. Czas pobierany z NTP (strefa Polski). W HA: `switch.panda_tryb_nocny`.
- **Głaskanie** – czujnik pojemnościowy ESP32-S3 na **GPIO4**. Wystarczy kawałek taśmy miedzianej (lub aluminiowej) przyklejony od środka głowy i przewód do GPIO4. Krótki dotyk = uśmiech, przytrzymanie 1,5 s = serduszka. Czułość i podgląd odczytu w panelu (Wygląd → Głaskanie). W HA: encja zdarzenia `event.panda_glaskanie` (`krotkie` / `dlugie`).


## Nowe style oczu (od 1.7.0)

`sowa`, `galaktyka`, `pixel`, `minimal`, `licznik`. Każdy styl pamięta swój kolor tęczówki.
Styl **Licznik** pokazuje moc z trenażera: wyślij na `panda/moc` liczbę watów albo `{"w":245,"ftp":260}`.
Wskazówka pokazuje % FTP (skala do 150%), kolor zmienia się wg stref. Bez danych przez 10 s tarcza wraca do spokojnego kołysania.


## Zegar na oczach (od 1.11.0)

W panelu (Wygląd → Zegar): włącznik, wygląd (cyfrowy, analogowy, pierścienie, nixie), co ile minut i jak długo. Lewe oko pokazuje godziny, prawe minuty (można zamienić). Na żądanie: przycisk „Pokaż teraz” albo MQTT `panda/zegar` (liczba sekund, puste = domyślnie).
