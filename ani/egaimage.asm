.286
.model small,c
.code

GC_INDEX    equ     03ceh
XXXX        equ     4444h

ega_init    proc    near
			mov     ax,0dh
			int     10h
			mov     dx,GC_INDEX
			mov     ax,205h
			out     dx,ax           ;write mode 0
			mov     ax,0f01h
			out     dx,ax           ;planes
			mov     ah,0
			mov     al,3            ;write command SET
			out     dx,ax
			ret
ega_init    endp

disp_image  proc    near uses si di bp ds,image:dword,adr,xsize,ysize
			push    0a000h
			pop     es
			mov     dx,GC_INDEX
			mov     di,adr
			mov     cx,di
			shr     di,3
			and     cl,7

			lds     si,image
			mov     ax,ysize
			mov     word ptr cs:afix2+1,ax
			mov     ax,xsize
			mov     bp,ax
			dec     ax
			mov     word ptr cs:afix1+2,ax
			mov     ax,8008h
			shr     ah,cl

da1:        push    ax
			push    si
			push    di
			out     dx,ax
afix2:      mov     cx,XXXX
@@:         mov     al,es:[di]
			movsb
			add     di,39
afix1:      add     si,XXXX
			loop    @b
			pop     di
			pop     si
			pop     ax
			dec     bp
			jz      @f
			inc     si
			ror     ah,1
			jnc     da1
			inc     di
			jmp short da1
@@:         ret
disp_image  endp

end
