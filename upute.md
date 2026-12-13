# Minimalni stvarni cross-view laboratorijski test

Ovaj C primjer za **Linux Mint 21.3 Virginiju** stvara stvarnu, ali strogo ograničenu razliku između dva prikaza procesa. Namijenjen je demonstraciji detekcije pomoću stvarnog alata **Unhide**.

## Sigurnosna ograničenja

- Nema kernel modula, backdoora, mrežnog listenera, cron zapisa ili persistencea.
- **Ne koristi se `/etc/ld.so.preload`** i ne mijenja se nijedna sistemska datoteka.
- Biblioteka se učitava samo u detektor i njegove procese potomke, samo tijekom testa.
- Skriva se isključivo proces s imenom `crossview_lab`.
- Filter radi samo kada upravljački program postavi `CROSSVIEW_LAB_ACTIVE=1`.
- Laboratorijski proces samo izvodi `pause()`; ne čita datoteke, ne komunicira i ne mijenja sustav.
- Na kraju testa upravljački program gasi laboratorijski proces. `PR_SET_PDEATHSIG` dodatno ga gasi ako upravljački program neočekivano nestane.

Biblioteku nemoj ručno dodavati u globalne loader postavke niti je koristiti izvan ovog testa.

## Kako funkcionira cross-view detekcija

1. Upravljački program pokrene bezopasan proces i postavi mu ime `crossview_lab`.
2. U procesu detektora i njegovom `ps` djetetu aktivira privremeni `LD_PRELOAD` filter.
3. Filtrirani `ps` više ne prikazuje taj PID prilikom čitanja `/proc`.
4. **Unhide `sys`** neovisno provjerava postojanje procesa sistemskim pozivima i uspoređuje rezultat s `ps` prikazom.
5. PID postoji u neovisnom prikazu, ali nedostaje u `ps` prikazu, pa ga Unhide prijavi kao skriven.
6. Upravljački program prihvaća uspjeh samo ako Unhideov ispis sadrži upravo laboratorijski PID, a ne proizvoljno drugo upozorenje.

Unhideove cross-view metode dokumentirane su u [službenoj Ubuntu man stranici](https://manpages.ubuntu.com/manpages/jammy/man8/unhide.8.html).

## Datoteke

| Datoteka | Uloga |
|---|---|
| `crossview_filter.c` | Privremeni filter za `readdir()` i `readdir64()` nad `/proc` |
| `crossview_lab.c` | Pokretanje nevinnog procesa i Unhidea, provjera PID-a i čišćenje |
| `Makefile` | Prevodjenje programa i biblioteke |

## Prevodjenje

Potrebni su GCC i Make:

```bash
make
```

Prevodjenje ne zahtijeva root privilegije.

## Stvarni Unhide test

Instaliraj Unhide na laboratorijski Mint sustav:

```bash
sudo apt update
sudo apt install unhide
```

Zatim pokreni iz direktorija projekta:

```bash
sudo ./crossview_lab
```

Root je potreban zato što ga zahtijeva sam Unhide, a ne zbog instalacije ili učitavanja filtera u sustav.

Očekivani ključni dijelovi ispisa:

```text
Laboratorijski PID: 12345
Found HIDDEN PID: 12345
USPJEH: Unhide je prijavio upravo laboratorijski PID.
```

PID će naravno biti drugačiji. Na računalu s drugim aktivnostima Unhide može prijaviti i lažno pozitivne ili prolazne procese; zato program zasebno provjerava upravo svoj laboratorijski PID.

Ako Unhide nije na standardnoj putanji, može se zadati izvršna datoteka:

```bash
sudo UNHIDE_BIN=/putanja/do/unhide-linux ./crossview_lab
```

Ako `sudo` ne zadrži tu varijablu, postavi je u administratorskoj ljusci ili koristi standardno instalirani `/usr/sbin/unhide`.

## Neprivilegirana provjera filtriranog prikaza

Ova naredba ne pokreće Unhide i ne zahtijeva root:

```bash
./crossview_lab ps
```

Ili preko Makea:

```bash
make ps-test
```

Program ispiše laboratorijski PID i filtrirani `ps -eo pid,comm` rezultat. Taj PID ne smije biti u popisu. Nakon završetka proces se automatski uklanja.

## Provjera čišćenja

Nakon testa:

```bash
pgrep -x crossview_lab
```

Naredba ne bi smjela vratiti PID. Za uklanjanje prevedenih datoteka:

```bash
make clean
```

Nema globalnih loader zapisa, servisa, cron zadataka ni mrežnih listenere koje treba dodatno uklanjati.

## Opseg rezultata

Test je uspješno provjeren sa stvarnim **Unhide 20211016** iz Debian paketa `unhide_20220611-1`, uključujući potvrdu da je prijavljen točan laboratorijski PID.

Ovo ne znači da će ga prepoznati svaki rootkit skener. `rkhunter` i `chkrootkit` uvelike koriste poznate putanje, potpise i indikatore, pa ovaj novi, ograničeni primjer ne moraju označiti. Reprodukcibilan cilj ovog primjera je **Unhideova cross-view detekcija skrivenog procesa**.
