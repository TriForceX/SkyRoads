#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

#define FRENCH_VERSION  0
#define GERMAN_VERSION  0
#define DEMO_HELP       1

#if GERMAN_VERSION
#define  PIC_PATH       "c:\\src\\sky2\\pic\\germ\\"
#elif FRENCH_VERSION
#define  PIC_PATH       "c:\\src\\sky2\\pic\\fr\\"
#else
#define  PIC_PATH       "c:\\src\\sky2\\pic\\"
#endif

#define  HELP_SCREEN1   PIC_PATH ## "help1.lbm"

#if DEMO_HELP && !GERMAN_VERSION && !FRENCH_VERSION
#define  HELP_SCREEN2   PIC_PATH ## "help2dem.lbm"
#else
#define  HELP_SCREEN2   PIC_PATH ## "help2.lbm"
#endif
#define  HELP_SCREEN3   PIC_PATH ## "help3.lbm"

uint ep[]={   0x303,0xb0b,0xc0c,
			  0x303,0xb0b,0x808,
			  0x303,0xb0b,0x202,
			  0x303,0xb0b,0xa0a,
			  0x303,0xb0b,0x909,
			  //0xf0f
};

void main(int argc,uchar *argv[]){
uint colors,i,x,y,xl,yl;
	get_ega_palette();
	out=xcreate("helpmenu.dat",0);

#if !FRENCH_VERSION
	Picture=load_lbm(HELP_SCREEN1,&palette[0][0],320*200);
	colors=reduce_colors(256,0,0);
	zero(egacol);
	egacol[1]=0xf0f;
	save_palette(colors);
	save_picture(Picture,0,200,0,320);
	draw_picture(Picture,palette);
#endif

	Picture=load_lbm(HELP_SCREEN2,&palette[0][0],320*200);
	colors=reduce_colors(256,0,0);
	zero(egacol);
	egacol[1]=0xf0f;
	memcpy(&egacol[colors-15],ep,2*15);
	save_palette(colors);
	save_picture(Picture,0,200,0,320);
	draw_picture(Picture,palette);

#if DEMO_HELP && !GERMAN_VERSION && !FRENCH_VERSION
	Picture=load_lbm(HELP_SCREEN3,&palette[0][0],320*200);
	colors=reduce_colors(256,0,0);
	zero(egacol);
	egacol[1]=0xf0f;
	save_palette(colors);
	save_picture(Picture,0,200,0,320);
	draw_picture(Picture,palette);
#endif

}
