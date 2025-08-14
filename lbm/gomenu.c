#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

#define LINES (4+8+2+25)

void main(int argc,uchar *argv[]){
uint colors,i,x,y,xl,yl;
uchar far *Picture1;
	get_ega_palette();
	Picture1=load_lbm(argv[2],&palette[0][0],320*200);
	Picture=load_lbm(argv[1],&palette[240][0],320*200);
	for(i=0;i<320*200;i++)
		if(x=Picture1[i]) Picture[i]=x;
		else Picture[i]+=240;
	draw_picture(Picture,palette);

	colors=reduce_colors(256,2,4);
	//zero(egacol);
	out=xcreate("gomenu.dat",0);
	save_palette(colors);
	save_picture(Picture,0,200,0,320);
	xfree(FP_SEG(Picture));


	/*colors=reduce_colors(256,2,4);
	save_palette(colors);
	for(i=0;i<5;i++)
		save_picture(Picture,i*LINES,LINES,0,160);
	for(i=0;i<5;i++)
		save_picture(Picture,i*LINES,LINES,160,160);
	xfree(FP_SEG(Picture));
	*/
	Picture=load_lbm(argv[3],&palette[0][0],320*200);
	colors=reduce_colors(256,0,0);
	save_palette(colors);

	picture_size(Picture,&x,&y,&xl,&yl);
	save_picture(Picture,y,yl,x,xl);

}
// gomenu.lbm goworlds.lbm gocur.lbm
