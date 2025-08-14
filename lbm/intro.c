#include <def.h>
#include <str.h>
#include <dos.h>
#include <video.h>
#include <pack.h>

#include "convert.h"

#define GERMAN_VERSION 0
#define FRENCH_VERSION 1
#define XMAS_VERSION   1

#define  PIC_PATH       "c:\\src\\sky2\\pic\\"

#define  BACKGROUND_FILE  PIC_PATH ## "logoroad.lbm"
#if XMAS_VERSION
#define  TITLE_FILE1      PIC_PATH ## "xmas\\logotxt1.lbm"
#define  TITLE_FILE2      PIC_PATH ## "xmas\\logotxt3.lbm"
#else
#define  TITLE_FILE1      PIC_PATH ## "logotxt1.lbm"
#define  TITLE_FILE2      PIC_PATH ## "logotxt3.lbm"
#endif

#define  SUBTITLE_FILE1   PIC_PATH ## "title0.lbm"
#if !XMAS_VERSION
#define  SUBTITLE_FILE2   PIC_PATH ## "title1.lbm"
#else
#define  SUBTITLE_FILE2   PIC_PATH ## "xmas\\title1.lbm"
#endif

#if GERMAN_VERSION

#define  SUBTITLE_FILE3   PIC_PATH ## "title2.lbm"
#define  SUBTITLE_FILE4   PIC_PATH ## "title3.lbm"
#define  SUBTITLE_FILE5   PIC_PATH ## "title4.lbm"
#define  SUBTITLE_FILE6   PIC_PATH ## "germ\\title5g.lbm"
#define  SUBTITLE_FILE7   PIC_PATH ## "title6.lbm"
#define  MENU_FILE1       PIC_PATH ## "germ\\menu1.lbm"
#define  MENU_FILE2       PIC_PATH ## "germ\\menu2.lbm"
#define  MENU_FILE3       PIC_PATH ## "germ\\menu3.lbm"

#elif FRENCH_VERSION

#define  SUBTITLE_FILE3   PIC_PATH ## "title2.lbm"
#define  SUBTITLE_FILE4   PIC_PATH ## "fr\\title3.lbm"
#define  SUBTITLE_FILE5   PIC_PATH ## "fr\\title4.lbm"
#define  SUBTITLE_FILE6   PIC_PATH ## "fr\\title5.lbm"
#define  SUBTITLE_FILE7   PIC_PATH ## "title6.lbm"
#define  MENU_FILE1       PIC_PATH ## "fr\\menu1.lbm"
#define  MENU_FILE2       PIC_PATH ## "fr\\menu2.lbm"
#define  MENU_FILE3       PIC_PATH ## "fr\\menu3.lbm"

#else

#define  SUBTITLE_FILE3   PIC_PATH ## "title2.lbm"
#define  SUBTITLE_FILE4   PIC_PATH ## "title3.lbm"
#define  SUBTITLE_FILE5   PIC_PATH ## "title4.lbm"
#define  SUBTITLE_FILE6   PIC_PATH ## "title5.lbm"
#define  SUBTITLE_FILE7   PIC_PATH ## "title6.lbm"
#define  MENU_FILE1       PIC_PATH ## "menu1.lbm"
#define  MENU_FILE2       PIC_PATH ## "menu2.lbm"
#define  MENU_FILE3       PIC_PATH ## "menu3.lbm"

#endif

#define BK_COLORS 80

uchar far *Background, far *Menu;

uchar text_palette[256][3];
uchar bkgr_palette[256][3];

uchar palette1[256][3];
uchar palette2[256][3];

#define MAX_PICS 10

uchar far *pic[MAX_PICS];
uchar color_dif[256][MAX_PICS],c[MAX_PICS],zero_array[320];

uint mx,my,mxl,myl;

uint mix_pics1(uint pics){
int h,x,xl;
uint i,j,dif,colors_found,endcol;
uchar far *p;
	p=pic[0];
	for(colors_found=i=0;i<320*100;i++){
		for(j=0;j<pics;j++)
			c[j]=pic[j][i];
		for(j=0;j<colors_found;j++)
			if(!memcmp(color_dif[j],c,pics)) break;
		if(j==colors_found){
			if(++colors_found==256){
				xputs("tuxis1");
				exit(1);
			}
			memcpy(color_dif[j],c,pics);
		}
		p[i]=j;
	}
	for(i=0;i<pics;i++){
		for(j=0;j<colors_found;j++)
			memcpy(palette[j],text_palette[color_dif[j][i]],3);
		convert_to_ega(colors_found,0);
		save_palette(colors_found);
	}
	picture_size(p,&x,&i,&xl,&j);
	save_picture(p,i,(j+1)&0xfffe,0,320);
	return colors_found;
}


uint mix_pics(uchar far *pic1,uchar far *pic2,uint size){
uint color_dif[256],c,colors_found,r,l;
register uint i,j;
uchar far *p;
	MK_FP(p,xalloc(320*200));
	for(colors_found=1,i=0;i<size;i++,p++){
		c=pic1[i]+(pic2[i]<<8);
		if(c & 0xff00){
			for(j=1;j<colors_found;j++)
				if(color_dif[j]==c) break;
			if(j==colors_found){
				memcpy(palette1[j],bkgr_palette[c&255],3);
				memcpy(palette2[j],text_palette[(c>>8)],3);
				if(++colors_found==256){
					xputs("tuxis");
					exit(1);
				}
				color_dif[j]=c;
			}
			*p=j;
		} else *p=0;
	}
	FP_OFF(p)=0;
	memcpy(palette,palette1,sizeof(palette));
	convert_to_ega(colors_found,0);
	save_palette(colors_found);
	memcpy(palette,palette2,sizeof(palette));
	convert_to_ega(colors_found,0);
	save_palette(colors_found);
	picture_size(p,&mx,&my,&mxl,&myl);
	mx--; mxl+=2; myl++;
	save_picture(p,my,myl,mx,mxl);
	xfree(FP_SEG(p));
	xfree(FP_SEG(pic2));
	return colors_found;
}

void main(int argc,uchar *argv[]){
uint dif,j,i;
uint first_color;
	get_ega_palette();
	Picture=Background=load_lbm(BACKGROUND_FILE,&palette[0][0],320*200);
	j=reduce_colors(BK_COLORS,0,0);
	out=xcreate("intro.dat",0);
	save_palette(j);
	save_picture(Background,0,200,0,320);
	memcpy(bkgr_palette,palette,sizeof(palette));
	pic[0]=load_lbm(TITLE_FILE1,text_palette[0],320*200);
	pic[1]=load_lbm(TITLE_FILE2,text_palette[0],320*200);
	if(SysErr) exit(0);
	mix_pics1(2);
	xfree(FP_SEG(pic[1]));
	xfree(FP_SEG(pic[0]));

	mix_pics(Background,load_lbm(MENU_FILE1,text_palette[0],320*200),320*200);



	draw_picture(pic[1],text_palette);





	_asm push mx;
	_asm push my;
	_asm push mxl;
	_asm push myl;

	mix_pics(Background,load_lbm(SUBTITLE_FILE1,text_palette[0],320*200),320*200);
	mix_pics(Background,load_lbm(SUBTITLE_FILE2,text_palette[0],320*200),320*200);
	mix_pics(Background,load_lbm(SUBTITLE_FILE3,text_palette[0],320*200),320*200);
	mix_pics(Background,load_lbm(SUBTITLE_FILE4,text_palette[0],320*200),320*200);
	mix_pics(Background,load_lbm(SUBTITLE_FILE5,text_palette[0],320*200),320*200);
	mix_pics(Background,load_lbm(SUBTITLE_FILE6,text_palette[0],320*200),320*200);
	mix_pics(Background,load_lbm(SUBTITLE_FILE7,text_palette[0],320*200),320*200);


	_asm pop myl;
	_asm pop mxl;
	_asm pop my;
	_asm pop mx;

	out=xcreate("mainmenu.dat",0);
	Picture=load_lbm(MENU_FILE1,palette[0],320*200);
	reduce_colors(256,0,256);
	save_palette(3);
	save_picture(Picture,my,myl,mx,mxl);
	xfree(FP_SEG(Picture));

	Picture=load_lbm(MENU_FILE2,palette[0],320*200);
	reduce_colors(256,0,256);
	save_picture(Picture,my,myl,mx,mxl);
	xfree(FP_SEG(Picture));

	Picture=load_lbm(MENU_FILE3,palette[0],320*200);
	reduce_colors(256,0,256);
	save_picture(Picture,my,myl,mx,mxl);
	xfree(FP_SEG(Picture));

}
