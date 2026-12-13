CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic

.PHONY: all ps-test file-test test clean

all: crossview_lab crossview_filter.so

crossview_lab: crossview_lab.c
	$(CC) $(CFLAGS) -o $@ $<

crossview_filter.so: crossview_filter.c
	$(CC) $(CFLAGS) -shared -fPIC -o $@ $< -ldl

ps-test: all
	./crossview_lab ps

file-test: all
	./crossview_lab file

test: all
	@echo "Za stvarni Unhide test potreban je root i paket unhide:"
	@echo "  sudo ./crossview_lab"
	@echo "Za neprivilegirane provjere filtriranih prikaza:"
	@echo "  ./crossview_lab ps"
	@echo "  ./crossview_lab file"

clean:
	rm -f crossview_lab crossview_filter.so crossview_artifact.txt
