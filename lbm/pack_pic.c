#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>

struct {
	uchar far *ptr;
	uchar colors;
} pal_h;

struct {
	uchar far *ptr;
	uint  a;
} ani_h;

struct {
	uchar far *ptr;
	uint  addr,lines,len;
} pic_h;

uchar pal[5*256];

void main(uint argc,uchar *argv[]){
uchar id[4];
uint h,out,w=0,i;
uchar far *p;
	FP_OFF(p)=0;
	h=xopenr(argv[1]);
	strcpy(strchr(argv[1],'.')+1,"lzs");
	out=xcreate(argv[1],0);
	do{
		xread(h,id,4);
		if(SysErr){
			norm_sys_err();
			break;
		}
		xseek(h,-4,1);
		if(!memicmp(id,"PICT",4)){
			xread(h,&pic_h,sizeof(pic_h));
			FP_SEG(p)=xalloc(pic_h.lines*pic_h.len);
			f_xread(h,p,pic_h.lines*pic_h.len);
			xwrite(out,&pic_h,sizeof(pic_h));
			pack_lzss(out,p,pic_h.lines*pic_h.len,stou(argv[2]),stou(argv[3]),stou(argv[4]));
			xfree(FP_SEG(p));
			w=0;
		} else if(!memicmp(id,"CMAP",4)){
			xread(h,&pal_h,sizeof(pal_h));
			xread(h,pal,5*pal_h.colors);
			xwrite(out,&pal_h,sizeof(pal_h));
			xwrite(out,pal,5*pal_h.colors);
			w=0;
		} else if(!memicmp(id,"ANIM",4)){
			xread(h,&ani_h,sizeof(ani_h));
			xwrite(out,&ani_h,sizeof(ani_h));
		} else {
			/*if(w){
				xputs("L„bu");
				return;
			} */
			xread(h,&i,2);
			xwrite(out,&i,2);
			w=1;
		}
	} while(!SysErr);
	if(SysErr) xputs("error");
}
