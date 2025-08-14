#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

void main(int argc,uchar *argv[]){
	get_ega_palette();
	Picture=load_lbm(argv[1],&palette[0][0],320*200);
	f_memset(Picture+FULL_DASH_Y*320,0,(200-FULL_DASH_Y)*320);
	reduce_colors(BACKGROUND_COLORS,0,0);
	strcpy(strrchr(argv[1],'.'),".dat");
	out=xcreate(argv[1],0);
	save_palette(BACKGROUND_COLORS);
	save_picture(Picture,0,FULL_DASH_Y,0,320);
	draw_picture(Picture,palette);
}
