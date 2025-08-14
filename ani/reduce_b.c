#include <def.h>
#include <str.h>
#include <dos.h>
#include <video.h>
#include <pack.h>
#include "..\lbm\convert.h"

#define SRC_X       318
#define SRC_Y       132

uchar far *src_pic;
uint far *dest_pic;
uchar dest_pal[256*10][3];

uint load_palette(void *pal){
register uint colors;
	rd_word();
	rd_word();
	colors=rd_byte();
	rd_mem((uchar *)pal,3*colors);
	rd_mem((void far *)0xf0000000,2*colors);
	return colors;
}

uchar far *load_picture(void){
uchar far *p;
	rd_mem(p,10);
	MK_FP(p,xalloc(320*200));
	if(SysErr) return;
	rd_mem(p,320*200);
	return p;
}

void open_picture(uchar *name){
	init_bit_i(xopenr(name),0,4096,0);
}

void reduce_pic(uchar far *dest,uchar far *src,uint x_factor,
								uint y_factor,uint far *buf,uint nr)
{   uint x,y,max_freq,col,next_x,next_y,curr_x,curr_y,c;
	register uint xx,yy;
	uint freq[256];

	f_memset(dest,0,64000);
	for (y=0;y < 200;y++)
		for (x=0;x < 320;x++) {
			curr_x=x*100/x_factor;
			curr_y=y*100/y_factor;
			next_x=(x+1)*100/x_factor;
			if (next_x == curr_x)
				next_x++;
			if (next_x >= SRC_X)
				break;
			next_y=(y+1)*100/y_factor;
			if (next_y == curr_y)
				next_y++;
			if (next_y >= SRC_Y)
				break;
			zero(freq);
			max_freq=0;
			for (yy=curr_y;yy < next_y;yy++)
				for (xx=curr_x;xx < next_x;xx++)
					if (++freq[c=src[xx+320*yy]] > max_freq) {
						max_freq=freq[c];
						col=c;
						}
			dest[x+320*y]=col;
			*buf++=col+(nr<<8);
			}
	}

uint remap1[10*256];
uint freq1[10*256];

void remap_colors1(uint sizez){
	_asm{
		les  si,dest_pic
		mov  cx,sizez
l1:     mov  bx,es:[si]
		shl  bx,1
		mov  ax,remap1[bx]
		mov  es:[si],ax
		add  si,2
		loop l1
	}
}

void make_freq1(uint size){
uint far *p;
register uint i;
	zero(freq1);
	for(p=dest_pic,i=0;i<size;i++,p++)
		freq1[*p]++;
}

uint col_dif1(int col1,int col2){
	_asm{
		mov  si,col1
		shl  si,1
		add  si,col1
		mov  di,col2
		shl  di,1
		add  di,col2
		mov  al,dest_pal[si]
		sub  al,dest_pal[di]
		jns  cd1
		neg  al
cd1:    cbw
		mov  dx,ax
		mov  al,dest_pal[si+1]
		sub  al,dest_pal[di+1]
		jns  cd2
		neg  al
cd2:    cbw
		add  dx,ax
		mov  al,dest_pal[si+2]
		sub  al,dest_pal[di+2]
		jns  cd3
		neg  al
cd3:    cbw
		add  ax,dx
	}
}

uint pics;

uint align_colors1(){
register uint i,j;
	make_freq1(50*25*pics);
	for(i=0;i<256*pics;i++)
		remap1[i]=i;
	for(i=0;i<256*pics;i++){
		if(!freq1[i])
			for(j=i+1;j<256*pics;j++)
				if(freq1[j]){
					freq1[i]=freq1[j];
					freq1[j]=0;
					remap1[j]=i;
					memcpy(dest_pal[i],dest_pal[j],3);
					break;
				}
	}
	for(i=0;i<256*pics;i++)
		if(!freq1[i]) break;
	return i;
}

uint test_dif1(uint max_dif){
register uint i,j;
uint cur_dif,m,n;
	make_freq1(50*25*pics);
	for(i=0;i<256*pics;i++)
		remap1[i]=i;
	for(i=1;i<256*pics;i++){
		if(freq1[i]){
			cur_dif=30000;
			for(j=0;j<256*pics;j++)
				if(freq1[j] && j!=i)
					if((m=col_dif1(i,j)) < cur_dif){
						n=j;
						cur_dif=m;
					}
			if((ulong)cur_dif*freq1[i]/8 <= max_dif){
				for(j=0;j<256*pics;j++)
					if(remap1[j]==i)
						remap1[j]=n;
				freq1[n]+=freq1[i];
				freq1[i]=0;
			}
		}
	}
	for(i=j=0;i<256*pics;i++)
		if(freq1[i]) j++;
	beep();
	return j;
}

uint reduce_col(uint colors){
register uint dif,j;
	if(colors<256){
		for(dif=5;;dif++)
			if((j=test_dif1(dif))<colors) break;
		remap_colors1(50*25*pics);
	}
	j=align_colors1();
	remap_colors1(50*25*pics);
	return j;
}

// (4+8+1+39*(0..4))*320+9,u
// (4+8+1+39*(0..4))*320+9+160,u

uint vgaaddr[10]={4489-320,16969-320,29449-320,41929-320,54409-320,
				  4649-320,17129-320,29609-320,42089-320,54569-320
};

uint main(uint argc,uchar **argv)
{   uint i,j,nr,size,colors,total_colors;

	xcdd("c:\\pic");
	pics=argc-1;
	FP_SEG(dest_pic)=xalloc(50*25*2*pics);
	FP_OFF(dest_pic)=0;

	if (SysErr) {
		xputs("Not enough memory\n");
		return 1;
		}
	for (i=0;i < argc-1;i++) {
		src_pic=load_lbm(argv[i+1],&palette[0][0],320*200);
		if (SysErr) {
			xputs("Not enough memory\n");
			return 1;
			}
		video_mode(0x13);
		set_color_regs(0,256,palette);
		memcpy(dest_pal[256*i],palette,256*3);
		reduce_pic((void far *)0xa0000000,src_pic,16,19,dest_pic+50*25*i,i);
		xfree(FP_SEG(src_pic));
		}
	colors=reduce_col(200);

	video_mode(0x13);
	set_color_regs(0,256,dest_pal);
	for(j=0;j<pics;j++){
		for(i=0;i<50*25;i++)
			VGABUF[i/50*320+i%50+vgaaddr[j]]=dest_pic[i+j*50*25];
		VGABUF[vgaaddr[j]+85-9]=1;
	}
	xgetch();
	video_mode(3);
	xputul(colors);

	xcdd("e:");
	if (SysErr)
		xputs("An error occured during processing\n");
	return SysErr;
	}
