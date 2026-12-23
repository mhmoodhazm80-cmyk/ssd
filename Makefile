CC ?= gcc
CFLAGS ?= -O2 -Wall

linux:
	$(CC) $(CFLAGS) core/genius_core.c gui/linux_gtk.c \
	  $$(pkg-config --cflags --libs gtk+-3.0) -lpthread -o genius-ssd-lab

deb:
	chmod +x build_deb.sh && ./build_deb.sh

win:
	x86_64-w64-mingw32-gcc $(CFLAGS) -municode -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 \
	  core/genius_core.c gui/windows_gui.c \
	  -o GeniusSSDLab-Windows-x64.exe -lgdi32 -lcomctl32 -lole32 -lrpcrt4 -mwindows

clean:
	rm -rf genius-ssd-lab GeniusSSDLab-Windows-x64.exe build_pkg *.deb
