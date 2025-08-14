.286
		.model  small,c

_TEST equ 1

ADLPORT equ     388h
OPSIZE  equ     5               ; Size of operator
MELOCHN equ     6               ; Melodic channels

; Structure of instrument                          Base Register
;
;  Operator 1 & 2
;   Tremolo / Vibrato / Sustain / KSR / Freq Mult  20
;   Key Scale Level / Output Level                 40
;   Attack Rate / Decay Rate                       60
;   Sustain Level / Release Rate                   80
;   Waveform Select                                E0
;
;  FeedBack Modulation Factor / Additive           C0

; Structure of song
;
;  bits 0-3 (Command)  bits 4-7 (Channel)   bits 8-15 (Argument)
;  0 Delay             -                    ticks
;  1 Change Program    channel              instrument number
;  2 Note On           channel              note
;  3 Note Off          channel              -
;  4 Volume Change     channel              volume
;  5 End of Song       -                    -
;  6 Loop Begin        -                    -
;  7 Time mark         -                    data

		public  Event

.data

basereg db      20h,40h,60h,80h,0e0h,20h,40h,60h,80h,0e0h,0c0h

;       Channel 0   1   2   3   4   5   BD  SD  TT  CY  HH
chnop   db      00h,01h,02h,08h,09h,0Ah,10h,14h,12h,15h,11h
		db      03h,04h,05h,0Bh,0Ch,0Dh,13h,0ffh,0ffh,0ffh,0ffh

chnchn  db      0,1,2,3,4,5,6,7,0ffh,8,0ffh

chgvol  db      63,20,16,14,12,10, 9, 8, 7, 6
		db       6, 5, 5, 4, 4, 4, 4, 4, 3, 3
		db       3, 3, 2, 2, 2, 1, 1, 1, 1, 0
		db       0

command dw      offset delay
		dw      offset chprog
		dw      offset noteon
		dw      offset noteoff
		dw      offset volume
		dw      offset songend
		dw      offset loopb
		dw      offset event

lofreq  db      0ach,0b6h,0c1h,0cdh,0d9h,0e6h,0f3h,002h,011h,022h,033h,045h
hifreq  db      0,   0,   0,   0,   0,   0,   0,   1,   1,   1,   1,   1

Delay   db      0

snare1  db       0Ch, 00h,0F8h,0B5h, 00h, 00h, 00h,0D6h, 4Fh, 00h, 01h
tom1    db       04h, 00h,0F7h,0B5h, 00h, 00h, 00h,0D6h, 4Fh, 00h, 01h
cymbal1 db       01h, 00h,0F5h,0B5h, 00h, 00h, 00h,0D6h, 4Fh, 00h, 01h
hihat1  db       01h, 00h,0F7h,0B5h, 00h, 4Eh, 00h, 10h, 00h, 00h, 01h

Empty   dw      6,0ff00h,5

.data?

Ins_Ptr dw      1 dup(?)
Song_Ptr dw     1 dup(?)
Loop_Ptr dw     1 dup(?)
PercKey db      1 dup(?)
ChnIns  db      11 dup(?)
Event   db      1 dup(?)

.code

AdlOut  macro   addr,value
		mov     ax,addr+value*256
		call    adlout
		endm

adlout: out     dx,al
		in      al,dx
		in      al,dx
		in      al,dx
		in      al,dx
		in      al,dx
		in      al,dx
		mov     al,ah
		inc     dx
		out     dx,al
		dec     dx
		mov     cx,35
@@:     in      al,dx
		loop    @b
		ret

stop    proc    near
		mov     Song_Ptr,offset Empty
		mov     PercKey,0e0h
		mov     dx,ADLPORT
		mov     ax,3f40h
@@:     push    ax
		call    adlout
		pop     ax
		inc     al
		cmp     al,55h
		jbe     @b
		mov     al,MELOCHN+1
@@:     push    ax
		call    noteoff
		pop     ax
		dec     al
		jns     @b
		ret
stop    endp

init    proc    near
		call    stop
;        xor     ax,ax
;@@:     cmp     al,40h
;        jnz     i1
;        mov     al,56h
;i1:     push    ax
;        call    adlout
;        pop     ax
;        inc     al
;        jnz     @b
		AdlOut  1,20h           ; Waveform Select Enable
		AdlOut  8,0             ; CSM Mode / Keyboard Split
		AdlOut  0bdh,0e0h       ; Percussion Mode On
		mov     Ins_Ptr,offset snare1
		mov     ax,MELOCHN+1
@@:     push    ax
		call    chprog
		pop     ax
		add     Ins_Ptr,11
		inc     al
		cmp     al,11
		jb      @b
		AdlOut  0a8h,0ach
		AdlOut  0b8h,0ch
		AdlOut  0a7h,2
		AdlOut  0b7h,0dh
		ret
init    endp

;-------Functions----------------------------------------------------------

delay:  mov     Delay,ah
		ret

chprog  proc    near            ; al = channel; ah = insnr
		push    ax
		call    noteoff
		pop     ax

		mov     si,ax
		and     si,0ff00h
		shr     si,4            ; si = insnr*16
		add     si,Ins_Ptr
		mov     di,ax
		and     di,0ffh         ; di = channel nr
		mov     ChnIns[di],ah

		xor     bx,bx
@@:     mov     ah,[si+bx]      ; first operator
		mov     al,chnop[di]
		add     al,basereg[bx]
		call    adlout
		inc     bx
		cmp     bx,OPSIZE
		jb      @b

li1:    mov     ah,[si+bx]      ; second operator
		mov     al,chnop[di+11]
		add     al,basereg[bx]
		jc      @f
		call    adlout
@@:     inc     bx
		cmp     bx,OPSIZE*2
		jb      li1

		mov     al,chnchn[di]   ; data for both operators
		cmp     al,0ffh
		jz      @f
		add     al,basereg[bx]
		mov     ah,[si+bx]
		call    adlout
@@:     ret
chprog  endp

noteon  proc    near            ; al=channel ah=note
		push    ax
		call    noteoff
		pop     ax

		mov     bl,al
		mov     bh,0

		push    ax
		cmp     al,MELOCHN+1;;
		mov     al,chnchn[bx]
		mov     bl,ah
		;cmp     al,0ffh
		;jz      @f
		jae     @f ;;

		push    ax

		xchg    ax,bx
		mov     cl,12
		div     cl
		add     al,2
		push    ax
		xchg    ax,bx
		add     al,0a0h
		shr     bx,8
		mov     ah,lofreq[bx]
		call    adlout
		pop     cx
		shl     cx,2
		pop     ax
		mov     ah,hifreq[bx]
		or      ah,cl
		add     al,0b0h
		cmp     al,0b0h+MELOCHN
		jae     bdrum
		or      ah,20h          ; Key-on
		call    adlout
		pop     ax
		ret
bdrum:  call    adlout
@@:     pop     ax
		mov     cl,al
		sub     cl,MELOCHN
		mov     ah,10h
		shr     ah,cl
		or      ah,PercKey
		mov     PercKey,ah
		mov     al,0bdh
ko1:    call    adlout
		ret
noteon  endp

noteoff proc    near            ; al=channel
		cmp     al,MELOCHN
		jae     @f
		add     al,0b0h
		xor     ah,ah
		jmp short ko1
@@:     mov     cl,al
		sub     cl,MELOCHN
		mov     ah,0efh
		ror     ah,cl
		and     ah,PercKey
		mov     PercKey,ah
		mov     al,0bdh
ko1:    jmp     adlout
noteoff endp

chgop   proc    near
		mov     ah,[si+1]       ; KSL / Output level
		mov     al,ah
		and     ax,03fc0h
		add     ah,chgvol[di]
		cmp     ah,3fh
		jbe     @f
		mov     ah,3fh
@@:     or      ah,al
		mov     al,chnop[bx]
		add     al,40h
		jmp     adlout
chgop   endp

volume  proc    near            ; al=channel ah=volume
		; 1 opr   change 1
		; FM      change 2
		; add     change 1&2
		mov     di,ax
		shr     di,8
		mov     bl,al
		mov     bh,0
		mov     si,word ptr ChnIns[bx]  ; si = ptr to ins data
		and     si,0ffh
		shl     si,4
		add     si,Ins_Ptr
		cmp     chnop[bx+11],0ffh
		jz      chgop           ; op2 not exist
		add     bx,11
		add     si,5
		call    chgop           ; change op2
		sub     bx,11
		sub     si,5
		test    byte ptr [si+10],1
		jnz     chgop           ; additive
		ret
volume  endp

songend proc    near
		mov     ax,Loop_Ptr
		mov     Song_Ptr,ax
		ret
songend endp

loopb   proc    near
		mov     ax,Song_Ptr
		mov     Loop_Ptr,ax
		ret
loopb   endp

event   proc    near
		mov     Event,ah
		ret
event   endp

adltick proc    near
		mov     dx,ADLPORT
at1:    cmp     Delay,0
		jz      at2
		dec     Delay
		ret
at2:    mov     si,Song_Ptr
		lodsw
		mov     Song_Ptr,si
		mov     bx,ax
		and     bx,7
		shl     bx,1
		shr     al,4
		call    command[bx]
		jmp     short at1
adltick endp

IFDEF   _TEST

dseg    dw      DGROUP
timcnt  db      0

timint: pusha
		push    ds
		mov     ds,dseg
		call    adltick
		pop     ds
		dec     timcnt
		js      @f
		mov     al,20h
		out     20h,al
		popa
		iret
@@:     mov     timcnt,19
		popa
		db      0eah
timv::  dw      0,0

xstop    proc near
		push    0
		pop     es
		mov     ax,word ptr cs:timv
		mov     dx,word ptr cs:timv+2
		cli
		mov     es:[8*4],ax
		mov     es:[8*4+2],dx
		mov     al,36h
		out     43h,al
		mov     al,0
		out     40h,al
		out     40h,al
		sti
		call    init
		ret
xstop    endp

play    proc near,songptr,insptr
		call    init
		mov     ax,songptr
		mov     Song_Ptr,ax
		mov     Loop_Ptr,ax
		mov     ax,insptr
		mov     Ins_Ptr,ax

		push    0
		pop     es
		mov     ax,es:[8*4]
		mov     dx,es:[8*4+2]
		mov     word ptr cs:timv,ax
		mov     word ptr cs:timv+2,dx
		cli
		mov     word ptr es:[8*4],offset timint
		mov     word ptr es:[8*4+2],cs
		mov     al,36h
		out     43h,al
		mov     al,0e4h
		out     40h,al
		mov     al,19h
		out     40h,al
		sti
		ret
play    endp

ELSE

play    proc near,songptr,insptr
		mov     ax,songptr
		mov     Song_Ptr,ax
		mov     Loop_Ptr,ax
		mov     ax,insptr
		mov     Ins_Ptr,ax
		mov     Event,0
		ret
play    endp

ENDIF

end

