CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic

.PHONY: all hold clean

all: hold_target hider.so

hold_target: hold_target.c
	$(CC) $(CFLAGS) -o $@ $<

hider.so: hider.c
	$(CC) $(CFLAGS) -shared -fPIC -o $@ $< -ldl

# Drzi skriveni proces i datoteku zivima; detektor pokreni u drugom terminalu:
#   sudo env LD_PRELOAD="$PWD/hider.so" unhide-linux brute
hold: all
	./hold_target

clean:
	rm -f hold_target hider.so hidden_file.txt