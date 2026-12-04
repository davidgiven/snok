all: snok.d64

snok.prg: snok.c
	mos-pet-clang -fno-inline -Os $< -o $@ -g

snok.d64: snok.prg
	c1541 -format "snok,01" d64 snok.d64 -write snok.prg
