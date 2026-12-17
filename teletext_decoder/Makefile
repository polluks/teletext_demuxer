VERSION     =   1

CC = ppc-morphos-gcc
CFLAGS = -noixemul -nostartfiles -O2 -fomit-frame-pointer -mno-prototype -mcpu=604e -mmultiple
CFLAGS += -W -Wall -Wpointer-arith -Wno-parentheses
LD = ppc-morphos-gcc
LDFLAGS = -nostartfiles -noixemul
LIBS = -labox -lm -lmath
STRIP = ppc-morphos-strip --remove-section .comment
VER := $(shell grep "define VERS " class_version.h | cut -d " " -f 5 | tr -d "\042" )
OUTPUT = teletext.decoder
OBJS = teletext.decoder.o

.PHONY: all clean install

all: $(OUTPUT)

clean:
	-rm -rf $(OBJS) *.bak *.s *.db $(OUTPUT) data

install: all
	mkdir -p /SYS/MorphOS/Classes/Multimedia
	cp $(OUTPUT) /SYS/MorphOS/Classes/Multimedia/
	-flushlib $(OUTPUT)

$(OUTPUT).db: $(OBJS) data
	$(LD) $(LDFLAGS) $(OBJS) $(LIBS) -o $(OUTPUT).db
	ppc-morphos-objcopy --add-section .dtcode=data $(OUTPUT).db
	ppc-morphos-objcopy --set-section-flags .dtcode=readonly $(OUTPUT).db

$(OUTPUT): $(OUTPUT).db
	$(STRIP) $(OUTPUT).db -o $(OUTPUT)

data.db: data.c class_version.h
	ppc-morphos-gcc -noixemul -s -O2 -nostdlib -o data.db data.c -labox

data: data.db
	ppc-morphos-objcopy -R .comment data.db data

teletext.decoder.o: teletext.decoder.c ../teletext_demuxer/teletext.demuxer.h class_version.h
	$(CC) $(CFLAGS) -c $<
