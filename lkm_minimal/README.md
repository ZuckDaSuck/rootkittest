# lab_stats

Jednostavan edukacijski Linux kernel modul (LKM) koji stvara datoteku
`/proc/lab_stats`. Pri čitanju prikazuje uptime sustava i broj prikazivanja
sadržaja.

Modul ne skriva procese, datoteke niti vlastito učitavanje. Namijenjen je
isključivo učenju osnova razvoja Linux kernel modula u izoliranom VM-u.

## Datoteke

- `lab_stats.c` — izvorni kod modula
- `Makefile` — naredbe za kompajliranje i čišćenje

## Zahtjevi

- Linux Mint ili slična Debian/Ubuntu distribucija
- Alati za kompajliranje
- Headeri za trenutno aktivni kernel
- Administratorske privilegije za učitavanje i uklanjanje modula

Instalacija zahtjeva:

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r)