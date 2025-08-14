.model small,c
.286

		extrn beep:proc

		public  sbport

.data

sbport  dw      210h
dmachn  dw      1
dmabase db      87h,83h,81h,82h

.code

READAX  macro
		out     43h,al
		in      al,40h
		mov     ah,al
		in      al,40h
		xchg    ah,al
		endm

READDX  macro
		xor     al,al
		out     43h,al
		in      al,40h
		mov     dl,al
		in      al,40h
		mov     dh,al
		xor     al,al
		endm

SBOUT   macro   val
local   ml1
ml1:    in      al,dx
		shl     al,1
		jc      ml1
		mov     al,val
		out     dx,al
		endm

OUTP    macro   port,value
		mov     al,value
		out     port,al
		endm


sbinit  proc    near
		cli
		mov     dx,sbport
		add     dx,6
		mov     al,1
		out     dx,al
		READDX
		mov     cx,dx
si2:    READDX
		sub     dx,cx
		neg     dx
		cmp     dx,8                    ;3 microseconds
		jb      si2
		mov     dx,sbport
		add     dx,6
		mov     al,0
		out     dx,al
		READDX
		mov     cx,dx
si4:    mov     dx,sbport
		add     dx,0eh
		in      al,dx
		shl     al,1
		jc      si3
si4a:   READDX
		sub     dx,cx
		neg     dx
		cmp     dx,240                  ;100 microseconds
		jb      si4
		add     sbport,10h
		cmp     sbport,260h
		jbe     sbinit
		xor     ax,ax
		mov     sbport,ax
		jmp     short siret
si3:    mov     dx,sbport               ;Device found
		add     dx,0ah
		in      al,dx
		cmp     al,0aah
		jnz     si4a
		mov     dx,sbport
		add     dx,0ch
		SBOUT   0d1h
siret:  sti
		ret
sbinit  endp

progdma proc    near
		mov     ax,dmachn               ; disable DMA channel
		or      al,4
		out     0ah,al
		xor     al,5ch                  ; mode 58h+channel
		out     0bh,al
		OUTP    0ch,0                   ; clear 16-bit flipflop
		mov     ax,bx
		shr     bx,12
		shl     ax,4
		add     ax,dx
		adc     bl,0
		mov     dx,dmachn
		shl     dx,1
		out     dx,al
		OUTP    dx,ah
		inc     dx
		OUTP    dx,cl
		OUTP    dx,ch
		mov     al,bl
		mov     bx,dmachn
		mov     dl,dmabase[bx]
		out     dx,al
		OUTP    0ah,byte ptr dmachn
		ret
progdma endp

sbdma   proc    near sample:dword,smprate:byte,len
		cmp     sbport,0
		jz      @f
		mov     cx,len
		dec     cx
		mov     bx,word ptr sample+2
		mov     dx,word ptr sample
		call    progdma
		mov     dx,sbport
		add     dx,0ch
		SBOUT   40h
		SBOUT   smprate                 ; 256-1000000/smprate
		SBOUT   14h
		SBOUT   cl
		SBOUT   ch
@@:     ret
sbdma   endp

sbstop  proc    near
		mov     dx,sbport
		or      dx,dx
		jz      sbsret
		add     dx,0ch
		SBOUT   0d0h
		mov     ax,dmachn
		or      al,4
		out     0ah,al
sbsret: ret
sbstop  endp

		end
