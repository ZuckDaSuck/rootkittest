obj-m += lab_stats.o

KDIR   ?= /lib/modules/$(shell uname -r)/build
PWD    := $(shell pwd)
MODULE := lab_stats

# --- build ---
all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

# --- rad s modulom ---
# ucitaj modul u kernel
load: all
	sudo insmod $(MODULE).ko
	@echo "[+] Ucitano. Provjeri: cat /proc/lab_stats"

# ukloni modul iz kernela
unload:
	sudo rmmod $(MODULE)

# procitaj izlaz /proc datoteke
show:
	cat /proc/lab_stats

# ponovno ucitaj (skini pa ucitaj)
reload: unload load

# zadnje poruke iz kernel loga (pr_info/pr_err)
log:
	sudo dmesg | tail -n 15

.PHONY: all clean load unload show reload log
