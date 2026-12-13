# Cross-view demonstracija - skriveni proces i datoteka

Mali, samostalni primjer za pokazivanje userland rootkit tehnike i njezine detekcije. `hold_target` drži skriveni proces i datoteku živima, a u drugom terminalu ih pronalazi cross-view detektor (unhide, rkd ili sličan).

## Datoteke

| Datoteka | Uloga |
|---|---|
| `hider.c` | userland hook (`readdir`/`readdir64`); skriva proces `hidden_proc` i datoteku `hidden_file.txt`, aktivan čim je učitan preko `LD_PRELOAD` |
| `hold_target.c` | sebi postavi ime `hidden_proc`, stvori `hidden_file.txt` i čeka do Ctrl+C |
| `Makefile` | prevođenje |

## Prevođenje

```bash
make
```

Nastaju `hold_target` i `hider.so`. Ne treba root za prevođenje.

## Pokretanje (dva terminala)

Terminal 1 - drži metu živom:

```bash
./hold_target
```

Ispiše PID skrivenog procesa i čeka. Ostavi ga otvorenim.

Terminal 2 - detektor s učitanim hookom:

```bash
sudo env LD_PRELOAD="$PWD/hider.so" unhide-linux brute
```

Očekivani ključni dio ispisa (PID će biti drugačiji):

```text
Found HIDDEN PID: 719
	Command: "hidden_proc"
```

Radi i `sys` metoda (rječitija, isti PID kroz više skeniranja):

```bash
sudo env LD_PRELOAD="$PWD/hider.so" unhide-linux sys
```

Za kraj u terminalu 1 pritisni Ctrl+C - `hold_target` obriše datoteku i izađe.

## Zašto detektor mora imati LD_PRELOAD

Ovo je najvažnija stvar za razumjeti i za obranu.

Userland hook laže **samo procesu u koji je učitan**. `hold_target` sam nema hook u sebi; skrivanje se događa tek kad hook učitaš u detektor. Zato detektor u terminalu 2 mora imati `LD_PRELOAD="$PWD/hider.so"`:

- s hookom: detektorov `readdir` pogled je lažan (ne vidi `hidden_proc`), ali neovisne metode (`kill`, `getpriority`, `getdents64`) vide istinu -> razlika = skriven proces.
- bez hooka: detektor vidi sve normalno i ispravno ne prijavi ništa, jer od njega stvarno ništa nije skriveno.

`sudo env ...` je nužan jer obični `sudo` briše `LD_PRELOAD`; `env` ga postavi nakon sudo-a. Ako ljuska ne nađe `unhide-linux`, daj punu putanju `/usr/sbin/unhide-linux`.

## Veza s pravim rootkitom

- **Tehnika** (hook na `readdir` koji filtrira listu) je stvarna userland rootkit tehnika.
- **Metoda detekcije** (cross-view: lažni put naspram neovisnog) je stvarna anti-rootkit metoda.
- Razlikuje se samo **ubacivanje**: pravi userland rootkit upiše biblioteku u `/etc/ld.so.preload`, pa je svaki novi proces (uključujući detektor) automatski učita. Ovaj primjer to namjerno ne radi, nego hook učitaš samo u detektor - čime ga dovedeš u isto stanje kao da je pokrenut na zaraženom sustavu, bez trajne izmjene.

Kernel rootkit laže i samom kernelu, pa ga neovisni put unutar sustava više ne probija; tada treba detekcija izvana (memorijska forenzika, Volatility). To je sljedeća razina i ovdje se ne dira.

## Ručna potvrda i čišćenje

Da potvrdiš da proces stvarno postoji iako ga filtrirani pogled ne vidi:

```bash
cat /proc/<PID>/comm      # vrati: hidden_proc
```

Čišćenje prevedenih datoteka:

```bash
make clean
```

## Sigurnosna ograničenja

- Nema kernel modula, backdoora, mreže, cron zapisa ni persistencea.
- Ne dira se `/etc/ld.so.preload` ni ijedna sistemska datoteka.
- Skrivanje vrijedi samo unutar procesa u koji je hook ručno učitan.
- Skrivaju se isključivo `hidden_proc` i `hidden_file.txt`.
- Pokretati u izoliranoj VM-i.