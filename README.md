# SamKnows GPL mirror

**English version:** [README.en.md](README.en.md)

Mirror plików udostępnionych przez SamKnows na licencji GPL pod adresem
<https://files.samknows.com/~gpl/> (stan pobrania: 2026-12-16).
SamKnows dostarcza urządzenia pomiarowe (Whitebox) m.in. dla
Systemu Monitorowania Jakości Internetu UKE.

Analiza techniczna (jak działa sonda, rola OpenWrt, zmiany względem upstreamu): [ANALYSIS.md](ANALYSIS.md) (PL), [ANALYSIS.en.md](ANALYSIS.en.md) (EN).

Sonda UKE w praktyce (30-dniowy test Whitebox 8+, próba zmanipulowania pomiaru, limit 1 Gb/s, koszty, opinie i jak zamówić sondę):
[SMJI.md](SMJI.md) (PL), [SMJI.en.md](SMJI.en.md) (EN).

Słownik pojęć (NAT, UPnP, TLS, RTC, OLT/ONT, GPL i inne, w kategoriach, z analogiami): [GLOSSARY.md](GLOSSARY.md) (PL), [GLOSSARY.en.md](GLOSSARY.en.md) (EN).

> Opisy i analiza w tym repozytorium mogą zawierać błędy. Uwagi i poprawki są mile widziane,
> szczegóły w sekcji [Uwagi i poprawki](#uwagi-i-poprawki).

Repozytorium ma dwie warstwy:

1. **Gałąź `main`**: każde archiwum rozpakowane do osobnego katalogu, wygodne do przeglądania.
2. **Gałęzie historii**: prawdziwa historia git (tam, gdzie była w archiwum) albo
   snapshot podpięty pod historię upstream OpenWrt, żeby diff pokazywał, co zmienił SamKnows.

## Zawartość `main`

| Katalog | Archiwum źródłowe | Data pliku | Co to jest | Gałąź historii |
|---|---|---|---|---|
| `openwrt_wr741nd_20110501/` | `openwrt_wr741nd_20110501.tar.gz` | 2011-11-03 | OpenWrt dla TP-Link TL-WR741ND (kopia robocza SVN trunk r26878) | `wr741nd`, `feeds/wr741nd/packages` |
| `openwrt_wr1043nd_20110501/` | `openwrt_wr1043nd_20110501.tar.gz` | 2011-11-03 | OpenWrt dla TP-Link TL-WR1043ND (SVN trunk r26878) | `wr1043nd`, `feeds/wr1043nd/packages` |
| `openwrt_wr741ndv4_20130502/` | `openwrt_wr741ndv4_20130502.tar.gz` | 2013-05-02 | OpenWrt dla TL-WR741ND v4 (SVN trunk r31467) | `wr741ndv4`, `feeds/wr741ndv4/packages` |
| `openwrt_wdr3600_20131104/` | `openwrt_wdr3600_20131104.tar.gz` | 2013-11-04 | OpenWrt Attitude Adjustment dla TL-WDR3600 (SVN branches/attitude_adjustment r35673) | `wdr3600`, `feeds/wdr3600/packages` |
| `openwrt_skwb8_gpl/` | `openwrt_skwb8_gpl.tar.xz` | 2017-03-21 | OpenWrt Chaos Calmer dla SamKnows Whitebox 8 (repo git) | `skwb8/samknows_firmware1`, `openwrt_packages/*` |
| `skwb8_uboot/` | `skwb8_uboot.tar.gz` | 2016-10-25 | U-Boot dla Whitebox 8 | `skwb8_uboot` |
| `skwb8_v5/` | `skwb8_v5.tar.gz` | 2023-09-05 | LEDE 17.01 dla Whitebox 8, wersja 5 | `skwb8_v5`, `lede_packages/skwb8_v5` |
| `skwb9p/` | `skwb9p.tar.gz` | 2023-06-30 | OpenWrt dla Whitebox 9+ | `skwb9p`, `lede_packages/skwb9p` |
| `skwb9p_v2/` | `skwb9p_v2.tar.gz` | 2023-09-05 | OpenWrt dla Whitebox 9+, wersja 2 | `skwb9p` (drugi commit) |
| `sip_client/`, `sip_server/` | `sip_client.tar.gz`, `sip_server.tar.gz` | 2023-03-30 | Klient i serwer testu SIP/RTP | `sip/pjsip-siprtp` |
| `gpl_linked_tests_20111101/` | `gpl_linked_tests_20111101.tar.gz` | 2011-11-03 | Testy linkowane z bibliotekami GPL | (tylko `main`) |
| `docs/` | `GNU_License.pdf`, `SamKnowsRouterAgent-v61-1728898889.pdf` | | Dokumenty PDF | |
| `docs/gpl-source-page/` | (spoza archiwów) | 2026-12-16 | Stan strony źródłowej w dniu pobrania, opisany [niżej](#strona-źródłowa-stan-z-16122026) | |
| `docs/smji/` | (spoza serwera SamKnows) | 2025 | Materiały z testu sondy UKE opisanego w [SMJI.md](SMJI.md): zdjęcia, wyniki, zrzuty ekranu, publiczne dokumenty UKE | |

Każdy katalog to zawartość archiwum bez jednego katalogu najwyższego poziomu
(np. `attitude_adjustment/` w `openwrt_wdr3600_20131104.tar.gz`).

### Co pominięto w gicie

Żeby repo dało się wygodnie przeglądać, w katalogach **nie ma**:

- `dl/` (tarballe źródeł pobrane przez system budowania, np. jądro i GCC, do ~310 MB na archiwum),
- `bin/`, `build_dir/`, `staging_dir/`, `tmp/` (wyniki i pliki tymczasowe budowania),
- metadanych `.svn/` i `.git/` (historia git jest w gałęziach poniżej).

Kompletne, oryginalne archiwa są pod <https://files.samknows.com/~gpl/> ([stan strony](#strona-źródłowa-stan-z-16122026)),
a ich sumy kontrolne z dnia pobrania w [`SHA256SUMS`](SHA256SUMS).
Kopia tych samych 14 plików (bez zmian, sumy się zgadzają) jest w release [`gpl-archives-2026-12-16`](https://github.com/olekstomek/samknows-gpl-mirror/releases/tag/gpl-archives-2026-12-16),
na wypadek gdyby serwer SamKnows przestał działać.

## Strona źródłowa (stan z 16.12.2026)

Cały kod pochodzi z publicznego katalogu <https://files.samknows.com/~gpl/>. To zwykły listing katalogu serwera Apache
z motywem Apaxy: 14 plików, bez opisów. Strona może kiedyś zniknąć. Według noty `GNU_License.pdf` SamKnows udostępnia źródła
przez trzy lata od ostatniej wysyłki Whiteboxa, a sama firma jest od 2023 r. częścią Cisco, więc domena samknows.com
przekierowuje już na thousandeyes.com. Dlatego zapisano stan strony z dnia pobrania:

<img src="docs/gpl-source-page/files-samknows-gpl-2026-12-16.png" width="780" alt="Listing files.samknows.com/~gpl/ z 16.12.2026">

- [`files-samknows-gpl-2026-12-16.png`](docs/gpl-source-page/files-samknows-gpl-2026-12-16.png): zrzut ekranu strony.
  Daty w kolumnie „Last modified” są w UTC.
- [`index-2026-12-16.html`](docs/gpl-source-page/index-2026-12-16.html): kopia HTML listingu pobrana tego samego dnia
  (bez arkusza stylów i ikon).
- [`files-2026-12-16.tsv`](docs/gpl-source-page/files-2026-12-16.tsv): każdy plik z dokładnym rozmiarem w bajtach,
  nagłówkiem `Last-Modified` z serwera i sumą SHA-256 (te same sumy co w [`SHA256SUMS`](SHA256SUMS)).
- Niezależną kopię strony ma też Internet Archive, np. z 15.04.2026: [web.archive.org](https://web.archive.org/web/20260415110216/https://files.samknows.com/~gpl/).

## Gałęzie historii

Każdy snapshot, dla którego istnieje publiczne źródło, jest podpięty pod dokładny commit upstreamu.
Ostatni commit gałęzi (albo dwa ostatnie, jeśli jest osobny commit z `feeds/`) pokazuje więc w diffie
dokładnie to, co SamKnows zmienił. Bazy wyszukano, porównując drzewa plików z commitami upstreamu
i wybierając commit z najmniejszą liczbą różnic.

### Firmware

| Gałąź | Baza upstream | Co jest na niej |
|---|---|---|
| `wr741nd`, `wr1043nd` | OpenWrt trunk SVN r26878 (`0da640d`) | commit upstream, potem `feeds/`, potem zmiany SamKnows |
| `wr741ndv4` | OpenWrt trunk SVN r31467 (`4ef95be`) | jak wyżej |
| `wdr3600` | OpenWrt 12.09 Attitude Adjustment SVN r35631 (`1f7d9b7`), kopia robocza r35673 | jak wyżej |
| `skwb8/samknows_firmware1` | OpenWrt 15.05 Chaos Calmer `04d677e` | oryginalna historia git z `openwrt_skwb8_gpl` (34 commity SamKnows, 2015–2016). Archiwum zawierało płytką (shallow) kopię; jej bazę `9d45714` (import SVN z tym samym drzewem co `04d677e`) zachowano jako osobny commit z pustym diffem i podpięto pod upstreamowy `04d677e`, dlatego hashe commitów SamKnows różnią się od oryginalnych, a treść, autorzy i daty są te same. |
| `skwb8_v5` | LEDE 17.01 `66b071f` (`v17.01.2-48`, 2017-08-01) | commit upstream, potem `feeds/`, potem zmiany SamKnows |
| `skwb9p` | OpenWrt main `c3322cf` (2022-11-02) | commit upstream, potem `feeds/`, potem `skwb9p`, a na końcu `skwb9p_v2` |

Historia upstreamu pochodzi z [openwrt/openwrt](https://github.com/openwrt/openwrt) i [openwrt/archive](https://github.com/openwrt/archive)
(te same hashe commitów).

### Feedy pakietów

| Gałąź | Baza upstream | Uwagi |
|---|---|---|
| `feeds/wr741nd/packages` | OpenWrt packages SVN r26863 (`150cffa`) | różnice to tylko końce linii (CRLF) w 6 plikach łatek |
| `feeds/wr1043nd/packages` | OpenWrt packages SVN r26800 (`380595b`), kopia robocza r26806 | jak wyżej |
| `feeds/wr741ndv4/packages` | OpenWrt packages SVN r31254 (`35b9f92`), kopia robocza r31273 | końce linii w 8 plikach |
| `feeds/wdr3600/packages` | OpenWrt packages_12.09 SVN r35529 (`2363121`), kopia robocza r35673 | końce linii oraz jedna zmiana SamKnows: `libs/curl/Makefile` dostaje `--with-ca-path=/etc/ssl/certs/` |
| `openwrt_packages/master`, `openwrt_packages/for-15.05`, `openwrt_packages/samknows_wb8` | fork openwrt/packages (oryginalne hashe) | zagnieżdżone repo `feeds/packages` z `openwrt_skwb8_gpl`, wypakowane na `samknows_wb8` |
| `lede_packages/skwb8_v5` | [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages) `68a506d` (gałąź `skwb8_v2`) | commit przypięty w `feeds.conf` paczki `skwb8_v5`; zawartość `feeds/packages` z archiwum jest z nim identyczna |
| `lede_packages/skwb9p` | SamKnows/lede_packages `5910cc8` (gałąź `skwb9p`) | jak wyżej, dla `skwb9p` i `skwb9p_v2` |

Źródło historii SVN pakietów: `https://git.openwrt.org/openwrt/svn-archive/packages.git`.

Bez osobnych gałęzi:

- `feeds/luci` (2011–2013) jest identyczny z katalogiem `contrib/package` w [openwrt/luci](https://github.com/openwrt/luci)
  z tego okresu (np. `0f17de5` dla `wr741nd`). Jedyna różnica to rozwinięte słowo kluczowe SVN `$Id$`.
  Historia gita LuCI nie zawiera numerów rewizji SVN, a feed to tylko podkatalog repozytorium, więc nie ma sensownej bazy do podpięcia.
- `feeds/xwrt` (X-Wrt z `x-wrt.googlecode.com`) nie ma publicznego źródła w gicie.
- Feed `samknows` (`openwrt_skwb8_gpl/feeds/samknows`) pochodzi z prywatnego repozytorium SamKnows.

### Pozostałe

| Gałąź | Baza upstream | Uwagi |
|---|---|---|
| `skwb8_uboot` | U-Boot `U-Boot-1_1_3` (`2893ecb`, 2005) z [u-boot/u-boot](https://github.com/u-boot/u-boot) | diff obejmuje zmiany z SDK Ralink/MediaTek (płytka `rt2880`, MT7621) i wycięcie innych płytek |
| `sip/pjsip-siprtp` | `pjsip-apps/src/samples/siprtp.c` z pjproject SVN r5035 ([`b20d77c`](https://github.com/pjsip/pjproject/blob/b20d77c49ff72195233dc3ba797e4117f3e777b4/pjsip-apps/src/samples/siprtp.c)) | pierwszy commit jest syntetyczny: plik przykładowy pjproject skopiowany w miejsca `siprtpjitter_client.c` i `siprtpjitter_server.c` (oba pliki SamKnows mają nagłówek `$Id: siprtp.c 5035`). Drugi commit to kod SamKnows. |

`gpl_linked_tests` (webget, pcap) nie ma znanego źródła upstream.

Commity snapshotów mają datę pliku archiwum z serwera.
Archiwa nie zawierały pliku `.gitmodules` ani submodułów.

## Kod SamKnows na GitHubie

SamKnows (od 2023 r. część Cisco ThousandEyes) publikuje część tego kodu także w organizacji
[github.com/SamKnows](https://github.com/SamKnows). Ten mirror nie zastępuje tamtych repozytoriów, tylko je uzupełnia.
Porównanie ze stanem z 16.12.2026:

| Na `main` | Odpowiednik na GitHubie SamKnows | Co jest tylko tutaj |
|---|---|---|
| `skwb8_v5/` | [SamKnows/lede_source](https://github.com/SamKnows/lede_source), gałąź `skwb8_v5`, commit `a9d0166` (2023-08-29) | nic: archiwum to ten commit bez `Jenkinsfile` i `jenkins/` |
| `skwb9p/` | SamKnows/lede_source, gałąź `skwb9p`, commit `82ebc5f` (2023-04-17); gałąź ma już nowszy `da406a5` (2023-07-17, łatka U-Boot `pstore`) | nic, jak wyżej |
| `skwb9p_v2/` | SamKnows/lede_source, gałąź `skwb9p_v2`, commit `b8b0bab` (2023-08-29) | nic, jak wyżej |
| `feeds/packages` w `skwb8_v5/`, `skwb9p/` | [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages) (gałęzie `lede_packages/*` niżej) | nic |
| `openwrt_skwb8_gpl/` (WB8, Chaos Calmer) | brak; według `feeds.conf` ich fork pakietów był na Bitbuckecie | historia 34 commitów SamKnows i fork `openwrt_packages` |
| `openwrt_wr741nd_*`, `openwrt_wr1043nd_*`, `openwrt_wr741ndv4_*`, `openwrt_wdr3600_*` | brak | całość |
| `skwb8_uboot/`, `sip_client/`, `sip_server/`, `gpl_linked_tests_20111101/` | brak | całość |

Feed `samknows` (`git@github.com:SamKnows/skopenwrt_packages.git` w `feeds.conf`) jest prywatny w obu źródłach.

Na gałęziach `skwb8_v5` i `skwb9p` tego mirrora zmiany SamKnows są jednym commitem. Pełna historia od tej samej bazy upstream
(`66b071f` i `c3322cf`) jest w SamKnows/lede_source: 58 commitów dla `skwb8_v5` i 71 dla `skwb9p`. To, że SamKnows zaczął
od tych samych commitów, potwierdza bazy dobrane w tym mirrorze. W lede_source są też wersje, których nie ma w archiwach GPL,
np. `skwb8_v2`–`skwb8_v4`, `skwb8_recovery_v1` i `v4`–`v6` i `skwb9p_installer`, oraz gałęzie innych urządzeń (Turris Omnia, Linksys MX5600).

Na wypadek zniknięcia tamtego repozytorium wszystkie jego gałęzie `skwb*` (Whitebox 8 i 9+) skopiowano tutaj bez zmian,
z oryginalnymi hashami, autorami i datami, jako `lede_source/<nazwa>` (stan z 16.12.2026):

| Gałąź tutaj | Ostatni commit | Data |
|---|---|---|
| `lede_source/skwb8_recovery_v1` | `c582a91` | 2017-06-07 |
| `lede_source/skwb8_recovery_v4` | `c1b4a0e` | 2021-02-15 |
| `lede_source/skwb8_recovery_v5` | `646ee44` | 2021-06-17 |
| `lede_source/skwb8_recovery_v6` | `2fce1de` | 2023-08-29 |
| `lede_source/skwb8_v2` | `8f7a64f` | 2015-11-10 |
| `lede_source/skwb8_v3` | `9e0c947` | 2020-11-04 |
| `lede_source/skwb8_v4` | `6f98af5` | 2021-02-11 |
| `lede_source/skwb8_v5` | `a9d0166` | 2023-08-29 |
| `lede_source/skwb9p` | `da406a5` | 2023-07-17 |
| `lede_source/skwb9p_installer` | `f4f65bd` | 2023-04-21 |
| `lede_source/skwb9p_installer_v2` | `3bf5f76` | 2023-09-01 |
| `lede_source/skwb9p_v2` | `b8b0bab` | 2023-08-29 |
| `lede_source/skwb9pv2test` | `45c6529` | 2023-05-17 |

## Powiązane projekty (ciekawostki)

- [sabyahsan/Youtube-test](https://github.com/sabyahsan/Youtube-test): akademicki test jakości YouTube w C
  (libcurl + ffmpeg, licencja MIT), napisany do uruchamiania na sondach SamKnows w pomiarach na dużą skalę.
  Mierzy m.in. przestoje (stalls), opóźnienie startu i przepływność, a audio i wideo tylko demultipleksuje, bez dekodowania.
  Opisuje go praca: Ahsan, Bajpai, Ott, Schönwälder, [„Measuring YouTube from dual-stacked hosts”](https://doi.org/10.1007/978-3-319-15509-8_19),
  PAM 2015. Osobny `Makefile_wrt` buduje go pod OpenWrt przez zewnętrzny `sk-probe/build_system/Makefile` (najpewniej system budowania sond SamKnows, nie ma go w repozytorium)
  i ma ustawienia CPU m.in. dla `wr741nd`, `wr741ndv4`, `wr1043nd` i `wdr3600`, czyli tych samych routerów co archiwa w tym mirrorze.
  **Nie jest częścią kodu GPL SamKnows ani firmware'u** z tego mirrora i nie jest już rozwijany (ostatni commit z 2019 r.).
  Buduje własne ffmpeg 2.2.3 z demuxerami MOV, Matroska i FLV, więc nie korzysta z łatki „Adapt ffmpeg to our needs”
  w forku `openwrt_packages` (WB8, 2015), która dodaje demuxery FLV i HLS ([ANALYSIS.md](ANALYSIS.md)); łączy je tylko temat.
  Testy SamKnows, w tym wideo, są w paczce pobieranej z serwera, której kod nie jest publiczny.

## Uwagi i poprawki

Analiza kodu ([ANALYSIS.md](ANALYSIS.md)) i opis testu sondy ([SMJI.md](SMJI.md)) powstały na podstawie przeglądu
kodu, dokumentów i jednego testu. Mogą zawierać błędy, nieścisłości albo nieaktualne informacje, a część wniosków
to wnioskowanie (oznaczone słowem „prawdopodobnie”). Jeśli coś się nie zgadza, czegoś brakuje albo znasz lepsze źródło:

- zgłoś to w [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues), najlepiej z linkiem do pliku, commitu albo źródła,
- albo otwórz [pull request](https://github.com/olekstomek/samknows-gpl-mirror/pulls) z poprawką.

Mile widziane są też informacje od osób, które testowały sondę UKE albo znają oprogramowanie SamKnows od środka.

## Licencja

Kod pochodzi od SamKnows i projektów upstream (OpenWrt, LEDE, U-Boot i inne)
i jest objęty licencjami podanymi w poszczególnych katalogach, głównie GPL-2.0.

Mirror nie jest powiązany z SamKnows, Cisco ani UKE. Nazwy produktów i znaki towarowe należą do ich właścicieli.
Opisy (README, ANALYSIS, SMJI, GLOSSARY), zdjęcia i zrzuty ekranu w `docs/smji/` są autorstwa właściciela tego repozytorium.
Dokumenty w `docs/smji/dokumenty/` to publicznie udostępnione dokumenty UKE i NASK, wrzucone bez zmian.
