# SamKnows GPL mirror

Mirror plików udostępnionych przez SamKnows na licencji GPL pod adresem
<https://files.samknows.com/~gpl/> (stan pobrania: 2026-12-16).
SamKnows dostarcza urządzenia pomiarowe (Whitebox) m.in. dla
Systemu Monitorowania Jakości Internetu UKE.

Analiza techniczna (jak działa sonda, rola OpenWrt, zmiany względem upstreamu): [ANALYSIS.md](ANALYSIS.md) (PL), [ANALYSIS.en.md](ANALYSIS.en.md) (EN).

Repozytorium ma dwie warstwy:

1. **Gałąź `main`**: każde archiwum rozpakowane do osobnego katalogu, wygodne do przeglądania.
2. **Gałęzie historii**: prawdziwa historia git (tam, gdzie była w archiwum) albo
   snapshot podpięty pod historię upstream OpenWrt, żeby diff pokazywał, co zmienił SamKnows.

## Zawartość `main`

| Katalog | Archiwum źródłowe | Data pliku | Co to jest | Gałąź historii |
|---|---|---|---|---|
| `openwrt_wr741nd_20110501/` | `openwrt_wr741nd_20110501.tar.gz` | 2011-11-03 | OpenWrt dla TP-Link TL-WR741ND (kopia robocza SVN trunk r26878) | `wr741nd` |
| `openwrt_wr1043nd_20110501/` | `openwrt_wr1043nd_20110501.tar.gz` | 2011-11-03 | OpenWrt dla TP-Link TL-WR1043ND (SVN trunk r26878) | `wr1043nd` |
| `openwrt_wr741ndv4_20130502/` | `openwrt_wr741ndv4_20130502.tar.gz` | 2013-05-02 | OpenWrt dla TL-WR741ND v4 (SVN trunk r31467) | `wr741ndv4` |
| `openwrt_wdr3600_20131104/` | `openwrt_wdr3600_20131104.tar.gz` | 2013-11-04 | OpenWrt Attitude Adjustment dla TL-WDR3600 (SVN branches/attitude_adjustment r35673) | `wdr3600` |
| `openwrt_skwb8_gpl/` | `openwrt_skwb8_gpl.tar.xz` | 2017-03-21 | OpenWrt Chaos Calmer dla SamKnows Whitebox 8 (repo git) | `skwb8/samknows_firmware1`, `openwrt_packages/*` |
| `skwb8_uboot/` | `skwb8_uboot.tar.gz` | 2016-10-25 | U-Boot dla Whitebox 8 | (tylko `main`) |
| `skwb8_v5/` | `skwb8_v5.tar.gz` | 2023-09-05 | LEDE 17.01 dla Whitebox 8, wersja 5 | `skwb8_v5` |
| `skwb9p/` | `skwb9p.tar.gz` | 2023-06-30 | OpenWrt dla Whitebox 9 Pro | `skwb9p` |
| `skwb9p_v2/` | `skwb9p_v2.tar.gz` | 2023-09-05 | OpenWrt dla Whitebox 9 Pro, wersja 2 | `skwb9p` (drugi commit) |
| `sip_client/`, `sip_server/` | `sip_client.tar.gz`, `sip_server.tar.gz` | 2023-03-30 | Klient i serwer testu SIP/RTP | (tylko `main`) |
| `gpl_linked_tests_20111101/` | `gpl_linked_tests_20111101.tar.gz` | 2011-11-03 | Testy linkowane z bibliotekami GPL | (tylko `main`) |
| `docs/` | `GNU_License.pdf`, `SamKnowsRouterAgent-v61-1728898889.pdf` | | Dokumenty PDF | |

Każdy katalog to zawartość archiwum bez jednego katalogu najwyższego poziomu
(np. `attitude_adjustment/` w `openwrt_wdr3600_20131104.tar.gz`).

### Co pominięto w gicie

Żeby repo dało się wygodnie przeglądać, w katalogach **nie ma**:

- `dl/` (tarballe źródeł pobrane przez system budowania, np. jądro i GCC, do ~310 MB na archiwum),
- `bin/`, `build_dir/`, `staging_dir/`, `tmp/` (wyniki i pliki tymczasowe budowania),
- metadanych `.svn/` i `.git/` (historia git jest w gałęziach poniżej).

Kompletne, oryginalne archiwa są pod <https://files.samknows.com/~gpl/>,
a ich sumy kontrolne z dnia pobrania w [`SHA256SUMS`](SHA256SUMS).

## Gałęzie historii

| Gałąź | Skąd |
|---|---|
| `skwb8/samknows_firmware1` | Oryginalna historia git z `openwrt_skwb8_gpl` (35 commitów SamKnows, 2015–2016). Archiwum zawierało płytką (shallow) kopię; bazę `9d45714` podpięto pod identyczne drzewo upstream OpenWrt Chaos Calmer (`04d677e` z [openwrt/archive](https://github.com/openwrt/archive)), dlatego hashe commitów SamKnows różnią się od oryginalnych, a treść, autorzy i daty są te same. |
| `openwrt_packages/master`, `openwrt_packages/for-15.05`, `openwrt_packages/samknows_wb8` | Zagnieżdżone repo `feeds/packages` z `openwrt_skwb8_gpl` (fork openwrt/packages, oryginalne hashe). Archiwum było wypakowane na `samknows_wb8`. |
| `wr741nd`, `wr1043nd`, `wr741ndv4`, `wdr3600` | Commit upstream OpenWrt odpowiadający rewizji SVN kopii roboczej, potem commit z `feeds/`, a na końcu commit ze zmianami SamKnows. Ostatni commit pokazuje więc, co SamKnows zmienił względem upstreamu. |
| `skwb8_v5` | Snapshot (archiwum nie zawierało historii). |
| `skwb9p` | Snapshot `skwb9p`, a na nim `skwb9p_v2`, więc diff pokazuje różnice między wersjami. |

Commity snapshotów mają datę pliku archiwum z serwera.
Archiwa nie zawierały pliku `.gitmodules` ani submodułów.

## Licencja

Kod pochodzi od SamKnows i projektów upstream (OpenWrt, LEDE, U-Boot i inne)
i jest objęty licencjami podanymi w poszczególnych katalogach, głównie GPL-2.0.
