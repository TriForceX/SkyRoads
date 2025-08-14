#include <def.h>
#include <str.h>
#include <dos.h>
#include "convert.h"

#define DOT_COL    255
#define DARK_RED   1
#define LIGHT_RED  2
#define MIDDLE_RED 3

uchar car[30*24],dark_car[30*24],light_car[30*24],far *Outpic;
uint car_x[100],car_y[100];

void save_car(uint x,uint y,uint p){
register uint j,i;
uchar c;
	for(j=0;j<24;j++)
		for(i=0;i<30;i++){
			c=Picture[(j+y)*320+i+x];
			//if(c) c+=256-BACKGROUND_COLORS-26-1;
			car[i*24+j]=c;
		}
	memcpy(dark_car,car,sizeof(car));
	memcpy(light_car,car,sizeof(car));
	for(i=0;i<24*30;i++)
		if(dark_car[i]==MIDDLE_RED || dark_car[i]==LIGHT_RED)
			dark_car[i]=DARK_RED;
	for(i=0;i<24*30;i++)
		if(light_car[i]==MIDDLE_RED || light_car[i]==DARK_RED)
			light_car[i]=LIGHT_RED;
	if(p) {
		f_memcpy(Outpic,dark_car,sizeof(car));
		Outpic+=sizeof(car);
	}
	f_memcpy(Outpic,car,sizeof(car));
	Outpic+=sizeof(car);
	if(p) {
		f_memcpy(Outpic,light_car,sizeof(car));
		Outpic+=sizeof(car);
	}
}

void main(int argc,uchar *argv[]){
uint dif,j,i,x,y,nr;
uint first_color;
	get_ega_palette();
	Picture=load_lbm(argv[1],&palette[0][0],320*200);
	MK_FP(Outpic,xalloc(0xffff));
	for(y=nr=0;y<200;y++)
		for(x=0;x<320;x++)
			if(Picture[y*320+x]==DOT_COL){
				car_x[nr]=x+1;
				car_y[nr]=y+1;
				Picture[y*320+x]=0;
				nr++;
			}
	reduce_colors(CAR_COLORS,4);
	out=xcreate("cars.dat",0);
	save_palette(CAR_COLORS);
	for(i=0;i<nr;i++)
		save_car(car_x[i],car_y[i],i>=14);
	xwrite(out,"PICT",4);
	i=0;
	xwrite(out,&i,2);
	i=FP_OFF(Outpic)/24;
	xwrite(out,&i,2);
	i=24;
	xwrite(out,&i,2);
	i=FP_OFF(Outpic);
	FP_OFF(Outpic)=0;
	xwritel(out,Outpic,i);
	draw_picture(Picture,palette);
}



/*
x    y    time


y (norm, yles, alla)
x vasakult paremale
time

30*24

254 color

	|-\
	|* \
	|* /
	|-/

*/
