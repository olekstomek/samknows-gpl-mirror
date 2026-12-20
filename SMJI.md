# Sonda UKE (SMJI) w praktyce: Whitebox 8+ na łączu T-Mobile w sieci Fiberhost

[English version](SMJI.en.md) · [Analiza kodu GPL](ANALYSIS.md) · [Słownik pojęć](GLOSSARY.md)

> Opis może zawierać błędy. Uwagi i poprawki: [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues) albo pull request (szczegóły w [README](README.md#uwagi-i-poprawki)).

[ANALYSIS.md](ANALYSIS.md) opisuje kod, który SamKnows publikuje na licencji GPL. Ten dokument dotyczy tego samego sprzętu
oglądanego od strony użytkownika. To zapis 30-dniowego testu sondy pożyczonej od UKE w sierpniu i wrześniu 2025 r.,
eksperymentu z próbą „zaniżenia” pomiaru oraz podsumowanie kosztów, popularności i opinii o Systemie Monitorowania
Jakości Internetu (SMJI). Wszystkie materiały (zdjęcia, zrzuty, dzienne wyniki, dokumenty UKE) są w katalogu [`docs/smji/`](docs/smji/).

## Spis treści

1. [W skrócie](#1-w-skrócie)
2. [Przebieg testu](#2-przebieg-testu)
3. [Sprzęt: Whitebox 8+ z bliska](#3-sprzęt-whitebox-8-z-bliska)
4. [Instalacja: od szafy Fiberhost do sondy](#4-instalacja-od-szafy-fiberhost-do-sondy)
5. [Wyniki pomiarów](#5-wyniki-pomiarów)
6. [Czy pomiar da się zmanipulować? Eksperyment z pobieraniem obok sondy](#6-czy-pomiar-da-się-zmanipulować-eksperyment-z-pobieraniem-obok-sondy)
7. [Ile ruchu i prądu zużywa sonda](#7-ile-ruchu-i-prądu-zużywa-sonda)
8. [Ograniczenie do 1 Gb/s](#8-ograniczenie-do-1-gbs)
9. [Koszty, popularność i opinie](#9-koszty-popularność-i-opinie)
10. [Jak zamówić sondę](#10-jak-zamówić-sondę)
11. [Ciekawostki](#11-ciekawostki)
12. [Materiały i co z nich usunięto](#12-materiały-i-co-z-nich-usunięto)
13. [Źródła](#13-źródła)

## 1. W skrócie

- **Test:** od 11.08 do 10.09.2025, łącze światłowodowe T-Mobile w sieci Fiberhost zbudowanej w ramach [POPC](GLOSSARY.md#popc),
  umowa 600/600 Mb/s (dziś 940/940 Mb/s u tego samego operatora). Sondę wypożyczono z ciekawości i dla testu,
  a nie w ramach sporu z operatorem.
- **Wynik:** średnio **620,42 Mb/s** pobierania i **637,02 Mb/s** wysyłania, a prędkość „zwykle dostępna” (przez 80% czasu)
  wyniosła 617,74 i 637,07 Mb/s. Łącze dawało więcej, niż obiecuje umowa, w 1108 z 1111 pomiarów. Trzy pomiary poniżej 600 Mb/s
  to dwa wyniki z eksperymentu opisanego niżej i jeden o nieznanej przyczynie.
- **Sprzęt:** SamKnows Whitebox 8+ (model SK-WB8+, [FCC ID](GLOSSARY.md#fcc) 2AGPP-SKWB8V3). To rodzina WB8 na MediaTek MT7621,
  dla której najbliższym kodem w tym repozytorium jest gałąź `skwb8_v5` (profil `sk-wb8`).
- **Odpowiedź na pytanie z eksperymentu:** tak, sonda ma mechanizm ochrony przed ruchem domowników. Regulamin [UKE](GLOSSARY.md#uke) wymaga,
  żeby obcy ruch na interfejsie [WAN](GLOSSARY.md#wan) sondy nie przekraczał 200 kb/s, a w przeciwnym razie test jest odkładany.
  Mechanizm widzi jednak tylko ruch, który przechodzi przez sondę. Pobieranie pliku laptopem wpiętym obok sondy do routera
  operatora obniżyło wynik z typowych ~622 do **567,78 Mb/s** i sonda tego nie zauważyła. Spadek był mały, bo test sondy
  otwiera wiele połączeń [TCP](GLOSSARY.md#tcp) i zabrał laptopowi ok. 90% łącza. [QoS](GLOSSARY.md#qos) operatora nie jest do tego potrzebny, choć jeden
  eksperyment go nie wyklucza. Ruch, który przez sondę płynie, działa za to zgodnie z regulaminem: domowa sieć wpięta za sondą
  powodowała w dni robocze długie bloki bez pomiarów.
- **Limit 1 Gb/s:** regulamin dopuszcza pomiary łączy do 1 Gb/s, a sonda ma porty 1 [GbE](GLOSSARY.md#gbe). Przez taki port przejdzie najwyżej
  ok. 941 Mb/s danych TCP, więc łącza 940/940 nie da się zmierzyć z zapasem, a szybszych w ogóle.
- **Koszty i popularność:** projekt kosztował 20,95 mln zł, w tym umowa z SamKnows na 12,6 mln zł netto zawarta z wolnej ręki.
  Planowano 4 tys., a potem 20 tys. sond. Od lipca do grudnia 2025 r. wypożyczyło je **51 osób prywatnych**
  (plus 4581 zestawów dla szkół przez [NASK](GLOSSARY.md#nask)). Media branżowe oceniają projekt krytycznie.
- **Koszt dla użytkownika:** sonda, wysyłka i zwrot są bezpłatne. Sonda pobiera ok. 4 W, a na łączu 600/600
  przesyła rzędu 1 TB danych miesięcznie.

## 2. Przebieg testu

| Data (czas polski) | Zdarzenie |
|---|---|
| 25.07.2025 | Prezes UKE podpisuje certyfikat [SMJI](GLOSSARY.md#smji) ([`certyfikat_smji.pdf`](docs/smji/dokumenty/certyfikat_smji.pdf)). Formularz wniosku z [PUE](GLOSSARY.md#pue) w materiałach autora ma tę samą datę wygenerowania. |
| 07.08.2025 | Mail z UKE: wniosek przyjęty, sonda pojedzie kurierem na koszt UKE, zwrot po 14 dniach od otrzymania. W załącznikach regulamin, klauzula informacyjna, instrukcja instalacji i instrukcja zwrotu ([rozdział 10](#10-jak-zamówić-sondę)) |
| 07.08.2025 | Zdjęcie szafy Fiberhost, do której podłączone jest łącze (rozdział 4) |
| 11.08.2025, 13:12–13:13 | Pierwsze pomiary w raporcie UKE (wysyłanie 13:12, pobieranie 13:13) |
| 05.09.2025, 18:12–18:14 | Eksperyment: pobieranie pliku laptopem wpiętym do routera operatora (rozdział 6) |
| 08.09.2025, 13:39 | Mail do firmy kurierskiej Global Express z prośbą o odbiór paczki i etykietę zwrotną (według instrukcji zwrotu od UKE) |
| 08.09.2025, ok. 20:40 | Sonda przepięta z routera operatora do [przełącznika](GLOSSARY.md#switch) TP-Link zarządzanego przez Omadę (rozdział 7) |
| 08–09.09.2025 | Odczyt liczników ruchu sondy w kontrolerze Omada (rozdział 7) |
| 09.09.2025, 07:13 | Ostatni pomiar, potem zwrot sondy |
| 11.09.2025, 12:45 | Powiadomienie z PUE „Odebrano dokument”: raport z certyfikowanych pomiarów i pismo przewodnie od UKE (dzień po zakończeniu okresu pomiarowego, [podgląd raportu](#jak-wygląda-raport-uke)). Na odbiór jest 14 dni. |
| 11.09.2025 | Panel SMJI pokazuje za 10.09 „Brak danych pomiarowych dla podanego numeru próbnika” ([PDF](docs/smji/pomiary/smji-brak-danych-po-zwrocie.pdf)) |

## 3. Sprzęt: Whitebox 8+ z bliska

| | |
|---|---|
| <img src="docs/smji/img/01-front.jpg" width="420" alt="Whitebox 8+ od przodu"> | <img src="docs/smji/img/02-top.jpg" width="300" alt="Whitebox 8+ z góry, cztery anteny"> |
| Przód: naklejki POPC/UE, logo SamKnows i UKE, diody (zasilanie, Wi-Fi 2,4 i 5 GHz, [WPS](GLOSSARY.md#wps), [LAN](GLOSSARY.md#lan)/WAN, USB). Naklejka inwentarzowa UKE jest zamazana. | Cztery zewnętrzne anteny |
| <img src="docs/smji/img/03-rear-ports.jpg" width="420" alt="Tył: porty"> | <img src="docs/smji/img/04-rear-ports-close.jpg" width="420" alt="Tył: porty z bliska"> |
| Tył: USB 2.0, WPS, Reset, LAN1–LAN4, WAN, zasilanie, włącznik. Podłączone są WAN (zielony), LAN1 (biały) i zasilanie. | Wszystkie porty Ethernet są 1 GbE |
| <img src="docs/smji/img/05-bottom-label.jpg" width="420" alt="Spód: tabliczka znamionowa"> | <img src="docs/smji/img/06-box-labels.jpg" width="420" alt="Pudełko: etykiety"> |
| Tabliczka: „Samknows Whitebox 8.0, Model: SK-WB8+, DC 12 V 2 A”, FCC ID 2AGPP-SKWB8V3, IC 20838-SKWB8V3, HVIN AP-MSM001-0034. S/N i [MAC](GLOSSARY.md#mac) zamazane. | Pudełko: model SK-WB8+ i naklejka UKE „SMJI-Whitebox 8+”. MAC, S/N i ID próbnika zamazane. |
| <img src="docs/smji/img/07-psu-on-device.jpg" width="300" alt="Zasilacz na sondzie"> | <img src="docs/smji/img/08-psu-label.jpg" width="300" alt="Zasilacz z bliska"> |
| Zasilacz YJS024W-1202000E (12 V, 2 A) z wymienną wtyczką: amerykańskie bolce plus nakładka europejska | Zasilacz w gniazdku |

Co z tego wynika:

- **Model i platforma.** Na tabliczce jest „Whitebox 8.0”, a na pudełku i w nazwie UKE „Whitebox 8+”. Blog SamKnows
  zapowiadał ten model hasłem „Same Whitebox, new antennas” (strona przekierowuje dziś na [ThousandEyes](GLOSSARY.md#thousandeyes), więc tego nie dało się
  ponownie sprawdzić). Pomoc ThousandEyes podaje dla Whitebox 8+ kod modelu `skwb8p`, rok 2022 i pomiar do 1 Gb/s w obu kierunkach
  ([Whitebox Model Specs](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs)). Starsza wersja SK-WB8 (FCC ID 2AGPP-SK-WB8V2) ma MediaTek MT7621A
  (2 rdzenie [MIPS](GLOSSARY.md#mips-arm), 880 MHz), 128 MiB [RAM](GLOSSARY.md#ram-flash), 16 MiB flash, Wi-Fi MT7603E (2,4 GHz) i MT7612E (5 GHz), 1×WAN i 4×LAN 1 GbE
  oraz USB 2.0 ([TechInfoDepot](https://techinfodepot.shoutwiki.com/wiki/SamKnows_SK-WB8), [fcc.report](https://fcc.report/FCC-ID/2AGPP-SK-WB8V2)).
  Kod SamKnows z 2016 r. (`CONFIG_RT_FIRST_CARD=7602` w sterowniku `MT7612E_LinuxSTA`) i autor obsługi WB8 w [OpenWrt](GLOSSARY.md#openwrt)
  („MT7602EN device ID (shows up as 7612)”) wskazują jednak dla 2,4 GHz układ MT7602, a nie MT7603E.
  Układ portów na zdjęciach jest ten sam. W gałęzi `skwb8_v5` jest dokładnie jeden profil tej rodziny:
  `Device/sk-wb8` w `target/linux/ramips/image/mt7621.mk` z plikiem [DTS](GLOSSARY.md#dts) `SK-WB8.dts`.
  Nie da się stwierdzić z zewnątrz, którą wersję firmware'u miała sonda UKE, ale najbliższy kod to `skwb8_v5`
  (patrz [ANALYSIS.md, rozdział 12](ANALYSIS.md#12-kontekst-uke-i-smji)).
- **Producent.** Prefiks MAC sondy (`24:0B:88`) należy do Taicang T&W Electronics ([maclookup](https://maclookup.app/macaddress/240b88)),
  fabryki grupy Shenzhen Gongjin Electronics, której domena to `twsz.com` ([twsz.com](https://twsz.com/en/about/layout.html)).
  To potwierdza trop z [ANALYSIS.md](ANALYSIS.md#11-ciekawostki): diody WB8 w kodzie nazywają się `twsz:green:*`.
- **Zasilacz** jest produktem globalnym: wtyczka amerykańska z europejską nakładką i oznaczenia z wielu rynków (m.in. UL, CE, GS
  i singapurski Safety Mark).

## 4. Instalacja: od szafy Fiberhost do sondy

| | |
|---|---|
| <img src="docs/smji/img/13-fiberhost-cabinet.jpg" width="300" alt="Szafa Fiberhost"> | <img src="docs/smji/img/12-setup-tmobile-fiberhost.jpg" width="420" alt="Router T-Mobile, sonda i ONT Fiberhost"> |
| Szafa uliczna Fiberhost. Według autora testu to [OLT](GLOSSARY.md#olt-ont) obsługujący to łącze. | Od lewej: router T-Mobile, Whitebox 8+ i ONT Fiberhost (czarne pudełko z wejściem światłowodu) |

<img src="docs/smji/img/11-speedtest-laptop.jpg" width="320" alt="Speedtest na laptopie">

Kontrolny Speedtest podczas instalacji, na laptopie wpiętym w port LAN sondy: 626,10 Mb/s pobierania, 639,39 Mb/s wysyłania, ping 6 ms, serwer T-Mobile.

```mermaid
flowchart LR
    OLT["OLT Fiberhost<br/>(szafa uliczna)"] -- "światłowód (POPC)" --> ONT["ONT Fiberhost"]
    ONT --> R["router T-Mobile"]
    R -- "LAN" --> S["Whitebox 8+<br/>(port WAN)"]
    S -- "LAN" --> O["sieć domowa Omada<br/>(wiele urządzeń)"]
    R -. "Wi-Fi" .-> W["urządzenia na Wi-Fi<br/>routera"]
    R -- "LAN, kabel<br/>(tylko w eksperymencie)" --> L["laptop"]
    S -. "test co godzinę" .-> T["serwery testowe SMJI"]
```

Tak sonda była podłączona przez prawie cały test: portem WAN bezpośrednio do routera operatora, zgodnie z § 30 regulaminu.
Tak też każe instrukcja instalacji z przesyłki ([`instrukcja_instalacji_whitebox_8plus.pdf`](docs/smji/dokumenty/instrukcja_instalacji_whitebox_8plus.pdf),
krok 3): odłączyć od routera wszystkie inne urządzenia przewodowe i wpiąć je do portów LAN1–LAN4 sondy. Port USB jest według
tej instrukcji wyłączony. Za sondą, w jej porcie LAN, stała reszta sieci domowej zarządzanej przez Omadę, z wieloma urządzeniami, w tym komputerem
używanym na co dzień. Część urządzeń korzystała też z Wi-Fi routera T-Mobile, a ten ruch sondę omijał.
Laptop był wpinany bezpośrednio w sondę tylko na czas Speedtestu i pomiaru poboru prądu przy transferze, a w eksperymencie
z rozdziału 6 do routera, obok sondy. Na ostatnią dobę sonda została przepięta do przełącznika TP-Link wewnątrz sieci domowej,
żeby odczytać jej liczniki ruchu w Omadzie (rozdział 7). Wtedy nic już przez nią nie płynęło.

Sonda **nie robi [NAT](GLOSSARY.md#nat)-u ani routingu**. Działa jak zwykły, niezarządzalny przełącznik (switch), do którego jest podpięty
mały komputer. W firmware'ze WB8 (`target/linux/ramips/base-files/etc/board.d/02_network`, płytka `sk-wb8`) wszystkie porty
przełącznika MT7530 (WAN, LAN i CPU) są w jednej grupie bez [VLAN](GLOSSARY.md#vlan)-ów, więc ramki między WAN a LAN przełącza sprzęt.
Sama sonda jest tylko jednym z hostów w tej sieci i dostaje adres z [DHCP](GLOSSARY.md#dhcp) routera przed nią (`network.wan.proto='dhcp'`).
Nie ma w niej firewalla, NAT-u ani serwera DHCP (szczegóły w [ANALYSIS.md, rozdział 5](ANALYSIS.md#5-jak-whitebox-wykrywa-ruch-domowników)).
Urządzenia za sondą są więc w tej samej sieci co router T-Mobile, jakby sondy nie było. Jeśli sieć za sondą ma własną bramę
z NAT-em (osobna podsieć, np. 192.168.0.x zamiast 192.168.1.x routera), to tę translację robi ta brama, a nie sonda.

Ciekawostka: ze środków Programu Operacyjnego Polska Cyfrowa (POPC) sfinansowano tu zarówno łącze, jak i sondę. Sieć Fiberhost
powstała w osi I POPC (sieci szerokopasmowe), a SMJI w osi II (e-usługi publiczne). T-Mobile sprzedaje usługę na cudzej sieci,
korzystając z [dostępu hurtowego](GLOSSARY.md#hurt). UKE sprawdza, czy ceny hurtowe w sieciach POPC pozwalają na to konkurencji, testem
„[margin squeeze](GLOSSARY.md#margin-squeeze)” (opis narzędzia z 2021 r.:
[`test_margin_squeeze_popc_opis_narzedzia_2021.pdf`](docs/smji/dokumenty/test_margin_squeeze_popc_opis_narzedzia_2021.pdf)).

## 5. Wyniki pomiarów

Zbiorcze wyniki z raportu UKE z 11.09.2025 r. (okres pomiarowy 11.08–10.09.2025, umowa 600/600 Mb/s):

| Prędkość | Pobieranie | Wysyłanie |
|---|---:|---:|
| Minimalna | 543,90 Mb/s | 620,62 Mb/s |
| Maksymalna | 636,21 Mb/s | 638,25 Mb/s |
| Zwykle dostępna (80% czasu) | 617,74 Mb/s | 637,07 Mb/s |
| Średnia | 620,42 Mb/s | 637,02 Mb/s |
| Liczba pomiarów | 552 | 559 |

![Wyniki godzinowe](docs/smji/wykresy/pomiary-godzinowe.svg)

Wszystkie 1111 wyników godzinowych są w [`raport-godzinowy-utc.csv`](docs/smji/pomiary/raport-godzinowy-utc.csv),
a dzienne zestawienia z panelu SMJI w [`docs/smji/pomiary/`](docs/smji/pomiary/) (18 PDF-ów, z ukrytym ID próbnika).

Obserwacje:

- **Operator daje zapas.** Pobieranie zatrzymuje się na ~622,8 Mb/s, a wysyłanie na ~637,2 Mb/s, czyli 3,8% i 6,2% powyżej umowy.
  To typowe: ogranicznik prędkości ([shaper](GLOSSARY.md#shaper)) ustawia się trochę wyżej niż wartość z umowy, żeby po odjęciu narzutu protokołów
  klient w Speedteście widział pełne 600. Wysyłanie jest wyjątkowo równe (połowa pomiarów mieści się w przedziale 0,06 Mb/s).
- **Kolejność testów.** W większości godzin wysyłanie kończy się o :12, a pobieranie o :13 (czas zakończenia testu).
- **Czas w raporcie to [UTC](GLOSSARY.md#utc), choć nigdzie tego nie napisano.** Wynik eksperymentu z 18:14 czasu polskiego jest w raporcie i na
  wykresie panelu jako 16:14. Załącznik nr 1 do regulaminu podaje, że czas jest zapisywany „wg czasu lokalnego urządzenia
  pomiarowego”. OpenWrt domyślnie ustawia strefę `UTC` (`package/base-files/files/bin/config_generate` w gałęzi `skwb8_v5`),
  więc „lokalny czas urządzenia” to UTC. Na wykresach w tym dokumencie czas jest przeliczony na polski.
- **Nie wszystkie godziny mają pomiar.** Między pierwszym a ostatnim pomiarem było 691 godzinnych terminów, a pomiarów pobierania jest 552 (80%).
  Panel SMJI pokazuje przy tym zawsze „Próby zakończone porażką: 0”, więc pominięty pomiar nie jest liczony jako porażka.
  Najmniej pomiarów było 25–29.08 (8–15 dziennie), a najwięcej w nocy (rozdział 6).
- **Pobierania zmierzono 552 razy, a wysyłania 559.** Raport nie podaje powodu, ale dane godzinowe pokazują, skąd bierze się różnica 7.
  W 546 godzinach są oba wyniki. W 13 godzinach jest tylko wysyłanie (zwykle o :12), a pobierania, które powinno przyjść minutę później,
  brak. W 6 godzinach jest odwrotnie: tylko pobieranie, za każdym razem o :14, czyli minutę później niż zwykle. 13 − 6 = 7.
  Wynika z tego, że wysyłanie i pobieranie to dwa osobne testy w tym samym cyklu i każdy z nich może zostać przerwany lub pominięty
  osobno. Najprostsze wyjaśnienie to ten sam mechanizm [ruchu obcego](GLOSSARY.md#cross-traffic) (rozdział 6): jeśli ktoś w domu zaczął przesyłać dane między
  testem wysyłania a pobierania, przepadało tylko pobieranie. Opóźnione o minutę pobieranie w godzinach bez wysyłania pasuje do opisu
  „pauza i ponowna próba”. To wniosek z danych, bo logika testów jest w zamkniętej paczce `testpackage.tar.gz`.
  Nie da się też wykluczyć, że część wyników odrzuciła walidacja po stronie serwera.
- **Najniższy wynik (543,90 Mb/s, 1.09 o 11:13)** nie ma znanej przyczyny. Drugi i trzeci najniższy to eksperyment z rozdziału 6.
  Według dokumentacji ThousandEyes ruch obcy jest sprawdzany przed testem i w jego trakcie, a test przerywa się po przekroczeniu progu.
  Sonda widzi jednak tylko ruch, który przez nią przechodzi (rozdział 6). Jeśli w tej minucie zaczęło się pobieranie na urządzeniu
  za sondą, test powinien zostać przerwany i nie trafiłby do raportu. Pobieranie na urządzeniu z Wi-Fi routera albo podpiętym wprost
  do routera sonda by przeoczyła i wynik byłby niższy, tak jak w eksperymencie. Możliwe są też przyczyny po stronie operatora albo
  serwera testowego. Wysyłanie w tej samej godzinie (636,81 Mb/s) jest typowe, więc spadek dotyczył tylko pobierania.
  Bez logów z tej minuty przyczyny nie da się ustalić.

Zrzuty z panelu SMJI (wykresy Plotly zapisane z przeglądarki i telefonu):

| | | |
|---|---|---|
| <img src="docs/smji/zrzuty/smji-pobieranie-2025-08-16.png" width="300" alt="Panel SMJI: pobieranie 16.08"> | <img src="docs/smji/zrzuty/smji-wysylanie-2025-08-16.png" width="300" alt="Panel SMJI: wysyłanie 16.08"> | <img src="docs/smji/img/14-smji-web-phone.jpg" width="160" alt="Panel SMJI na telefonie 5.09"> |
| 16.08: pobieranie (oś od 612 Mb/s) | 16.08: wysyłanie (oś od 636,5 Mb/s) | 5.09 na telefonie: spadek do 567,78 Mb/s |

### Jak wygląda raport UKE

Raport przychodzi na PUE jako PDF z plikiem podpisu elektronicznego (`.xades`). W tym teście miał 28 stron.
Poniżej pierwsza, druga i ostatnia strona. Imię i nazwisko, adres, publiczny adres IP i numer sprawy są zakryte szarym polem.

| | | |
|---|---|---|
| <img src="docs/smji/zrzuty/raport-uke-1.png" width="300" alt="Raport UKE, strona 1"> | <img src="docs/smji/zrzuty/raport-uke-2.png" width="300" alt="Raport UKE, strona 2"> | <img src="docs/smji/zrzuty/raport-uke-3.png" width="300" alt="Raport UKE, strona 28"> |
| Strona 1: identyfikator raportu (numer sprawy), data wygenerowania, okres pomiarowy, publiczny adres IP z datą, liczba pomiarów i dane łącza z wniosku | Strona 2: parametry z umowy, wyniki zbiorcze i początek listy wszystkich pomiarów | Strona 28: informacje prawne |

Co warto zauważyć:

- **Raport podaje każdy pomiar.** Po wynikach zbiorczych idzie pełna lista: godzina i prędkość dla każdego z 552 pomiarów pobierania
  i 559 wysyłania. Z tej listy powstał plik [`raport-godzinowy-utc.csv`](docs/smji/pomiary/raport-godzinowy-utc.csv).
- **Czas bez strefy.** Pierwszy pomiar ma w raporcie godzinę 11:13, choć w Polsce była 13:13. To ten sam UTC co w panelu.
- **Jeden adres IP z datą.** Tabela 1 wymienia publiczny adres IP pomiarów z datą 12.08.2025, choć pomiary zaczęły się 11.08.
  Adres pozwala operatorowi powiązać raport z konkretną usługą.
- **Literówka w certyfikowanym dokumencie:** w tabeli 1 jest „dowlnoad”.
- **Raport nie wydaje werdyktu.** Podaje liczby obok prędkości z umowy, ale nie pisze, czy usługa była zgodna z umową.
  Ostatnia strona wyjaśnia, że raport może posłużyć w reklamacji, a ocena polega na porównaniu wyników z punktu 3
  z wartościami z umowy. Jednocześnie UKE zastrzega, że na prędkość wpływa też środowisko użytkownika, więc operator
  mimo negatywnych wyników może wykazać, że usługa była świadczona zgodnie z umową.

## 6. Czy pomiar da się zmanipulować? Eksperyment z pobieraniem obok sondy

### Co zrobiono

Przez prawie cały test sonda była wpięta portem WAN bezpośrednio do routera T-Mobile, a za nią stała domowa sieć Omada
(schemat w rozdziale 4). Mierzy mniej więcej co godzinę, o tej samej minucie. 5.09.2025 r. o 18:12–18:14 duży plik pobierał laptop wpięty kablem
do innego portu LAN tego samego routera, obok sondy. Ruch laptopa w ogóle nie przechodził przez sondę.

| | | |
|---|---|---|
| <img src="docs/smji/zrzuty/menedzer-zadan-1.png" width="300" alt="Menedżer zadań 18:12"> | <img src="docs/smji/zrzuty/menedzer-zadan-2.png" width="300" alt="Menedżer zadań 18:13"> | <img src="docs/smji/zrzuty/menedzer-zadan-3.png" width="300" alt="Menedżer zadań 18:14"> |
| 18:12: laptop pobiera średnio ok. 350 Mb/s (chwilami do ~620), z zapadnięciem do ~60 Mb/s na ok. 12 s | 18:13: zapadnięcie do ~50 Mb/s na ok. 9 s | 18:14: zapadnięcie do ~45 Mb/s na ok. 9 s |

Wartości są odczytane z wykresów Menedżera zadań (każdy obejmuje ostatnie 60 s), więc są przybliżone.

### Wynik

| 5.09 (czas polski) | Pobieranie | Wysyłanie |
|---|---:|---:|
| godz. 16 | 622,70 Mb/s (16:13) | 637,15 Mb/s (16:13) |
| godz. 17 | **589,25 Mb/s** (17:13) | 636,84 Mb/s (17:12) |
| godz. 18 | **567,78 Mb/s** (18:14) | **634,73 Mb/s** (18:13) |
| godz. 19 | brak pomiaru | brak pomiaru |
| godz. 20 | 620,60 Mb/s (20:13) | 636,06 Mb/s (20:12) |
| mediana z 30 dni | 622,68 Mb/s | 637,14 Mb/s |

Pomiar o 18:14 wyszedł o 8,8% niżej niż mediana i trafił do certyfikowanego raportu bez żadnej adnotacji.
Wynik o 17:13 też jest niższy. Możliwe, że pobieranie trwało już wtedy, ale zrzuty ekranu są tylko z 18:12–18:14.
O 19:00 pomiaru brak, więc w tej godzinie sonda test odłożyła albo pominęła.

### Kto komu zabrał pasmo i czy to QoS operatora

Spadek był mały, choć laptop pobierał setki Mb/s. Rachunek zgadza się jednak bez żadnego QoS. W czasie testu sonda dostała
568 Mb/s, a laptop spadł do ~50 Mb/s. Razem to ok. 615–620 Mb/s, czyli tyle, ile przepuszcza ogranicznik operatora
(~622,8 Mb/s, rozdział 5). Łącze było pełne, a sonda zabrała z niego ok. 90%. Wystarczą do tego dwa zwykłe mechanizmy TCP:

1. **Liczba połączeń.** Test SamKnows otwiera wiele równoległych połączeń TCP (pole `threads` w opisie danych, Załącznik nr 1
   do regulaminu). TCP dzieli łącze mniej więcej po równo między połączenia, a nie między urządzenia. Analogia z systemu płatności:
   jeśli pula 9 połączeń do bazy obsługuje zapytania po kolei, a 8 z nich trzyma serwis rozliczeń, to rozliczenia dostaną
   ok. 8/9 przepustowości, choć nikt nie ustawił im priorytetu.
2. **Opóźnienie ([RTT](GLOSSARY.md#rtt)).** Według [OPZ](GLOSSARY.md#opz) serwery testowe SMJI stoją w polskich [punktach wymiany ruchu](GLOSSARY.md#ixp) (regulamin mówi o „neutralnym punkcie sieci”), kilka milisekund od abonenta.
   Połączenie z krótszym RTT szybciej rozpędza okno TCP i po każdej stracie pakietu szybciej wraca do pełnej prędkości,
   więc w kolejce routera wygrywa z połączeniem do dalszego serwera.

Zapadnięcia u laptopa trwają ok. 9–12 s, czyli mniej więcej tyle, ile według liczników Omady trwa jeden test pełną
prędkością (rozdział 7). Na zrzutach widać co najmniej dwa takie okna. Możliwe, że jedno z nich to test wysyłania:
gdy sonda zapycha kierunek w górę, potwierdzenia TCP ([ACK](GLOSSARY.md#ack)) laptopa czekają w kolejce routera i jego pobieranie też zwalnia.

QoS po stronie operatora, np. priorytet dla adresów serwerów testowych, jest możliwy, ale ten eksperyment go nie potrzebuje
i nie potrafi go odróżnić od zwykłego TCP. Laptop pobierał jeden plik i sam nie zapełniał łącza (średnio ok. 300–350 Mb/s),
więc konkurencja dla sondy była słaba. Jak to rozstrzygnąć, opisuje
[plan na następną sondę](#jak-to-sprawdzić-przy-następnej-sondzie).

### Jak działa ochrona i dlaczego tym razem nie zadziałała

Mechanizm istnieje i jest opisany w regulaminie e-usługi (§ 32 pkt 3):

> Ruch sieciowy nie dotyczący pomiaru nie przekracza 200 kb/s w żadnym kierunku (uplink/downlink) na interfejsie WAN
> Urządzenia pomiarowego. Jeżeli ruch sieciowy nie dotyczący pomiaru przekroczy ten próg, Agent nie rozpocznie pomiaru
> do czasu następnej próby przewidzianej Harmonogramem pomiaru.

Dokumentacja SamKnows (dziś Cisco ThousandEyes) dodaje szczegóły: jeśli ruch obcy przekroczy próg przed testem albo w jego trakcie,
test się zatrzymuje, agent czeka chwilę (ok. minutę) i próbuje ponownie, a po pięciu kolejnych nieudanych próbach porzuca cały cykl
do następnego terminu ([ThousandEyes](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/test-interruption-cross-traffic),
[SamKnows](https://samknows.zendesk.com/hc/en-gb/articles/360001852117-What-to-do-if-your-Whitebox-isn-t-collecting-data-Cross-traffic)).

```mermaid
flowchart TD
    A["Harmonogram: test co godzinę"] --> B{"Ruch obcy na WAN sondy<br/>powyżej 200 kb/s?"}
    B -- nie --> C["Test: wiele połączeń TCP,<br/>najpierw wysyłanie, potem pobieranie"]
    B -- tak --> D["Pauza ok. 1 min<br/>i ponowna próba"]
    D --> B
    D -- "po 5 ponowieniach" --> E["Cykl pominięty do następnej godziny<br/>(w panelu: mniej pomiarów, 0 porażek)"]
    C --> F["Wynik w raporcie"]
```

Kluczowe jest słowo **„na interfejsie WAN Urządzenia pomiarowego”**. Sonda liczy ruch, który przez nią płynie:
w WB8 liczniki portów przełącznika MT7530, dla których SamKnows dopisał do OpenWrt odczyt tablicy MAC i zerowanie liczników
([ANALYSIS.md, rozdział 5](ANALYSIS.md#5-jak-whitebox-wykrywa-ruch-domowników)). Laptop wpięty do routera operatora omija sondę,
więc jego ruch jest dla niej niewidzialny. Analogia z backendu: to jak rate limiter, który liczy żądania tylko na jednej instancji
za load balancerem. Ruch przychodzący innym wejściem w ogóle do niego nie trafia.

Sonda ma jeszcze dwie możliwe drogi, żeby zobaczyć resztę domu, i żadna nie zadziałała:

- **[UPnP](GLOSSARY.md#upnp) IGD.** Firmware zawiera `libminiupnpc` (ANALYSIS.md, rozdział 6), więc sonda mogłaby pytać router o liczniki całego łącza.
  Na routerze T-Mobile UPnP było najpewniej włączone (domyślnie). Gdyby agent korzystał z tych liczników, test przy kilkuset Mb/s
  ruchu laptopa zostałby odłożony, a się wykonał. Wygląda więc na to, że agent nie używa UPnP do wykrywania ruchu
  (albo router nie podaje przez IGD liczników łącza).
- **Radia Wi-Fi.** W WB8 v5 radia domyślnie pracują w trybie `monitor` (ANALYSIS.md, rozdział 5), więc sonda mogłaby słuchać ruchu
  w eterze. Kabel laptopa jest jednak dla radia tak samo niewidoczny jak dla przełącznika, a w danych nic nie wskazuje,
  żeby sonda reagowała na ruch urządzeń z Wi-Fi routera.

**Czy sonda rozgłasza własną sieć Wi-Fi?** Według kodu [GPL](GLOSSARY.md#gpl) nie. W gałęzi `skwb8_v5` SamKnows zmienił domyślną konfigurację
w `package/kernel/mac80211/files/lib/wifi/mac80211.sh`: usunął punkt dostępowy `mode=ap` z [SSID](GLOSSARY.md#ssid) `LEDE` (i przy okazji
`disabled=1`), a w jego miejsce wpisał `mode=monitor`. Radio jest więc włączone, ale w [trybie monitor](GLOSSARY.md#tryby-wifi) tylko słucha i nie wysyła
ramek [beacon](GLOSSARY.md#beacon). Takiej sondy nie widać w analizatorze Wi-Fi, nawet jako sieci ukrytej, bo ukryta sieć też nadaje beacony,
tylko z pustym SSID. W starszym firmware (`skwb8/samknows_firmware1`, 2017) domyślny interfejs to `mode sta`, czyli klient bez
skonfigurowanej sieci, który też niczego nie rozgłasza. Jedyna droga do innej konfiguracji to przycisk WPS
(`files/etc/rc.button/wps`), który przełącza radio w klienta (`mode=sta`) domowego routera i działa tylko wtedy, gdy agent
utworzy plik `/tmp/samknows/enable_wps`. Obserwacja autora testu, który nie widział w analizatorze nowej sieci, zgadza się z kodem.
Zastrzeżenie: na sondzie UKE był najpewniej nowszy firmware WB8+ (`skwb8p`), którego źródeł GPL nie ma na stronie SamKnows.

Logika testów jest w zamkniętej paczce `testpackage.tar.gz` pobieranej z serwera, więc z kodu GPL nie da się rozstrzygnąć,
których z tych źródeł agent naprawdę używa.

Drobna ciekawostka: wynik z 18:14 ma minutę opóźnienia względem typowego :13. Pomiarów pobierania zakończonych o :14 lub później (32 o :14 i 3 o :15) jest 35 z 552
i mają nieco niższą medianę (619,9 zamiast 622,7 Mb/s). Może to ślad pauzy i ponownej próby, ale z raportu nie da się tego potwierdzić.

### Kiedy sonda odkładała testy

![Kalendarz pomiarów](docs/smji/wykresy/pomiary-kalendarz.svg)

Brakujące godziny nie rozkładają się równo. W weekendy sonda zmierzyła 88% godzin (169 z 192), a w dni robocze 77% (383 z 499).
Większość braków to kilka długich bloków w dni robocze: 12.08 od 14:00 do północy, 25–27.08 od rana lub południa do północy
i 28–29.08 przez większą część dnia. Bloki kończą się o północy, a w nocy sonda mierzy normalnie.

To samo zbiorczo, według godziny dnia:

![Liczba pomiarów wg godziny](docs/smji/wykresy/pomiary-wg-godziny.svg)

Panel SMJI pokazuje przy tym „Próby zakończone porażką: 0”, więc powodu nie podaje. Wyjaśnienie daje jednak topologia.
Przez większość testu za sondą stała cała domowa sieć Omada z wieloma urządzeniami, w tym komputerem używanym na co dzień.
Jej ruch płynął przez przełącznik sondy, więc w godzinach, gdy przekraczał 200 kb/s, sonda odkładała testy zgodnie z § 32.
W nocy sieć jest prawie bezczynna i sonda mierzy co godzinę. Pasuje do tego ostatnia doba: gdy sonda trafiła do przełącznika
wewnątrz sieci Omada i nic już przez nią nie płynęło, zmierzyła wszystkie 11 godzin, także wieczorne 21–23, w których w dni
robocze zwykle brakowało co trzeciego pomiaru. To jednak tylko jedna, głównie nocna doba, więc to mocna poszlaka, a nie dowód.

Ten jeden test pokazuje więc obie strony mechanizmu. Ruch sieci za sondą blokował pomiary (szare bloki w kalendarzu),
a ruch laptopa obok sondy obniżył wynik (568 Mb/s), bo sonda go nie widziała. Ochrona działa dokładnie tak, jak opisuje regulamin:
chroni przed ruchem, który przechodzi przez sondę, i tylko przed nim.

### Jak to sprawdzić przy następnej sondzie

Przy kolejnym wypożyczeniu da się to rozstrzygnąć kilkoma prostymi próbami. Obciążenie warto włączyć kilka minut przed
terminem testu i trzymać je co najmniej kwadrans.

| Próba | Jak | Co znaczy wynik |
|---|---|---|
| Wiele połączeń obok sondy | Laptop przy routerze: `iperf3 -c <publiczny serwer w Polsce> -R -P 16 -t 900` albo program pobierający w wielu wątkach | Sonda dostaje wyraźnie mniej, np. połowę: zwykły podział TCP. Sonda dalej ma prawie pełną prędkość: priorytet (QoS) gdzieś po drodze. |
| To samo w drugą stronę | `iperf3 ... -P 16` bez `-R` w czasie testu wysyłania | To samo dla wysyłania. Przy okazji widać, jak zapchane wysyłanie spowalnia pobieranie. |
| Ruch przez port LAN sondy | Laptop w porcie LAN sondy, to samo obciążenie | Według § 32 test powinien zostać odłożony: brak pomiaru w tej godzinie, a nie niższy wynik. Kalendarz z tego testu już na to wskazuje. |
| Ruch przez Wi-Fi routera | Laptop na Wi-Fi routera, blisko sondy | Brak pomiaru: sonda słyszy Wi-Fi. Niższy wynik: nie słyszy. |

Każda taka próba obniża albo usuwa certyfikowany wynik z danej godziny, więc lepiej robić je wtedy, gdy raport nie jest
potrzebny do reklamacji. Termin testu trzeba odczytać z panelu (czas UTC, dane z poprzedniego dnia), bo nowa sonda może mieć
inny harmonogram niż :12 i :13 z tego testu. Przy łączu 940/940 sonda i tak pokaże najwyżej ok. 941 Mb/s (rozdział 8),
więc spadek będzie widać, a ewentualnego zapasu operatora już nie.

### Co z tego wynika

- **Manipulacja działa tylko w dół.** Ruch obok sondy może zaniżyć wynik, ale nie zawyżyć. Ryzyko dotyczy więc nieuczciwego
  abonenta, który chciałby „udowodnić” złą jakość łącza, a nie operatora.
- **Pojedyncze spadki niewiele zmieniają.** Prędkość „zwykle dostępna” to wartość osiągana przez 80% czasu. Dwa zaniżone pomiary
  z 552 nie ruszyły jej wcale. Żeby wpłynąć na raport, trzeba by mocno obciążać łącze wieloma połączeniami przez większość
  godzin pomiarowych, i to w sposób, którego sonda nie widzi.
- **Instalacja zgodna z regulaminem nie chroni przed tym z definicji.** § 30 wymaga tylko podłączenia sondy do wolnego portu LAN
  routera operatora z DHCP (Rysunek 1 w regulaminie to zwykły panel routera). Nie wymaga, żeby domowa sieć była za sondą.
  Urządzenia na pozostałych portach routera i na jego Wi-Fi są wtedy poza zasięgiem liczników sondy. W tym teście za sondą
  stała sieć Omada, ale Wi-Fi routera nie.
- **Sieć za sondą przesuwa pomiary na noc.** W dni robocze sonda zmierzyła 95% godzin nocnych (0–7), ale tylko 66% godzin
  między 9 a 23. Raport opiera się wtedy bardziej na nocy niż na wieczornym szczycie, kiedy łącza bywają najbardziej obciążone.
  Przy 30 dniach to nie problem, ale przy minimalnym okresie dwóch dób (§ 1) wynik mógłby pochodzić prawie tylko z nocy.
- **Raport tego nie pokazuje.** Załącznik nr 1 wymienia pliki z wynikami testów, ale nie ma w nim pliku z ruchem obcym,
  choć specyfikacja przetargowa z 2022 r. wymieniała „wielkość ruchu w tle” wśród czynników, które system ma w miarę możliwości uwzględniać i identyfikować (OPZ, WMP-7 pkt 9).
- **Odwrotne ryzyko jest teoretyczne, ale znane.** Według OPZ serwery testowe SMJI miały stanąć w punktach wymiany ruchu (EPIX, Equinix, Thinx, TPIX).
  Operator, który chciałby wypaść lepiej, mógłby traktować ruch do tych adresów priorytetowo. To ogólna słabość każdego systemu
  z publicznie znanymi serwerami testowymi. W tym teście nic na to nie wskazuje, a pierwsza próba z tabeli powyżej by to sprawdziła.

## 7. Ile ruchu i prądu zużywa sonda

<img src="docs/smji/zrzuty/omada-sonda-1h34m.png" width="300" alt="Omada: sonda po 1 h 34 min"> <img src="docs/smji/zrzuty/omada-sonda-10h.png" width="300" alt="Omada: sonda po 10 h">

Na ostatnią dobę testu (od 8.09 ok. 20:40) sonda była wpięta do przełącznika TP-Link zarządzanego przez kontroler Omada,
właśnie po to, żeby zobaczyć, ile danych zużywa. Nic już wtedy przez nią nie płynęło, więc liczniki portu to wyłącznie ruch
samej sondy. W tym czasie mierzyła co godzinę, bez przerw.
Omada pokazuje liczniki ruchu sondy na porcie przełącznika (MAC i port zamazane). „Czas działania” jest tu w godzinach
(„1g 34m” = 1 h 34 min, „10g” = 10 h):

| Odczyt (czas polski) | Czas połączenia | W dół (do sondy) | W górę (od sondy) |
|---|---|---:|---:|
| 8.09, 22:15 | 1 h 34 min | 3,92 GB | 2,29 GB |
| 9.09, 06:41 | 10 h 0 min | 9,77 GB | 6,37 GB |
| **różnica (8 h 26 min, 8 cykli testów)** | | **5,85 GB** | **4,08 GB** |

W nocy jeden godzinny cykl to średnio ok. **0,73 GB pobrania i 0,51 GB wysyłania**. Przy ~620 Mb/s odpowiada to ok. 9–10 s
pełnej prędkości pobierania i 6–7 s wysyłania. Specyfikacja z przetargu z 2022 r. wymagała testu trwającego co najmniej 15 s
w każdym kierunku (OPZ, WMP-6 pkt 8), ale umowę zawarto później z wolnej ręki (rozdział 9). Poza tym nie wiadomo,
czy Omada liczy GB czy GiB, a liczniki przełącznika nie są przyrządem pomiarowym. Wieczorem ruch był większy
(3,92 GB w pierwszych 1,5 h, czyli przy dwóch cyklach), prawdopodobnie przez inne testy z katalogu SamKnows (wideo, [CDN](GLOSSARY.md#cdn), gry, rozdział 11).

W skali miesiąca daje to **rzędu 1 TB** przy łączu 600/600 (od ~0,9 TB przy samych nocnych cyklach do ~1,2 TB przy tempie z całych 10 h).
Przy łączu 940/940 będzie proporcjonalnie więcej. Na światłowodzie zwykle nie ma limitów, ale warto o tym wiedzieć.

| | |
|---|---|
| <img src="docs/smji/img/09-power-idle.jpg" width="260" alt="Pobór prądu 4,6 W"> | <img src="docs/smji/img/10-power-running.jpg" width="260" alt="Pobór prądu 3,8 W"> |
| Watomierz: 4,6 W | 3,8 W przy pracującej sondzie |

Na zdjęciach watomierz pokazuje **3,8–4,6 W** (zasilacz ma 24 W, więc pracuje daleko od limitu). Przez 30 dni to ok. 3 kWh,
czyli kilka złotych za prąd.

## 8. Ograniczenie do 1 Gb/s

Limit wynika z trzech miejsc naraz:

1. **Regulamin** (§ 13 i § 37): „maksymalna przepustowość łącza, dla którego mogą być dokonywane pomiary [...] wynosi 1 Gb/s”.
   § 38 dopuszcza tylko przewodową sieć abonenta w standardach od 10Base-T do 1000Base-T.
2. **Specyfikacja przetargowa** (OPZ z 2022 r., WMP-4): „pomiar prędkości transmisji danych do 1 Gb/s w obu kierunkach”.
3. **Sprzęt:** wszystkie porty Whitebox 8+ to 1 GbE.

Ile realnie przejdzie przez port 1 GbE? Ramka Ethernet z pakietem 1500 B zajmuje na kablu 1538 B (preambuła, nagłówek, suma
kontrolna i przerwa międzyramkowa), a danych użytkowych TCP jest w niej 1448 B ([IPv4](GLOSSARY.md#ip) i znaczniki czasu TCP).
1000 Mb/s × 1448/1538 ≈ **941 Mb/s**, a z IPv6 ok. 929 Mb/s. To jak bramki na autostradzie: przepustowość pasa to 1000 samochodów
na godzinę, ale odstępy między samochodami też zajmują miejsce.

Co to znaczy w praktyce:

- **Łącze 940/940** (obecna umowa autora) to prawdopodobnie nieprzypadkowo właśnie granica gigabitowego Ethernetu.
  Sonda zmierzy co najwyżej ok. 941 Mb/s. Wynik powie więc „łącze jest co najmniej tak szybkie jak port sondy”,
  ale nie pokaże zapasu, jaki operator daje na łączu 600/600 (+3,8% i +6,2%).
  Do tego dwurdzeniowy MIPS 880 MHz sam obsługuje wszystkie połączenia TCP testu, więc przy ~940 Mb/s pracuje prawdopodobnie
  blisko swoich możliwości. Każde spowolnienie po stronie sondy od razu spycha wynik poniżej wartości z umowy.
- **Łączy 2 Gb/s i szybszych** (coraz częstszych na [XGS-PON](GLOSSARY.md#pon)) SMJI w obecnej formie nie zweryfikuje.
- **Sprzęt na szybsze łącza już istnieje.** Whitebox 9+ z tego repozytorium (gałąź `skwb9p`) ma port WAN 2,5 GbE ([PHY](GLOSSARY.md#phy) RTL8221),
  choć jego przełącznik LAN jest podłączony do procesora łączem 1 Gb/s ([ANALYSIS.md, rozdział 5](ANALYSIS.md#5-jak-whitebox-wykrywa-ruch-domowników)).
  Na grudzień 2026 r. regulamin UKE nadal mówi o 1 Gb/s i nic nie wskazuje na wymianę sond. Jeśli przy kolejnym wypożyczeniu
  przyjdzie inne urządzenie, najprawdopodobniej to będzie właśnie WB9+, ale to tylko przypuszczenie.

## 9. Koszty, popularność i opinie

### Oś czasu

| Data | Wydarzenie | Źródło |
|---|---|---|
| 1.12.2018 | UKE udostępnia certyfikowany mechanizm PRO Speed Test (aplikacja na komputer, operator V-SPEED). Po roku: ponad 32 tys. zarejestrowanych, 440 tys. pomiarów, w tym prawie 30 tys. certyfikowanych. | [UKE](https://uke.gov.pl/akt/certyfikowany-mechanizm-monitorowania-internetu,274.html) |
| 8.04.2022 | UKE dostaje blisko 16 mln zł z UE (POPC, działanie 2.1) na własny system. Plan: 17 sond sieciowych i 4 tys. konsumenckich, koniec w czerwcu 2023 r. | [TELKO.in](https://www.telko.in/uke-otrzyma-16-mln-zl-na-wlasny-system-monitorowania-jakos-ci-internetu) |
| 2.09.2022 | Specyfikacja przetargu (OPZ): 4000 sond konsumenckich, 17 sieciowych, pomiar do 1 Gb/s, test min. 15 s | [BIP UKE](https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/208/53/1/opz_smji.pdf) |
| 19.09.2023 | Umowa z **SamKnows Limited** za **12 617 775,00 zł netto**, w trybie negocjacji bez ogłoszenia (z wolnej ręki). Uzasadnienie: Whitebox to „jedyne rozwiązanie gotowe do użycia” z próbnikami sprzętowymi. Licencja na 60 miesięcy („Test Agents”, „Measurement Platform”, „SamKnows One”, „Test Targets”). Tydzień wcześniej SamKnows kupiło Cisco. | [ogłoszenie TED (BIP UKE)](https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/94/738/2/2023-ojs183-572477-pl.pdf) |
| 29.12.2023 | UKE publikuje instrukcję zamawiania Whitebox 8+ i „rejestr publiczny” wyników | [UKE](https://uke.gov.pl/system-monitorowania-jakosci-internetu/rotator-smji/instrukcja-zamawiania-whitebox-8,2.html), [BIP](https://bip.uke.gov.pl/smji/) |
| 6.08.2024 | UKE szacuje koszt usługi wsparcia przy wysyłce sond. Plan: 2 tys. sond do końca 2024 r. i 18 tys. do końca 2025 r., razem 20 tys. | [BIP UKE](https://bip.uke.gov.pl/szacowanie-wartosci-zamowienia-/zaproszenie-do-ustalenia-szacunkowej-wartosci-zamowienia-ba-wzp-26-6-47-2024,222.html), [TELKO.in](https://www.telko.in/uke-chce-rozeslac-20-tys-probnikow-do-pomiarow-jakosci-sieci-uzytkownikom-internetu) |
| 31.10.2024 | Koniec certyfikowanego PRO Speed Test (miesiąc przed wygaśnięciem certyfikatu). Od 2018 r.: 356 tys. testów certyfikowanych i ponad 3,2 mln niecertyfikowanych. | [Telepolis](https://www.telepolis.pl/wiadomosci/speed-test-juz-nie-bedzie-mierzyl-internetu-dla-uke) |
| 25.07.2025 | Certyfikat SMJI. Według dostępnych źródeł przez prawie 9 miesięcy Polska nie miała żadnego certyfikowanego mechanizmu pomiaru. | [`certyfikat_smji.pdf`](docs/smji/dokumenty/certyfikat_smji.pdf), [UKE](https://uke.gov.pl/en/newsroom/the-president-of-uke-signed-the-smji-certificate,411.html) |
| 25.07–31.12.2025 | **51 zestawów** dla osób prywatnych, **4581** dla NASK (pomiary w szkołach OSE), 12 dla Instytutu Łączności. Pobieranie poniżej 80% deklaracji w 4 przypadkach, wysyłanie w 8. | [TELKO.in](https://www.telko.in/zapedy-uke-do-budowy-systemu-do-monitoringu-internetu-kosztowne-dla-podatnikow), [GSMONLINE](https://www.gsmonline.pl/artykuly/uke-wydal-16-mln-zl-z-unii-z-systemu-skorzystalo-51-internautow) |
| 22.12.2025–20.04.2026 | Rzecznik Praw Obywatelskich pyta, dlaczego wniosek można złożyć tylko elektronicznie. UKE odpowiada, że wymaga tego POPC (trwałość projektu do 7.05.2029 r.), a od 14.04.2026 r. dopuszcza w wyjątkowych przypadkach wniosek papierowy. | [RPO](https://bip.brpo.gov.pl/sites/default/files/2026-01/Do_UKE__internet_jakosc_uslug_22_12_2025.pdf), [UKE 13.01](https://bip.brpo.gov.pl/sites/default/files/2026-01/Odpowiedz_UKE_internet_jakosc_uslug_13_01_2026.pdf), [UKE 20.04](https://bip.brpo.gov.pl/sites/default/files/2026-04/Odpowiedz_UKE_internet_jakosc_uslug_20_04_2026.pdf) |
| 4–12.05.2026 | Krytyczne artykuły w mediach branżowych (niżej) | |

### Pieniądze

- **Wartość projektu:** 20 950 906,19 zł, w tym 17 730 751,90 zł (84,63%) z UE i reszta z budżetu państwa, okres realizacji 2022–2023
  ([UKE](https://uke.gov.pl/system-monitorowania-jakosci-internetu/)).
- **Największa pozycja:** umowa z SamKnows na 12,6 mln zł netto (sondy, licencje na 5 lat, wdrożenie).
- **Dla skali:** 20,95 mln zł podzielone przez 4644 zestawy wydane w 2025 r. daje ok. 4,5 tys. zł na zestaw. Krytycy liczą
  tylko 51 osób prywatnych, bo to one były głównym adresatem e-usługi. Oba wyliczenia pomijają koszty utrzymania
  i to, że sondy mogą krążyć do 2029 r.

### Opinie

- **ISPortal, „Nowy system pomiarowy UKE – wtopa dekady?”** (12.05.2026): 51 zestawów to wynik „kompromitująco niski” na tle
  ok. 3 mln testów w SpeedTest.pl w samym kwietniu 2025 r. Zarzuty: „urzędnicze zapętlenie” (żeby udowodnić, że internet nie działa,
  trzeba mieć działający internet, by przejść procedurę na PUE), mała wartość dla problemów występujących nieregularnie, brak publicznych
  wskaźników (koszt pomiaru, czas od wniosku do raportu). Autor pyta też o łańcuch dostaw: dokumentacja FCC wskazuje producentów
  z Chin (Taicang T&W Electronics i Shenzhen Gongjin Electronics), ale zaznacza, że nie twierdzi bez dowodów, iż to dostawcy
  wysokiego ryzyka ([ISPortal](https://isportal.pl/wtopa-dekady/)).
- **TELKO.in** (4.05.2026): narzędzie nie jest „user friendly”, a pomiary w szkołach mają być dla UKE „alibi”. Autor pyta,
  czy to nie było „przepalenie unijnych funduszy” ([TELKO.in](https://www.telko.in/zapedy-uke-do-budowy-systemu-do-monitoringu-internetu-kosztowne-dla-podatnikow)).
- **TELKO.in, opinia przedsiębiorcy telekomunikacyjnego** (6.05.2026): niejasna instrukcja, sonda nie informuje, czy jest dobrze
  podłączona (przy błędzie wyniki po prostu się nie pojawiają), a w sieciach [FTTH](GLOSSARY.md#ftth) problemy zwykle leżą po stronie domowej sieci
  (Wi-Fi, położenie routera), której sonda nie bada ([TELKO.in](https://www.telko.in/system-monitorowania-jakosci-internetu-uke-na-cenzurze-to-zadna-pomoc-dla-uzytkownika-internetu)).
- **Argumenty UKE:** pomiar certyfikowany w rozumieniu art. 4 ust. 4 rozporządzenia UE 2015/2120 (podstawa do reklamacji
  i sporu sądowego), bezpłatny, automatyczny i niezależny od komputera użytkownika (obciążenie, Wi-Fi, aplikacje w tle).
  Ogłoszenie o umowie podkreśla, że użytkownik ma tylko się uwierzytelnić i podłączyć sondę.
- **Z perspektywy tego testu:** proces zadziałał od wniosku do raportu, a raport przyszedł dzień po zakończeniu pomiarów.
  Potwierdziły się jednak dwa zarzuty z mediów. Panel nie mówi, dlaczego pomiarów jest mniej, a sonda nie widzi ruchu,
  który ją omija (rozdział 6).

## 10. Jak zamówić sondę

Stan na grudzień 2026 r., według instrukcji UKE i regulaminu (kopie w [`docs/smji/dokumenty/`](docs/smji/dokumenty/)):

1. **Konto na PUE.** Wejdź na [pue.uke.gov.pl](https://pue.uke.gov.pl) (Platforma Usług Elektronicznych UKE), załóż konto
   i uzupełnij dane w „Twoje konto”.
2. **Wniosek.** Znajdź formularz „Wniosek o udostępnienie próbnika konsumenckiego w celu dokonania pomiaru jakości usługi
   dostępu do sieci Internet” (zakładka Konsument → SMJI). Podaj adres usługi, adres wysyłki, operatora, prędkości z umowy i medium.
   Zaznacz zgody i podpisz wniosek [Profilem Zaufanym](GLOSSARY.md#profil-zaufany) albo podpisem kwalifikowanym lub osobistym, a potem wyślij.
   Instrukcja ze zrzutami: [`jak_zamowic_urzadzenie_pomiarowe...pdf`](docs/smji/dokumenty/jak_zamowic_urzadzenie_pomiarowe_do_weryfikacji_jakosci_uslug_dostepu_do_internetu.pdf).
3. **Bez Profilu Zaufanego.** Od 14.04.2026 r. w wyjątkowych przypadkach można złożyć wniosek papierowy
   ([`zalacznik_nr_2_do_regulaminu_uslugi_smji.pdf`](docs/smji/dokumenty/zalacznik_nr_2_do_regulaminu_uslugi_smji.pdf))
   i złożyć go osobiście w siedzibie UKE w Warszawie (ul. Giełdowa 7/9), gdzie pracownik sprawdza dowód tożsamości (§ 14 ust. 2 regulaminu z 14.04.2026 r.).
4. **Przesyłka.** UKE wysyła na swój koszt zestaw: sondę, zasilacz, kabel [RJ-45](GLOSSARY.md#rj45), instrukcję i etykietę zwrotną (§ 15–16).
   W tym teście potwierdzenie przyszło mailem z UKE, a sondę dowiózł kurier, który wcześniej umawia się na odbiór.
   Ten sam mail zawierał regulamin i klauzulę informacyjną (identyczne z kopiami w repozytorium, ta sama suma [SHA-256](GLOSSARY.md#hash)), instrukcję
   instalacji ([`instrukcja_instalacji_whitebox_8plus.pdf`](docs/smji/dokumenty/instrukcja_instalacji_whitebox_8plus.pdf))
   i instrukcję zwrotu. Pytania techniczne można kierować na smji@uke.gov.pl.
   Jedna osoba może zamówić jeden zestaw (§ 17). Gdy sond brakuje, pierwszeństwo mają osoby zamawiające po raz pierwszy, a potem te, które najdłużej nie mierzyły (§ 19).
5. **Podłączenie.** Wolny port LAN routera operatora z włączonym DHCP i gniazdko 230 V (§ 30). Tylko łącza stacjonarne
   do 1 Gb/s i przewodowa sieć Ethernet (§ 37–39).
6. **Pomiar.** Do 24 pomiarów na dobę. Okres pomiarowy to co najmniej dwie doby (§ 1), w tym teście było to 30 dni.
   Wyniki są w panelu [smji.uke.gov.pl](https://smji.uke.gov.pl) po wpisaniu ID z naklejki na sondzie, ale tylko za poprzedni dzień.
7. **Zwrot i raport.** Odeślij sondę z etykietą zwrotną. Raport pojawi się na PUE dopiero po potwierdzeniu, że sonda wróciła
   cała (§ 25). Regulamin nie podaje terminu zwrotu (§ 11: po okresie pomiarowym zakończonym raportem), ale mail UKE i instrukcja
   zwrotu proszą o zwrot po 14 dniach od otrzymania przesyłki.
   W tym teście sonda pracowała ok. 4 tygodnie (11.08–9.09.2025) i UKE nie wzywał do wcześniejszego zwrotu, a regulamin
   wymaga zwrotu po okresie pomiarowym albo na każde wezwanie UKE (§ 11). Termin 14 dni wygląda więc na prośbę organizacyjną,
   a nie na sztywny limit, ale to wniosek z jednego przypadku. Odbiór umawia się samodzielnie z firmą kurierską Global Express
   (telefonicznie albo mailem na zlecenia@globalexpress.pl), na koszt UKE. O raporcie informuje mail z PUE „Odebrano dokument”.
   Na odbiór jest 14 dni: trzeba zalogować się na pue.uke.gov.pl, wejść w Dokumenty → Odebrane i podpisać urzędowe poświadczenie
   doręczenia (UPD) Profilem Zaufanym albo podpisem kwalifikowanym. Dopiero wtedy można pobrać raport.
8. **Czego nie wolno.** Pożyczać sondy innym (§ 12) ani jej kopiować, modyfikować, dekompilować czy dezasemblować
   jej oprogramowania (§ 29). Kod w tym repozytorium pochodzi ze strony GPL SamKnows, a nie z urządzenia.

Praktyczne wskazówki z testu:

- Czas w panelu i w raporcie to UTC. Latem odejmij 2 godziny od czasu polskiego, zimą 1 godzinę, zanim porównasz wynik
  z własnymi notatkami.
- Ruch urządzeń, które omijają sondę, obniża wynik i sonda go nie zauważy. Jeśli zależy Ci na czystych wynikach, nie zapychaj
  łącza w okolicy pełnych godzin. Jeśli domowa sieć stoi za sondą, sonda będzie częściej odkładać pomiary, ale wyniki będą
  uczciwsze. W tym teście sonda za siecią domową zmierzyła w dni robocze tylko 66% godzin między 9 a 23 (rozdział 6).
- Mniejsza „Ilość pomiarów” w panelu przy zerze porażek oznacza, że sonda odkładała albo pomijała testy, najpewniej z powodu
  ruchu, który widzi (rozdział 6).
- Panel pokazuje tylko wczorajsze wyniki. Jeśli chcesz mieć własną historię, zapisuj stronę codziennie (tak powstały PDF-y w tym repozytorium).

## 11. Ciekawostki

- **ID próbnika działa jak PIN.** Panel SMJI prosi o „ID swojego próbnika” i odpowiada „PIN poprawny. Pobieranie wyników pomiarów.”
  ID jest wydrukowane na naklejce sondy i na pudełku. Kto zna ID, widzi wyniki aktualnego wypożyczającego. Po zwrocie panel
  pokazuje „Brak danych pomiarowych”, ale sonda trafia do następnej osoby. Dlatego ID jest zamazane na wszystkich zdjęciach
  i ukryte w PDF-ach w tym repozytorium.
- **Panel pokazuje tylko poprzedni dzień.** Każdy zapisany PDF ma datę pomiarów o jeden dzień wcześniejszą niż data zapisu
  (np. zapis z 26.08 pokazuje 25.08), a 11.09, dzień po zakończeniu okresu pomiarowego, panel nie miał już danych.
- **Panel to Streamlit 1.31.1** (okno „Made with”), a wykresy to Plotly. Domyślna nazwa eksportu wykresu z Plotly to `newplot.png`.
  <img src="docs/smji/zrzuty/smji-streamlit.png" width="400" alt="Panel SMJI: Made with Streamlit">
- **„Rejestr publiczny” wyników jest pusty.** Jedyny plik na [BIP UKE](https://bip.uke.gov.pl/smji/), `rejestr_smji_29_12_2023.xlsx`,
  ma tylko dwa wiersze nagłówka (lokalizacja, dane z umowy, wyniki pomiaru). Plik pobrany 16.12.2026 r. jest bajt w bajt identyczny
  z kopią z sierpnia 2025 r. (SHA-256 `c3d529d7…`, [kopia](docs/smji/dokumenty/rejestr_smji_29_12_2023.xlsx)).
- **Katalog testów jest szeroki.** Załącznik nr 1 do regulaminu opisuje ponad 40 rodzajów plików z wynikami. Oprócz prędkości
  są tam opóźnienie pod obciążeniem, [DNS](GLOSSARY.md#dns), przeglądanie stron, CDN, wideokonferencje, media społecznościowe, YouTube, Netflix
  i opóźnienia do serwerów 23 gier (od Among Us po World of Warcraft). Nazwy plików (`curr_httpgetmt`, `curr_webget`, `curr_dlping`)
  to nazwy testów SamKnows. To pasuje do [ANALYSIS.md](ANALYSIS.md#6-testy-i-narzędzia-pomiarowe-widoczne-w-kodzie): testy nie siedzą
  w firmwarze, tylko przychodzą w paczce z serwera.
- **Szkoły i NASK.** Najwięcej sond (4581) trafiło do szkół w Ogólnopolskiej Sieci Edukacyjnej, którą obsługuje NASK.
  W materiałach jest dokument NASK o jakości jego usług
  ([`jakosc_uslug_nask_pib_od_2024-11-10.pdf`](docs/smji/dokumenty/jakosc_uslug_nask_pib_od_2024-11-10.pdf)).
- **SamKnows jest dziś częścią Cisco ThousandEyes.** Strony samknows.com przekierowują na thousandeyes.com, a pomoc dla posiadaczy
  Whiteboxów jest na docs.volunteers.thousandeyes.com. Umowę z UKE podpisano tydzień po przejęciu przez Cisco.
- **Ten sam program unijny po obu stronach kabla:** łącze Fiberhost i sonda UKE mają na obudowie te same logotypy POPC.

## 12. Materiały i co z nich usunięto

| Katalog | Zawartość |
|---|---|
| [`docs/smji/img/`](docs/smji/img/) | 14 wybranych zdjęć (z 25), zmniejszonych do 1600 px. Pominięto duplikaty, czyli te same ujęcia zrobione dwa razy. |
| [`docs/smji/zrzuty/`](docs/smji/zrzuty/) | Menedżer zadań Windows (eksperyment), Omada (liczniki sondy), wykresy z panelu SMJI, okno Streamlit, trzy strony raportu UKE z zakrytymi danymi osobowymi |
| [`docs/smji/pomiary/`](docs/smji/pomiary/) | 18 dziennych zestawień z panelu SMJI (PDF), wynik „brak danych” po zwrocie i `raport-godzinowy-utc.csv` (1111 wyników z raportu UKE) |
| [`docs/smji/wykresy/`](docs/smji/wykresy/) | Wykresy SVG z tego dokumentu (PL i EN), generowane z pliku CSV: wyniki godzinowe i kalendarz pomiarów |
| [`docs/smji/dokumenty/`](docs/smji/dokumenty/) | Publiczne dokumenty UKE: regulamin z 17.09.2024 r. (PDF; obecna wersja z 14.04.2026 r. jest na stronie UKE tylko jako HTML i różni się dodaniem § 14 ust. 2 o wniosku papierowym, numeracja paragrafów jest ta sama) z załącznikami nr 1 i 2 (wzór wniosku papierowego z kwietnia 2026 r.), klauzula informacyjna, formularz wniosku, instrukcja zamawiania, instrukcja instalacji Whitebox 8+ z przesyłki (PL/EN, 2 strony), informacje o projekcie, certyfikat SMJI, pusty rejestr, opis testu margin squeeze POPC i dokument jakości usług NASK |

Ze względu na prywatność:

- **Nie publikujemy** maili od UKE i do firmy kurierskiej (zawierają dane osobowe i numer sprawy; opisano tylko ich treść), instrukcji zwrotu (dane kontaktowe pracownika UKE), pisma przewodniego UKE, pełnego raportu z certyfikowanych pomiarów ani pliku podpisu (`.xades`).
  Raport zawiera imię i nazwisko, adres świadczenia usługi, publiczny adres IP i numer sprawy. Z raportu wzięto wyniki pomiarów
  (CSV i tabela w rozdziale 5) oraz zrzuty trzech stron, na których te dane są zakryte jednolitym szarym polem
  (nie pikselizacją, której nie da się w pełni zaufać przy tekście).
- **Zamazano lub ukryto:** ID próbnika (na zdjęciach i w PDF-ach, bo działa jak PIN), adres MAC, numer seryjny,
  adres IPv6 sondy (zawiera MAC) i MAC przełącznika w Omadzie. Kod kreskowy na etykiecie pudełka (koduje MAC) i S/N z kodem kreskowym
  na zasilaczu zakryto jednolitym szarym polem, podobnie jak drobną, nieczytelną etykietę na spodzie w zdjęciu portów z bliska.
- **Usunięto metadane [EXIF](GLOSSARY.md#exif)**, w tym współrzędne GPS, które były w trzech zdjęciach z telefonu.
- PDF-y z panelu zostały zamienione na obrazy (110 dpi), więc nie zawierają już warstwy tekstowej z ID.

## 13. Źródła

Podane przez autora:

- ISPortal, „Nowy system pomiarowy UKE – wtopa dekady?” (12.05.2026): https://isportal.pl/wtopa-dekady/
- UKE, System Monitorowania Jakości Internetu: https://uke.gov.pl/system-monitorowania-jakosci-internetu/
- TELKO.in, „UKE chce rozesłać 20 tys. próbników...” (7.08.2024): https://www.telko.in/uke-chce-rozeslac-20-tys-probnikow-do-pomiarow-jakosci-sieci-uzytkownikom-internetu
- BIP UKE, zaproszenie BA.WZP.26.6.47.2024 (6.08.2024): https://bip.uke.gov.pl/szacowanie-wartosci-zamowienia-/zaproszenie-do-ustalenia-szacunkowej-wartosci-zamowienia-ba-wzp-26-6-47-2024,222.html
- TELKO.in, „Zapędy UKE do budowy systemu do monitoringu internetu kosztowne dla podatników” (4.05.2026): https://www.telko.in/zapedy-uke-do-budowy-systemu-do-monitoringu-internetu-kosztowne-dla-podatnikow
- TELKO.in, „System Monitorowania Jakości Internetu UKE na cenzurze...” (6.05.2026): https://www.telko.in/system-monitorowania-jakosci-internetu-uke-na-cenzurze-to-zadna-pomoc-dla-uzytkownika-internetu
- UKE, „Certyfikowany mechanizm monitorowania internetu” (PRO Speed Test, 18.12.2019): https://uke.gov.pl/akt/certyfikowany-mechanizm-monitorowania-internetu,274.html
- TELKO.in, „UKE otrzyma 16 mln zł na własny system monitorowania jakości internetu” (8.04.2022): https://www.telko.in/uke-otrzyma-16-mln-zl-na-wlasny-system-monitorowania-jakos-ci-internetu

Dodatkowe:

- Ogłoszenie o udzieleniu zamówienia SamKnows (TED 2023/S 183-572477, kopia na BIP UKE): https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/94/738/2/2023-ojs183-572477-pl.pdf
- Opis przedmiotu zamówienia SMJI (OPZ, 2022): https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/208/53/1/opz_smji.pdf
- Regulamin e-usługi i załączniki: https://uke.gov.pl/system-monitorowania-jakosci-internetu/regulamin-e-uslugi
- Instrukcja zamawiania Whitebox 8+: https://uke.gov.pl/system-monitorowania-jakosci-internetu/rotator-smji/instrukcja-zamawiania-whitebox-8,2.html
- Rejestr publiczny SMJI (BIP): https://bip.uke.gov.pl/smji/
- UKE, certyfikat SMJI: https://uke.gov.pl/en/newsroom/the-president-of-uke-signed-the-smji-certificate,411.html
- Telepolis, koniec certyfikacji PRO Speed Test (31.10.2024): https://www.telepolis.pl/wiadomosci/speed-test-juz-nie-bedzie-mierzyl-internetu-dla-uke
- GSMONLINE, „UKE wydał 16 mln zł z Unii – z systemu skorzystało 51 internautów” (4.05.2026): https://www.gsmonline.pl/artykuly/uke-wydal-16-mln-zl-z-unii-z-systemu-skorzystalo-51-internautow
- [RPO](GLOSSARY.md#rpo) i UKE, korespondencja o wnioskach papierowych: https://bip.brpo.gov.pl/sites/default/files/2026-01/Do_UKE__internet_jakosc_uslug_22_12_2025.pdf, https://bip.brpo.gov.pl/sites/default/files/2026-01/Odpowiedz_UKE_internet_jakosc_uslug_13_01_2026.pdf, https://bip.brpo.gov.pl/sites/default/files/2026-04/Odpowiedz_UKE_internet_jakosc_uslug_20_04_2026.pdf
- ThousandEyes, „Test interruption: cross traffic”: https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/test-interruption-cross-traffic
- SamKnows, „What to do if your Whitebox isn't collecting data: Cross traffic”: https://samknows.zendesk.com/hc/en-gb/articles/360001852117-What-to-do-if-your-Whitebox-isn-t-collecting-data-Cross-traffic
- ThousandEyes, „Whitebox Model Specs”: https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs
- UKE, obecny regulamin e-usługi z 14.04.2026 r. (HTML): https://uke.gov.pl/system-monitorowania-jakosci-internetu/regulamin-e-uslugi
- SamKnows, „Same Whitebox, new antennas” (dziś przekierowuje na ThousandEyes): https://samknows.com/blog/whitebox-8-plus
- TechInfoDepot, SamKnows SK-WB8: https://techinfodepot.shoutwiki.com/wiki/SamKnows_SK-WB8
- fcc.report, FCC ID 2AGPP-SK-WB8V2: https://fcc.report/FCC-ID/2AGPP-SK-WB8V2
- maclookup.app, prefiks 24:0B:88: https://maclookup.app/macaddress/240b88
- Gongjin Electronics (T&W), struktura grupy: https://twsz.com/en/about/layout.html
