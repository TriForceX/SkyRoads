PROJ	=REDUCE_B
DEBUG	=0
CC	=qcl
AS	=qcl
CFLAGS_G	= /AS /W1 /Ze 
CFLAGS_D	= /Zi /Od 
CFLAGS_R	= /O /Ol /Gs /DNDEBUG 
CFLAGS	=$(CFLAGS_G) $(CFLAGS_R)
AFLAGS_G	= /Cl /W2 /P2 
AFLAGS_D	= /Zi 
AFLAGS_R	= /DNDEBUG 
AFLAGS	=$(AFLAGS_G) $(AFLAGS_R)
LFLAGS_G	= /CP:0xfff /NOI /SE:0x80 /ST:0x800 /noext /nonulls
LFLAGS_D	= /CO
LFLAGS_R	= 
LFLAGS	=$(LFLAGS_G) $(LFLAGS_R)
RUNFLAGS	=world0.lbm world1.lbm world2.lbm world3.lbm world4.lbm world5.lbm world6.lbm world7.lbm world8.lbm world9.lbm
OBJS_EXT = 	
LIBS_EXT = 	slib286.lib pack.lib 

.asm.obj: ; $(AS) $(AFLAGS) -c $*.asm

all:	$(PROJ).EXE

reduce_b.obj:	reduce_b.c

convert.obj:	..\lbm\convert.c

$(PROJ).EXE:	reduce_b.obj convert.obj $(OBJS_EXT)
	echo >NUL @<<$(PROJ).crf
reduce_b.obj +
convert.obj +
$(OBJS_EXT)
$(PROJ).EXE

$(LIBS_EXT);
<<
	link $(LFLAGS) @$(PROJ).crf

run: $(PROJ).EXE
	$(PROJ) $(RUNFLAGS)

