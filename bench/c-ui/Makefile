CC = clang
PKG_CFLAGS := $(shell pkg-config --cflags gtk4 libadwaita-1)
PKG_LIBS   := $(shell pkg-config --libs gtk4 libadwaita-1)
CFLAGS     := -std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections -Wall -Wextra $(PKG_CFLAGS)
LDFLAGS    := -flto=full -Wl,--gc-sections $(PKG_LIBS)

all: bench_c_ui bench_c_ui_unstripped

bench_c_ui_unstripped: main.c window.ui
	$(CC) $(CFLAGS) main.c -o bench_c_ui_unstripped $(LDFLAGS)

bench_c_ui: main.c window.ui
	$(CC) $(CFLAGS) main.c -o bench_c_ui $(LDFLAGS) -s

clean:
	rm -f bench_c_ui bench_c_ui_unstripped
