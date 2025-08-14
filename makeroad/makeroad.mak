PROJ	=MAKEROAD
DEBUG	=0
CC	=qcl
AS	=qcl
CFLAGS_G	= /AS /W2 /Ze 
CFLAGS_D	= /Zi /Od 
CFLAGS_R	= /O /Ol /Gs /DNDEBUG 
CFLAGS	=$(CFLAGS_G) $(CFLAGS_R)
AFLAGS_G	= /Cl /W2 /P2 
AFLAGS_D	= /Zi /l 
AFLAGS_R	= /DNDEBUG 
AFLAGS	=$(AFLAGS_G) $(AFLAGS_R)
LFLAGS_G	= /CP:0xfff /NOI /NOE /SE:0x80 /ST:0x800 
LFLAGS_D	= /CO 
LFLAGS_R	= 
LFLAGS	=$(LFLAGS_G) $(LFLAGS_R)
RUNFLAGS	=
OBJS_EXT = 	
LIBS_EXT = 	..\..\..\lib\pack.lib ..\..\..\lib\slib286.lib 

.asm.obj: ; $(AS) $(AFLAGS) -c $*.asm

all:	$(PROJ).EXE

makeroad.obj:	makeroad.c

$(PROJ).EXE:	makeroad.obj $(OBJS_EXT)
	echo >NUL @<<$(PROJ).crf
makeroad.obj +
$(OBJS_EXT)
$(PROJ).EXE

$(LIBS_EXT);
<<
	link $(LFLAGS) @$(PROJ).crf

run: $(PROJ).EXE
	$(PROJ) $(RUNFLAGS)

