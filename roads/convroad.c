#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>

#define ROADS 30
#define STAGE_COLORS 72

uint Road_Dat[500*7];

struct {
	uint offs;
	uint len;
} hdr[ROADS+1];

void norm_road(uint len){
register uint *p,i;
	for(p=Road_Dat,i=0;i<len;i++,p++){
		if((*p&0xf00)==0x100) *p&=0xf0f;
		if((*p&0xf00)>=0x600) *p&=0xff;
	}
}

char *spc(char *s){
	while(*s==' ') s++;
	return s;
}

uchar buf[1000];

void main(uint argc,uchar *argv[]){
uint out,list,h,road=0;
uchar name[80];
uint req_len;
	out=xcreate("roads.lzs",0);
	xseek(out,sizeof(hdr),0);
	list=xopenr(argv[1]);
	while(1){
		xfgets(list,name,80);
		if(SysErr || !*name) break;
		strrep(name,'\t',' ');
		req_len=stou(spc(strchr(name,' ')));
		hdr[road].offs=xseek(out,0,1);
		h=xopenr(name);
		xread(h,buf,STAGE_COLORS*3+6);
		xwrite(out,buf,STAGE_COLORS*3+6);
		hdr[road].len=xread(h,Road_Dat,req_len?req_len*14:sizeof(Road_Dat));
		norm_sys_err();
		xclose(h);
		norm_road(hdr[road].len);
		pack_lzss(out,Road_Dat,hdr[road].len,5,8,10);
		road++;
	}
	norm_sys_err();
	xseek(out,0,0);
	xwrite(out,hdr,sizeof(hdr));
}
