#include <def.h>
#include <str.h>
#include <dos.h>

uchar buf[50000];

void main(){
uchar far *p;
uint i,len=12;
uint index[6],h;
	index[0]=len;
	len+=xread(xopenr("pauk"),&buf[len-12],0xffff);
	norm_sys_err();
	index[1]=len;
	len+=xread(xopenr("jump"),&buf[len-12],0xffff);
	norm_sys_err();
	index[2]=len;
	len+=xread(xopenr("pups"),&buf[len-12],0xffff);
	norm_sys_err();
	index[3]=len;
	len+=xread(xopenr("fuelout"),&buf[len-12],0xffff);
	norm_sys_err();
	index[4]=len;
	len+=xread(xopenr("supplies"),&buf[len-12],0xffff);
	norm_sys_err();
	index[5]=len;
	xwrite(h=xcreate("out",0),index,12);
	xwrite(h,buf,len-12);
	xseek(h,32100,0);
}
