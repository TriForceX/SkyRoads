#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include "convert.h"

uchar palette[512][3];
uchar ega_palette[256][3];
uchar remap[256],remap1[256],remap2[256];
uint egacol[256],out;
uint freq[256],freq1[256];
uchar far *Picture;
uint max_max_dif,colors_used;

uchar far *load_lbm(uchar *name,uchar *pal,uint size){
uchar far *lbm;
uchar count,byt;
uchar id[4],*p;
uint h;
ulong len;
	FP_SEG(lbm)=xalloc(size);
	FP_OFF(lbm)=0;
	h=xopenr(name);
	xseek(h,12,0);
	while(!SysErr){
		if(xfgetch(h)) xseek(h,-1,1);
		xread(h,id,4);
		xread(h,&len,4);
		_asm{
			mov dx,len
			mov ax,len+2
			xchg al,ah
			xchg dl,dh
			mov len+2,dx
			mov len,ax
		}
		if(!memcmp(id,"CMAP",4)){
			f_xread(h,pal,len);
			for(p=(uchar *)pal;p<(uchar *)pal+3*256;p++){
				*p>>=2;
			}
			continue;
		}
		if(!memcmp(id,"BODY",4)) break;
		xseek(h,len,1);
	}
	init_bit_i(h,0,0xffff,0);
	while(!SysErr && FP_OFF(lbm)<size){
		count=rd_byte();
		if(count<0x80){
			rd_mem(lbm,count+1);
			lbm+=count+1;
		} else {
			byt=rd_byte();
			_asm{
				mov  cx,1
				sub  cl,count
				mov  al,byt
				les  di,lbm
				rep  stosb
				mov  lbm,di
			}
		}
	}
	norm_sys_err();
	xclose(h);
	FP_OFF(lbm)=0;
	return lbm;
}

uchar egapal[]={0,1,2,3,4,5,6,7,0x38,0x39,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,0};

void get_ega_palette(){
register uint i,j;
/*    _asm{
		push es
		pop  ds
		lea  dx,egapal
		mov  ax,1009h
		int  10h
	}*/
	for(i=0;i<16;i++){
		ega_palette[i][0]=(((egapal[i]&0x20)>>5)+((egapal[i]&4)>>1))*63/3;
		ega_palette[i][1]=(((egapal[i]&0x10)>>4)+((egapal[i]&2)>>0))*63/3;
		ega_palette[i][2]=(((egapal[i]&0x08)>>3)+((egapal[i]&1)<<1))*63/3;
	}
	for (i=1;i < 16;i++)
		for (j=0;j < 16;j++) {
			ega_palette[i*16+j][0]=(ega_palette[i][0]+ega_palette[j][0])/2;
			ega_palette[i*16+j][1]=(ega_palette[i][1]+ega_palette[j][1])/2;
			ega_palette[i*16+j][2]=(ega_palette[i][2]+ega_palette[j][2])/2;
			}
}

uint col_dif(int col1,int col2){
	_asm{
		mov  si,col1
		shl  si,1
		add  si,col1
		mov  di,col2
		shl  di,1
		add  di,col2
		mov  al,palette[si]
		sub  al,palette[di]
		jns  cd1
		neg  al
cd1:    cbw
		mov  dx,ax

		mov  al,palette[si+1]
		sub  al,palette[di+1]
		jns  cd2
		neg  al
cd2:    cbw
		add  dx,ax

		mov  al,palette[si+2]
		sub  al,palette[di+2]
		jns  cd3
		neg  al
cd3:    cbw
		add  ax,dx
	}
}

uint ega_col_dif(sint r,sint g,sint b,uint u)
{   sint h,s,v,hh,ss,vv,d,w,ww;

	if (r < 20)
		r=0;
	if (g < 20)
		g=0;
	if (b < 20)
		b=0;

	h=(r+g+b)/3;
	s=h-r;
	v=h-g;
	w=h-b;
	hh=(ega_palette[u][0]+ega_palette[u][1]+ega_palette[u][2])/3;
	ss=hh-ega_palette[u][0];
	vv=hh-ega_palette[u][1];
	ww=hh-ega_palette[u][2];

	h=abs(h-hh);
	s=abs(s-ss);
	v=abs(v-vv);
	w=abs(w-ww);

	return h+s+v+w;

	r-=ega_palette[u][0];
	g-=ega_palette[u][1];
	b-=ega_palette[u][2];
	return abs(r)+abs(g)+abs(b);
	}


void remap_colors(){
	_asm{
		les  si,Picture
		mov  cx,320*200
		mov  bh,0
l1:     mov  bl,es:[si]
		mov  al,remap[bx]
		mov  es:[si],al
		inc  si
		loop l1
	}
}

void make_freq(uint size){
uchar far *p;
register uint i;
	zero(freq);
	for(p=Picture,i=0;i<size;i++,p++)
		freq[*p]++;
}

uint test_dif(uint max_dif,uint skip_colors){
register uint i,j;
uint cur_dif,m,n;
	make_freq(320*200);
	for(i=0;i<256;i++)
		remap[i]=i;
	for(i=skip_colors;i<256;i++){
		if(freq[i]){
			cur_dif=30000;
			for(j=0;j<256;j++)
				if(freq[j] && j!=i)
					if((m=col_dif(i,j)) < cur_dif){
						n=j;
						max_max_dif=cur_dif=m;
					}
			if((ulong)cur_dif*freq[i]/40 <= max_dif){
				for(j=0;j<256;j++)
					if(remap[j]==i)
						remap[j]=n;
				freq[n]+=freq[i];
				freq[i]=0;
			}
		}
	}
	for(i=j=0;i<256;i++)
		if(freq[i]) j++;
	beep();
	return j;
}

		//c1=a1;c2=a2;
		//if(oddline) xchg c1,c2;
		//if(a1==a2) c1=a1;
		//if(b1==b2) c2=b1;

void convert_buf(){
register uint i,e;
uchar c1,c2,a1,a2,b1,b2;
	for(i=0;i<64000;i+=2){
		e=egacol[VGA_SCREEN[i]];
		c1=a1=e&255;
		c2=a2=e>>8;
		e=egacol[VGA_SCREEN[i+1]];
		b1=e&255;
		b2=e>>8;
		if((i/320)&1)
			_asm{
				mov al,c1
				mov ah,c2
				mov c1,ah
				mov c2,al
			}
		if(a1==a2) c1=a1;
		if(b1==b2) c2=b1;
		VGA_SCREEN[i]=c1;
		VGA_SCREEN[i+1]=c2;
	}
}

void convert_to_ega(uint cols,uint notmix){
uchar rmap[256];
uint min_dif,c,i,r,g,b,n;
register uint m,j;
	//set_color_regs(0,16,palette+256);
	for(j=0;j < 16;j++) {
		ega_palette[j][0]/=2;
		ega_palette[j][1]/=2;
		ega_palette[j][2]/=2;
	}
	for(i=0;i<cols;i++){
		r=palette[i][0];
		g=palette[i][1];
		b=palette[i][2];
		min_dif=30000;
		for(j=0;j < 256;j++){
			if((m=ega_col_dif(r,g,b,j)) < min_dif){
				rmap[i]=j;
				min_dif=m;
			}
			if(i<notmix) j+=16;
		}

	}
	for(j=0;j<cols;j++){
		m=rmap[j];
		egacol[j]=(m&15)+((m&0xf0)<<4);
	}
	/*
	beep();
	video_mode(0x13);
	f_memcpy(VGA_SCREEN,Picture,64000);
	convert_buf();
	xgetch();
	*/
}

void zap_ega(uint begin,uint end){
register uint i;
	for(i=begin;i<end;i++)
		if(freq1[i]) egacol[remap1[i]]=0;
}

uint align_colors(uint skipcolors){
register uint i,j;
	make_freq(320*200);
	for(i=0;i<256;i++)
		remap[i]=i;
	for(i=skipcolors;i<256;i++){
		if(!freq[i])
			for(j=i+1;j<256;j++)
				if(freq[j]){
					freq[i]=freq[j];
					freq[j]=0;
					remap[j]=i;
					memcpy(palette[i],palette[j],3);
					break;
				}
	}
	for(i=skipcolors;i<255;i++)
		if(!freq[i]) break;
	memset(palette[i],0,(256-i)*3);
	return i;
}

void save_palette(uint nr){
	xwrite(out,"CMAP",4);
	xwrite(out,&nr,1);
	xwrite(out,palette,nr*3);
	xwrite(out,egacol,nr*2);
}

void save_picture(uchar far *ptr,uint begline,uint lines,uint begx,uint len){
uint l=begline*320+begx;
uchar far *o;
	xwrite(out,"PICT",4);
	xwrite(out,&l,2);
	xwrite(out,&lines,2);
	xwrite(out,&len,2);

	/*FP_SEG(o)=xalloc(lines*len);
	FP_OFF(o)=0;
	for(l=begline;l<begline+lines;l++,o+=len)
		f_memcpy(o,&ptr[l*320+begx],len);
	FP_OFF(o)=0;
	pack_lzss(out,o,lines*len,2,9,12);
	xfree(FP_SEG(o));
	*/

	for(l=begline;l<begline+lines;l++,o+=len)
		xwritel(out,&ptr[l*320+begx],len);

}

void draw_picture(uchar far *pic,uchar *pal){
	video_mode(0x13);
	 set_color_regs(0,256,pal);
	f_memcpy(VGA_SCREEN,pic,320*200);
	xgetch();


	video_mode(0x13);
	f_memcpy(VGA_SCREEN,Picture,64000);
	convert_buf();
	xgetch();


	video_mode(3);
	xputs("max dif:");
	xputul(max_max_dif);
	xputs("\ncolors used:");
	xputul(colors_used);
}

uint reduce_colors(uint colors,uint skipcolors,uint notmix){
register uint dif,j;
	if(!skipcolors) skipcolors++;
	if(colors<256){
		for(dif=0;;dif++)
			if((j=test_dif(dif,skipcolors))<colors) break;
		remap_colors();
	}
	memcpy(freq1,freq,sizeof(freq));
	colors_used=j=align_colors(skipcolors);
	memcpy(remap1,remap,sizeof(remap));
	remap_colors();
	convert_to_ega(j,notmix);
	return j;
}

uchar zero_line[320];

uint col_empty(uchar far *pic,uint col,uint y,uint yl){
register uint i;
	for(i=y;i<y+yl;i++)
		if(pic[320*i+col]) return 0;
	return 1;
}

void picture_size(uchar far *pic,uint *x,uint *y,uint *xl,uint *yl){
register int i;
	for(i=0;i<200;i++)
		if(f_memcmp(&pic[i*320],zero_line,320)) break;
	*y=i;
	for(i=199;i>=0;i--)
		if(f_memcmp(&pic[i*320],zero_line,320)) break;
	*yl=i-*y+1;
	for(i=0;i<320;i++)
		if(!col_empty(pic,i,*y,*yl)) break;
	*x=i;
	for(i=319;i>=0;i--)
		if(!col_empty(pic,i,*y,*yl)) break;
	*xl=(i-*x+2)&0xfffe;
}

void change_bright(uint bright){
uchar *p=palette[0];
uint i,c;
	for(i=0;i<256;i++,p++){
		c=(bright**p+50)/100;
		*p=(c<0x40)?c:0x3f;
	}
}
