#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

#define GERMAN_VERSION 0
#define FRENCH_VERSION 1

#define PIC_PATH       "c:\\src\\sky2\\pic\\"

#if GERMAN_VERSION
#define BACKGROUND_FILE  PIC_PATH ## "germ\\setmenu.lbm"
#elif FRENCH_VERSION
#define BACKGROUND_FILE  PIC_PATH ## "fr\\setmenu.lbm"
#else
#define BACKGROUND_FILE  PIC_PATH ## "setmenu.lbm"
#endif

#define CURSOR_FILE      PIC_PATH ## "setcur.lbm"

#define DOT_COL    3
#define CUR1       1
#define CUR2       2

uint cl[]={1,3,5,7,9,2,4,6,8,10};

void main(){
uint colors,i,y,x,nr;
uchar far *Picture1,far *p;
uint x1,x2,y1,y2,r,l,j;
	get_ega_palette();
	Picture=load_lbm(BACKGROUND_FILE,&palette[0][0],320*200);
	colors=reduce_colors(256,0,0);
	memset(egacol,0,14*2);
	egacol[1]=0xf0f;
	out=xcreate("setmenu.dat",0);
	save_palette(colors);
	save_picture(Picture,0,200,0,320);
	xfree(FP_SEG(Picture));

	Picture=load_lbm(CURSOR_FILE,&palette[0][0],320*200);
	convert_to_ega(3,3);
	save_palette(3);
	MK_FP(Picture1,xalloc(320*200));
	for(i=0;i<10;i++){
		j=cl[i];
		f_memcpy(Picture1,Picture,320*200);
		x1=320; x2=0; y1=200; y2=0;
		for(p=Picture1;FP_OFF(p)<320*200;p++)
			if(*p!=j) *p=0;
			else {
				*p=2-(j&1);
				r=FP_OFF(p)%320; l=FP_OFF(p)/320;
				if(r<x1) x1=r;
				if(r>x2) x2=r;
				if(l<y1) y1=l;
				if(l>y2) y2=l;
			}
		save_picture(Picture1,y1,y2-y1+1,x1,x2-x1+1);
		beep();
	}
}

// 79*57
