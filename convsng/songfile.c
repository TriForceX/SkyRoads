#include <def.h>
#include <dos.h>
#include <str.h>
#include <pack.h>

// 6-10-12

struct {
	uint offset,instruments,songlen;
	} hdr[20];

uchar buf[40000];

void main(uint argc,uchar **argv)
{   register uint i;
	uint h,o;

	o=xcreate("muzax.lzs",0x20);
	xseek(o,sizeof(hdr),0);
	for (i=0;i < argc-1-3;i++) {
		h=xopenr(argv[i+1]);
		xread(h,&hdr[i].instruments,2);
		xread(h,&hdr[i].songlen,2);
		xread(h,buf,hdr[i].songlen);
		xclose(h);
		hdr[i].offset=xseek(o,0L,1);
		pack_lzss(o,buf,hdr[i].songlen,stou(argv[argc-3]),stou(argv[argc-2]),stou(argv[argc-1]));
		}
	xseek(o,0L,0);
	xwrite(o,hdr,sizeof(hdr));
	}

