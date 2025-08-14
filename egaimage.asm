.286
.model small,c

			extrn   Bk_Seg:word
			extrn   Dest_Seg:word
			extrn   Src_Seg:word
			extrn   Line_Len:word
			extrn   Trans_Cols:byte
			extrn   Prot_Cols:byte
			extrn   Vga:byte
			extrn   egapal:word
			extrn   Fontptr:dword

.code

GC_INDEX    equ     03ceh
XXXX        equ     4444h
EGA_SEG     equ     0a000h

ega_init    proc    near
			cmp     Vga,0
			jnz     @f
			mov     dx,GC_INDEX
			mov     ax,205h
			out     dx,ax           ;write mode 2
			mov     ax,0f01h
			out     dx,ax           ;planes
			mov     ax,3            ;write command SET
			out     dx,ax
@@:         ret
ega_init    endp

disp_image  proc    near uses si di bp ds,image_seg,adr:dword,xsize,ysize
			push    EGA_SEG
			pop     es
			mov     dx,GC_INDEX

			mov     di,word ptr adr
			mov     cx,di
			mov     ax,word ptr adr+2
			shl     ax,13
			shr     di,3
			or      di,ax
			and     cl,7
			mov     ds,image_seg
			xor     si,si
			mov     ax,ysize
			mov     word ptr cs:afix2+1,ax
			mov     ax,xsize
			mov     bp,ax
			dec     ax
			mov     word ptr cs:afix1+2,ax
			mov     ax,8008h
			shr     ah,cl
			jmp short $+2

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

mix_image   proc    near uses si di ds,adr,ysize
			mov     es,Dest_Seg
			mov     dx,GC_INDEX
			mov     di,adr
			mov     bx,di
			mov     cx,di
			shr     di,3
			and     cl,7
			mov     ax,ysize
			mov     word ptr cs:afix2+1,ax
			mov     ax,Line_Len
			dec     ax
			mov     word ptr cs:afix1+2,ax
			mov     al,Trans_Cols
			mov     byte ptr cs:afix3+1,al
			mov     al,Prot_Cols
			mov     byte ptr cs:afix4+1,al

			mov     ax,8008h
			shr     ah,cl
			mov     cx,Line_Len
			xor     si,si
			mov     ds,Src_Seg

			jmp short da1

dtcol:      mov     ds,ss:Bk_Seg
			mov     al,[bx]
			mov     ds,ss:Src_Seg
			clc
			jmp short da4

da1:        pusha
			out     dx,ax
afix2:      mov     cx,XXXX
@@:         mov     al,es:[di]
			lodsb
afix4:      cmp     al,11h
			jb      da5
afix3:      cmp     al,11h
			jb      dtcol
da4:        stosb
da5:        adc     di,39
			add     bx,320
afix1:      add     si,XXXX
			loop    @b
			popa
			inc     bx
			inc     si
			ror     ah,1
			adc     di,0
			loop    da1
			ret
mix_image   endp

convert_col proc near uses si di ds,image_seg,height,wwidth,oddaddr
			mov     di,oddaddr
			mov     cx,height
			mov     ds,image_seg
			xor     si,si
ccpic:      push    cx
			mov     cx,wwidth
			shr     cx,1
			jcxz    cczero
ccline:     lodsw
			mov     bl,al
			mov     bh,0
			shl     bx,1
			mov     dx,ss:egapal[bx]
			mov     bl,ah
			mov     bh,0
			shl     bx,1
			mov     bx,ss:egapal[bx]
			mov     ax,dx
			or      di,di
			jnz     @f
			xchg    al,ah
@@:         cmp     dl,dh
			jnz     @f
			mov     al,dl
@@:         cmp     bl,bh
			jnz     @f
			mov     ah,bl
@@:         mov     [si-2],ax
			loop    ccline
cczero:     test    wwidth,1
			jz      ccnoodd
			lodsb
			mov     bl,al
			mov     bh,0
			shl     bx,1
			mov     ax,ss:egapal[bx]
			or      di,di
			jnz     @f
			xchg    al,ah
@@:         mov     [si-1],al
ccnoodd:    pop     cx
			xor     di,1
			loop    ccpic
			ret
convert_col endp

pute_pixel  proc    near x,y,color
			mov     dx,GC_INDEX
			mov     ax,5
			out     dx,ax
			mov     ax,color
			shl     ax,8
			out     dx,ax
			mov     al,byte ptr y
			mov     cl,40
			mul     cl
			mov     bx,ax
			mov     ax,x
			mov     cl,al
			shr     ax,3
			add     bx,ax
			and     cl,7
			mov     ax,8008h
			shr     ah,cl
			out     dx,ax
			mov     ax,0a000h
			mov     es,ax
			or      es:[bx],al
			or      es:[bx+2000h],al
			ret
pute_pixel  endp

gete_pixel  proc    near uses si,x,y
			push    0a200h
			pop     es
			mov     al,byte ptr y
			mov     cl,40
			mul     cl
			mov     si,ax
			mov     ax,x
			mov     cl,al
			shr     ax,3
			add     si,ax
			and     cx,7
			inc     cl
			mov     dx,GC_INDEX
			mov     ax,0ff08h
			out     dx,ax
			mov     ax,304h
@@:         out     dx,ax
			mov     bl,es:[si]
			rol     bl,cl
			rcl     ch,1
			dec     ah
			jns     @b
			mov     ah,0
			mov     al,ch

			ret
gete_pixel  endp

pute_char   proc    near uses si di ds,x,y,char,color
			mov     ax,0a000h
			mov     es,ax
			mov     dx,GC_INDEX
			mov     ax,color
			shl     ax,8
			out     dx,ax
			mov     ax,5
			out     dx,ax
			lds     si,Fontptr
			mov     ax,char
			shl     ax,3
			add     si,ax
			mov     ax,y
			mov     cl,40
			mul     cl
			mov     di,ax
			mov     ax,x
			mov     cl,al
			shr     ax,3
			add     di,ax
			and     cl,7
			sub     cl,8
			neg     cl
			mov     byte ptr cs:pfix+2,cl
			jmp short $+2
@@:         mov     cx,8
putc1:      lodsb
			mov     ah,0
pfix:       shl     ax,7
			mov     bl,al
			mov     al,8
			out     dx,ax
			or      es:[di],al
			mov     ah,bl
			out     dx,ax
			or      es:[di+1],al
			add     di,40
			loop    putc1
			ret

pute_char   endp

end
