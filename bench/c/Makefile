CC = clang
PKG_CFLAGS := $(shell pkg-config --cflags gtk4 libadwaita-1)
PKG_LIBS   := $(shell pkg-config --libs gtk4 libadwaita-1)
CFLAGS     := -std=c23 -O3 -march=native -flto=full -ffunction-sections -fdata-sections $(PKG_CFLAGS)
LDFLAGS    := -flto=full -Wl,--gc-sections $(PKG_LIBS)

all: bench_c bench_c_unstripped

bench_c_unstripped: main.c
	$(CC) $(CFLAGS) main.c -o bench_c_unstripped $(LDFLAGS)

bench_c: main.c
	$(CC) $(CFLAGS) main.c -o bench_c $(LDFLAGS) -s

clean:
	rm -f bench_c bench_c_unstripped
