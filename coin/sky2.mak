PROJ	=SKY_COIN
DEBUG	=0
CC	=qcl
AS	=qcl
CFLAGS_G	= /AS /W1 /Ze /G2 
CFLAGS_D	= /Zi /Od 
CFLAGS_R	= /Od /Gs /DNDEBUG 
CFLAGS	=$(CFLAGS_G) $(CFLAGS_R)
AFLAGS_G	= /Cl /W2 /P2 
AFLAGS_D	= /Zi 
AFLAGS_R	= /DNDEBUG 
AFLAGS	=$(AFLAGS_G) $(AFLAGS_R)
LFLAGS_G	= /CP:0xfff /NOI /SE:0x80 /ST:0x800 /nodef /nonulls /m
LFLAGS_D	= /CO /m
LFLAGS_R	= 
LFLAGS	=$(LFLAGS_G) $(LFLAGS_R)
RUNFLAGS	=ahti_9.ro
OBJS_EXT = 	
LIBS_EXT = 	slib286.lib pack.lib 

.asm.obj: ; $(AS) $(AFLAGS) -c $*.asm

all:	$(PROJ).EXE

sky2.obj:	sky2.c

game.obj:	game.c

trek.obj:	..\trek.asm

miscasm.obj:	miscasm.asm

egaimage.obj:	..\egaimage.asm

intro.obj:	intro.c

adlib.obj:	..\adlib.asm

blaster.obj:	..\blaster.asm

setup.obj:	setup.c

$(PROJ).EXE:	sky2.obj game.obj trek.obj miscasm.obj egaimage.obj intro.obj adlib.obj \
	blaster.obj setup.obj $(OBJS_EXT)
	echo >NUL @<<$(PROJ).crf
sky2.obj +
game.obj +
trek.obj +
miscasm.obj +
egaimage.obj +
intro.obj +
adlib.obj +
blaster.obj +
setup.obj +
$(OBJS_EXT)
$(PROJ).EXE

$(LIBS_EXT);
<<
	link $(LFLAGS) @$(PROJ).crf

run: $(PROJ).EXE
	$(PROJ) $(RUNFLAGS)

