#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

void main(int argc,uchar *argv[]){
uint colors,i,x,y,xl,yl;
uchar *p;
	get_ega_palette();
	Picture=load_lbm(argv[1],&palette[0][0],320*200);
	colors=reduce_colors(256,0,0);
	out=xcreate("order.dat",0);
	save_palette(colors);
	save_picture(Picture,0,200,0,320);

	draw_picture(Picture,palette);
	p=palette;
	for(i=0;i<3*256;i++,p++){
		*p=*p + (63-*p)*32/64;
	}

	draw_picture(Picture,palette);
}
// order.lbm
