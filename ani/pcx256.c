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

uchar Cnt=0,Msk=0;
extern uchar palette[256*3];

uchar getmask(){
	if(Cnt) {
		Cnt--;
		return Msk;
	}
	Cnt=rd_byte();
	if((Cnt & 0xc0)==0xc0) {
		Cnt&=0x3f;Cnt--;
		Msk=rd_byte();
		return Msk;
	}
	Msk=Cnt;Cnt=0;
	return Msk;
}

uchar far *load_320x200x256_pcx(uchar *fname,uchar *palette,uint size){
uint h;
pcx_hdr_t hdr;
uchar *p,far *pcx;
	if(size>320*200) size=320*200;
	FP_SEG(pcx)=xalloc(size);
	FP_OFF(pcx)=0;
	h=xopenr(fname);
	xseek(h,-769L,2);
	if(xfgetch(h)!=0xc) sys_err(255);
	xread(h,palette,3*256);
	for(p=palette;p<&palette[256*3];p++) *p>>=2;
	rewind(h);
	init_bit_i(h,0,0xffff,0);
	rd_mem(&hdr,sizeof(hdr));
	while(!SysErr && FP_OFF(pcx)<size)
		*pcx++=getmask();
	xclose(h);
	FP_OFF(pcx)=0;
	return pcx;
}

