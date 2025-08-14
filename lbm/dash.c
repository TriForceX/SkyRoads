#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

void main(int argc,uchar *argv[]){
register uint i;
	get_ega_palette();
	Picture=load_lbm(argv[1],&palette[0][0],320*200);
	reduce_colors(DASHBOARD_COLORS,9,9);
	for(i=0;i<16;i++)
		egacol[i]=i+(i<<8);
	out=xcreate("dashbrd.dat",0);
	save_palette(DASHBOARD_COLORS);
	save_picture(Picture,DASH_Y,200-DASH_Y,0,320);
	draw_picture(Picture,palette);
	xfree(FP_SEG(Picture));
	Picture=load_lbm(argv[2],&palette[0][0],320*200);
	save_picture(Picture,DASH_Y,200-DASH_Y,0,320);
	draw_picture(Picture,palette);
}
// dashbrd.lbm egaboard.lbm