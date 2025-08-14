#include <def.h>
#include <str.h>
#include <dos.h>
#include <video.h>
#include <pack.h>

#include "convert.h"

#define  PIC_PATH       "c:\\src\\sky2\\pic\\xmas\\"

#define  FILE1          PIC_PATH ## "goworlds.lbm"
#define  FILE2          PIC_PATH ## "icon1.lbm"
#define  FILE3          PIC_PATH ## "icon2.lbm"
#define  FILE4          PIC_PATH ## "icon3.lbm"
#define  FILE5          PIC_PATH ## "icon4.lbm"
#define  FILE6          PIC_PATH ## "icon5.lbm"

uchar far *Background;

uchar bkgr_palette[256][3];

uint add_picture(uint first_col,uchar *fname){
uchar far *p;
uint k,i;
	Picture=p=load_lbm(fname,&palette[0][0],320*200);
	k=reduce_colors(255,0,0);
	if(first_col+k>255){
		xputs("tuxis");
		abort();
	}
	for(i=0;i<320*200;i++)
		if(p[i])
			Background[i]=p[i]+first_col;
	xfree(FP_SEG(p));
	memcpy(bkgr_palette[first_col],palette[0],k*3);

	memcpy(palette,bkgr_palette,256*3);
	Picture=Background;
	k=reduce_colors(200,0,0);
	memcpy(bkgr_palette,palette,256*3);

	return k;
}

void main(int argc,uchar *argv[]){
uint dif,j,i;
uint first_color;
	get_ega_palette();
	Picture=Background=load_lbm(FILE1,&palette[0][0],320*200);
	j=reduce_colors(255,0,0);
	memcpy(bkgr_palette,palette,256*3);
	j=add_picture(j,FILE2);
	j=add_picture(j,FILE3);
	j=add_picture(j,FILE4);
	j=add_picture(j,FILE5);
	j=add_picture(j,FILE6);
	draw_picture(Background,bkgr_palette);
}
