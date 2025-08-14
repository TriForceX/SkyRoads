.286
		.model  small,c


;=======D E C L A R A T I O N S===============================================

EXTRN   Road_Dat        :BYTE
EXTRN   Vga             :WORD
EXTRN   Background_Seg  :WORD

PUBLIC  initvid
PUBLIC  video
PUBLIC  PicDatSegments


;=======S T R U C T U R E S===================================================

table_t STRUC
slab    dw      ?
inside  dw      ?
outside dw      ?
front   dw      ?
tunnel  dw      ?
dwall   dw      ?
table_t ENDS

col_t   STRUC
vgaleft db      ?
vgaright db     ?
egaleft db      ?
egaright db     ?
col_t   ENDS


;=======D E F I N I T I O N S=================================================

EGAPORT             equ     3ceh
LINE0               equ     32
MINX                equ     110
MAXX                equ     MINX+319
CARW                equ     29
CARH                equ     24
GROUNDZ             equ     80
MINZ                equ     GROUNDZ-CARH-36
MAXZ                equ     MINZ-1+138
ROOFZ               equ     GROUNDZ+20
PLATEDEPTH          equ     7
ROWS                equ     11
VIRTUAL_ROWS        equ     ROWS+2
GROUNDROWS          equ     4
COLS                equ     7
PHASES              equ     8
PHAS                equ     3           ;log2(PHASES)
ELEMENTS            equ     20
SHADOWS             equ     5
SHDCONST            equ     5
INDEXSIZE           equ     VIRTUAL_ROWS*(COLS/2+1)*(SIZE table_t)
PLATEW              equ     46
SHDH                equ     9
SHDZDIF             equ     8
TUNNEL              equ     1
WALL                equ     2
DWALL               equ     4
WALLROOFCOL         equ     61
WALLRIGHTCOL        equ     64
PLATESIDECOL0       equ     31
PLATEFRONTCOL0      equ     16
ARCHINSIDECOL       equ     65
TUNNELINSIDECOL     equ     67

b                   equ     byte ptr
w                   equ     word ptr
ofs                 equ     offset


;=======G L O B A L   D A T A=================================================

					.data?

X                   dw      1 dup(?)
Y                   dw      1 dup(?)
Z                   dw      1 dup(?)
CarPtr              dd      1 dup(?)
AllScreen           dw      1 dup(?)
ShadowH             dw      1 dup(?)
VideoPageSeg        dw      1 dup(?)

CopyBackround       dw      1 dup(?)
DrawLeft            dw      1 dup(?)
DrawRight           dw      1 dup(?)
Car                 dw      1 dup(?)
Draw                dw      1 dup(?)
FindFrag            dw      1 dup(?)

Rows                dw      1 dup(?)
Columns             dw      1 dup(?)
Side                dw      1 dup(?)
Half                dw      1 dup(?)
RowPtr              dw      1 dup(?)
Height              dw      1 dup(?)
FrontHeight         dw      1 dup(?)
SideHeight          dw      1 dup(?)
DiagHeight          dw      1 dup(?)
Color               dw      1 dup(?)
FrontColor          dw      1 dup(?)
SideColor           dw      1 dup(?)
Color1              dw      1 dup(?)
FrontColor1         dw      1 dup(?)
IndexSeg            dw      1 dup(?)
LastIndexSeg        dw      1 dup(?)
IndexOfsDif         dw      1 dup(?)
SrcSeg              dw      1 dup(?)
DestSeg             dw      1 dup(?)
LastY               dw      1 dup(?)
CarOfs              dw      1 dup(?)
LastCarOfs          dw      1 dup(?)
ShdOfs              dw      1 dup(?)
LastShdOfs          dw      1 dup(?)
ElmCoord            dw      1 dup(?)

PicDatSegments      dw      PHASES dup (?)
CarMask             db      (CARH+SHDH)*CARW dup (?)
LastCarMask         db      (CARH+SHDH)*CARW dup (?)

					.data

LeftEndMask         db      000h,080h,0c0h,0e0h,0f0h,0f8h,0fch,0feh
RightEndMask        db      000h,001h,003h,007h,00fh,01fh,03fh,07fh

ColInfo             col_t   <00,00,00,00>
					col_t   <01,01,06,06>
					col_t   <02,02,02,02>
					col_t   <03,03,06,06>
					col_t   <04,04,06,06>
					col_t   <05,05,06,06>
					col_t   <06,06,06,06>
					col_t   <07,07,06,06>
					col_t   <08,08,08,08>
					col_t   <09,09,09,09>
					col_t   <10,10,10,10>
					col_t   <11,11,06,06>
					col_t   <12,12,12,12>
					col_t   <13,13,06,06>
					col_t   <14,14,06,06>
					col_t   <15,15,06,06>
					col_t   <16,16,11,11>
					col_t   <17,17,11,11>
					col_t   <18,18,11,11>
					col_t   <19,19,11,11>
					col_t   <20,20,11,11>
					col_t   <21,21,11,11>
					col_t   <22,22,11,11>
					col_t   <23,23,11,11>
					col_t   <24,24,11,11>
					col_t   <25,25,11,11>
					col_t   <26,26,11,11>
					col_t   <27,27,11,11>
					col_t   <28,28,11,11>
					col_t   <29,29,11,11>
					col_t   <30,30,11,11>
					col_t   <31,46,03,08>
					col_t   <32,47,03,08>
					col_t   <33,48,03,08>
					col_t   <34,49,03,08>
					col_t   <35,50,03,08>
					col_t   <36,51,03,08>
					col_t   <37,52,03,08>
					col_t   <38,53,03,08>
					col_t   <39,54,03,08>
					col_t   <40,55,03,08>
					col_t   <41,56,03,08>
					col_t   <42,57,03,08>
					col_t   <43,58,03,08>
					col_t   <44,59,03,08>
					col_t   <45,60,03,08>
					col_t   <46,00,00,00>
					col_t   <47,00,00,00>
					col_t   <48,00,00,00>
					col_t   <49,00,00,00>
					col_t   <50,00,00,00>
					col_t   <51,00,00,00>
					col_t   <52,00,00,00>
					col_t   <53,00,00,00>
					col_t   <54,00,00,00>
					col_t   <55,00,00,00>
					col_t   <56,00,00,00>
					col_t   <57,00,00,00>
					col_t   <58,00,00,00>
					col_t   <59,00,00,00>
					col_t   <60,00,00,00>
					col_t   <61,61,07,07>
					col_t   <62,62,11,11>
					col_t   <63,64,03,08>
					col_t   <64,00,00,00>
					col_t   <65,65,08,08>
					col_t   <66,66,11,11>
					col_t   <67,67,08,08>
					col_t   <71,70,02,10>;68
					col_t   <70,69,02,10>;69
					col_t   <69,68,02,10>;70
					col_t   <68,69,10,02>;71
					col_t   <69,70,10,02>;72
					col_t   <70,71,10,02>;73

XLimits             dw      (MAXZ-MINZ+1-9) dup (0)
					dw      89,111,123,133,138,143,148,153,158

Mirror              db      000h,080h,040h,0c0h,020h,0a0h,060h,0e0h
					db      010h,090h,050h,0d0h,030h,0b0h,070h,0f0h
					db      008h,088h,048h,0c8h,028h,0a8h,068h,0e8h
					db      018h,098h,058h,0d8h,038h,0b8h,078h,0f8h
					db      004h,084h,044h,0c4h,024h,0a4h,064h,0e4h
					db      014h,094h,054h,0d4h,034h,0b4h,074h,0f4h
					db      00ch,08ch,04ch,0cch,02ch,0ach,06ch,0ech
					db      01ch,09ch,05ch,0dch,03ch,0bch,07ch,0fch
					db      002h,082h,042h,0c2h,022h,0a2h,062h,0e2h
					db      012h,092h,052h,0d2h,032h,0b2h,072h,0f2h
					db      00ah,08ah,04ah,0cah,02ah,0aah,06ah,0eah
					db      01ah,09ah,05ah,0dah,03ah,0bah,07ah,0fah
					db      006h,086h,046h,0c6h,026h,0a6h,066h,0e6h
					db      016h,096h,056h,0d6h,036h,0b6h,076h,0f6h
					db      00eh,08eh,04eh,0ceh,02eh,0aeh,06eh,0eeh
					db      01eh,09eh,05eh,0deh,03eh,0beh,07eh,0feh
					db      001h,081h,041h,0c1h,021h,0a1h,061h,0e1h
					db      011h,091h,051h,0d1h,031h,0b1h,071h,0f1h
					db      009h,089h,049h,0c9h,029h,0a9h,069h,0e9h
					db      019h,099h,059h,0d9h,039h,0b9h,079h,0f9h
					db      005h,085h,045h,0c5h,025h,0a5h,065h,0e5h
					db      015h,095h,055h,0d5h,035h,0b5h,075h,0f5h
					db      00dh,08dh,04dh,0cdh,02dh,0adh,06dh,0edh
					db      01dh,09dh,05dh,0ddh,03dh,0bdh,07dh,0fdh
					db      003h,083h,043h,0c3h,023h,0a3h,063h,0e3h
					db      013h,093h,053h,0d3h,033h,0b3h,073h,0f3h
					db      00bh,08bh,04bh,0cbh,02bh,0abh,06bh,0ebh
					db      01bh,09bh,05bh,0dbh,03bh,0bbh,07bh,0fbh
					db      007h,087h,047h,0c7h,027h,0a7h,067h,0e7h
					db      017h,097h,057h,0d7h,037h,0b7h,077h,0f7h
					db      00fh,08fh,04fh,0cfh,02fh,0afh,06fh,0efh
					db      01fh,09fh,05fh,0dfh,03fh,0bfh,07fh,0ffh

ShdShapes           db      0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0
					db      0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0
					db      0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0
					db      0,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,0,0
					db      0,0,1,1,1,1,1,0,0,0,1,1,1,1,1,1,1,0,0,0,1,1,1,1,1,1,0,0,0

					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0
					db      0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0
					db      0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0
					db      0,0,0,0,0,1,1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,1,1,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,1,1,1,0,1,1,1,1,1,0,1,1,1,1,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,1,1,1,0,1,1,1,0,1,1,1,1,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,1,1,0,1,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
					db      0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

HeightTab           db      1,2,3,3,4,4,1,1

ElmDraw             dw      plate,tunneld,wall,arch,dblwall,darch
					dw      nilfn,nilfn,nilfn,nilfn,nilfn,nilfn
					dw      nilfn,nilfn,nilfn,nilfn


;=======C O D E===============================================================

		.code

;*******Initialize data for video soft**

initvid proc    near

		push    si
		push    di

		call    expand

		mov     CopyBackround,ofs vgacopy
		mov     DrawLeft,ofs vgadrwl
		mov     DrawRight,ofs vgadrwr
		mov     Car,ofs vgacar
		cmp     Vga,1
		jz      iv2
		mov     CopyBackround,ofs egacopy
		mov     DrawLeft,ofs egadrwl
		mov     DrawRight,ofs egadrwr
		mov     Car,ofs egacar
		call    convega
		mov     dx,EGAPORT
		mov     ax,5
		out     dx,ax
		mov     ax,0f01h
		out     dx,ax
		mov     ax,3
		out     dx,ax

iv2:    pop     di
		pop     si
		ret

initvid endp


;*******Draw the trek & car*************

video   proc    near x,y,z,carptr:FAR PTR BYTE,allscreen,shadowh,videopageseg

		push    si                      ;enter
		push    di                      ;
		push    bp                      ;
		push    ds                      ;

		mov     ax,x                    ;copy parameters
		mov     X,ax                    ;
		mov     ax,y                    ;
		mov     Y,ax                    ;
		mov     ax,z                    ;
		mov     Z,ax                    ;
		mov     ax,w carptr             ;
		mov     w CarPtr,ax             ;
		mov     ax,w carptr+2           ;
		mov     w CarPtr+2,ax           ;
		mov     ax,allscreen            ;
		mov     AllScreen,ax            ;
		mov     ax,shadowh              ;
		mov     ShadowH,ax              ;
		mov     ax,videopageseg         ;
		mov     VideoPageSeg,ax         ;

		call    CopyBackround           ;clear screen

		mov     ax,VideoPageSeg         ;set destination
		mov     cx,LINE0*320/16         ;
		cmp     Vga,0                   ;
		jnz     @f                      ;
		shr     cx,3                    ;
@@:     add     ax,cx                   ;
		mov     es,ax                   ;

		mov     bp,ofs Road_Dat         ;bp=ptr to road data
		mov     ax,Y                    ;
		shr     ax,PHAS                 ;
		mov     cx,COLS*2               ;
		mul     cx                      ;
		add     bp,ax                   ;
		add     bp,(ROWS-4)*COLS*2      ;

@@:     mov     bx,Y                    ;ds=base segment of road shape data
		and     bx,PHASES-1             ;      in current phase (Y & PHASES-1)
		shl     bx,1                    ;
		mov     ds,PicDatSegments[bx]   ;
		xor     di,di                   ;di=index pointer
		mov     ss:Half,0

		mov     ss:Rows,ROWS            ;init row counter

vi0:    mov     ss:Side,0               ;take the left side
		mov     ax,ss:DrawLeft          ;
		mov     ss:Draw,ax              ;
		cmp     ss:Rows,GROUNDROWS
		jnz     vi1
		push    di
		mov     di,ROWS*(COLS/2+1)*(SIZE table_t)
		cmp     ss:Half,0
		jz      vi1
		mov     di,(ROWS+1)*(COLS/2+1)*(SIZE table_t)

vi1:    mov     ss:Columns,COLS/2+1     ;init col counter

vi2:    mov     bl,[bp+1]               ;draw given element
		and     bx,0fh                  ;
		shl     bx,1                    ;
		call    ss:ElmDraw[bx]          ;

@@:     add     di,SIZE table_t         ;next col
		add     bp,2                    ;
		cmp     ss:Side,0               ;
		jz      @f                      ;
		sub     bp,2+2                  ;
@@:     dec     ss:Columns              ;
		jnz     vi2                     ;

		sub     di,(COLS/2+1)*SIZE table_t;right side
		add     bp,(COLS/2-1)*2         ;
		mov     ax,ss:DrawRight         ;
		mov     ss:Draw,ax              ;
		inc     ss:Side                 ;
		cmp     ss:Side,2               ;
		jb      vi1                     ;

		cmp     ss:Rows,GROUNDROWS
		jnz     @f
		pop     di
		inc     ss:Half
		cmp     ss:Half,2
		jae     @f
		sub     bp,(COLS/2+1)*2
		call    ss:Car
		jmp     vi0

@@:     add     di,(COLS/2+1)*SIZE table_t;next row
		sub     bp,(2*COLS-3)*2         ;
		dec     ss:Rows                 ;
		jz      $+5                     ;
		jmp     vi0                     ;

		mov     ax,1
		call    copydif

		mov     ax,ss
		mov     ds,ax
		mov     es,ax
		mov     ax,Y
		mov     LastY,ax
		mov     ax,CarOfs
		mov     LastCarOfs,ax
		mov     ax,ShdOfs
		mov     LastShdOfs,ax
		mov     si,ofs CarMask
		mov     di,ofs LastCarMask
		mov     cx,(CARH+SHDH)*CARW/2
		rep     movsw

		pop     ds
		pop     bp
		pop     di
		pop     si
		ret

video   endp


;*******Construct road elements*********

;-------Plate---------------------------

plate   proc    near

		mov     al,[bp]
		and     al,0fh
		jz      plret

		mov     si,[di].slab
		mov     [si],al
		call    ss:Draw                 ;ground
		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		test    b [bp],0fh
		pop     bp
		jnz     @f
		mov     al,[bp]
		and     al,0fh
		add     al,PLATESIDECOL0-1
		mov     [si],al
		call    ss:Draw                 ;right side
		jmp     short pl1
@@:     call    skip

pl1:    test    b [bp-COLS*2],0fh
		jnz     plret
		mov     al,[bp]
		and     al,0fh
		add     al,PLATEFRONTCOL0-1
		mov     [si],al
		call    ss:Draw                 ;front

plret:  ret

plate   endp

;-------Wall----------------------------

wall    proc    near

		call    plate

		cmp     b [bp-COLS*2+1],WALL
		jae     w1
		mov     si,[di].front
		call    ss:Draw                 ;front

w1:     mov     si,[di].outside
		mov     al,[bp]
		shr     al,4
		jnz     @f
		mov     al,WALLROOFCOL
@@:     mov     [si],al
		call    ss:Draw                 ;roof

		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		cmp     b [bp+1],WALL
		pop     bp
		jae     wret
		call    ss:Draw                 ;right side

wret:   ret

wall    endp

;-------Arch----------------------------

arch    proc    near

		call    plate
		cmp     b [bp-COLS*2+1],WALL
		jae     @f
		mov     si,[di].inside
		mov     b [si],ARCHINSIDECOL
		call    ss:Draw                 ;inside

@@:     mov     si,[di].outside
		mov     al,[bp]
		shr     al,4
		jnz     @f
		mov     al,WALLROOFCOL
@@:     mov     [si],al
		call    ss:Draw                 ;roof

		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		cmp     b [bp+1],WALL
		pop     bp
		jae     ar1
		call    ss:Draw                 ;right side

ar1:    cmp     b [bp-COLS*2+1],WALL
		jae     arret
		mov     si,[di].front
		call    skip                    ;skip wallfront
		call    ss:Draw                 ;front (left side)
		call    ss:Draw                 ;front (right side)

arret:  ret

arch    endp

;-------Dblwall-------------------------

dblwall proc    near

		call    plate

		cmp     b [bp-COLS*2+1],WALL
		jae     dw1
		mov     si,[di].front
		call    ss:Draw                 ;front

dw1:    mov     si,[di].outside
		call    skip                    ;skip lower roof

		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		cmp     b [bp+1],WALL
		pop     bp
		jae     dw2
		call    ss:Draw                 ;lower right side

dw2:    mov     si,[di].dwall
		mov     al,[bp]
		shr     al,4
		jnz     @f
		mov     al,WALLROOFCOL
@@:     mov     [si],al
		call    ss:Draw                 ;roof

		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		cmp     b [bp+1],DWALL
		pop     bp
		jae     dw3
		call    ss:Draw                 ;higher side
		jmp     short dw4
dw3:    call    skip

dw4:    cmp     b [bp-COLS*2+1],DWALL
		jae     dwret
		call    ss:Draw                 ;higher front

dwret:  ret

dblwall endp

;-------Darch---------------------------

darch   proc    near

		call    plate
		cmp     b [bp-COLS*2+1],WALL
		jae     @f
		mov     si,[di].inside
		mov     b [si],ARCHINSIDECOL
		call    ss:Draw                 ;inside

@@:     mov     si,[di].outside
		call    skip                    ;skip lower roof

		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		cmp     b [bp+1],WALL
		pop     bp
		jae     dar1
		call    ss:Draw                 ;lower right side

dar1:   cmp     b [bp-COLS*2+1],WALL
		jae     dar2
		mov     si,[di].front
		call    skip                    ;skip wallfront
		call    ss:Draw                 ;lower front (left side)
		call    ss:Draw                 ;lower front (right side)

dar2:   mov     si,[di].dwall
		mov     al,[bp]
		shr     al,4
		jnz     @f
		mov     al,WALLROOFCOL
@@:     mov     [si],al
		call    ss:Draw                 ;roof

		push    bp
		mov     bx,ss:Side
		shl     bx,2
		neg     bx
		add     bx,2
		add     bp,bx
		cmp     b [bp+1],DWALL
		pop     bp
		jae     dar3
		call    ss:Draw                 ;higher side
		jmp     short dar4
dar3:   call    skip

dar4:   cmp     b [bp-COLS*2+1],DWALL
		jae     daret
		call    ss:Draw                 ;higher front

daret:  ret

darch   endp

;-------Tunnel--------------------------

tunneld proc    near

		call    plate
		cmp     b [bp-COLS*2+1],TUNNEL
		jae     @f
		mov     si,[di].inside
		mov     b [si],TUNNELINSIDECOL
		call    ss:Draw                 ;inside

@@:     mov     si,[di].tunnel
		call    ss:Draw                 ;roof1
		call    ss:Draw                 ;roof2
		call    ss:Draw                 ;roof3
		call    ss:Draw                 ;roof4
		call    ss:Draw                 ;roof5
		call    ss:Draw                 ;roof6
		cmp     b [bp-COLS*2+1],TUNNEL
		jae     trret
		call    ss:Draw                 ;front (left side)
		call    ss:Draw                 ;front (left side)

trret:  ret

tunneld endp


;*******Draw given element of the road**

;-------EGAdraw an element on left------

egadrwl proc    near

		push    di
		push    bp

		mov     dx,EGAPORT

		xor     bh,bh
		xor     ch,ch
		lodsb                           ;color
		mov     bl,al
		shl     bx,2
		mov     al,ss:ColInfo[bx].egaleft
		xor     bh,bh

		mov     ah,al
		xor     al,al
		out     dx,ax                   ;color ok
		lodsw                           ;vram base
		mov     di,ax

ed1:    lodsb                           ;xdif
		cmp     al,0ffh
		jz      edret
		xor     ah,ah
		mov     bp,di                   ;push di
		sub     di,ax
		lodsb                           ;beginmask
		mov     ah,al
		lodsb                           ;length of the rest of line
		mov     cl,al
		mov     bl,al
		shr     cl,3
		and     bl,7
		mov     al,8
		out     dx,ax
		inc     b es:[di]               ;beginmask ok
		inc     di
		mov     ah,0ffh
		out     dx,ax
		rep     stosb                   ;line ok
		mov     ah,ss:LeftEndMask[bx]
		out     dx,ax
		inc     b es:[di]               ;endmask ok
		mov     di,bp                   ;pop di
		add     di,40                   ;y++
		jmp     ed1

edret:  pop     bp
		pop     di
		ret

egadrwl endp

;-------EGAdraw an element on right-----

egadrwr proc    near

		push    di
		push    bp

		mov     dx,EGAPORT

		xor     bh,bh
		xor     ch,ch
		lodsb                           ;color
		mov     bl,al
		shl     bx,2
		mov     al,ss:ColInfo[bx].egaright
		xor     bh,bh

		mov     ah,al
		xor     al,al
		out     dx,ax                   ;color ok
		lodsw                           ;vram base
		mov     di,ax
		dec     di

ed1:    lodsb                           ;xdif
		cmp     al,0ffh
		jz      edret
		xor     ah,ah
		mov     bp,di                   ;push di
		add     di,ax
		lodsb                           ;beginmask
		mov     bl,al
		mov     ah,ss:Mirror[bx]
		lodsb                           ;length of the rest of line
		mov     cl,al
		mov     bl,al
		shr     cl,3
		and     bl,7
		mov     al,8
		out     dx,ax
		inc     b es:[di]               ;beginmask ok
		dec     di
		mov     ah,0ffh
		out     dx,ax
		std
		rep     stosb                   ;line ok
		cld
		mov     ah,ss:RightEndMask[bx]
		out     dx,ax
		inc     b es:[di]               ;endmask ok
		mov     di,bp                   ;pop di
		add     di,40                   ;y++
		jmp     ed1

edret:  pop     bp
		pop     di
		ret

egadrwr endp

;-------VGAdraw an element on left------

vgadrwl proc    near

		push    di
		push    bp

		xor     ch,ch
		lodsb                           ;color
		mov     bl,al
		xor     bh,bh
		shl     bx,2
		mov     al,ss:ColInfo[bx].vgaleft

		mov     dl,al                   ;dl=color
		lodsw                           ;vram base
		mov     di,ax
		xor     ah,ah

vd1:    lodsb                           ;xdif
		cmp     al,0ffh
		jz      vdret
		mov     bp,di                   ;push di
		sub     di,ax
		lodsb                           ;length of the line
		inc     si
		mov     cl,al
		mov     al,dl

		shr     cx,1                    ;draw line using stosw
		jnc     @f                      ;
		stosb                           ;
@@:     mov     ah,al                   ;
		rep     stosw                   ;
		xor     ah,ah                   ;

		mov     di,bp                   ;pop di
		add     di,320                  ;y++
		jmp     vd1

vdret:  pop     bp
		pop     di
		ret

vgadrwl endp

;-------VGAdraw an element on right-----

vgadrwr proc    near

		push    di
		push    bp

		xor     ch,ch
		lodsb                           ;color
		mov     bl,al
		xor     bh,bh
		shl     bx,2
		mov     al,ss:ColInfo[bx].vgaright

		mov     dl,al                   ;dl=color
		lodsw                           ;vram base
		mov     di,ax
		dec     di
		xor     ah,ah

vd1:    lodsb                           ;xdif
		cmp     al,0ffh
		jz      vdret
		mov     bp,di                   ;push di
		add     di,ax
		lodsb                           ;length of the line
		inc     si
		mov     cl,al
		mov     al,dl
		std

		shr     cx,1                    ;draw line using stosw
		jnc     @f                      ;
		stosb                           ;
@@:     dec     di                      ;
		mov     ah,al                   ;
		rep     stosw                   ;
		xor     ah,ah                   ;

		cld
		mov     di,bp                   ;pop di
		add     di,320                  ;y++
		jmp     vd1

vdret:  pop     bp
		pop     di
		ret

vgadrwr endp

;-------Skip the data of given element--

skip    proc    near

sk1:    add     si,3
		cmp     b [si],0ffh
		jnz     sk1
		inc     si

		ret

skip    endp


;*******Car to screen*******************

;-------Draw EGA car--------------------

egacar  proc    near

		push    bx
		push    di
		push    bp
		push    ds
		push    es
		mov     ax,ss
		mov     ds,ax
		mov     es,VideoPageSeg

		call    carmask

		mov     ax,MAXZ
		sub     ax,Z
		mov     cx,320/8
		imul    cx
		mov     di,ax
		mov     ax,X
		sub     ax,MINX
		mov     cx,ax
		and     cx,7
		sar     ax,3
		add     di,ax
		mov     bl,80h
		shr     bl,cl

		mov     bh,CARW
		lds     si,CarPtr
		xor     bp,bp
		mov     dx,EGAPORT
ec1:    mov     ah,bl
		mov     al,8
		out     dx,ax
		mov     cx,CARH
ec2:    lodsb
		or      al,al
		jz      ec3
		cmp     ss:CarMask[bp],0
		jz      ec3
		mov     ss:CarMask[bp],2
		mov     ah,al
		xor     al,al
		out     dx,ax
		inc     b es:[di]
ec3:    add     di,320/8
		add     bp,CARW
		loop    ec2
		sub     di,CARH*320/8
		sub     bp,CARH*CARW-1
		ror     bl,1
		jnc     @f
		inc     di
@@:     dec     bh
		jnz     ec1

		call    egashd

		pop     es
		pop     ds
		pop     bp
		pop     di
		pop     bx
		ret

egacar  endp

;-------Draw VGA car--------------------

vgacar  proc    near

		push    bx
		push    di
		push    ds
		push    es
		mov     ax,ss
		mov     ds,ax
		mov     es,VideoPageSeg

		call    carmask

		mov     ax,MAXZ
		sub     ax,Z
		mov     cx,320
		imul    cx
		mov     di,ax
		add     di,X
		sub     di,MINX
		mov     CarOfs,di

		lds     si,CarPtr
		xor     bx,bx
		mov     dx,CARW
vc1:    mov     cx,CARH

vc2:    lodsb
		or      al,al
		jz      vc3
		cmp     ss:CarMask[bx],0
		jz      vc3
		mov     ss:CarMask[bx],2
		mov     es:[di],al
vc3:    add     di,320
		add     bx,CARW
		loop    vc2
		sub     di,CARH*320-1
		sub     bx,CARH*CARW-1
		dec     dx
		jnz     vc1

		call    vgashd

		pop     es
		pop     ds
		pop     di
		pop     bx
		ret

vgacar  endp

;-------Compute car mask----------------

carmask proc    near

		push    es
		mov     ax,ss
		mov     es,ax

		mov     di,ofs CarMask
		mov     cx,(CARH+SHDH)*CARW/2
		xor     ax,ax
		rep     stosw

		mov     di,ofs CarMask
		mov     bx,Z
		mov     si,MAXZ
		sub     si,Z
		shl     si,1
		mov     dx,CARH+SHDH
cm1:    cmp     bx,MAXZ
		ja      cm3
		cmp     bx,MINZ
		jb      cm3

		;beg = (xlim && X > MINX+160-xlim) ? MINX+160+xlim : MINX
		;end = (xlim && X < MINX+160-xlim) ? MINX+160-xlim : MAXX+1
		;ptr+= (x < minx) ? minx--x : 0
		;cnt-= X+CARW-maxx

		push    bx
		push    di

		mov     bx,MINX
		mov     cx,MAXX+1
		cmp     ss:XLimits[si],0
		jz      cm1a
		mov     ax,MINX+160
		sub     ax,XLimits[si]
		cmp     ss:X,ax
		jl      @f
		mov     bx,MINX+160
		add     bx,XLimits[si]
@@:     cmp     ss:X,ax
		jge     cm1a
		mov     cx,ax

cm1a:   mov     ax,cx
		mov     cx,CARW
		sub     bx,ss:X
		jnl     @f
		xor     bx,bx
@@:     cmp     bx,CARW
		jae     cm2
		add     di,bx
		sub     cx,bx

		mov     bx,ss:X
		add     bx,CARW
		sub     bx,ax
		jnl     @f
		xor     bx,bx
@@:     sub     cx,bx
		jbe     cm2

		mov     al,1
		rep     stosb

cm2:    pop     di
		pop     bx

cm3:    add     di,CARW
		dec     bx
		add     si,2
		cmp     dx,SHDH+1
		jnz     @f
		mov     ax,ShadowH
		sub     ax,SHDZDIF
		sub     bx,ax
		shl     ax,1
		add     si,ax
@@:     dec     dx
		jz      $+5
		jmp     cm1

		pop     es
		ret

carmask endp


;*******Shadow to screen****************

;-------Draw EGA shadow-----------------

egashd  proc    near

		push    dx
		mov     ax,ss
		mov     ds,ax

		xor     dx,dx
		mov     ax,ShadowH
		mov     cx,SHDCONST
		div     cx
		cmp     ax,SHADOWS
		jae     esret
		mov     cx,CARW*SHDH
		mul     cx
		mov     si,ofs ShdShapes
		add     si,ax

		mov     ax,MAXZ
		sub     ax,Z
		add     ax,CARH-SHDZDIF
		add		ax,ShadowH
		mov     cx,320/8
		imul    cx
		mov     di,ax
		mov     ax,X
		sub     ax,MINX
		mov     cx,ax
		and     cx,7
		sar     ax,3
		add     di,ax
		mov     dl,80h
		shr     dl,cl

		mov     dh,CARW
		xor     bx,bx
		mov		ax,800h
		push    dx
		mov     dx,EGAPORT
		out     dx,ax
		pop     dx
es1:    mov     ah,dl
		push    dx
		mov     dx,EGAPORT
		mov     al,8
		out     dx,ax
		pop     dx
		mov     cx,SHDH
es2:    cmp     b [si+bx],0
		jz      es3
		cmp     CarMask[CARW*CARH+bx],0
		jz      es3
		cmp     CarMask[CARW*CARH+bx-(SHDZDIF)*CARW],2
		jz      es3
		inc     b es:[di]
es3:    add     bx,CARW
		add     di,320/8
		loop    es2
		sub     bx,SHDH*CARW-1
		sub     di,SHDH*320/8
		ror     dl,1
		jnc     @f
		inc     di
@@:     dec     dh
		jnz     es1

esret:  pop     dx
		ret

egashd  endp

;-------Draw VGA shadow-----------------

vgashd  proc    near

		mov     ax,ss
		mov     ds,ax

		xor     dx,dx
		mov     ax,ShadowH
		mov     cx,SHDCONST
		div     cx
		cmp     ax,SHADOWS
		jae     vsret
		mov     cx,CARW*SHDH
		mul     cx
		mov     si,ofs ShdShapes
		add     si,ax

		mov     ax,MAXZ
		sub     ax,Z
		add     ax,CARH-SHDZDIF
		add     ax,ShadowH
		mov     cx,320
		imul    cx
		mov     di,ax
		add     di,X
		sub     di,MINX
		mov     ShdOfs,di

		xor     bx,bx
		mov     dx,CARW
vs1:    mov     cx,SHDH

vs2:    cmp     b [si+bx],0
		jz      vs3
		cmp     CarMask[CARW*CARH+bx],0
		jz      vs3
		mov     CarMask[CARW*CARH+bx],2

		mov		al,es:[di]
		cmp		al,WALLROOFCOL
		jnz		@f
		mov		al,WALLRIGHTCOL
@@:		cmp		al,0
		jz		@f
		cmp		al,16
		jae		@f
		add		al,15*3
@@:		mov     es:[di],al

vs3:    add     di,320
		add     bx,CARW
		loop    vs2
		sub     di,SHDH*320-1
		sub     bx,SHDH*CARW-1
		dec     dx
		jnz     vs1

vsret:  ret

vgashd  endp


;*******Copy backround******************

;-------Screen cleaner in EGA mode------

egacopy proc    near

		push    ds
		mov     dx,EGAPORT
		mov     ax,5
		out     dx,ax
		mov     ax,0f01h
		out     dx,ax
		mov     ax,3
		out     dx,ax
		mov     ax,8
		out     dx,ax
		mov     ds,ss:Background_Seg
		mov     es,ss:VideoPageSeg
		xor     si,si
		xor     di,di
		mov     cx,320*(MAXZ-MINZ+1)/8
		rep     movsb
		pop     ds
		ret

egacopy endp

;-------Screen cleaner in VGA mode------

vgacopy proc    near

		mov     ax,0
		call    copydif
		ret

vgacopy endp


;*******Copy differences to screen******

;-------Copydif dispatcher--------------

copydif	proc	near

		push	ds
		mov     bx,ss
		mov     ds,bx

		cmp     Vga,0
		jnz		$+5
		jmp     cdret1

		mov     bx,Background_Seg
		mov     SrcSeg,bx
		mov     bx,VideoPageSeg
		mov     DestSeg,bx
		mov     FindFrag,ofs findfrg0
		or      ax,ax
		jz      @f
		mov     bx,VideoPageSeg
		mov     SrcSeg,bx
		mov     DestSeg,0a000h
		mov     FindFrag,ofs findfrg1

@@:     cmp     AllScreen,0
		jz      $+5
		jmp     copyall

		mov     ax,Y
		sub		ax,LastY
		jnz		$+5
		jmp		cdret
		cmp		ax,PHASES
		jb		$+5
		jmp		copyall

		mov     IndexOfsDif,0
		mov     ax,Y
		shr     ax,PHAS
		mov     bx,LastY
		shr     bx,PHAS
		cmp     ax,bx
		jnz     @f
		add     IndexOfsDif,(COLS/2+1)*SIZE table_t
@@:     mov     bx,LastY
		and     bx,PHASES-1
		shl		bx,1
		mov		ax,PicDatSegments[bx]
		mov		LastIndexSeg,ax
		mov		bx,Y
		and		bx,PHASES-1
		shl		bx,1
		mov		ax,PicDatSegments[bx]
		mov		IndexSeg,ax

		mov     ax,Y                    ;bx=ptr to road data
		shr     ax,PHAS                 ;
		mov     cx,COLS*2               ;
		mul     cx                      ;
		add     ax,ofs Road_Dat         ;
		add     ax,(ROWS-4)*COLS*2      ;
		mov     RowPtr,ax               ;

		mov     Rows,ROWS               ;init row counter
cd0:    mov     Columns,1               ;init col counter
cd1:    mov     Side,0                  ;take the left side

cd2:    mov     bx,RowPtr
		mov     ax,COLS/2+1
		sub     ax,Columns
		cmp     Side,1
		jnz     @f
		sub     ax,COLS-1
		neg     ax
@@:     shl     ax,1
		add     bx,ax

		mov     al,[bx]
		and		ax,0fh
		mov		Color,ax
		mov		al,[bx]
		shr		al,4
		mov		Color1,ax

		mov     al,[bx+1]
		mov     di,ax
		and     di,7
		mov     al,HeightTab[di]
		mov		Height,ax

		mov     al,[bx-COLS*2]
		and		ax,0fh
		mov		FrontColor,ax
		mov     al,[bx-COLS*2]
		shr		al,4
		mov		FrontColor1,ax
		mov     al,[bx+1-COLS*2]
		mov     di,ax
		and     di,7
		mov     al,HeightTab[di]
		mov		FrontHeight,ax

	    mov		si,Side
		shl		si,2
		neg		si
		add		si,2
		mov		al,[bx+si]
		and		ax,0fh
		mov		SideColor,ax
		mov     al,[bx+1+si]
		mov     di,ax
		and     di,7
		mov     al,HeightTab[di]
		mov     SideHeight,ax

		mov     al,[bx+1+si-COLS*2]
		mov     di,ax
		and     di,7
		mov     al,HeightTab[di]
		mov     DiagHeight,ax

		call    FindFrag

		xor     Side,1
		jz      $+5
		jmp     cd2
		inc     Columns
		cmp     Columns,COLS/2+1
		ja      $+5
		jmp     cd1
		sub     RowPtr,2*COLS
		dec     Rows
		cmp     Rows,1
		jz      $+5
		jmp     cd0


cdret:  call    copycar

cdret1: pop     ds
		ret

copyall:mov     si,LINE0*320
		mov     cx,320*(MAXZ-MINZ+1-LINE0)/2
		cmp     ss:AllScreen,0
		jz      @f
		xor     si,si
		mov     cx,320*(MAXZ-MINZ+1)/2

@@:     mov     ds,ss:SrcSeg
		mov     es,ss:DestSeg
		mov     di,si
		rep		movsw
		jmp		cdret

copydif	endp

;-------Find the changed fragments (0)--

findfrg0 proc   near

		cmp     Color,0
		jnz     ff1
		cmp     FrontColor,0
		jz      ff1
		cmp     FrontHeight,1
		jnz     @f
		mov     ax,0000h
		call    copyfrag
@@:     cmp     SideColor,0
		jnz     ff1
		mov     ax,0001h
		call    copyfrag

ff1:    cmp     Height,3
		jae     ff2
		cmp     FrontHeight,3
		jnz     @f
		mov     ax,0200h
		call    copyfrag
@@:     cmp     FrontHeight,3
		jb      ff2
		cmp     SideHeight,3
		jae     ff2
		mov     ax,0201h
		call    copyfrag

ff2:    cmp     Height,1
		jnz     ff3
		cmp     FrontHeight,2
		jnz     ff3
		mov     ax,0400h
		call    copyfrag
		mov     ax,0401h
		call    copyfrag
		mov     ax,0402h
		call    copyfrag
		mov     ax,0403h
		call    copyfrag
		mov     ax,0404h
		call    copyfrag
		mov     ax,0405h
		call    copyfrag

ff3:    cmp     Height,4
		jae     ff4
		cmp     FrontHeight,4
		jnz     ff4
		mov     ax,0500h
		call    copyfrag
		cmp     SideHeight,4
		jae     ff4
		mov     ax,0501h
		call    copyfrag

ff4:    ret

findfrg0 endp

;-------Find the changed fragments (1)--

findfrg1 proc   near

		cmp     Height,1
		jnz     @f
		mov     ax,Color
		cmp     FrontColor,ax
		jz      @f
		cmp     FrontHeight,1
		jnz     @f
		;;cmp     b [bx-2*COLS*2+1],4
		;;jae     @f
		mov     ax,0000h
		call    copyfrag

@@:     cmp     Color,0
		jz      @f
		cmp     FrontColor,0
		jnz     @f
		cmp     Columns,2
		jbe     ff0
		cmp     DiagHeight,1
		jnz     @f
ff0:    mov     ax,8002h
		call    copyfrag

@@:     cmp     SideColor,0
		jnz     @f
		mov     ax,Color
		cmp     FrontColor,ax
		jz      @f
		cmp     DiagHeight,1
		jnz     @f
		mov     ax,0001h
		call    copyfrag

@@:     cmp     Height,2
		jz      ff1
		cmp     Height,3
		jnz     @f
ff1:    mov     ax,Height
		cmp     FrontHeight,ax
		jnz     ff2
		mov     ax,Color1
		cmp     FrontColor1,ax
		jz      @f
ff2:    mov     ax,0200h
		call    copyfrag

@@:     cmp     Height,2
		jb      @f
		cmp     FrontHeight,3
		jae     @f
		cmp     Height,2
		jnz     ff2a
		cmp     FrontHeight,2
		jz      @f
ff2a:   mov     ax,8300h
		call    copyfrag

@@:     cmp     Height,2
		jnz     ff3
		cmp     FrontHeight,2
		jnz     ff4
ff3:    cmp     Height,3
		jb      @f
		cmp     FrontHeight,3
		jae     @f
		cmp     SideHeight,3
		jae     @f
ff4:    mov     ax,0201h
		call    copyfrag

@@:     cmp     Height,4
		jnz     @f
		mov     ax,Height
		cmp     FrontHeight,ax
		jnz     ff5
		mov     ax,Color1
		cmp     FrontColor1,ax
		jz      @f
ff5:    mov     ax,0500h
		call    copyfrag

@@:     cmp     Height,4
		jnz     @f
		cmp     FrontHeight,4
		jnb     @f
		mov     ax,8502h
		call    copyfrag

@@:     cmp     Height,4
		jnz     @f
		cmp     FrontHeight,4
		jnb     @f
		cmp     SideHeight,4
		jnb     @f
		mov     ax,0501h
		call    copyfrag

@@:     mov     ax,Height
		cmp     FrontHeight,ax
		ja      $+5
		jmp     @f
		cmp     Height,2
		jbe     $+5
		jmp     ff8
		cmp     FrontHeight,4
		jnz     ff6
		mov     ax,0500h
		call    copyfrag
		cmp     SideHeight,4
		jz      ff5a
		cmp     DiagHeight,4
		jz      ff5a
		mov     ax,0501h
		call    copyfrag
ff5a:   cmp     SideHeight,3
		jae     @f
		cmp     DiagHeight,3
		jae     @f
		mov     ax,0201h
		call    copyfrag
		jmp     short @f
ff6:    cmp     FrontHeight,2
		jnz     ff7
		mov     ax,0400h
		call    copyfrag
		mov     ax,0401h
		call    copyfrag
		mov     ax,0402h
		call    copyfrag
		mov     ax,0403h
		call    copyfrag
		mov     ax,0404h
		call    copyfrag
		mov     ax,0405h
		call    copyfrag
		jmp     short @f
ff7:    mov     ax,0200h
		call    copyfrag
		cmp     SideHeight,3
		jae     @f
		cmp     DiagHeight,3
		jae     @f
		mov     ax,0201h
		call    copyfrag
		jmp     short @f
ff8:    mov     ax,0500h
		call    copyfrag
		cmp     SideHeight,4
		jz      @f
		cmp     DiagHeight,4
		jz      @f
		mov     ax,0501h
		call    copyfrag

@@:     ret

findfrg1 endp

;-------Copy a fragment to destination--

copyfrag proc	near

		push	bx
		push    bp
		push    ds

		mov		ElmCoord,ax
		mov     di,ElmCoord
		and     di,7fffh
		shr		di,8-1
		mov		ax,ROWS
		sub		ax,Rows
		mov     cx,COLS/2+1
		mul		cx
		add     ax,COLS/2+1
		sub     ax,Columns
		mov		cx,SIZE table_t
		mul		cx
		add		di,ax

		mov     al,0ffh

		add     di,IndexOfsDif
		mov		ds,LastIndexSeg
		mov		bx,[di]
		mov		cx,ss:ElmCoord
		and		cx,0ffh
		jz		cf1
@@:		add		bx,3
		cmp		[bx],al
		jnz		@b
		inc		bx
		loop	@b

cf1:    mov     si,[bx+1]
		mov     dx,bx
		sub     di,ss:IndexOfsDif
		mov		ds,ss:IndexSeg
		mov		bx,[di]
		mov		cx,ss:ElmCoord
		and		cx,0ffh
		jz		cf2
@@:		add		bx,3
		cmp		[bx],al
		jnz		@b
		inc		bx
		loop	@b

cf2:    mov     bp,[bx+1]
		add     bx,3
		test    ss:ElmCoord,8000h
		jnz     cf3
@@:     cmp     [bx],al
		jnz     cf2a
		jmp     cfret
cf2a:   cmp     bp,si
		jae     cf3
		add     bx,3
		add     bp,320
		jmp     @b

cf3:    add     bp,LINE0*320
		cld
		cmp		ss:Side,0
		jz		@f
		std
		dec     bp
@@:		xor		ch,ch
		mov		dx,ds
		mov     ax,ss:SrcSeg
		mov     es,ss:DestSeg

		cmp     ss:Side,0
		jnz     cf5

cf4:    mov     ds,dx
		mov     cl,[bx]
		cmp     cl,0ffh
		jz      cfret
		mov     si,bp
		sub     si,cx
@@:     mov     cl,[bx+1]
		mov     ds,ax

		shr     si,1
		adc     cx,0
		shl     si,1
		shr     cx,1
		adc     cx,0
		mov     di,si
		rep     movsw

		add     bp,320
		add     bx,3
		jmp     cf4

cf5:    mov     ds,dx
		mov     cl,[bx]
		cmp     cl,0ffh
		jz      cfret
		mov     si,bp
		add     si,cx
@@:     mov     cl,[bx+1]
		mov     ds,ax

		shr     si,1
		sbb     cx,0
		inc     cx
		shl     si,1
		shr     cx,1
		adc     cx,0
		mov     di,si
		rep     movsw

		add     bp,320
		add     bx,3
		jmp     cf5

cfret:  cld
		pop     ds
		pop		bp
		pop		bx
		ret

copyfrag endp

;-------Copy car to dest----------------

copycar	proc	near

		push	ds
		mov		ds,ss:SrcSeg
		mov		es,ss:DestSeg

		mov     si,ss:LastCarOfs
		mov     bx,ofs LastCarMask
		mov     dx,CARH
		call    copysprite

		mov     si,ss:LastShdOfs
		mov     bx,ofs LastCarMask+CARH*CARW
		mov     dx,SHDH
		call    copysprite

		cmp     ss:DestSeg,0a000h
		jnz     ccret

		mov     si,ss:CarOfs
		mov     bx,ofs CarMask
		mov     dx,CARH
		call    copysprite

		mov     si,ss:ShdOfs
		mov     bx,ofs CarMask+CARH*CARW
		mov     dx,SHDH
		call    copysprite

ccret:  pop     ds
		ret

copycar	endp

copysprite proc near

cs1:    mov     di,si
		mov     cx,CARW
cs2:    cmp     b ss:[bx],2
		jnz     cs3
		mov     al,[si]
		mov     es:[di],al
cs3:    inc     si
		inc     di
		inc     bx
		loop    cs2
		add     si,320-CARW
		dec     dx
		jnz     cs1

		ret

copysprite endp


;*******Convert picture data to EGA*****

convega proc    near

		push    ds
		xor     di,di

cl00:   mov     ds,ss:PicDatSegments[di]
		mov     dx,VIRTUAL_ROWS*(COLS/2+1)*ELEMENTS
		mov     si,INDEXSIZE

cl0:    inc     si
		lodsw
		shr     ax,3
		mov     [si-2],ax
cl1:    lodsb
		cmp     al,0ffh
		jz      cl3
		mov     cl,al
		and     cl,7
		mov     ah,cl
		mov     bl,al
		shr     bl,3
		inc     bl
		mov     bh,0ffh
		shl     bh,cl
		not     bh
		mov     cl,[si]
		add     si,2
		sub     cl,ah
		jnc     cl2
		neg     cl
		mov     al,0ffh
		shl     al,cl
		and     bh,al
		xor     cl,cl
cl2:    mov     [si-3],bx
		mov     [si-1],cl
		jmp     cl1

cl3:    dec     dx
		jnz     cl0

		add     di,2
		cmp     di,PHASES*2
		jnz     cl00

		pop     ds
		ret

convega endp


;*******Insert fillers to picdat********

expand  proc    near

		push    ds
		xor     bx,bx

cl0:    mov     ax,ss:PicDatSegments[bx]
		mov     ds,ax
		mov     es,ax
		mov     dx,VIRTUAL_ROWS*(COLS/2+1)*ELEMENTS
		xor     di,di
		mov     si,[di]
		mov     cx,INDEXSIZE/2
		rep     movsw

cl1:    movsb
		movsw
cl2:    lodsb
		stosb
		cmp     al,0ffh
		jz      cl3
		movsb
		xor     al,al
		stosb
		jmp     short cl2

cl3:    dec     dx
		jnz     cl1

		add     bx,2
		cmp     bx,PHASES*2
		jnz     cl0

		pop     ds
		ret

expand  endp


;*******Nullfunction********************

nilfn   proc    near

		ret

nilfn   endp


		end
