# Analiza techniczna kodu GPL SamKnows Whitebox (2011–2023)

**English version:** [ANALYSIS.en.md](ANALYSIS.en.md) · Test sondy UKE w praktyce: [SMJI.md](SMJI.md) · Słownik pojęć: [GLOSSARY.md](GLOSSARY.md)

Ten dokument opisuje, co jest w paczkach z <https://files.samknows.com/~gpl/> zmirrorowanych w tym repozytorium.
Odpowiada na pytania: jak działa sonda pomiarowa SamKnows („Whitebox”), jaką rolę pełni w niej OpenWrt
i co dokładnie SamKnows zmienił względem oficjalnych wersji OpenWrt.

> Analiza statyczna kodu. Niczego nie budowano ani nie uruchamiano. Ścieżki odnoszą się do gałęzi `main`
> tego repozytorium, a porównania z upstreamem do gałęzi historii opisanych w [README](README.md).
> Każdy snapshot z publicznym źródłem jest tam podpięty pod dokładny commit upstreamu, więc zmiany SamKnows
> widać bezpośrednio w diffie ostatniego commitu gałęzi.
> Kod samych testów pomiarowych i agenta SamKnows **nie jest** w paczkach (patrz rozdział 3), więc część wniosków
> o ich działaniu to wnioskowanie z konfiguracji. Takie miejsca są oznaczone słowem „prawdopodobnie”.
>
> Analiza może zawierać błędy. Uwagi i poprawki: [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues) albo pull request (szczegóły w [README](README.md#uwagi-i-poprawki)).

## Spis treści

1. [W skrócie](#1-w-skrócie)
2. [Zawartość paczki i oś czasu](#2-zawartość-paczki-i-oś-czasu)
3. [Architektura: cienki firmware, logika z serwera](#3-architektura-cienki-firmware-logika-z-serwera)
4. [Rola OpenWrt](#4-rola-openwrt)
5. [Jak Whitebox wykrywa ruch domowników](#5-jak-whitebox-wykrywa-ruch-domowników)
6. [Testy i narzędzia pomiarowe widoczne w kodzie](#6-testy-i-narzędzia-pomiarowe-widoczne-w-kodzie)
7. [Odporność i aktualizacje](#7-odporność-i-aktualizacje)
8. [Zmiany względem upstream OpenWrt](#8-zmiany-względem-upstream-openwrt)
9. [Bezpieczeństwo – obserwacje](#9-bezpieczeństwo--obserwacje)
10. [Licencje i zgodność z GPL](#10-licencje-i-zgodność-z-gpl)
11. [Ciekawostki](#11-ciekawostki)
12. [Kontekst: UKE i SMJI](#12-kontekst-uke-i-smji)
13. [Jak odtworzyć porównania](#13-jak-odtworzyć-porównania)

---

## 1. W skrócie

- Whitebox to **sonda pomiarowa łącza internetowego** stawiana w domu abonenta. Przez 12 lat (2011–2023)
  SamKnows zmienił pod spodem cztery platformy sprzętowe i pięć generacji [OpenWrt](GLOSSARY.md#openwrt), ale **pomysł pozostał ten sam**:
  minimalny firmware na OpenWrt, który po starcie pobiera z serwera SamKnows paczkę z testami
  i odsyła tam wyniki.
- **OpenWrt jest tu fundamentem, a nie tylko systemem.** Daje [toolchain](GLOSSARY.md#buildroot), jądro, sterowniki, system budowania obrazów,
  konfigurację [UCI](GLOSSARY.md#uci), init ([procd](GLOSSARY.md#procd)), aktualizacje (sysupgrade) i mechanizm [feedów](GLOSSARY.md#feed). SamKnows dokłada do tego niewiele własnego kodu:
  od 0 do 43 zmienionych lub usuniętych plików [upstreamu](GLOSSARY.md#upstream) na wersję firmware'u, kilkanaście dodanych łatek i własny feed pakietów.
  Zamiast profilu „router” używa własnego profilu `DEVICE_TYPE:=samknows`, więc urządzenie
  **nie jest routerem**: nie ma firewalla, [NAT](GLOSSARY.md#nat), serwera [DHCP](GLOSSARY.md#dhcp) ani forwardingu.
- Testy (pomiar prędkości, opóźnień, przeglądania stron, wideo, [VoIP](GLOSSARY.md#voip)) **nie są częścią firmware'u**. Firmware ma tylko
  klienta `dcsclient`, który aktywuje urządzenie na serwerze [DCS](GLOSSARY.md#dcs) (Data Collection Server), ściąga `testpackage.tar.gz`
  do [RAM](GLOSSARY.md#ram-flash)-u (`/tmp/ispmon`) i uruchamia `runonce.sh`. Dzięki temu SamKnows zmienia testy bez wgrywania nowego firmware'u.
- Najciekawszy problem inżynierski to **wykrywanie ruchu domowników** ([cross-traffic](GLOSSARY.md#cross-traffic)), żeby nie mierzyć łącza, gdy ktoś
  z niego korzysta. Rozwiązanie ewoluowało: od [mostka](GLOSSARY.md#bridge) programowego i liczników interfejsów (2011),
  przez liczniki portów [przełącznika](GLOSSARY.md#switch) i tablicę [MAC](GLOSSARY.md#mac) (WB8, łatki SamKnows z 2020 r., z których pierwsza trafiła do OpenWrt), do mostka
  z portem [WAN](GLOSSARY.md#wan) 2,5 [GbE](GLOSSARY.md#gbe) na [ARM](GLOSSARY.md#mips-arm)-ie (WB9+, 2023).
- Dokładne bazy upstream udało się ustalić dla wszystkich siedmiu firmware'ów (rozdział 2), więc każdą zmianę SamKnows
  da się zobaczyć jako diff.
- Bezpieczeństwo wyraźnie dojrzewało: w 2011 r. był wspólny hash hasła roota i logowanie hasłem po [SSH](GLOSSARY.md#ssh), w 2016 r.
  [telnet](GLOSSARY.md#telnet) włączony na stałe, a w 2023 r. są już tylko klucze SSH, wyłączony [failsafe](GLOSSARY.md#failsafe), brak konsoli,
  usunięte narzędzia diagnostyczne, rozruch [A/B](GLOSSARY.md#ab) z automatycznym powrotem i raportowanie awarii jądra przez [pstore](GLOSSARY.md#pstore).

## 2. Zawartość paczki i oś czasu

| Katalog / gałąź | Data pliku | Urządzenie | Platforma | Baza OpenWrt (dokładny commit) | Jądro |
|---|---|---|---|---|---|
| `openwrt_wr741nd_20110501` / `wr741nd` | 2011-11-03 | TP-Link TL-WR741ND | Atheros AR7240, MIPS 24Kc | trunk **r26878** (2011-05-11), `0da640d` w [openwrt/archive](https://github.com/openwrt/archive) | 2.6.37.6 |
| `openwrt_wr1043nd_20110501` / `wr1043nd` | 2011-11-03 | TP-Link TL-WR1043ND | Atheros AR9132 | trunk **r26878** | 2.6.37.6 |
| `openwrt_wr741ndv4_20130502` / `wr741ndv4` | 2013-05-02 | TP-Link TL-WR741ND v4 | Atheros AR9331 | trunk **r31467** (2012-04-24), `4ef95be` | 3.3.3 |
| `openwrt_wdr3600_20131104` / `wdr3600` | 2013-11-04 | TP-Link TL-WDR3600 | Atheros AR9344 + przełącznik AR8327 | **12.09 Attitude Adjustment** r35631–r35673 (luty 2013), `1f7d9b7` | 3.3.8 |
| `openwrt_skwb8_gpl` / `skwb8/samknows_firmware1` | 2017-03-21 | **SamKnows Whitebox 8** (SK-WB8) | MediaTek MT7621 (2× MIPS 1004Kc, 880 MHz), 128 MB RAM, 16 MB SPI NOR, Wi-Fi MT7602 + MT7612 | **15.05 Chaos Calmer** `04d677e` (2016-01-12) + 34 commity SamKnows | 3.18 |
| `skwb8_uboot` / `skwb8_uboot` | 2016-10-25 | Whitebox 8 | MT7621 | [U-Boot](GLOSSARY.md#uboot) `U-Boot-1_1_3` (`2893ecb`, 2005) z [SDK](GLOSSARY.md#sdk) Ralink/MediaTek | – |
| `skwb8_v5` / `skwb8_v5` | 2023-09-05 | Whitebox 8, firmware „5” | MT7621 | **LEDE 17.01**, `v17.01.2-48-g66b071f` (2017-08-01) | 4.4 |
| `skwb9p`, `skwb9p_v2` / `skwb9p` | 2023-06-30, 2023-09-05 | **SamKnows Whitebox 9+** (`samknows,whitebox-v9plus`) | MediaTek MT7622 (2× Cortex-A53), 1 GB RAM, 128 MB SPI-NAND, Wi-Fi 6 MT7915, WAN 2,5 GbE ([PHY](GLOSSARY.md#phy) RTL8221), 4 porty [LAN](GLOSSARY.md#lan) (MT7531) | **OpenWrt main** `c3322cf` (2022-11-02, między 22.03 a 23.05) | 5.15 |
| `sip_client`, `sip_server` / `sip/pjsip-siprtp` | 2023-03-30 | (dowolne) | – | przykład `siprtp.c` z pjproject [SVN](GLOSSARY.md#svn) r5035 (`b20d77c`) | – |
| `gpl_linked_tests_20111101` | 2011-11-03 | (starsze Whiteboxy) | – | – | – |
| `docs/` | 2012, 2024 | – | – | Nota [GPL](GLOSSARY.md#gpl) dla Whiteboxa i nota open source „SamKnows Router Agent v6.1” (już pod marką Cisco) | – |

Bazy ustalono, porównując drzewa (hashe plików) z każdym commitem upstreamu w danym okresie i wybierając commit
z najmniejszą liczbą różnic. Dla paczek SVN rewizja jest zapisana w `.svn/entries`, a dla WB8 (2016) archiwum zawiera
prawdziwe repo git, którego płytka baza `9d45714` ma **identyczne drzewo** jak upstreamowy `04d677e`.

Daty plików są mylące. Na przykład `openwrt_wr741ndv4_20130502` bazuje na trunku z kwietnia 2012 r., a `skwb8_v5` z 2023 r.
stoi na LEDE 17.01 z 2017 r. (z łatkami z 2020 r.). Firmware urządzeń w terenie jest więc o kilka lat starszy niż data publikacji.

```mermaid
timeline
    2011 : TL-WR741ND, TL-WR1043ND : OpenWrt trunk r26878, jądro 2.6.37 : dcsclient w C (v1.10)
    2012-2013 : TL-WR741ND v4, TL-WDR3600 : trunk r31467 i 12.09 AA, jądro 3.3
    2015-2016 : Whitebox 8 (MT7621) : 15.05 Chaos Calmer, jądro 3.18 : repo git, własny feed, dcsclient w shellu
    2017-2023 : Whitebox 8 firmware 5 : LEDE 17.01, jądro 4.4 : łatki MT7530 (2020), utwardzenie
    2022-2023 : Whitebox 9+ (MT7622, ARM64) : OpenWrt main 11.2022, jądro 5.15 : A/B, pstore, 2,5 GbE
```

## 3. Architektura: cienki firmware, logika z serwera

Najlepsza analogia z backendu: firmware to coś jak **obraz bazowy z JVM i małym launcherem**, a testy to
**JAR pobierany przy każdym starcie z serwera konfiguracji**. Serwer DCS pełni jednocześnie rolę config servera,
repozytorium artefaktów i endpointu do zbierania wyników.

### Co jest w firmware

| Element | Gdzie | Rola |
|---|---|---|
| `/etc/init.d/pm` | `files/` (2011–2013), feed `samknows` (2016) | Skrypt startowy procd/rc.common. Ustawia crontab i uruchamia `setup.sh`. |
| `setup.sh` | `/etc/setup.sh`, później `/usr/lib/samknows/setup.sh` | Synchronizuje czas, pyta o adres DCS, aktywuje urządzenie, pobiera paczkę z testami. |
| `dcsclient` | `/usr/sbin/dcsclient` | Klient protokołu DCS: aktywacja, wersja paczki, pobranie paczki, wysyłka wyników i logów. |
| `unit_specific` | `/etc/unit_specific` | „Profil” modelu: nazwa modelu, interfejsy do zebrania adresów MAC, dioda statusu, interfejs WAN/LAN, interfejsy Wi-Fi. |
| `udhcpcrestart.sh`, `reboot.sh` | `/usr/sbin`, `/usr/lib/samknows` | [Watchdogi](GLOSSARY.md#watchdog): odnowienie DHCP, cotygodniowy restart. |

### Przebieg od włączenia do testów

```mermaid
sequenceDiagram
    participant WB as Whitebox (setup.sh + dcsclient)
    participant NTP as ntp.samknows.com (HTTP)
    participant DIR as dcs.samknows.com
    participant DCS as Wybrany serwer DCS
    WB->>WB: losowe opóźnienie 0–59 s, dioda miga co 100 ms
    WB->>NTP: GET /?tz=UTC&fmt=new (zwykłe HTTP)
    NTP-->>WB: aktualny czas, date -s
    WB->>DIR: GET /dcs?model=skwb8&mac=…&mac1=… (HTTPS)
    DIR-->>WB: nazwa hosta DCS
    WB->>DCS: GET /activate?v=2&mac=…
    DCS-->>WB: X-Unit-ID / unit id
    WB->>DCS: GET /version?current=… (nagłówek X-Unit-ID)
    DCS-->>WB: wersja paczki + URL
    WB->>DCS: pobranie testpackage.tar.gz
    WB->>WB: rozpakowanie do /tmp/ispmon, uruchomienie runonce.sh
    Note over WB: testy działają z RAM-u według harmonogramu z paczki
    WB->>DCS: POST /submit (wyniki z /tmp/output)<br/>(POST /log tylko w dcsclient 2011–2013)
```

Szczegóły warte uwagi:

- **Czas przez zwykłe HTTP, zanim zacznie się [TLS](GLOSSARY.md#tls).** Tanie routery nie mają zegara [RTC](GLOSSARY.md#rtc), więc po starcie mają rok 1970,
  a z taką datą żaden certyfikat TLS nie przejdzie walidacji. SamKnows rozwiązuje to „jajko i kurę” zapytaniem
  HTTP do `ntp.samknows.com`, a potem sprawdza, czy czas jest późniejszy niż `1206316800` (24 marca 2008 r.).
- **Losowe opóźnienie** `sleep $(($RANDOM % 60))` rozkłada w czasie zapytania tysięcy sond po np. awarii prądu
  w całej dzielnicy (ochrona przed efektem „[thundering herd](GLOSSARY.md#thundering-herd)”).
- **Dioda jako interfejs użytkownika**: miganie co 100 ms oznacza pracę, co 250 ms błąd, a światło ciągłe aktywację.
- **Wszystko w RAM-ie.** Paczka z testami, wyniki i klucze lądują w `/tmp`, więc po restarcie są pobierane od nowa.
  Flash się nie zużywa, a firmware pozostaje ogólny.
- **Ewolucja `dcsclient`:**
  - 2011 (v1.10) to binarka w C z OpenSSL, która generuje parę kluczy [RSA](GLOSSARY.md#rsa) urządzenia i wymienia klucze publiczne z DCS
    (nagłówki `X-Unit-PublicKey`, `X-DCS-PublicKey`). Ma opcje wysyłki szyfrowanej (`-S`, `-L`), sprawdza certyfikat
    i zgodność CN z nazwą hosta.
  - 2012–2013 (v1.11) to nowsza wersja tego samego programu, zbudowana nowszym toolchainem (Linaro GCC 4.6 zamiast 4.5).
  - 2016 (WB8) to **340-liniowy skrypt shell na curl** (`feeds/samknows/samknows_base-files/src/usr/sbin/dcsclient`).
    Aktywacja `v=2` opiera się już tylko na adresach MAC, a wymiana kluczy RSA zniknęła. Wysyłka idzie z nagłówkiem
    `X-Encrypted: false` i polega wyłącznie na TLS.
- Agent nowszych generacji (2024, „SamKnows Router Agent v6.1”) jest prawdopodobnie napisany w C++, na co wskazują jego biblioteki.
  Z noty licencyjnej w `docs/` wynika, że używa boost 1.84, ZeroMQ (cppzmq, azmq), protobuf, curl z nghttp2 (HTTP/2), OpenSSL 3, ffmpeg 6.1, mdns, croncpp,
  spdlog, fmt, toml11, a biblioteką C jest [musl](GLOSSARY.md#libc). Nazwa wskazuje na agenta wbudowywanego w routery operatorów. Jego kod nie jest
  w paczkach GPL, bo to osobny, zamknięty program.

## 4. Rola OpenWrt

OpenWrt to w tym projekcie **cały „system operacyjny plus fabryka obrazów”**. SamKnows nie pisze własnej dystrybucji
Linuksa. Bierze konkretny commit OpenWrt, dokłada kilka łatek i własne pakiety, a potem buduje obraz jak każdy użytkownik OpenWrt.

Analogia dla kogoś z ekosystemu Springa i Mavena:

| OpenWrt | Odpowiednik w świecie Java/Spring | Jak używa tego SamKnows |
|---|---|---|
| buildroot OpenWrt (`make world`) | Maven plus plugin budujący obraz Dockera | Buduje toolchain (uClibc, potem musl), jądro, pakiety i gotowy obraz flash. Do `make world` w WB8 v5 dopięty jest własny krok `lmap/lmap-tools.sh`. |
| `.config` i `diffconfig` | `pom.xml` i profile Mavena | WB9+ ma `.config.base` oraz dwa „profile”: `.config.production` i `.config.recovery`. Z jednego drzewa powstają dwa obrazy. |
| feedy (`feeds.conf`) | repozytoria artefaktów (Nexus) z przypiętymi wersjami | Własny feed `samknows` (Bitbucket, później prywatny GitHub `SamKnows/skopenwrt_packages`) oraz fork feedu `packages` (`openwrt_packages`, później publiczny [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages)). Wersje są przypięte do commitów (`^hash`), więc build jest powtarzalny. |
| katalog `files/` | `src/main/resources` nadpisujące domyślne pliki | W latach 2011–2013 cała logika SamKnows leżała w `files/`: skrypty, `dcsclient`, konfiguracja sieci, `passwd`, klucze SSH i CA. |
| `DEVICE_TYPE` i `DEFAULT_PACKAGES` | wybór startera (np. `spring-boot-starter-web` albo batch) | SamKnows definiuje `DEVICE_TYPE:=samknows` z `DEFAULT_PACKAGES.samknows:=odhcp6c` w miejsce profilu `router`. W obrazie nie ma firewalla, dnsmasq, odhcpd, ppp ani wpad. Ten sam trik jest w WB8 (2016) i w WB9+ (2023). |
| UCI i `board.d` | `application.yml` generowany przy pierwszym starcie | `02_network` tworzy konfigurację sieci dla płytki (mostek, [VLAN](GLOSSARY.md#vlan)-y, Wi-Fi z [routingiem źródłowym](GLOSSARY.md#routing-zrodlowy)). `03_system` i `04_system` nadają nazwę hosta `SKWB8-<mac>` albo `SKWB-<mac>`. `99_add_factory_ip` dodaje adres serwisowy. |
| procd i `/etc/init.d` | cykl życia beanów, `@PostConstruct` | `pm`, `bootcount` (zeruje licznik nieudanych startów w U-Boot), `gro` (`ethtool -K eth0 gro off`), cron. |
| `sysupgrade` i `platform.sh` | strategia deploymentu (rolling, blue/green) | WB8 ma partycję `recovery` w NOR, a WB9+ ma A/B na wolumenach [UBI](GLOSSARY.md#ubi) z próbnym startem. Szczegóły w rozdziale 7. |
| SDK OpenWrt | osobny moduł budowany na wspólnym BOM | `CONFIG_SDK=y` plus łatka `target/sdk/Makefile`, która dokłada `staging_dir/target` do SDK. Zamknięty agent jest prawdopodobnie budowany osobno na tym SDK, poza drzewem GPL. |
| opkg | menedżer pakietów | Commit „No repositories” czyści `distfeeds.conf`. Urządzenie nie instaluje niczego z repozytoriów OpenWrt. |

### Jak bardzo SamKnows zmienia OpenWrt

Niewiele. Gałęzie historii w tym repo pokazują to wprost:

| Firmware | Zmienione pliki upstreamu | Dodane w drzewie |
|---|---|---|
| WR741ND / WR1043ND (2011) | 0 (poza drobnicą w `scripts/config`) | `files/`, łatka [libpcap](GLOSSARY.md#libpcap), `.config` |
| WR741ND v4 (2013) | 0 | `files/`, `.config` |
| WDR3600 (2013) | 2 (`netfilter.mk`, `config-3.3`) | `files/`, `feeds.conf` |
| WB8 (2016) | 34 commity, opisane w rozdziale 8 | [DTS](GLOSSARY.md#dts) płytki, feed `samknows` |
| WB8 v5 (2023) | 37 zmienionych i 6 usuniętych względem LEDE 17.01 (plus 12 dodanych łatek i plików) | `lmap/`, łatki MT7530, umdns, iproute2 |
| WB9+ (2023) | 19 zmienionych względem OpenWrt main (plus 15 dodanych łatek i plików) | DTS, łatki U-Boot, fstools i Ethernetu |

### Wkład SamKnows z powrotem do OpenWrt

- Obsługa **SK-WB8** trafiła do OpenWrt w maju 2016 r. ([lista openwrt-devel, PATCHv1–v10](https://lists.openwrt.org/pipermail/openwrt-devel/2016-April/015241.html)
  od Andrew Yonga). Plik `target/linux/ramips/dts/mt7621_samknows_whitebox-v8.dts` jest w OpenWrt do dziś
  (również w drzewie `skwb9p` z 2022 r.), więc WB8 może działać na czystym OpenWrt
  ([tabela sprzętu](https://openwrt.org/toh/samknows/sk-wb8)).
- **Salvatore Mesoraca (SamKnows)** napisał w 2020 r. łatki do sterownika przełącznika MT7530 (`arl_table`, `reset_mibs`,
  `flush_arl_table`). Pierwsza z nich jest w upstreamie jako commit `2a43ab4` „ramips: add arl_table support for MT7530”
  (2020-06-17).
- Przy WB9+ (2022) pracował **Alexander Couzens** (lynxis), znany deweloper OpenWrt. Jest autorem łatek Ethernetu 2,5 GbE
  i zmian w `fstools`, które pozwalają mieć dwa wolumeny `rootfs_data` dla A/B. W upstreamie OpenWrt nie ma (w momencie
  tej analizy) pliku DTS dla Whitebox 9+.

## 5. Jak Whitebox wykrywa ruch domowników

Pomiar prędkości łącza ma sens tylko wtedy, gdy nikt w domu go w tym czasie nie używa. Inaczej wynik jest zaniżony,
a domownikom psuje się Netflix. Dlatego sonda musi wiedzieć, ile ruchu generują inni (cross-traffic).
Widać tu cztery rozwiązania:

```mermaid
flowchart LR
    A["2011-2013 WR741ND (v1, v4)<br/>mostek programowy br-lan = eth0 + eth1<br/>liczniki interfejsu z /proc/net/dev"] --> B["2011-2013 WR1043ND, WDR3600<br/>wszystkie porty przełącznika w VLAN 1<br/>liczniki portu przełącznika, Wi-Fi w trybie monitor"]
    B --> C["2016-2023 WB8<br/>przełącznik MT7530 bez VLAN-ów<br/>liczniki MIB + tablica MAC (ARL)<br/>Wi-Fi jako klient przez WPS"]
    C --> D["2023 WB9+<br/>mostek br-wan = WAN 2,5 GbE + lan1-4<br/>ruch przez CPU ARM"]
```

1. **2011–2013: mostek i liczniki.** `files/etc/config/network` w WR741ND (v1 z 2011 r. i v4 z 2013 r.) łączy porty LAN (`eth0`)
   i WAN (`eth1`) w jeden mostek z DHCP. Sonda stoi **szeregowo** między modemem a urządzeniami domowymi, a cały ruch przechodzi przez CPU.
   Program `gpl_linked_tests_20111101/pcap/pcap.c` w wariancie `WR741ND` dla interfejsów przewodowych (`eth0`, `eth1`, `br-lan`)
   nie używa libpcap: co 5 s (`SAMPLERATE`) czyta liczniki bajtów interfejsu z `/proc/net/dev` (funkcja `execprocdev()`)
   i zapisuje do plików `<plik>_tx` i `<plik>_rx` przepływność w bajtach na sekundę. libpcap (tryb promiscuous, `SNAPLEN 60`,
   czyli tylko nagłówki) służy tam do Wi-Fi: program przestawia kartę w [tryb monitor](GLOSSARY.md#tryby-wifi), skanuje sieci (`PCAPWIFISCAN;…`)
   i liczy pakiety na kanale, a na starszych platformach (np. WRT54GL, ALIX) także do liczenia ruchu przewodowego.
   Łatka `package/libpcap/patches/300-fix-heavy-cpu-utilization.patch` zmienia sposób czekania na pakiety (`poll`) w `pcap-linux.c`.
   Jej nazwa wskazuje, że bez niej przechwytywanie mocno obciążało słaby procesor.
2. **2011–2013: przełącznik.** W WR1043ND (przełącznik RTL8366RB) i WDR3600 (AR8327) wszystkie porty są w jednym VLAN-ie,
   a CPU ma tylko DHCP na `eth0`.
   Ruch domowy jest przełączany sprzętowo i nie dociera do CPU, więc sonda odczytuje liczniki portów ([MIB](GLOSSARY.md#mib)) przełącznika.
   Dla WR1043ND potwierdza to `pcap.c`: w wariancie `WR1043ND` co 5 s wywołuje `swconfig dev rtl8366rb port 0 show`
   i liczy przepływność z `IfInOctets` i `IfOutOctets` portu 0 (funkcja `execswconfig()`). Dla WDR3600 kodu nie ma,
   więc tam to tylko prawdopodobne. W WDR3600 oba radia Wi-Fi są w trybie `monitor`, czyli pasywnie obserwują eter.
3. **2016–2023: WB8.** MT7621 ma wbudowany przełącznik MT7530. Konfiguracja `02_network` wyłącza VLAN-y i wrzuca porty 0–4
   oraz CPU do jednej grupy. Żeby agent mógł czytać przełącznik, SamKnows:
   - buduje `swconfig` jako bibliotekę statyczną `libswlib.a` z nagłówkiem `swlib.h` (commit „swconfig: build an independent static library”),
   - w 2020 r. dodaje do sterownika odczyt **tablicy adresów MAC ([ARL](GLOSSARY.md#arl))**, czyli informacji, jakie urządzenia są za którym portem,
     oraz **zerowanie liczników MIB**.
   Do tego dochodzi Wi-Fi: dwa radia (2,4 i 5 GHz) łączą się jako **klient** z domowym routerem przez **[WPS](GLOSSARY.md#wps)**
   (`skwps` i `/etc/rc.button/wps`), a każde ma własną tablicę routingu (`ip rule add from <ip> table wlan2g`,
   łatki `netifd/010-ipv4_routes` i `iproute2/950-wlan_tables`). Dzięki temu test można puścić konkretnie przez Wi-Fi 2,4 GHz,
   5 GHz albo kabel. Domyślny tryb Wi-Fi w WB8 v5 to jednak `monitor` (`mac80211.sh`).
4. **2023: WB9+.** Wszystkie porty (`eth0` = WAN 2,5 GbE przez PHY RTL8221 oraz `lan1`–`lan4` z przełącznika MT7531)
   tworzą mostek `br-wan`. To powrót do pomysłu z 2011 r., ale na dwurdzeniowym ARM-ie z 1 GB RAM.
   Ruch domowy znów przechodzi przez CPU, więc wystarczą zwykłe liczniki interfejsów Linuksa.
   Port WAN 2,5 GbE prawdopodobnie pozwala mierzyć łącza szybsze niż 1 Gb/s. Przełącznik LAN jest jednak podłączony do CPU
   przez RGMII 1 Gb/s, więc łączny ruch domowników przez sondę jest prawdopodobnie ograniczony do ok. 1 Gb/s.
   Pasuje do tego specyfikacja z pomocy [ThousandEyes](GLOSSARY.md#thousandeyes): Whitebox 9+ (`skwb9p`, 2023) mierzy do 2,5 Gb/s pobierania
   i 1 Gb/s wysyłania ([Whitebox Model Specs](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs)).

Analogia: to jak monitoring obciążenia bazy przed uruchomieniem batcha. Najpierw (2011) wszystkie zapytania idą przez
jeden serwer i liczysz jego ruch, potem (2011–2020) czytasz gotowe liczniki z `pg_stat`, a w końcu (2023) dostajesz serwer
na tyle mocny, że znów może stać w ścieżce każdego zapytania.

## 6. Testy i narzędzia pomiarowe widoczne w kodzie

Kodu właściwych testów nie ma, ale da się je częściowo odtworzyć z konfiguracji i dwóch starszych programów.

| Test / narzędzie | Skąd wiadomo | Co robi |
|---|---|---|
| **webget** (przeglądanie stron) | `gpl_linked_tests_20111101/webget/webget.c` (autor: Raghu P.V., 2011, v1.15) | Wielowątkowo (pthreads i libcurl) pobiera stronę, parsuje HTML, ściąga osadzone obiekty i mierzy czas i przepływność. Format wyniku to `WEBGETMT;czas;OK;host;czas_us;bajty;prędkość;obiekty;strumienie`. Rekordy rozdzielane średnikiem to format wyników SamKnows. |
| **pcap** (ruch domowników, skan Wi-Fi) | `gpl_linked_tests_20111101/pcap/pcap.c` | Opisany w rozdziale 5. Gałęzie `#ifdef` zdradzają wcześniejsze platformy: **Linksys WRT54GL, WRT160NL, Netgear WNR3500L z DD-WRT i PC Engines ALIX**. |
| **VoIP / [IMS](GLOSSARY.md#ims)** | `sip_client/`, `sip_server/` (2023, GPL-2.0) | `siprtpjitter_client/server` na pjsip: połączenie SIP z mediami RTP oraz pomiar opóźnienia, [jittera](GLOSSARY.md#jitter) i strat. Obsługuje [UDP](GLOSSARY.md#udp), [TCP](GLOSSARY.md#tcp), TLS + SRTP i 3GPP mediasec (RFC 3329), znakowanie [DSCP](GLOSSARY.md#dscp) (domyślnie CS6 dla głosu) oraz realm IMS (domyślnie `samknows.com`). Służy do testów usług głosowych operatorów. |
| **Wideo** | fork `openwrt_packages`, commit „Adapt ffmpeg to our needs” | Dodaje demuxery **[FLV](GLOSSARY.md#hls)** i **HLS** do `ffmpeg-custom`, więc prawdopodobnie służy do testów odtwarzania wideo (YouTube, HLS). Router Agent v6.1 też zawiera ffmpeg. |
| Przepustowość | `.config` WB8: `iperf3` | Klasyczny test TCP i UDP. |
| Trasa | `mtr`, `traceroute` (własny pakiet w feedzie) | Śledzenie trasy i strat na przeskokach. |
| Diagnostyka strat w jądrze | `kmod-drop_monitor` (`.config` WB8 v5); pakiet `dropwatch` jest w feedzie SamKnows od 2016 r., ale nie jest włączony w żadnym `.config` | Pozwala odróżnić straty na łączu od strat w samej sondzie. |
| Emulacja i generowanie ruchu | `kmod-netem`, `kmod-pktgen` | Generator pakietów w jądrze i emulacja opóźnień, prawdopodobnie do kalibracji i testów laboratoryjnych. |
| [UPnP](GLOSSARY.md#upnp) | `libminiupnpc` | Prawdopodobnie odczyt adresu zewnętrznego i liczników WAN z domowego routera (IGD). |
| Łącza komórkowe | `kmod-usb-net-qmi-wwan`, `cdc-mbim`, `cdc-ncm`, `huawei-cdc-ncm`, `hso`, `rndis`, `usb-modeswitch`, `uqmi`, `umbim`, `comgt` | WB8 obsługuje modemy USB 3G/4G, więc może mierzyć też internet mobilny. |
| [mDNS](GLOSSARY.md#mdns) | `umdns` z łatkami SamKnows, rozgłaszanie na `wan` | Wykrywanie sondy w sieci domowej, prawdopodobnie przez aplikację. |

## 7. Odporność i aktualizacje

Sonda stoi u obcego człowieka, bez serwisanta, latami. Każda generacja dokłada mechanizmy samonaprawy:

| Okres | Mechanizm |
|---|---|
| 2011 | Cron co 5 minut ponownie uruchamia `setup.sh`. Codziennie o 6:00 `udhcpcrestart.sh` sprawdza ping do bramy i w razie potrzeby restartuje `udhcpc`. |
| 2016 (WB8) | O 6:10 `reboot.sh` robi `reboot -f`, jeśli uptime przekracza 7 dni. `bootcount` w środowisku U-Boot jest zerowany po udanym starcie. Opublikowany `skwb8_uboot` (1.1.3) zwiększa go przy każdym starcie (`lib_mips/board.c`), a gdy przekroczy 3, uruchamia system z przesunięcia `recovery_offset` (domyślnie 0xDE0000, czyli dokładnie za partycją `firmware`, na początku partycji `recovery` o rozmiarze 1,8 MB w NOR). Po 6 próbach licznik wraca do zera. Przycisk reset przestaje uruchamiać tryb failsafe. Partycja `factory` (kalibracja radia, MAC) staje się zapisywalna. |
| 2023 (WB8 v5) | Failsafe wyłączony w `preinit`, brak logowania na konsoli szeregowej (`inittab`), `bootdelay=0` w U-Boot ustawiane z paczki testowej. |
| 2023 (WB9+) | **A/B na UBI**: wolumeny `a_fit`/`b_fit` i osobne `a_rootfs_data`/`b_rootfs_data`. Nowy obraz trafia do drugiego slotu i startuje próbnie raz (`ab_try`). Jeśli się nie zgłosi, U-Boot wraca do starego slotu, a w ostateczności startuje obraz `recovery` (initramfs). **pstore/ramoops**: log paniki jądra przeżywa restart w RAM-ie (skompresowany deflate). Gdy U-Boot widzi wpis (`pstore check`), startuje recovery z pakietem `samknows_pstore-reporter`, który prawdopodobnie wysyła raport awarii. Przytrzymanie przycisku reset przy starcie uruchamia recovery, a przytrzymanie przez 22 s włącza pobieranie obrazu przez [TFTP](GLOSSARY.md#tftp) w pętli. |

Analogia: A/B z próbnym startem to **blue/green deployment z automatycznym rollbackiem po nieudanym health checku**,
a pstore to **rejestrator lotu**, który po katastrofie mówi, co się stało.

## 8. Zmiany względem upstream OpenWrt

### 2011–2013 (WR741ND, WR1043ND, WR741ND v4, WDR3600)

Upstream jest prawie nietknięty, a wszystko jest w `files/`:

- sieć: w WR741ND i WR741ND v4 mostek `eth0 eth1` z DHCP, w WR1043ND i WDR3600 jeden VLAN na wszystkie porty przełącznika;
  w WR741ND, WR1043ND i WR741ND v4 dodatkowo alias `10.98.11.62/24`,
- `dropbear` na porcie **2222** z logowaniem hasłem roota (wszystkie cztery), `authorized_keys` SamKnows (WR741ND, WR1043ND, WR741ND v4), własne `passwd`/`shadow`,
- Wi-Fi: w WR741ND tryb `sta` do sieci `WR741ND-OpenWrt`, a w WDR3600 oba radia w trybie `monitor`,
- `netfilter.mk` (WDR3600): wyłączone automatyczne ładowanie modułów `ipt-core`, `conntrack`, `nat`, `nathelper`,
  bo urządzenie nie routuje, a conntrack kosztuje CPU i dodaje opóźnienia,
- `libtree.so` (WDR3600): binarna biblioteka drzew BST, RB i AVL, prawdopodobnie zależność agenta.

### 2016 (WB8, 34 commity Cristiana Moralesa Vegi)

Pełna historia jest w gałęzi `skwb8/samknows_firmware1`. Najważniejsze commity:

| Commit | Co robi |
|---|---|
| ralink: add support for SamKows Whitebox 8 | DTS płytki `SK-WB8.dts`, profil obrazu |
| Use SamKnows specific network configuration | `02_network`: `wan` na `eth0` (DHCP, DHCPv6), `wlan2g` i `wlan5g` z metrykami |
| Set packages | `DEVICE_TYPE:=samknows`, `DEFAULT_PACKAGES.samknows:=odhcp6c` |
| Optimize for 1004kc / ramips: add mips16 support | `-march=1004kc` i MIPS16, czyli mniejszy i szybszy kod na MT7621 |
| swconfig: build an independent static library | `libswlib.a` dla agenta |
| Build libwpa_ctrl.a | biblioteka sterowania wpa_supplicant dla `skwps` |
| Handle WPS button / Support 2 WiFi in one network | parowanie WPS i routing źródłowy per radio |
| Disable-modules-autoloading, Disable AUDIO_SUPPORT | moduły ładowane tylko na żądanie, wycięty dźwięk |
| Disable Reset button as a failsafe mode trigger, Remove unused button actions | brak failsafe z przycisku |
| Make the factory partition writable, Create /etc/fw_env.config | dostęp do partycji `factory` i środowiska U-Boot |
| Set root password, Add authorized_keys, Change SSH daemon port to 2222, Enable telnet unconditionally | dostęp serwisowy, opisany w rozdziale 9 |
| No repositories, Set SamKnows banner, Change hostname, Git everything | porządki |

### 2023 (WB8 v5, względem LEDE 17.01.2-48)

Poza `files/`, `lmap/` i `.config` `git diff` obejmuje 55 ścieżek (37 zmienionych, 6 usuniętych, 12 dodanych). Najważniejsze zmiany:

- utwardzenie: brak logowania na konsoli (`inittab`), wyłączony failsafe (`preinit`), dropbear na 2222 **tylko z kluczem**
  (`PasswordAuth off`, `RootPasswordAuth off`),
- `sysctl.conf`: usunięte ustawienia routera (`ip_forward`, conntrack), bo urządzenie jest hostem, a nie routerem,
- **narzędzia wycięte z obrazu**: katalog `files/` w archiwum ma 15 dowiązań symbolicznych do `/ispmon/removed-tools/…`
  w miejscu `gdb`, `gdbserver`, `strace`, `tcpdump`, `socat`, `netcat`, `dd`, `xxd`, `hexdump`, `objdump`, `strings`, `opkg`,
  `fwtool`, a nawet `dropbear` i `openvpn`. Dowiązania nadpisują w obrazie prawdziwe binarki. Skrypt **`lmap/lmap-tools.sh`**,
  uruchamiany po zbudowaniu obrazu, sprawdza, czy żadna z nich nie przeciekła, a oryginały pakuje do `removed-tools.tgz`.
  (Te dowiązania wskazują poza drzewo, więc na `main` i w gałęzi `skwb8_v5` tego mirrora są zwykłymi plikami z tekstem
  ścieżki docelowej, np. `skwb8_v5/files/usr/bin/dd` zawiera `/ispmon/removed-tools/dd`. Jako dowiązania widać je w oryginalnym
  `skwb8_v5.tar.gz`, np. `tar -tvzf skwb8_v5.tar.gz | grep removed-tools`, i w gałęzi `skwb8_v5` repozytorium SamKnows/lede_source.) Narzędzia pojawiają się
  w systemie tylko wtedy, gdy dostarczy je paczka testowa z serwera. Ten sam skrypt dokłada do paczki krok ustawiający
  `bootdelay 0` w U-Boot dla firmware'u w wersji 4 („Prevent u-boot access”),
- przełącznik MT7530: odczyt ARL, zerowanie MIB i czyszczenie ARL per port (łatki z 2020 r.),
- `libpcap`: poprawka zaokrąglania bufora ring (backport z libpcap 2017),
- `umdns`: rozgłaszanie na interfejsie `wan` i łatki zapytań SRV i timeoutów,
- `hostapd`: eksport `libwpa_client.so`, a `mac80211.sh` domyślnie ustawia `mode=monitor`,
- partycja `recovery` w DTS i nazwa hosta `SKWB8-<mac>`.

### 2023 (WB9+, względem OpenWrt main c3322cf)

Poza `files/` i `.config` diff obejmuje 34 ścieżki (19 zmienionych, 15 dodanych):

- `mt7622-samknows-whitebox-v9plus.dts`, profil obrazu z FIT, UBI i obrazem recovery (initramfs),
- U-Boot 2022.10: `435-add-samknows-whitebox-v9plus.patch` (środowisko A/B, pstore, menu rozruchu), CPU port MT7531,
  komenda `fdt chosen`; v2 dokłada łatkę `231-cmd-pstore-ensure-pstore-commands-don-t-overflow.patch`,
- jądro 5.15: obsługa 2500base-x w `mtk_eth_soc` („base2500 hack”), zmiana prędkości SGMII, łatka debug,
- `fstools`: konfigurowalna nazwa `rootfs_data` (do A/B), `nand.sh` i `platform.sh` do sysupgrade A/B,
- `dropbear`: port 2222, tylko klucze, `shadow` z zablokowanym hasłem roota (`root:*`),
- `busybox cron` startuje nawet bez crontabów, prawdopodobnie dlatego, że zadania dopisuje później agent,
- `DEVICE_TYPE:=samknows`, z domyślnych pakietów MT7622 usunięty `wpad-basic-wolfssl`,
- SDK z `staging_dir/target` do budowania agenta poza drzewem,
- baner „samknows PERFORMANCE MONITORING, SW: Whitebox 9+ Build” i nazwa hosta `SKWB-<mac>`.

### Feedy pakietów

- **2011–2013, feed `packages` z SVN** (gałęzie `feeds/<urządzenie>/packages`): poza końcami linii (CRLF) w kilku plikach łatek
  feed jest identyczny z upstreamem. Jedyna prawdziwa zmiana SamKnows jest w WDR3600: `libs/curl/Makefile` dostaje
  `--with-ca-path=/etc/ssl/certs/`. curl szuka wtedy certyfikatów CA w katalogu, w którym firmware ma `AddTrust_External_Root.pem`
  i jego dowiązanie po hashu (`157753a5.0`).
- **2011–2013, feed `luci`**: identyczny z `contrib/package` w openwrt/luci. Różni się tylko rozwiniętym słowem kluczowym `$Id$`.
- **2016, `openwrt_packages`** (fork na Bitbucket) i **2017–2022, [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages)**
  (gałęzie `lede_packages/skwb8_v5` i `lede_packages/skwb9p`). Zawartość `feeds/packages` z archiwów 2023 jest identyczna
  z commitami przypiętymi w `feeds.conf`. Commity SamKnows (wszystkie Cristiana Moralesa Vegi):
  „Add traceroute”, „Add dropwatch” (2016), „ffmpeg: add FLV and HLS support”, „Fix Boost build”, „Add psmisc package”,
  „Add jq package” (2017) oraz „curl: remove dependency on the ca-bundle” (2022, WB9+).

### U-Boot WB8 (gałąź `skwb8_uboot`)

Względem upstreamowego U-Boot 1.1.3 z 2005 r. diff ma 87 zmienionych plików, 227 dodanych i 3487 usuniętych.
To typowy obraz SDK producenta układu: wycięte wszystkie obce płytki i architektury, dodana płytka `rt2880`
z obsługą MT7621 (DDR3, SPI flash, przełącznik), a konfiguracja w `.config` (`MT7621_ASIC_BOARD`, `MT7621_CPU_880MHZ`,
`ON_BOARD_1024M_DRAM_COMPONENT`). SamKnows lub producent dopisał w `lib_mips/board.c` licznik `bootcount` i start z partycji `recovery` po więcej niż 3 nieudanych startach (rozdział 7).

### SIP (gałąź `sip/pjsip-siprtp`)

Oba programy powstały z przykładu `pjsip-apps/src/samples/siprtp.c` z pjproject (SVN r5035 z 27 marca 2015 r.; pliki SamKnows
wciąż mają nagłówek `$Id: siprtp.c 5035 …`). Drugi commit gałęzi pokazuje, co SamKnows dopisał: parsowanie argumentów
(stare i nowe CLI), kody błędów, TLS/SRTP z mediasec, DSCP, tryb demona serwera, CMake i statystyki jittera i strat.

## 9. Bezpieczeństwo – obserwacje

Obserwacje z kodu, bez testów na żywym urządzeniu:

- **2011–2013: wspólne dane logowania w obrazie.** `files/etc/passwd` (WR741ND) i `files/etc/shadow` (WDR3600) zawierają
  hash hasła roota w formacie [MD5-crypt](GLOSSARY.md#hash) (`$1$…`). W paczkach WR741ND, WR1043ND i WR741ND v4 to ten sam hash,
  więc prawdopodobnie był wspólny dla wszystkich sond tych generacji.
  Dropbear na porcie 2222 przyjmuje logowanie hasłem roota. MD5-crypt jest dziś łatwy do łamania na GPU.
- **2016 (WB8): telnet włączony bezwarunkowo.** Commit „Enable telnet unconditionally” zastępuje upstreamową logikę
  „telnet tylko bez hasła roota” zwykłym `login`. Hasło roota jest ustawione w obrazie.
- **Czas przez zwykłe HTTP.** Ktoś w ścieżce sieciowej może podsunąć fałszywy czas, a od czasu zależy walidacja certyfikatów.
- **Model zaufania do serwera.** DCS dostarcza archiwum, które sonda rozpakowuje i uruchamia jako root (`runonce.sh`).
  W kodzie nie widać podpisu paczki ani przypięcia certyfikatu ([pinningu](GLOSSARY.md#pinning)). Integralność opiera się więc tylko na TLS
  i zaufanych urzędach certyfikacji (w WB8 pakiet `ca-certificates` oraz własne „SamKnows Ltd Root CA”).
  W `dcsclient` z 2016 r. odpowiedź serwera (URL paczki) trafia do `eval`. To nie jest dodatkowe ryzyko,
  bo serwer i tak może uruchomić dowolny kod, ale dobrze pokazuje, że DCS ma pełną kontrolę nad sondą.
- **Magazyn CA z 2011 r.** `files/etc/ca-bundle.crt` zawiera tylko dwa certyfikaty: **AddTrust External CA Root**
  (wygasł 30 maja 2020 r., co zepsuło wtedy wiele urządzeń wbudowanych) oraz **SamKnows Ltd Root CA**
  (RSA 2048, podpis SHA-1, ważny od 2010 do 2030 r.).
- **2023: wyraźne utwardzenie.** Tylko klucze SSH na porcie 2222, zablokowane hasło roota (WB9+), brak logowania na konsoli,
  wyłączony failsafe, `bootdelay=0`, usunięte narzędzia diagnostyczne i brak repozytoriów opkg.
- **Dostęp fizyczny nadal coś daje.** U-Boot WB9+ ma menu i ścieżkę TFTP po przytrzymaniu przycisku reset, a w kodzie
  nie widać weryfikacji podpisu obrazów FIT. Kto ma urządzenie w ręku, prawdopodobnie może uruchomić własny obraz.
  To typowe dla sprzętu sieciowego i zwykle pożądane przez entuzjastów OpenWrt.
- **Prywatność.** WR741ND (v1 i v4) oraz WB9+ stoją szeregowo w ścieżce ruchu domowego, a ruch przechodzi przez ich CPU,
  więc technicznie widzą go w całości.
  Opublikowany `pcap.c` liczy tylko bajty i pakiety (60 bajtów nagłówka, bez treści). WB8 potrafi odczytać listę adresów MAC
  urządzeń z tablicy ARL przełącznika. Co faktycznie zbiera paczka testowa, nie da się sprawdzić, bo jej kod nie jest publiczny.

## 10. Licencje i zgodność z GPL

- `docs/GNU_License.pdf` to nota dołączana do Whiteboxa. Źródła GPL można pobrać z `files.samknows.com/~gpl/` albo zamówić
  na CD (5 GBP plus wysyłka) pod `gplsource@samknows.com`. Oferta obowiązuje trzy lata od ostatniej wysyłki urządzenia.
  Po przejęciu przez Cisco nota „Open Source Used In SamKnows Router Agent v6.1” (2024) kieruje prośby o kod źródłowy
  do formularza Cisco (link w PDF), z numerem referencyjnym dokumentu.
- Paczki z lat 2011–2013 zawierają też `dl/` z tarballami źródeł upstreamu (jądro, GCC, pakiety), co ułatwia odtworzenie buildu.
- **Czego brakuje w paczkach:**
  - `dcsclient` (2011–2013) jest tylko binarką. To program w przestrzeni użytkownika linkowany z OpenSSL (licencja OpenSSL, nie GPL),
    więc nie musi mieć źródeł.
  - Paczki testowej (`ispmon`) i agenta nie ma. To osobne programy, a granicę tę dodatkowo wzmacnia budowanie przez SDK.
  - Feed `samknows` jest w paczce WB8 (2017) tylko jako Makefile'e i skrypty, a sam feed wskazuje w `feeds.conf` prywatne repo
    (`bitbucket_script:SamKnows/openwrt_packages.git`). Źródła `skwps` też są w prywatnym repo, ale to program w przestrzeni
    użytkownika linkowany z `libwpa_ctrl` (licencja [BSD](GLOSSARY.md#permisywne)), więc GPL go nie obejmuje.
  - **Moduł jądra `MT7612E_LinuxSTA` (WB8, 2016–2017): możliwa luka w zgodności z GPL.** Dowody z paczki `openwrt_skwb8_gpl`:
    - `.config` wbudowuje pakiet w obraz: `CONFIG_PACKAGE_kmod-MT7612E_LinuxSTA=y`.
    - `feeds/samknows/MT7612E_LinuxSTA/Makefile` buduje moduł `mt7662e_sta.ko`, ładowany przy starcie (`AutoLoad 91`),
      ze źródeł z prywatnego repozytorium: `PKG_SOURCE_URL:=bitbucket_script:SamKnows/MT7612E_LinuxSTA.git`,
      commit `54d3ff21253dc4e543576fb4b5168caf6d2d2422`, wersja `301102`. Makefile nie ma pola `PKG_LICENSE`.
    - Archiwum nie ma katalogu `dl/` ani żadnej innej kopii tych źródeł (sprawdzone na pełnej liście plików archiwum).

    Moduł ładowany do jądra Linuksa jest zwykle uznawany za utwór zależny od jądra na GPL-2.0, więc jego źródła powinny być
    częścią „kompletnego kodu źródłowego” z sekcji 3 GPLv2. Nie wiadomo, na jakich warunkach MediaTek przekazał ten sterownik
    SamKnows, więc to ocena techniczna, nie prawna. Najprostszy sposób, żeby to wyjaśnić, to poprosić SamKnows (dziś Cisco)
    o te źródła kanałem z oferty GPL. W paczkach z 2023 r. nie da się sprawdzić, czy sterownik nadal jest używany, bo brakuje
    w nich całego feedu `samknows` (niżej). Łatki `mac80211.sh` w `skwb8_v5` sugerują sterownik oparty na mac80211 (np. otwarty mt76), ale to tylko poszlaka.
  - W paczkach z 2023 r. (`skwb8_v5`, `skwb9p`) **nie ma w ogóle feedu `samknows`** (`samknows-base-files`,
    `samknows_pstore-reporter`, `samknows_recovery-upgrade-nand`). `feeds.conf` wskazuje go w prywatnym repo
    `git@github.com:SamKnows/skopenwrt_packages.git` (commit `3df4a7d` w `skwb8_v5`, `8f0645e` w `skwb9p`, `9a7cc7a` w `skwb9p_v2`).
    To prawdopodobnie skrypty i konfiguracja, więc GPL może ich nie obejmować, ale bez nich obrazu nie da się odtworzyć 1:1.
- `sip_client` i `sip_server` są wprost na **GPL-2.0**. To nie tylko linkowanie z pjsip (licencja GPL albo komercyjna):
  oba pliki są modyfikacją przykładu `siprtp.c` z pjproject, który sam jest na GPL-2.0+.
  To ten sam powód, dla którego Orange musiał opublikować kod aplikacji „WiFi Calling”.
- `gpl_linked_tests` (webget, pcap) linkuje z libcurl (licencja MIT) i libpcap (licencja BSD), a pliki nie mają nagłówka licencyjnego.
  Nazwa sugeruje, że SamKnows publikuje je ostrożnościowo, bo na starszych platformach były linkowane z bibliotekami z firmware'u GPL.

## 11. Ciekawostki

- **Ten sam adres serwisowy od 12 lat:** `10.98.11.62/24` jest aliasem w sieci WR741ND (2011), w `02_network` WB8 (2016)
  i w `99_add_factory_ip` WB9+ (2023, „only for board validation”).
- **Ślady kopiuj-wklej:** skrypt WPS w WB8 steruje diodami `tp-link:blue:wlan2g/5g`, które istnieją w TP-Link Archer C7 (AC1750),
  a nie w WB8, gdzie diody nazywają się `twsz:green:*`. Prefiks `twsz` to prawdopodobnie producent [ODM](GLOSSARY.md#odm) T&W (Shenzhen). Potwierdzają to dwa tropy: `twsz.com` to domena
  Shenzhen Gongjin Electronics (T&W), a prefiks MAC sondy [UKE](GLOSSARY.md#uke) z 2025 r. (`24:0B:88`) należy do jej fabryki Taicang T&W
  ([SMJI.md](SMJI.md#3-sprzęt-whitebox-8-z-bliska)).
- **Feed SamKnows zdradza flotę sprzętu:** są w nim profile `ac1750`, `ac1750v2` (TP-Link Archer C7), `wdr3600`, `wdr4900`
  (TP-Link na PowerPC), `turris` (router CZ.NIC) i `skwb8`. Kod `pcap.c` dokłada do tego WRT54GL, WRT160NL, WNR3500L i ALIX.
- **„Git everything”:** jeden z 34 commitów usuwa prawie cały `.gitignore` (zostają tylko `/feeds/packages` i `/feeds/samknows`).
  Dzięki temu w repo WB8 są wersjonowane `.config`, `feeds.conf`, `files/` i `package/feeds`, czyli cała konfiguracja buildu.
- **Data graniczna `1206316800`** w `setup.sh` to 24 marca 2008 r. Prawdopodobnie nieprzypadkowo, bo SamKnows powstał w 2008 r.
- **WB8 w upstreamie:** obsługa SK-WB8 przeszła na liście openwrt-devel **10 wersji łatki** w kwietniu 2016 r. Wśród późniejszych
  poprawek są commity z 2022 r. („fix booting on Samknows SK-WB8”, Piotr Dymacz) i z 2024 r. (częstotliwość Wi-Fi, Mieczysław Nalewaj).
  Obaj autorzy noszą polskie nazwiska. Plik DTS zmieniały też później ogólne porządki w `ramips` (ostatnio w czerwcu 2025 r.).
- **`gro off`:** WB8 wyłącza Generic Receive Offload na `eth0`. [GRO](GLOSSARY.md#gro) skleja pakiety w jądrze, co zafałszowuje pomiary
  (czasy, liczbę pakietów i to, co widzi pcap).
- **Cisco:** SamKnows został przejęty przez Cisco 12 września 2023 r. ([Cisco](https://www.cisco.com/c/en/us/about/corporate-strategy-office/acquisitions/samknows.html)).
  Nota „SamKnows Router Agent v6.1” z października 2024 r. jest już dokumentem Cisco.
- **„lmap”:** nazwa katalogu w WB8 v5 nawiązuje prawdopodobnie do standardu IETF [LMAP](GLOSSARY.md#lmap) (Large-Scale Measurement of Broadband
  Performance, RFC 7594), opisującego właśnie takie sondy.
- **Zamknięty sterownik Wi-Fi obok mt76 (2016):** obraz WB8 zawiera zarówno `kmod-mt76`, jak i zamknięty sterownik MediaTek `MT7612E_LinuxSTA` w trybie klienta
  z parametrami dwóch kart (MT7602 i MT7612) wpisanymi w `MYCFLAGS`. Upstreamowa łatka z 2016 r. obchodzi problem inaczej:
  łata ID urządzenia MT7602EN, które zgłasza się jako 7612.

## 12. Kontekst: UKE i SMJI

UKE buduje **System Monitorowania Jakości Internetu ([SMJI](GLOSSARY.md#smji))**, w którym konsumenci dostają bezpłatnie sondy podłączane do domowego
routera ([UKE: informacje o projekcie](https://www.uke.gov.pl/gfx/uke/userfiles/_public/informacje_o_projkecie_smji.pdf)).
W czerwcu 2025 r. Prezes UKE podpisał dokument rekomendujący certyfikację systemu SamKnows, przygotowany z Politechniką Łódzką
i firmą Rateart ([UKE](https://uke.gov.pl/en/newsroom/smji-signing-of-the-document-recommending-the-awarding-of-a-certificate-to-the-samknows-system,404.html)).
We wrześniu 2026 r. media opisywały wydawanie urządzeń „Whitebox 8+”
([Telepolis](https://www.telepolis.pl/wiadomosci/uke-pomiar-szybkosci-internetu-urzadzenie),
[Spider's Web](https://spidersweb.pl/2026/09/uke-mierniki-internet-za-darmo-wniosek.html)).

Z samego kodu nie da się ustalić, który z firmware'ów działa w sondach UKE. Najbliżej są `skwb8_v5` (Whitebox 8)
i `skwb9p_v2` (Whitebox 9+). Na urządzeniu odróżni je nazwa hosta (`SKWB8-<mac>` albo `SKWB-<mac>`), baner
i plik `/etc/samknows/firmwareversion`.

Sonda wypożyczona od UKE w 2025 r. to model SK-WB8+ („Samknows Whitebox 8.0”, [FCC ID](GLOSSARY.md#fcc) 2AGPP-SKWB8V3) z tym samym układem
portów co WB8 na MT7621, więc najbliższy jej kod to `skwb8_v5` (profil `sk-wb8`). ThousandEyes podaje dla Whitebox 8+
osobny kod modelu `skwb8p` i rok 2022, więc firmware tej sondy może się różnić od opublikowanego `skwb8_v5`
([Whitebox Model Specs](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs)). Test tej sondy, wyniki 30 dni pomiarów,
eksperyment z ruchem omijającym sondę, limit 1 Gb/s oraz koszty i opinie o SMJI opisuje [SMJI.md](SMJI.md).

## 13. Jak odtworzyć porównania

Wszystkie snapshoty z publicznym źródłem są podpięte pod upstream w gałęziach tego repo:

```sh
git clone https://github.com/olekstomek/samknows-gpl-mirror && cd samknows-gpl-mirror
git fetch origin 'refs/heads/*:refs/remotes/origin/*'

# firmware: ostatni commit = zmiany SamKnows (bez feeds/)
git diff --stat origin/wdr3600~1 origin/wdr3600
git diff --stat origin/skwb8_v5~1 origin/skwb8_v5
git diff --stat origin/skwb9p~2 origin/skwb9p~1        # skwb9p względem OpenWrt main c3322cf
git diff --stat origin/skwb9p~1 origin/skwb9p          # skwb9p -> skwb9p_v2
git log --oneline origin/skwb8/samknows_firmware1 | head -35   # 34 commity SamKnows i commit bazowy (kopia 04d677e)

# feedy, U-Boot i SIP
git diff origin/feeds/wdr3600/packages~1 origin/feeds/wdr3600/packages -- libs/curl/Makefile
git log --oneline -i --author=samknows origin/lede_packages/skwb8_v5 origin/lede_packages/skwb9p
git diff --stat origin/skwb8_uboot~1 origin/skwb8_uboot | tail -1
git diff -w --stat origin/sip/pjsip-siprtp~1 origin/sip/pjsip-siprtp
```

Bazę wyszukano, licząc dla każdego commitu upstreamu w danym okresie liczbę różniących się ścieżek
(`git diff --no-renames --raw <commit> <snapshot> | wc -l`) i wybierając minimum. Dla kopii roboczych SVN punktem
wyjścia była rewizja z `.svn/entries`, a dla SIP nagłówek `$Id:` w plikach.
