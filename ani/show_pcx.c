#include <def.h>
#include <str.h>
#include <dos.h>
#include <video.h>
#include <pack.h>

typedef struct {
	uchar pcx_id;                    /* 0x0a*/
	uchar version;
	uchar encoding;                  /* 01 rle (rll) */
	uchar bpp;                       /* bits per pixel */
	uint upleftx,uplefty;
	uint lorightx,lorighty;
	uint display_xres,display_yres; /* # pixels on screen*/
	uchar palette[48];
	uchar reserved;
	uchar nplanes;
	uint bytesperline;
	uint paletteinfo;
	uchar reserved2[58];
} pcx_hdr_t;
pcx_hdr_t pcx;

uint h;

ulong fpos;

/**************************** main program **********************************/

uchar Cnt=0,Msk=0;

uchar getmask(){
long i=xseek(h,0,1);
	if(Cnt) {
		Cnt--;
		return Msk;
	}
	Cnt=rd_byte();
	fpos++;

	if((Cnt & 0xc0)==0xc0) {
		Cnt&=0x3f;Cnt--;
		Msk=rd_byte(); fpos++;
		return Msk;
	}
	Msk=Cnt;Cnt=0;
	return Msk;
}

uchar palette[256*3],*p;

void main(uint argc,uchar *argv[]){
uint plane,x,y;
uchar n;
	h=xopenr(argv[1]);
	xseek(h,-769L,2);
	if(xfgetch(h)!=0xc) abort();
	xread(h,palette,3*256);
	for(p=palette;p<&palette[256*3];p++) *p>>=2;

	rewind(h);
	init_bit_i(h,0,0xffff,0);
	rd_mem(&pcx,sizeof(pcx));
	video_mode(0x13);
	set_color_regs_wait(0,256,palette);

	for(y=0;y<200;y++)
		for(x=0;x<320;x++)
			VGA_SCREEN[y*320+x]=getmask();
	xgetch();
	xclose(h);
	video_mode(3);
}
