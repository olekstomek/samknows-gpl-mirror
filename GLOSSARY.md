# Słownik pojęć

**English version:** [GLOSSARY.en.md](GLOSSARY.en.md) · [Analiza kodu GPL](ANALYSIS.md) · [Test sondy UKE](SMJI.md)

Krótkie wyjaśnienia skrótów i pojęć z [ANALYSIS.md](ANALYSIS.md) i [SMJI.md](SMJI.md), pogrupowane tematycznie.
Przy wielu hasłach jest analogia (często z backendu albo z codziennego życia) i odnośnik do miejsca, w którym pojęcie
ma znaczenie dla tego repozytorium. W obu dokumentach pierwsze wystąpienie hasła linkuje tutaj.

> Definicje są celowo uproszczone, żeby dało się czytać analizę bez sięgania do specyfikacji.
> Poprawki i propozycje nowych haseł: [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues) albo pull request.

## Spis treści

1. [Sieć lokalna i Ethernet](#1-sieć-lokalna-i-ethernet)
2. [Adresy, routing i usługi sieciowe](#2-adresy-routing-i-usługi-sieciowe)
3. [Transport i jakość łącza](#3-transport-i-jakość-łącza)
4. [Wi-Fi](#4-wi-fi)
5. [Dostęp światłowodowy i rynek telekomunikacyjny](#5-dostęp-światłowodowy-i-rynek-telekomunikacyjny)
6. [Bezpieczeństwo i kryptografia](#6-bezpieczeństwo-i-kryptografia)
7. [Sprzęt](#7-sprzęt)
8. [Firmware, OpenWrt i rozruch](#8-firmware-openwrt-i-rozruch)
9. [Pomiary i system SamKnows](#9-pomiary-i-system-samknows)
10. [Głos i wideo](#10-głos-i-wideo)
11. [Licencje](#11-licencje)
12. [Instytucje, prawo i procedury w Polsce](#12-instytucje-prawo-i-procedury-w-polsce)

---

## 1. Sieć lokalna i Ethernet

- <a id="lan"></a>**LAN** (Local Area Network): sieć lokalna, czyli urządzenia w domu lub biurze. W sondzie porty LAN1–LAN4
  służą do podpięcia sieci domowej za sondą. Gdzie: [SMJI 4][S4].
- <a id="wan"></a>**WAN** (Wide Area Network): strona „w stronę internetu”. Port WAN sondy idzie do routera operatora,
  a regulamin UKE liczy ruch obcy właśnie na tym interfejsie. Gdzie: [SMJI 6, ochrona][S6-ochrona].
- <a id="gbe"></a>**GbE, 1000Base-T, 2,5 GbE** (Gigabit Ethernet): Ethernet po skrętce z prędkością 1 Gb/s (1000Base-T)
  albo 2,5 Gb/s. 10Base-T to dawny standard 10 Mb/s. Port 1 GbE przepuszcza najwyżej ok. 941 Mb/s danych TCP,
  bo część pasma zajmują nagłówki i przerwy między ramkami. Gdzie: [SMJI 8][S8].
- <a id="ramka"></a>**Ramka Ethernet**: jednostka danych w Ethernecie. Pakiet IP o rozmiarze 1500 B (MTU) zajmuje na kablu 1538 B
  razem z preambułą, nagłówkiem, sumą kontrolną i przerwą międzyramkową. *Analogia:* samochód na autostradzie zajmuje
  więcej miejsca niż jego długość, bo potrzebny jest odstęp. Gdzie: [SMJI 8][S8].
- <a id="mac"></a>**Adres MAC**: sprzętowy adres karty sieciowej (np. `24:0B:88:…`). Pierwsze trzy bajty (prefiks, OUI)
  wskazują producenta, co pozwoliło ustalić fabrykę sondy. Adres MAC jednoznacznie identyfikuje urządzenie, dlatego jest
  zamazany na zdjęciach. Gdzie: [SMJI 3][S3], [SMJI 12][S12].
- <a id="switch"></a>**Przełącznik (switch)**: urządzenie, które przekazuje ramki między portami na podstawie adresów MAC,
  sprzętowo, bez udziału procesora. W WB8 jest wbudowany w układ MT7621 (MT7530). *Analogia:* sortownia paczek, która patrzy
  tylko na kod adresata, nie na zawartość. Gdzie: [ANALYSIS 5][A5], [SMJI 4][S4].
- <a id="bridge"></a>**Mostek (bridge, `br-lan`, `br-wan`)**: programowy przełącznik w jądrze Linuksa, który łączy kilka
  interfejsów w jedną sieć. W odróżnieniu od przełącznika sprzętowego cały ruch przechodzi przez procesor, więc wystarczą
  zwykłe liczniki interfejsu. Gdzie: [ANALYSIS 5][A5].
- <a id="vlan"></a>**VLAN** (Virtual LAN): podział jednego fizycznego przełącznika na kilka logicznych sieci.
  W routerach zwykle oddziela port WAN od portów LAN. WB8 wyłącza VLAN-y, więc wszystkie porty są w jednej sieci.
  *Analogia:* jeden budynek biurowy z osobnymi kartami wstępu na piętra. Gdzie: [ANALYSIS 5][A5], [SMJI 4][S4].
- <a id="mib"></a>**Liczniki MIB**: liczniki ruchu (bajty, ramki, błędy) prowadzone przez przełącznik dla każdego portu,
  np. `IfInOctets` i `IfOutOctets`. Nazwa pochodzi z SNMP (Management Information Base). Sonda czyta je, żeby wiedzieć,
  ile ruchu generują domownicy. *Analogia:* liczniki metryk w Prometheusie, które tylko rosną. Gdzie: [ANALYSIS 5][A5].
- <a id="arl"></a>**ARL** (Address Resolution Logic): tablica przełącznika, która pamięta, za którym portem jest dany adres MAC.
  SamKnows dopisał do OpenWrt jej odczyt dla MT7530. *Analogia:* mapa „kto siedzi przy którym biurku”. Gdzie: [ANALYSIS 5][A5].
- <a id="swconfig"></a>**swconfig**: narzędzie OpenWrt do konfiguracji przełączników sprzętowych (porty, VLAN-y, liczniki).
  W nowszym OpenWrt zastępuje je DSA, gdzie porty przełącznika są zwykłymi interfejsami Linuksa. Gdzie: [ANALYSIS 5][A5].
- <a id="phy"></a>**PHY, RGMII, SGMII**: PHY to układ, który zamienia sygnał z kabla na dane cyfrowe. RGMII i SGMII to
  interfejsy między PHY lub przełącznikiem a procesorem. W WB9+ przełącznik LAN łączy się z procesorem przez RGMII 1 Gb/s,
  co ogranicza łączny ruch domowników. Gdzie: [ANALYSIS 5][A5].
- <a id="promisc"></a>**Tryb promiscuous**: karta sieciowa odbiera wszystkie ramki, a nie tylko adresowane do siebie.
  Używają go narzędzia przechwytujące pakiety (libpcap, tcpdump). Gdzie: [ANALYSIS 5][A5].
- <a id="gro"></a>**GRO** (Generic Receive Offload): jądro skleja wiele odebranych pakietów w jeden duży, żeby oszczędzić CPU.
  WB8 to wyłącza, bo zafałszowuje pomiary czasu i liczby pakietów. *Analogia:* batchowanie zapytań, które przyspiesza
  przetwarzanie, ale psuje pomiar opóźnienia pojedynczego zapytania. Gdzie: [ANALYSIS 11][A11].
- <a id="rj45"></a>**RJ-45**: wtyk kabla Ethernet (skrętki). Gdzie: [SMJI 10][S10].

## 2. Adresy, routing i usługi sieciowe

- <a id="ip"></a>**IP, IPv4, IPv6**: protokół adresowania w internecie. IPv4 ma adresy 32-bitowe (np. `192.168.1.10`),
  IPv6 128-bitowe. Adres IPv6 tworzony automatycznie (SLAAC z EUI-64) może zawierać adres MAC, dlatego w materiałach jest ukryty.
  Gdzie: [SMJI 12][S12].
- <a id="publiczny-ip"></a>**Publiczny adres IP**: adres, pod którym łącze jest widoczne w internecie. Pozwala operatorowi powiązać
  raport UKE z konkretną usługą, więc w zrzutach raportu jest zakryty. Gdzie: [SMJI 5, raport][S5-raport].
- <a id="dhcp"></a>**DHCP, DHCPv6**: protokół, którym urządzenie dostaje adres IP, bramę i DNS od serwera (zwykle routera).
  Sonda jest klientem DHCP routera operatora (`udhcpc`, `odhcp6c`) i sama nie ma serwera DHCP. *Analogia:* recepcja hotelu,
  która przydziela numer pokoju na czas pobytu. Gdzie: [SMJI 4][S4], [SMJI 10][S10].
- <a id="nat"></a>**NAT** (Network Address Translation): router zamienia prywatne adresy urządzeń domowych na jeden publiczny adres
  i z powrotem. Sonda **nie robi** NAT-u, tylko przełącza ramki jak zwykły switch. *Analogia:* centrala telefoniczna w firmie:
  na zewnątrz jeden numer, a wewnątrz numery wewnętrzne, i centrala pamięta, kto do kogo dzwoni.
  Gdzie: [SMJI 4][S4], [ANALYSIS 1][A1].
- <a id="routing"></a>**Routing i forwarding**: przekazywanie pakietów między różnymi sieciami (np. z LAN do internetu). To podstawowa
  rola routera. Sonda nie routuje (`ip_forward` jest wyłączony), jest tylko hostem w sieci. Gdzie: [ANALYSIS 8][A8].
- <a id="routing-zrodlowy"></a>**Routing źródłowy (policy routing)**: wybór trasy na podstawie adresu źródłowego pakietu
  (`ip rule add from <ip> table …`). W WB8 pozwala puścić test konkretnie przez Wi-Fi 2,4 GHz, 5 GHz albo kabel.
  Gdzie: [ANALYSIS 5][A5].
- <a id="brama"></a>**Brama (gateway)**: router, przez który urządzenie wysyła ruch poza swoją sieć lokalną. Gdzie: [SMJI 4][S4].
- <a id="firewall"></a>**Firewall, netfilter, conntrack**: netfilter to mechanizm filtrowania pakietów w jądrze Linuksa,
  a conntrack śledzi stan połączeń (potrzebny m.in. do NAT-u). Sonda ich nie potrzebuje, a conntrack kosztowałby CPU
  i dodawał opóźnienia, więc SamKnows go wyłącza. Gdzie: [ANALYSIS 8][A8].
- <a id="dns"></a>**DNS** (Domain Name System): zamiana nazw (np. `dcs.samknows.com`) na adresy IP. *Analogia:* książka
  telefoniczna internetu. Jeden z testów SamKnows mierzy czas odpowiedzi DNS. Gdzie: [SMJI 11][S11].
- <a id="mdns"></a>**mDNS** (multicast DNS): wykrywanie urządzeń w sieci lokalnej bez serwera DNS (np. drukarki, Chromecasty).
  WB8 v5 ma `umdns`, prawdopodobnie po to, żeby sondę znalazła aplikacja. Gdzie: [ANALYSIS 6][A6].
- <a id="upnp"></a>**UPnP, IGD** (Universal Plug and Play, Internet Gateway Device): protokół, którym urządzenia w sieci domowej
  rozmawiają z routerem bez konfiguracji, np. proszą o otwarcie portu albo pytają o adres zewnętrzny i liczniki łącza
  (profil IGD). Firmware sondy ma `libminiupnpc`, ale wyniki eksperymentu sugerują, że agent nie używa UPnP do wykrywania ruchu.
  *Analogia:* recepcja w budynku, którą każdy lokator może poprosić o otwarcie drzwi bez pytania administratora.
  Gdzie: [ANALYSIS 6][A6], [SMJI 6, ochrona][S6-ochrona].
- <a id="http"></a>**HTTP, HTTPS**: protokół stron WWW i większości API. HTTPS to HTTP wewnątrz [TLS](#tls). Sonda pobiera czas
  przez zwykłe HTTP, a resztę komunikacji z DCS prowadzi przez HTTPS. Gdzie: [ANALYSIS 3][A3].
- <a id="ntp"></a>**NTP** (Network Time Protocol): protokół synchronizacji zegara. SamKnows mimo nazwy `ntp.samknows.com`
  pobiera czas zwykłym zapytaniem HTTP. Gdzie: [ANALYSIS 3][A3].
- <a id="utc"></a>**UTC** (czas uniwersalny): czas bez strefy i bez zmiany na letni. Panel i raport SMJI podają czas w UTC,
  choć tego nie piszą. W Polsce jest UTC+1 zimą i UTC+2 latem. Gdzie: [SMJI 5][S5].
- <a id="cdn"></a>**CDN** (Content Delivery Network): sieć serwerów rozsianych blisko użytkowników, z których pobiera się
  popularne treści (wideo, aktualizacje). *Analogia:* lokalne magazyny dużego sklepu internetowego. Gdzie: [SMJI 11][S11].
- <a id="ixp"></a>**Punkt wymiany ruchu (IXP: EPIX, Thinx, TPIX, Equinix)**: miejsce, w którym sieci wielu operatorów łączą się
  ze sobą bezpośrednio. EPIX, Thinx i TPIX działają w Polsce, a Equinix to międzynarodowa sieć centrów danych z punktami wymiany.
  Według OPZ tam stoją serwery testowe SMJI. *Analogia:* węzeł przesiadkowy, w którym przewoźnicy wymieniają pasażerów.
  Gdzie: [SMJI 6, QoS][S6-qos].
- <a id="lte"></a>**Modem komórkowy (QMI, MBIM, NCM, 3G/4G)**: QMI i MBIM to interfejsy sterowania modemami USB, a NCM to sposób
  przesyłania przez USB ramek Ethernet. Ich sterowniki w obrazie WB8 sugerują, że sonda może mierzyć też internet mobilny.
  Gdzie: [ANALYSIS 6][A6].

## 3. Transport i jakość łącza

- <a id="tcp"></a>**TCP** (Transmission Control Protocol): protokół z potwierdzeniami, który gwarantuje dostarczenie danych
  w kolejności. Używają go strony WWW, pobieranie plików i testy prędkości. *Analogia:* list polecony za potwierdzeniem odbioru.
  Gdzie: [SMJI 6, QoS][S6-qos].
- <a id="udp"></a>**UDP** (User Datagram Protocol): protokół bez potwierdzeń i bez retransmisji. Szybszy, ale pakiety mogą zginąć.
  Używają go głos (RTP), DNS i gry. *Analogia:* zwykła pocztówka. Gdzie: [ANALYSIS 6][A6].
- <a id="ack"></a>**ACK**: potwierdzenie odbioru danych w TCP. Gdy kierunek wysyłania jest zapchany, potwierdzenia czekają w kolejce
  i spowalnia się też pobieranie. Gdzie: [SMJI 6, QoS][S6-qos].
- <a id="okno-tcp"></a>**Okno TCP i kontrola przeciążenia**: TCP stopniowo zwiększa ilość danych wysyłanych bez czekania na
  potwierdzenie, a po stracie pakietu ją zmniejsza. Łącze dzieli się mniej więcej po równo między połączenia, a nie między
  urządzenia, więc program z wieloma połączeniami dostaje większą część. *Analogia:* pula połączeń do bazy: serwis, który
  trzyma 8 z 9 połączeń, dostaje 8/9 przepustowości. Gdzie: [SMJI 6, QoS][S6-qos].
- <a id="rtt"></a>**RTT** (Round-Trip Time): czas, w jakim pakiet dociera do celu i wraca odpowiedź. To liczba, którą pokazuje
  `ping`. Połączenie z krótszym RTT szybciej się rozpędza i wygrywa w kolejce routera. Gdzie: [SMJI 6, QoS][S6-qos].
- <a id="ping"></a>**Ping, opóźnienie (latency)**: pomiar RTT pakietami ICMP. Opóźnienie pod obciążeniem (np. `dlping`) mierzy
  ping w czasie pełnego pobierania i pokazuje, czy router ma za duże bufory (bufferbloat). Gdzie: [SMJI 11][S11].
- <a id="jitter"></a>**Jitter i straty pakietów**: jitter to zmienność opóźnienia między kolejnymi pakietami, a straty to pakiety,
  które nie dotarły. Dla rozmów głosowych są ważniejsze niż sama prędkość. *Analogia:* autobus, który średnio jest punktualny,
  ale raz przyjeżdża 5 minut wcześniej, a raz 5 minut później. Gdzie: [ANALYSIS 6][A6].
- <a id="przepustowosc"></a>**Przepustowość, Mb/s**: ilość danych na sekundę. 1 Mb/s to milion bitów na sekundę, czyli 0,125 MB/s.
  Operatorzy podają prędkości w Mb/s, a programy do pobierania zwykle w MB/s. Gdzie: [SMJI 5][S5].
- <a id="shaper"></a>**Ogranicznik prędkości (shaper, policer)**: mechanizm u operatora, który przycina łącze do prędkości z umowy.
  Zwykle jest ustawiony trochę wyżej (tu o 3,8% i 6,2%), żeby po odjęciu narzutu protokołów klient widział pełną wartość.
  Gdzie: [SMJI 5][S5].
- <a id="qos"></a>**QoS** (Quality of Service): nadawanie priorytetu wybranemu ruchowi, np. głosowi przed pobieraniem plików.
  Teoretycznie operator mógłby w ten sposób faworyzować serwery testowe. *Analogia:* pas dla autobusów. Gdzie: [SMJI 6, QoS][S6-qos].
- <a id="dscp"></a>**DSCP, CS6**: pole w nagłówku IP, którym oznacza się klasę ruchu dla QoS. CS6 to klasa zwykle używana
  dla ruchu sterującego siecią, a klient SIP SamKnows domyślnie oznacza nią głos. Gdzie: [ANALYSIS 6][A6].
- <a id="cross-traffic"></a>**Ruch obcy (cross-traffic)**: ruch domowników w czasie pomiaru. Zaniża wynik, więc sonda go wykrywa
  i przy przekroczeniu 200 kb/s odkłada test. Widzi jednak tylko ruch, który przez nią przechodzi. *Analogia:* rate limiter,
  który liczy żądania tylko na jednej instancji za load balancerem. Gdzie: [ANALYSIS 5][A5], [SMJI 6, ochrona][S6-ochrona].
- <a id="thundering-herd"></a>**Thundering herd**: tysiące urządzeń, które po awarii prądu startują jednocześnie i w tej samej
  sekundzie odpytują serwer. Losowe opóźnienie 0–59 s rozkłada te zapytania w czasie. *Analogia:* jitter przy ponowieniach
  (retry with jitter) w kliencie HTTP. Gdzie: [ANALYSIS 3][A3].

## 4. Wi-Fi

- <a id="ssid"></a>**SSID**: nazwa sieci Wi-Fi. Gdzie: [SMJI 6, ochrona][S6-ochrona].
- <a id="beacon"></a>**Beacon**: ramka, którą punkt dostępowy nadaje kilka razy na sekundę, żeby ogłosić swoją sieć. Sieć ukryta też
  nadaje beacony, tylko z pustym SSID. Sondy nie widać w analizatorze Wi-Fi, bo niczego nie nadaje. Gdzie: [SMJI 6, ochrona][S6-ochrona].
- <a id="tryby-wifi"></a>**Tryby radia: AP, sta, monitor**: AP (access point) rozgłasza sieć, sta (station) to klient, który łączy się
  z cudzą siecią, a monitor tylko pasywnie słucha wszystkiego w eterze. Radia WB8 v5 domyślnie są w trybie monitor.
  *Analogia:* AP to nadawca radiowy, sta to słuchacz dostrojony do jednej stacji, a monitor to skaner, który słucha wszystkich
  częstotliwości. Gdzie: [ANALYSIS 5][A5], [SMJI 6, ochrona][S6-ochrona].
- <a id="wps"></a>**WPS** (Wi-Fi Protected Setup): parowanie z siecią Wi-Fi przyciskiem, bez wpisywania hasła. W WB8 przycisk WPS
  przełącza radio w klienta domowego routera. Gdzie: [ANALYSIS 5][A5].
- <a id="pasma"></a>**2,4 GHz i 5 GHz**: dwa pasma Wi-Fi. 2,4 GHz ma większy zasięg, a 5 GHz większą prędkość i mniej zakłóceń.
  Wi-Fi 6 (802.11ax) to nowszy standard, który ma WB9+. Gdzie: [ANALYSIS 2][A2].
- <a id="mac80211"></a>**mac80211, mt76, wpa_supplicant, hostapd**: mac80211 to wspólna warstwa Wi-Fi w jądrze Linuksa, mt76 to
  otwarty sterownik układów MediaTek, wpa_supplicant obsługuje klienta Wi-Fi, a hostapd punkt dostępowy. Gdzie: [ANALYSIS 8][A8].

## 5. Dostęp światłowodowy i rynek telekomunikacyjny

- <a id="ftth"></a>**FTTH** (Fiber To The Home): światłowód doprowadzony do mieszkania lub domu. Gdzie: [SMJI 4][S4].
- <a id="olt-ont"></a>**OLT, ONT**: w sieci światłowodowej PON OLT (Optical Line Terminal) stoi u operatora i obsługuje wielu klientów
  po jednym włóknie rozdzielonym splitterem, a ONT (Optical Network Terminal) to „modem światłowodowy” u klienta.
  *Analogia:* OLT to serwer, a ONT to klient w modelu jeden do wielu. Gdzie: [SMJI 4][S4].
- <a id="pon"></a>**PON, GPON, XGS-PON**: pasywna sieć optyczna, w której jedno włókno z OLT dzieli się pasywnie na wielu klientów.
  GPON daje 2,5 Gb/s w dół i 1,25 Gb/s w górę na całe drzewo, a XGS-PON symetryczne 10 Gb/s. Na XGS-PON operatorzy sprzedają
  łącza 2 Gb/s i szybsze, których SMJI nie zmierzy. Gdzie: [SMJI 8][S8].
- <a id="hurt"></a>**Dostęp hurtowy, operator infrastrukturalny**: operator infrastrukturalny (tu Fiberhost) buduje sieć,
  a operator detaliczny (tu T-Mobile) sprzedaje na niej usługę pod swoją marką. *Analogia:* sklep internetowy, który wynajmuje
  magazyn i kurierów od firmy logistycznej. Gdzie: [SMJI 4][S4].
- <a id="margin-squeeze"></a>**Margin squeeze (test zawężenia marży)**: sprawdzenie, czy cena hurtowa zostawia konkurentom miejsce
  na zysk przy cenie detalicznej. UKE stosuje go w sieciach POPC. Gdzie: [SMJI 4][S4].
- <a id="popc"></a>**POPC** (Program Operacyjny Polska Cyfrowa 2014–2020): program unijny, z którego sfinansowano zarówno sieć
  Fiberhost (oś I, sieci szerokopasmowe), jak i SMJI (oś II, e-usługi publiczne). Gdzie: [SMJI 4][S4], [SMJI 9][S9].

## 6. Bezpieczeństwo i kryptografia

- <a id="tls"></a>**TLS** (Transport Layer Security): szyfrowanie połączenia i sprawdzenie, że po drugiej stronie jest właściwy serwer.
  To „S” w HTTPS. Sprawdzenie certyfikatu wymaga poprawnej daty, więc sonda bez zegara RTC najpierw pobiera czas zwykłym HTTP.
  *Analogia:* rozmowa w zamkniętym pokoju po sprawdzeniu dowodu osobistego rozmówcy. Gdzie: [ANALYSIS 3][A3], [ANALYSIS 9][A9].
- <a id="certyfikat"></a>**Certyfikat, CA, Root CA, CN**: certyfikat potwierdza tożsamość serwera, a podpisuje go urząd certyfikacji (CA).
  Root CA to urząd na szczycie łańcucha zaufania, któremu urządzenie ufa z góry. CN (Common Name) to nazwa hosta w certyfikacie.
  Po wygaśnięciu Root CA (jak AddTrust w 2020 r.) urządzenia ze starym magazynem certyfikatów przestają się łączyć.
  *Analogia:* notariusz poświadcza dokument, a państwo poświadcza notariusza. Gdzie: [ANALYSIS 9][A9].
- <a id="pinning"></a>**Pinning certyfikatu**: klient akceptuje tylko konkretny certyfikat lub klucz, a nie dowolny podpisany przez
  zaufane CA. W kodzie sondy go nie widać. Gdzie: [ANALYSIS 9][A9].
- <a id="rsa"></a>**RSA, klucz publiczny i prywatny**: kryptografia asymetryczna. Kluczem publicznym można zaszyfrować
  albo sprawdzić podpis, a tylko właściciel klucza prywatnego może odszyfrować albo podpisać. Dcsclient z 2011 r. generował
  parę kluczy RSA urządzenia. *Analogia:* skrzynka pocztowa: każdy może wrzucić list, ale tylko właściciel ma klucz. Gdzie: [ANALYSIS 3][A3].
- <a id="hash"></a>**Hash, SHA-1, SHA-256, MD5-crypt**: funkcja skrótu zamienia dane w krótki „odcisk palca”. SHA-256 służy w repo
  do sprawdzania, czy pliki są identyczne (`SHA256SUMS`). SHA-1 jest dziś za słaby do podpisów, a MD5-crypt (`$1$…`) do
  przechowywania haseł, bo jedna karta graficzna sprawdza dziesiątki milionów haseł na sekundę. Gdzie: [ANALYSIS 9][A9], [SMJI 11][S11].
- <a id="ssh"></a>**SSH, dropbear, authorized_keys**: SSH to szyfrowany zdalny terminal, dropbear to jego lekka implementacja
  w OpenWrt, a `authorized_keys` to lista kluczy publicznych, które mogą się zalogować bez hasła. Sondy używają portu 2222
  zamiast standardowego 22. Gdzie: [ANALYSIS 8][A8], [ANALYSIS 9][A9].
- <a id="telnet"></a>**Telnet**: nieszyfrowany zdalny terminal, poprzednik SSH. Hasło idzie przez sieć jawnym tekstem.
  Gdzie: [ANALYSIS 9][A9].
- <a id="failsafe"></a>**Failsafe**: tryb ratunkowy OpenWrt uruchamiany przyciskiem przy starcie, z dostępem roota bez hasła.
  W sondach jest wyłączony, żeby nikt z dostępem fizycznym nie dostał się do systemu. Gdzie: [ANALYSIS 7][A7], [ANALYSIS 9][A9].
- <a id="konsola"></a>**Konsola szeregowa (UART)**: piny na płytce, przez które można rozmawiać z bootloaderem i systemem kablem
  USB-UART. Firmware 2023 wyłącza na niej logowanie. Gdzie: [ANALYSIS 7][A7].
- <a id="exif"></a>**EXIF**: metadane zdjęcia (aparat, data, często współrzędne GPS). Przed publikacją zostały usunięte. Gdzie: [SMJI 12][S12].
- <a id="redakcja"></a>**Zakrycie a pikselizacja**: tekst na zrzutach zakryto jednolitym polem, bo pikselizację krótkich tekstów
  (np. numerów) czasem da się odwrócić, porównując z wygenerowanymi wariantami. Gdzie: [SMJI 12][S12].

## 7. Sprzęt

- <a id="soc"></a>**SoC** (System on Chip): jeden układ z procesorem, kontrolerami pamięci, Ethernetem, a często też przełącznikiem.
  MT7621 (WB8) i MT7622 (WB9+) to SoC firmy MediaTek. Gdzie: [ANALYSIS 2][A2].
- <a id="mips-arm"></a>**MIPS, ARM, ARM64**: architektury procesorów. MIPS (np. 1004Kc w WB8) dominował w tanich routerach,
  a dziś zastępuje go ARM (np. Cortex-A53 w WB9+). MIPS16 to tryb krótszych instrukcji, który zmniejsza kod.
  Gdzie: [ANALYSIS 2][A2], [ANALYSIS 8][A8].
- <a id="ram-flash"></a>**RAM, flash NOR, SPI-NAND**: RAM to pamięć operacyjna, kasowana po wyłączeniu. Flash przechowuje firmware:
  NOR jest mały i niezawodny (16 MB w WB8), a NAND większy (128 MB w WB9+), ale wymaga obsługi złych bloków (stąd UBI).
  Sonda trzyma testy i wyniki w RAM-ie, żeby nie zużywać flasha. Gdzie: [ANALYSIS 3][A3], [ANALYSIS 7][A7].
- <a id="rtc"></a>**RTC** (Real-Time Clock): zegar z bateryjką, który liczy czas, gdy urządzenie jest wyłączone. Tanie routery go
  nie mają, więc po starcie myślą, że jest 1 stycznia 1970 r. *Analogia:* zegarek, który staje po zdjęciu z ręki, więc po
  każdym założeniu trzeba go nastawić. Gdzie: [ANALYSIS 3][A3].
- <a id="odm"></a>**ODM** (Original Design Manufacturer): fabryka, która projektuje i produkuje sprzęt sprzedawany pod cudzą marką.
  Dla Whiteboxa 8 to najpewniej T&W (Shenzhen Gongjin Electronics). Gdzie: [ANALYSIS 11][A11], [SMJI 3][S3].
- <a id="fcc"></a>**FCC ID, IC, HVIN, CE, UL, GS**: oznaczenia certyfikacji sprzętu. FCC ID (USA) i IC (Kanada) pozwalają znaleźć
  publiczną dokumentację radiową urządzenia, HVIN to sprzętowy numer wersji, a CE, UL i GS to znaki bezpieczeństwa i zgodności.
  Gdzie: [SMJI 3][S3].
- <a id="factory"></a>**Partycja factory**: obszar flasha z danymi fabrycznymi: adresami MAC i kalibracją radia. Gdzie: [ANALYSIS 7][A7].
- <a id="dioda"></a>**Dioda statusu**: w sondzie jedyny „interfejs użytkownika”. Częstotliwość migania mówi, co robi urządzenie.
  Gdzie: [ANALYSIS 3][A3].

## 8. Firmware, OpenWrt i rozruch

- <a id="firmware"></a>**Firmware**: oprogramowanie zapisane w urządzeniu: bootloader, jądro i system plików. Gdzie: [ANALYSIS 3][A3].
- <a id="openwrt"></a>**OpenWrt, LEDE**: dystrybucja Linuksa dla routerów i urządzeń sieciowych. LEDE to fork z lat 2016–2018,
  który potem z powrotem połączył się z OpenWrt. Nazwy wersji to np. 12.09 Attitude Adjustment, 15.05 Chaos Calmer, 17.01 (LEDE).
  *Analogia:* dla SamKnows OpenWrt to jak Spring Boot z parentem Mavena: gotowy fundament, na który dokłada się mało własnego kodu.
  Gdzie: [ANALYSIS 4][A4].
- <a id="upstream"></a>**Upstream, fork, diff**: upstream to oryginalny projekt (tu OpenWrt), fork to jego kopia rozwijana osobno,
  a diff to różnica między nimi. Gałęzie w tym repo są podpięte pod commity upstreamu, więc diff pokazuje tylko zmiany SamKnows.
  Gdzie: [ANALYSIS 8][A8], [README](README.md#gałęzie-historii).
- <a id="svn"></a>**SVN, git, trunk, rewizja**: systemy kontroli wersji. OpenWrt do 2016 r. był w SVN, gdzie główna gałąź to trunk,
  a każda zmiana ma numer rewizji (np. r26878). Gdzie: [ANALYSIS 2][A2].
- <a id="buildroot"></a>**Buildroot i toolchain**: system budowania OpenWrt (`make world`) najpierw buduje kompilator (toolchain,
  np. GCC), potem jądro, pakiety i gotowy obraz. *Analogia:* Maven z pluginem, który na końcu buduje obraz Dockera.
  Gdzie: [ANALYSIS 4][A4].
- <a id="libc"></a>**uClibc, musl**: lekkie biblioteki standardowe C dla systemów wbudowanych, zamiast glibc z dużych dystrybucji.
  Gdzie: [ANALYSIS 4][A4].
- <a id="feed"></a>**Feed (`feeds.conf`)**: zewnętrzne repozytorium pakietów OpenWrt, przypięte do commitu. SamKnows ma własny,
  prywatny feed `samknows` i fork feedu `packages`. *Analogia:* repozytorium artefaktów w Nexusie. Gdzie: [ANALYSIS 4][A4], [ANALYSIS 8][A8].
- <a id="files"></a>**Katalog `files/`**: pliki kopiowane do obrazu na koniec budowania, nadpisujące domyślne.
  *Analogia:* `src/main/resources`. Gdzie: [ANALYSIS 4][A4].
- <a id="config"></a>**`.config`, diffconfig**: wybór pakietów i opcji budowania. Gdzie: [ANALYSIS 4][A4].
- <a id="sdk"></a>**SDK OpenWrt**: paczka z toolchainem i nagłówkami do budowania programów poza drzewem OpenWrt. Zamknięty agent
  SamKnows jest prawdopodobnie budowany właśnie tak. Gdzie: [ANALYSIS 4][A4], [ANALYSIS 10][A10].
- <a id="opkg"></a>**opkg**: menedżer pakietów OpenWrt, odpowiednik `apt`. W sondach nie ma skonfigurowanych repozytoriów.
  Gdzie: [ANALYSIS 4][A4].
- <a id="uci"></a>**UCI, `board.d`**: UCI to wspólny format konfiguracji OpenWrt (`/etc/config/*`), a skrypty `board.d` generują
  domyślną konfigurację przy pierwszym starcie. *Analogia:* `application.yml` wygenerowany dla konkretnego środowiska.
  Gdzie: [ANALYSIS 4][A4].
- <a id="procd"></a>**procd, init.d, preinit, inittab**: procd to proces startowy OpenWrt (PID 1), który uruchamia usługi ze skryptów
  `/etc/init.d`. preinit to wczesny etap startu (tu jest failsafe), a `inittab` określa m.in. konsolę logowania.
  *Analogia:* cykl życia beanów i `@PostConstruct`. Gdzie: [ANALYSIS 4][A4], [ANALYSIS 7][A7].
- <a id="busybox"></a>**BusyBox, cron**: BusyBox to jeden program z lekkimi wersjami podstawowych narzędzi Uniksa (`sh`, `ls`, `crond`).
  cron uruchamia zadania o zadanych porach. Gdzie: [ANALYSIS 7][A7].
- <a id="kernel"></a>**Jądro, moduł jądra (kmod)**: jądro Linuksa zarządza sprzętem i procesami. Moduł (`.ko`, w OpenWrt pakiet
  `kmod-*`) to sterownik doładowywany do działającego jądra. Gdzie: [ANALYSIS 10][A10].
- <a id="dts"></a>**DTS** (Device Tree Source): opis sprzętu płytki (porty, diody, partycje flasha) w pliku tekstowym, z którego
  jądro wie, co jest na płytce. *Analogia:* plik konfiguracyjny, dzięki któremu ten sam kod działa na różnych płytkach.
  Gdzie: [ANALYSIS 4][A4], [ANALYSIS 8][A8].
- <a id="uboot"></a>**U-Boot, bootloader**: pierwszy program po włączeniu zasilania. Inicjuje pamięć i ładuje jądro z flasha.
  `bootdelay` to czas na przerwanie startu klawiszem (0 zamyka tę drogę), a `bootcount` liczy nieudane starty.
  *Analogia:* BIOS lub UEFI w komputerze. Gdzie: [ANALYSIS 7][A7], [ANALYSIS 8][A8].
- <a id="sysupgrade"></a>**sysupgrade**: mechanizm aktualizacji firmware'u w OpenWrt. Gdzie: [ANALYSIS 4][A4].
- <a id="ab"></a>**Rozruch A/B, recovery**: dwa sloty systemu. Nowa wersja trafia do nieaktywnego slotu i startuje próbnie,
  a gdy się nie zgłosi, bootloader wraca do starej. Recovery to osobny, minimalny obraz ratunkowy. *Analogia:* blue/green
  deployment z automatycznym rollbackiem po nieudanym health checku. Gdzie: [ANALYSIS 7][A7].
- <a id="ubi"></a>**UBI, FIT, initramfs**: UBI zarządza flashem NAND (wolumeny, zużycie, złe bloki), FIT to format obrazu
  łączący jądro i DTS w jednym pliku, a initramfs to system plików w RAM-ie, ładowany razem z jądrem (np. dla recovery).
  Gdzie: [ANALYSIS 7][A7].
- <a id="pstore"></a>**pstore, ramoops**: zapis logu paniki jądra w obszarze RAM, który przeżywa restart. *Analogia:* rejestrator lotu.
  Gdzie: [ANALYSIS 7][A7].
- <a id="tftp"></a>**TFTP**: prosty protokół przesyłania plików, którym bootloader może pobrać obraz z sieci przy odzyskiwaniu
  urządzenia. Gdzie: [ANALYSIS 7][A7].
- <a id="watchdog"></a>**Watchdog**: mechanizm, który sprawdza, czy system lub usługa działa, i restartuje ją, gdy przestaje.
  W sondach to proste skrypty (odnowienie DHCP, cotygodniowy restart). Gdzie: [ANALYSIS 7][A7].

## 9. Pomiary i system SamKnows

- <a id="whitebox"></a>**Whitebox, sonda, próbnik**: urządzenie pomiarowe SamKnows stawiane u abonenta. UKE nazywa je próbnikiem
  konsumenckim. WB8, WB8+ i WB9+ to kolejne modele. Gdzie: [ANALYSIS 1][A1], [SMJI 3][S3].
- <a id="agent"></a>**Agent, paczka testowa (`testpackage.tar.gz`, `ispmon`)**: zamknięte oprogramowanie z testami, które sonda
  pobiera przy każdym starcie z serwera do RAM-u i uruchamia. Dzięki temu testy zmieniają się bez nowego firmware'u.
  *Analogia:* JAR pobierany przy starcie z serwera konfiguracji. Gdzie: [ANALYSIS 3][A3].
- <a id="dcs"></a>**DCS** (Data Collection Server): serwer SamKnows, który aktywuje sondę, wydaje paczkę testową i odbiera wyniki.
  `dcsclient` to jego klient w firmware. Gdzie: [ANALYSIS 3][A3].
- <a id="harmonogram"></a>**Harmonogram pomiaru**: plan testów z paczki testowej. W tym teście wysyłanie kończyło się zwykle o :12,
  a pobieranie o :13. Gdzie: [SMJI 5][S5].
- <a id="zwykle-dostepna"></a>**Prędkość zwykle dostępna**: wartość, którą łącze osiągało przez 80% czasu pomiaru. Kilka zaniżonych
  wyników jej nie zmienia. *Analogia:* percentyl p20 czasu odpowiedzi, tylko liczony dla prędkości. Gdzie: [SMJI 5][S5].
- <a id="pomiar-certyfikowany"></a>**Pomiar certyfikowany**: pomiar mechanizmem z certyfikatem Prezesa UKE, który może być dowodem
  w reklamacji. Gdzie: [SMJI 9][S9].
- <a id="iperf"></a>**iperf3, mtr, traceroute**: iperf3 mierzy przepustowość TCP i UDP między dwoma komputerami, a mtr i traceroute
  pokazują trasę pakietów i straty na kolejnych przeskokach. Gdzie: [ANALYSIS 6][A6], [SMJI 6, plan][S6-plan].
- <a id="webget"></a>**webget, httpgetmt**: testy SamKnows. webget mierzy czas wczytania strony z osadzonymi obiektami,
  a httpgetmt pobiera dane wieloma połączeniami HTTP jednocześnie (test prędkości). Gdzie: [ANALYSIS 6][A6], [SMJI 11][S11].
- <a id="libpcap"></a>**libpcap, tcpdump**: biblioteka i narzędzie do przechwytywania pakietów. Program `pcap` SamKnows liczy tylko
  nagłówki, bez treści. Gdzie: [ANALYSIS 5][A5].
- <a id="lmap"></a>**LMAP** (Large-Scale Measurement of Broadband Performance): standard IETF (RFC 7594) opisujący systemy sond
  mierzących łącza na dużą skalę. Gdzie: [ANALYSIS 11][A11].
- <a id="thousandeyes"></a>**ThousandEyes, Cisco**: SamKnows od września 2023 r. należy do Cisco i działa w ramach Cisco ThousandEyes.
  Gdzie: [SMJI 11][S11].
- <a id="panel"></a>**Panel SMJI, ID próbnika**: strona z wynikami za poprzedni dzień. ID z naklejki działa jak PIN, więc w materiałach
  jest ukryte. Gdzie: [SMJI 11][S11].

## 10. Głos i wideo

- <a id="voip"></a>**VoIP, SIP, RTP, SRTP**: VoIP to rozmowy przez internet. SIP zestawia i kończy połączenie, RTP przenosi dźwięk,
  a SRTP to szyfrowany RTP. *Analogia:* SIP to umówienie spotkania, a RTP to sama rozmowa. Gdzie: [ANALYSIS 6][A6].
- <a id="ims"></a>**IMS, mediasec**: IMS to architektura usług głosowych operatorów komórkowych (VoLTE, WiFi Calling). mediasec
  to rozszerzenie 3GPP mechanizmu z RFC 3329 (uzgadnianie zabezpieczeń w SIP), którym telefon i sieć ustalają ochronę mediów. Gdzie: [ANALYSIS 6][A6].
- <a id="pjsip"></a>**pjsip, pjproject**: otwarta biblioteka SIP i mediów na licencji GPL lub komercyjnej. Klient i serwer SIP
  SamKnows powstały z jej przykładu `siprtp.c`. Gdzie: [ANALYSIS 8, SIP][A8-sip].
- <a id="hls"></a>**HLS, FLV, demuxer, ffmpeg**: HLS i FLV to formaty strumieniowania wideo, demuxer rozdziela strumień na obraz
  i dźwięk, a ffmpeg to biblioteka do obróbki wideo. Dodanie demuxerów sugeruje testy odtwarzania wideo. Gdzie: [ANALYSIS 6][A6].

## 11. Licencje

- <a id="gpl"></a>**GPL, GPLv2, GPL-2.0+**: licencja „copyleft”. Kto rozprowadza program na GPL (także w urządzeniu), musi udostępnić
  jego kompletny kod źródłowy razem z modyfikacjami. GPL-2.0+ pozwala też użyć nowszej wersji licencji. Na GPLv2 jest jądro
  Linuksa. *Analogia:* przepis kulinarny, który możesz zmieniać i sprzedawać danie, ale z każdym daniem musisz dać przepis.
  Gdzie: [ANALYSIS 10][A10].
- <a id="kompletny-kod"></a>**Kompletny kod źródłowy, utwór zależny**: GPLv2 (sekcja 3) wymaga wszystkich źródeł potrzebnych do
  zbudowania programu, razem ze skryptami budowania. Utwór zależny to program zbudowany na kodzie GPL. Moduł jądra Linuksa
  zwykle się za taki uznaje, stąd pytanie o źródła `MT7612E_LinuxSTA`. Gdzie: [ANALYSIS 10][A10].
- <a id="permisywne"></a>**BSD, MIT, licencja OpenSSL**: licencje permisywne. Pozwalają używać kodu w programach zamkniętych,
  jeśli zachowa się informację o autorach. Program linkowany tylko z takimi bibliotekami nie musi mieć otwartych źródeł.
  Gdzie: [ANALYSIS 10][A10].

## 12. Instytucje, prawo i procedury w Polsce

- <a id="uke"></a>**UKE** (Urząd Komunikacji Elektronicznej): polski regulator rynku telekomunikacyjnego. Gdzie: [ANALYSIS 12][A12].
- <a id="smji"></a>**SMJI** (System Monitorowania Jakości Internetu): system UKE, w którym konsument dostaje sondę na kilka tygodni
  i raport do reklamacji. Gdzie: [SMJI 1][S1].
- <a id="pue"></a>**PUE** (Platforma Usług Elektronicznych UKE): portal, przez który składa się wniosek i odbiera raport. Gdzie: [SMJI 10][S10].
- <a id="profil-zaufany"></a>**Profil Zaufany, podpis kwalifikowany, XAdES, UPD**: sposoby podpisywania dokumentów elektronicznych
  w Polsce. XAdES to format pliku podpisu (`.xades`), a UPD (urzędowe poświadczenie doręczenia) potwierdza odbiór pisma.
  Gdzie: [SMJI 10][S10].
- <a id="opz"></a>**OPZ, BIP, TED, z wolnej ręki**: OPZ (opis przedmiotu zamówienia) to specyfikacja przetargu, BIP to Biuletyn
  Informacji Publicznej, a TED to dziennik ogłoszeń o zamówieniach UE. Zamówienie z wolnej ręki (negocjacje bez ogłoszenia)
  to umowa z jednym wykonawcą bez konkurencji. Gdzie: [SMJI 9][S9].
- <a id="regulamin"></a>**Regulamin e-usługi SMJI (§)**: zasady korzystania z sondy. Najważniejsze paragrafy dla tego repo to § 30
  (podłączenie), § 32 (ruch obcy do 200 kb/s), § 13 i § 37–38 (limit 1 Gb/s) i § 29 (zakaz modyfikacji oprogramowania).
  Gdzie: [SMJI 6, ochrona][S6-ochrona], [SMJI 10][S10].
- <a id="2015-2120"></a>**Rozporządzenie UE 2015/2120**: unijne przepisy o otwartym internecie. Art. 4 ust. 4 pozwala uznać wynik
  certyfikowanego pomiaru za podstawę reklamacji. Gdzie: [SMJI 9][S9].
- <a id="nask"></a>**NASK, OSE**: NASK to państwowy instytut badawczy, który prowadzi Ogólnopolską Sieć Edukacyjną (OSE) dla szkół.
  Najwięcej sond SMJI trafiło do szkół OSE. Gdzie: [SMJI 9][S9].
- <a id="rpo"></a>**RPO** (Rzecznik Praw Obywatelskich): pytał UKE, dlaczego wniosek o sondę można złożyć tylko elektronicznie.
  Gdzie: [SMJI 9][S9].

[A1]: ANALYSIS.md#1-w-skrócie
[A2]: ANALYSIS.md#2-zawartość-paczki-i-oś-czasu
[A3]: ANALYSIS.md#3-architektura-cienki-firmware-logika-z-serwera
[A4]: ANALYSIS.md#4-rola-openwrt
[A5]: ANALYSIS.md#5-jak-whitebox-wykrywa-ruch-domowników
[A6]: ANALYSIS.md#6-testy-i-narzędzia-pomiarowe-widoczne-w-kodzie
[A7]: ANALYSIS.md#7-odporność-i-aktualizacje
[A8]: ANALYSIS.md#8-zmiany-względem-upstream-openwrt
[A8-sip]: ANALYSIS.md#sip-gałąź-sippjsip-siprtp
[A9]: ANALYSIS.md#9-bezpieczeństwo--obserwacje
[A10]: ANALYSIS.md#10-licencje-i-zgodność-z-gpl
[A11]: ANALYSIS.md#11-ciekawostki
[A12]: ANALYSIS.md#12-kontekst-uke-i-smji
[S1]: SMJI.md#1-w-skrócie
[S3]: SMJI.md#3-sprzęt-whitebox-8-z-bliska
[S4]: SMJI.md#4-instalacja-od-szafy-fiberhost-do-sondy
[S5]: SMJI.md#5-wyniki-pomiarów
[S5-raport]: SMJI.md#jak-wygląda-raport-uke
[S6-qos]: SMJI.md#kto-komu-zabrał-pasmo-i-czy-to-qos-operatora
[S6-ochrona]: SMJI.md#jak-działa-ochrona-i-dlaczego-tym-razem-nie-zadziałała
[S6-plan]: SMJI.md#jak-to-sprawdzić-przy-następnej-sondzie
[S8]: SMJI.md#8-ograniczenie-do-1-gbs
[S9]: SMJI.md#9-koszty-popularność-i-opinie
[S10]: SMJI.md#10-jak-zamówić-sondę
[S11]: SMJI.md#11-ciekawostki
[S12]: SMJI.md#12-materiały-i-co-z-nich-usunięto
