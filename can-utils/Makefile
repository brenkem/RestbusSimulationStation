DESTDIR ?=
PREFIX ?= /usr/local
LIBDIR ?= /usr/include
SHMLIB ?= /usr/local/lib

MAKEFLAGS = -k

CFLAGS    = -O2 -Wall -Wno-parentheses \
	    -fno-strict-aliasing

CPPFLAGS += -Iinclude \
	    -D_FILE_OFFSET_BITS=64 \
	    -DSO_RXQ_OVFL=40 \
	    -DPF_CAN=29 \
	    -DAF_CAN=PF_CAN

PROGRAMS = can-calc-bit-timing candump cansniffer cansend canplayer \
		cangen canbusload cangw canfdtest \
		canserver framecmd framelist sniff \
		configtocan configtoupdater canupdater \
		arxmltoxml41

LIB = stdrss.h liblib.h

all: $(PROGRAMS)

clean:
	rm -f $(PROGRAMS) *.o

install:
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	cp -f $(LIB) $(LIBDIR)
	cp -f $(PROGRAMS) $(DESTDIR)$(PREFIX)/bin

distclean:
	rm -f $(PROGRAMS) *.o *~

cansend.o:	lib.h
cangen.o:	lib.h
candump.o:	lib.h
sniff.o:	lib.h
canplayer.o:	lib.h
canlogserver.o:	lib.h
canbusload.o:	lib.h
log2long.o:	lib.h
log2asc.o:	lib.h
asc2log.o:	lib.h
canframelen.o:  canframelen.h
framecmd.o:	lib.h
framelist.o:	lib.h

cansend:	cansend.o	lib.o
cangen:		cangen.o	lib.o
candump:	candump.o	lib.o
sniff:		sniff.o		lib.o
canplayer:	canplayer.o	lib.o
canlogserver:	canlogserver.o	lib.o
log2long:	log2long.o	lib.o
log2asc:	log2asc.o	lib.o
asc2log:	asc2log.o	lib.o
canbusload:	canbusload.o	canframelen.o
framecmd:	framecmd.o	lib.o
framelist:	framelist.o 	lib.o
canserver:
configtocan:
configtoupdater:

canupdater:
#	gcc -L. -Wl,-rpath=$(SHMLIB) -Wall -o canupdater canupdater.c -lfunc
	cc -O2 -Wno-parentheses -fno-strict-aliasing -Iinclude -D_FILE_OFFSET_BITS=64 -DSO_RXQ_OVFL=40 -DPF_CAN=29 -DAF_CAN=PF_CAN -Llibfunc -Wl,-rpath=/usr/local/lib -Wall -o canupdater canupdater.c -lfunc

arxmltoxml41:
	gcc arxmltoxml41.c -I/usr/include/libxml2 -lxml2 -o arxmltoxml41
