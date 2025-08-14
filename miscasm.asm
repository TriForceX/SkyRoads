.286
.Model  small,c

		public  Scancode
		public  Time
		public  Road_Dat
		public  Fontptr
		public  Fontptrl
		public  Fontptrh
		public  Sound_FX_Ptr
		extrn   Background_Seg:word
		extrn   adltick:proc

MAX_STAGE_LEN = 500

w       equ     <word ptr>
b       equ     <byte ptr>

.Data?

Time            dw      1 dup(?)
				dw      3*7 dup(?)
Road_Dat        dw      MAX_STAGE_LEN*7 dup(?)
Fontptr         dw      2 dup(?)
Fontptrl        dw      2 dup(?)
Fontptrh        dw      2 dup(?)
Zero_Data       dw      1 dup(?)
TimCnt          db      1 dup(?)


.Data

Sound_FX_Ptr    dw      offset Zero_Data
Scancode        db      48h,50h,4bh,4dh,47h,49h,4fh,51h,1,39h,19h,0
tcnt            db      55h

.Code

dseg    dw      DGROUP

init_timer_interrupt proc near
		push    0
		pop     es
		mov     ax,es:[8*4]
		mov     dx,es:[8*4+2]
		mov     w cs:timv,ax
		mov     w cs:timv+2,dx
		cli
		mov     w es:[8*4],offset timint
		mov     w es:[8*4+2],cs
		mov     w es:[24h*4],offset errorint
		mov     w es:[24h*4+2],cs
		mov     al,36h
		out     43h,al
		mov     al,0e4h
		out     40h,al
		mov     al,19h
		out     40h,al
		mov     al,0b6h
		out     43h,al
		mov     al,2
		out     42h,al
		mov     al,0
		out     42h,al
		sti
		ret

errorint:
		mov     al,3
		iret

timint: cld
		pusha
		push    ds
		mov     ds,dseg
		call    adltick
		cmp     TimCnt,0
		jz      @f
		cmp     TimCnt,5
		jnz     ti1
@@:     inc     Time
		mov     bx,Sound_FX_Ptr
		mov     cx,[bx]
		or      cx,cx
		jz      @f
		add     Sound_FX_Ptr,2
@@:     add     cx,2
		mov     al,0b6h
		out     43h,al
		mov     al,cl
		out     42h,al
		mov     al,ch
		out     42h,al
ti1:    dec     TimCnt
		js      @f
		mov     al,20h
		out     20h,al
		pop     ds
		popa
		iret
@@:     mov     TimCnt,9
		pop     ds
		popa
		db      0eah
timv::  dw      0,0

init_timer_interrupt endp

deinit_timer_interrupt proc near
		push    0
		pop     es
		mov     ax,w cs:timv
		mov     dx,w cs:timv+2
		cli
		mov     es:[8*4],ax
		mov     es:[8*4+2],dx
		mov     al,36h
		out     43h,al
		mov     al,0
		out     40h,al
		out     40h,al
		mov     al,0b6h
		out     43h,al
		mov     al,0
		out     42h,al
		out     42h,al
		in      al,61h
		and     al,0fch
		out     61h,al
		sti
		ret
deinit_timer_interrupt endp

init_keyboard_interrupt proc near
		mov     bx,-1
@@:     inc     bx
		and     Scancode[bx],7fh
		jnz     @b

		push    0
		pop     es
		mov     ax,es:[9*4]
		mov     dx,es:[9*4+2]
		mov     w cs:keyv,ax
		mov     w cs:keyv+2,dx
		cli
		mov     w es:[9*4],offset keyint
		mov     w es:[9*4+2],cs
		sti
		ret

keyint: pusha
		push    ds
		mov     ds,dseg
		in      al,60h
		mov     bx,offset Scancode
@@:     cmp     al,[bx]
		jz      @f
		inc     bx
		test    b [bx],7fh
		jnz     @b
@@:     and     b [bx],7fh
		and     al,80h
		xor     al,80h
		or      [bx],al
		in      al,61h
		mov     ah,al
		or      al,80h
		out     61h,al
		mov     al,ah
		out     61h,al
		mov     al,20h
		out     20h,al

		pop     ds
		popa
		iret
		db      0eah
keyv::  dw      0,0

init_keyboard_interrupt endp

deinit_keyboard_interrupt proc near
		push    0
		pop     es
		mov     ax,w cs:keyv
		mov     dx,w cs:keyv+2
		cli
		mov     es:[9*4],ax
		mov     es:[9*4+2],dx
		sti
		ret
deinit_keyboard_interrupt endp

beep    proc    near
		push    ax
		push    cx
		mov     al,0b6h
		out     43h,al
		mov     ax,533h
		out     42h,al
		mov     al,ah
		out     42h,al
		jmp     $+2
		in      al,61h
		mov     ah,al
		or      al,3
		out     61h,al
		mov     cx,2400h
		loop    $
		mov     cx,633h
		mov     al,cl
		out     42h,al
		mov     al,ch
		out     42h,al
		mov     cx,3400h
		loop    $
		mov     al,ah
		and     al,0fch
		out     61h,al
		pop     cx
		pop     ax
		ret
beep    endp

putv_char proc near uses si di ds,x,y,chr,color
		mov     si,chr
		shl     si,3
		add     si,Fontptr
		mov     bl,b color
		mov     ax,0a000h
		mov     es,ax
		mov     ds,Fontptr+2
		mov     ax,y
		mov     cx,320
		mul     cx
		add     ax,x
		mov     di,ax

		mov     dl,8
pc1:    lodsb
		mov     cx,8
pc2:    rol     al,1
		jnc     @f
		mov     es:[di],bl
@@:     inc     di
		loop    pc2
		add     di,320-8
		dec     dl
		jnz     pc1
		ret
putv_char endp

end
