# Userland rootkit - vježba (LD_PRELOAD)

Demonstracijski userland rootkit za kolegij SIS (FOI), tema: detekcija i analiza
rootkita open-source alatima. Služi isključivo za učenje u izoliranom okruženju.

> **UPOZORENJE**
> Pokretati samo u izoliranoj virtualnoj mašini, bez mrežnog pristupa produkcijskim
> sustavima. **Napravi snapshot VM-a prije testiranja**, pogotovo prije sustavnog
> učitavanja preko `/etc/ld.so.preload`. Backdoor sluša samo na `127.0.0.1`, ali
> rootkit svejedno mijenja ponašanje cijelog sustava.

## Što program radi

Rootkit je dijeljena biblioteka (`.so`) koja se učitava preko `LD_PRELOAD` i ima
dvije funkcije:

### 1. Skrivanje datoteka i procesa

Presreće libc funkcije `readdir` i `readdir64` (preko `dlsym(RTLD_NEXT, ...)`).
Kad god proces čita direktorij, hook preskače unose koje treba sakriti:

- U `/proc` (prepoznaje se preko `readlink` na `/proc/self/fd/<dirfd>`) skriva
  procese čiji naziv u `/proc/<pid>/comm` počinje s `rk_`.
- U svim ostalim direktorijima skriva datoteke/mape čije ime počinje s `rk_`.

Efekt: sve s prefiksom `rk_` postaje nevidljivo alatima koji idu preko libc-a
(`ls`, `ps`, Nemo...).

### 2. Backdoor

Konstruktor biblioteke (`__attribute__((constructor))`) se izvrši automatski pri
učitavanju i forka child proces koji:

- otvori TCP socket na `127.0.0.1:4444`,
- na konekciju pošalje `pass:` i pročita unos,
- ako se unos poklapa s hardkodiranom lozinkom `vjezba123`, preusmjeri socket na
  stdin/stdout/stderr i pokrene `/bin/sh -i`.

Dobiveni shell ima privilegije procesa koji je učitao rootkit. Shell se pokreće
pod imenom `rk_shell`, pa ga vlastiti hook skriva u `/proc`.

Napomena: lozinka stoji u plaintextu u binarci (`strings rk.so | grep vjezba`),
pa je slaba zaštita - više marker za vježbu nego prava autentikacija.

## Preduvjeti

Linux Mint 21.3 (Ubuntu 22.04 baza) ili slično. Potrebni paketi:

```bash
sudo apt install build-essential netcat-openbsd
sudo apt install chkrootkit rkhunter unhide   # detekcijski alati
```

## Datoteke

| Datoteka     | Opis                                    |
|--------------|-----------------------------------------|
| `rootkit.c`  | izvorni kod rootkita                    |
| `Makefile`   | kompajliranje i pomoćni targeti         |
| `README.md`  | ovaj dokument                           |

## Pokretanje (preko Makefilea)

```bash
make            # kompajlira rk.so
make demo       # pokaže skrivanje: rk_tajna.txt nestaje pod LD_PRELOAD
make load       # pokrene backdoor na portu 4444
make connect    # spoji se na backdoor (lozinka: vjezba123)
make detect     # odradi detekcijske testove
make clean      # pospremi build + test datoteke
```

Za puni efekt na cijeli sustav (svaki `ls`, `ps`):

```bash
make install    # upiše rk.so u /etc/ld.so.preload (sudo) - PRVO SNAPSHOT
make uninstall  # makne preload i ugasi backdoor
```

Ručno kompajliranje bez Makefilea:

```bash
gcc -shared -fPIC -o rk.so rootkit.c -ldl
LD_PRELOAD=$PWD/rk.so ls
```

## Detekcija (za projekt)

Iako rootkit skriva `rk_` stavke, ostavlja tragove koje otkrivaju open-source alati:

- **Otvoreni port:** `ss -ltnp | grep 4444` - backdoor se vidi bez obzira na skrivanje.
- **Preloadana biblioteka:** `cat /etc/ld.so.preload` ili `grep -l rk.so /proc/*/maps`.
- **Neslaganje listinga:** usporedi presretnuti `ls` s alatom koji ne ide preko
  libc-a (npr. statički linkan `busybox ls` ili direktan `getdents64`) - `rk_`
  datoteke se pojave. Klasičan znak userland rootkita.
- **Gotovi alati:**
  - `sudo unhide proc` - lovi skrivene procese usporedbom `/proc` i `ps`,
  - `sudo chkrootkit`,
  - `sudo rkhunter -c`.

## Čišćenje

```bash
make uninstall   # ako si radio 'make install'
make clean       # build artefakti i test datoteke
```

Ako nešto krene po zlu, vrati VM na snapshot.