.PHONY: all clean install uninstall tncattach

all:
	gcc -Wall -std=gnu11 -static-libgcc tncattach.c Serial.c TCP.c KISS.c TAP.c -o tncattach

rebuild: clean all

clean:
	rm -f tncattach

install:
	@echo "Installing tncattach..."
	install -d $(DESTDIR)//usr/local/bin
	install -Dm755 tncattach $(DESTDIR)//usr/local/bin/tncattach
	@echo "Installing man page..."
	gzip -9 tncattach.8
	install -d $(DESTDIR)//usr/local/share/man/man8
	install -Dm644 tncattach.8.gz $(DESTDIR)//usr/local/share/man/man8/tncattach.8.gz

uninstall:
	@echo "Uninstalling tncattach"
	rm $(DESTDIR)//usr/local/bin/tncattach
	rm $(DESTDIR)//usr/local/share/man/man8/tncattach.8.gz
