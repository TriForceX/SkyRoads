#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include "..\lbm\convert.h"

typedef struct {
	uchar   sign[4];
	uint    nr_of_frames;
	} ani_header_t;

typedef struct {
	uint    offs;
	uchar   x_len;
	uchar   y_len;
	} box_header_t;

uchar far *last_pic;
uchar far *curr_pic;

uint nr_of_boxes;

uint max_box_size=0xffff;
uint suppress_display;

uchar far *(*load_pic)(uchar *name,uchar *pal,uint size);

uchar far *load_320x200x256_pcx(uchar *fname,uchar *palette,uint size);

/*
void load_lbm(uchar *name,uchar far *lbm,uint size){
uchar count,byt;
uchar id[4],*p;
uint h;
ulong len;
	h=xopenr(name);
	xseek(h,12,0);
	while(!SysErr){
		if (xfgetch(h))
			xseek(h,-1,1);
		xread(h,id,4);
		xread(h,&len,4);
		_asm{
			mov dx,len
			mov ax,len+2
			xchg al,ah
			xchg dl,dh
			mov len+2,dx
			mov len,ax
			}
		if(!memcmp(id,"BODY",4)) break;
		xseek(h,len,1);
		}
	init_bit_i(h,0,0xffff,0);
	while(!SysErr && FP_OFF(lbm)<size){
		count=rd_byte();
		if(count<0x80){
			rd_mem(lbm,count+1);
			lbm+=count+1;
		} else {
			byt=rd_byte();
			_asm{
				mov  cx,1
				sub  cl,count
				mov  al,byt
				les  di,lbm
				rep  stosb
				mov  lbm,di
			}
		}
	}
	norm_sys_err();
	xclose(h);
}
*/

uint line_changed(uint line,uint beg,uint len)
{   uint offs;

	offs=320*line+beg;
	return f_memcmp(last_pic+offs,curr_pic+offs,len);
	}

uint row_changed(uint row,uint beg,uint len)
{   uint offs;

	offs=320*beg+row;
	_asm {
		push    ds
		mov     si,offs
		mov     cx,len
		mov     es,word ptr curr_pic+2
		mov     ds,word ptr last_pic+2
		jcxz    j0
	 l0:mov     al,byte ptr [si]
		add     si,320
		cmp     al,byte ptr es:[si-320]
		loope   l0
		mov     ax,1
		jne     j1
	 j0:mov     ax,cx
	 j1:pop     ds
		}
	}

void shrink_box(uint x_base,uint y_base,uint x_len,uint y_len)
{   register uint i;
	box_header_t box_header;

	while (!line_changed(y_base,x_base,x_len) &&
			!line_changed(y_base+1,x_base,x_len) && y_len >= 2) {
		y_base+=2;
		y_len-=2;
		}
	while ( !line_changed(y_base+y_len-1,x_base,x_len) &&
			!line_changed(y_base+y_len-2,x_base,x_len) && y_len >= 2)
		y_len-=2;
	if (!y_len)
		return;
	while ( !row_changed(x_base,y_base,y_len) &&
			!row_changed(x_base+1,y_base,y_len) && x_len >= 2) {
		x_base+=2;
		x_len-=2;
		}
	while ( !row_changed(x_base+x_len-1,y_base,y_len) &&
			!row_changed(x_base+x_len-2,y_base,y_len) && x_len >= 2)
		x_len-=2;
	if (!x_len)
		return;

	if (y_len >= 3*2) {
		for (i=y_len-4;i && (line_changed(y_base+i,x_base,x_len) ||
							 line_changed(y_base+i+1,x_base,x_len));i-=2)
			;
		if (i) {
			shrink_box(x_base,y_base,x_len,i);
			shrink_box(x_base,y_base+i+2,x_len,y_len-i-2);
			return;
			}
		}
	if (x_len >= 3*2) {
		for (i=x_len-4;i && (row_changed(x_base+i,y_base,y_len) ||
							 row_changed(x_base+i+1,y_base,y_len));i-=2)
			;
		if (i) {
			shrink_box(x_base,y_base,i,y_len);
			shrink_box(x_base+i+2,y_base,x_len-i-2,y_len);
			return;
			}
		}

	if (x_len*y_len > max_box_size || x_len > 255)
		if (y_len > x_len) {
			shrink_box(x_base,y_base,x_len,(y_len/2)&~1);
			shrink_box(x_base,y_base+((y_len/2)&~1),x_len,y_len-((y_len/2)&~1));
			return;
			}
		  else {
			shrink_box(x_base,y_base,((x_len/2)&~1),y_len);
			shrink_box(x_base+((x_len/2)&~1),y_base,x_len-((x_len/2)&~1),y_len);
			return;
			}

	// now 1 <= x_len,y_len <= 255

	save_picture(curr_pic,y_base,y_len,x_base,x_len);
	nr_of_boxes++;
	for (i=y_base;i < y_base+y_len;i++) {
		*((uchar far *)0xa0000000+320*i+x_base)=0x0f;
		*((uchar far *)0xa0000000+320*i+x_base+x_len-1)=0x0f;
		}
	f_memset((uchar far *)0xa0000000+320*y_base+x_base,0x0f,x_len);
	f_memset((uchar far *)0xa0000000+320*(y_base+y_len-1)+x_base,0x0f,x_len);

	/*
	if (FP_OFF(out_ptr)+sizeof(box_header)+x_len*y_len < FP_OFF(out_ptr)) {
		xputs("Output buffer overflow\n");
		exit(1);
		}

	nr_of_boxes++;
	box_header.offs=320*y_base+x_base;
	box_header.x_len=x_len;
	box_header.y_len=y_len;
	f_memcpy(out_ptr,&box_header,sizeof(box_header));
	out_ptr+=sizeof(box_header);
	for (i=y_base;i < y_base+y_len;i++) {
		f_memcpy(out_ptr,curr_pic+320*i+x_base,x_len);
		out_ptr+=x_len;
		if (!suppress_display) {
			*((uchar far *)0xa0000000+320*i+x_base)=0x0f;
			*((uchar far *)0xa0000000+320*i+x_base+x_len-1)=0x0f;
			}
		}
	if (!suppress_display) {
		f_memset((uchar far *)0xa0000000+320*y_base+x_base,0x0f,x_len);
		f_memset((uchar far *)0xa0000000+320*(y_base+y_len-1)+x_base,0x0f,x_len);
		}
	*/
	}

uint main(uint argc,uchar **argv)
{   register uint i;
	uchar out_fname[90];
	ani_header_t ani_header;
	uint list_h;
	uchar pic_fname[80];
	ulong nr_offset;

	get_ega_palette();

	load_pic=load_lbm;
	while (--argc && **(++argv) == '-')
		switch (tolower((*argv)[1])) {
			case 'b'    :max_box_size=stou((*argv)+2);
						break;
			case 'n'    :suppress_display=1;
						break;
			case 'p'    :load_pic=load_320x200x256_pcx;
						break;
			}
	if (!max_box_size)
		max_box_size=1;

	if (argc < 2) {
		xputs("Usage: MAKE_ANI [-Bmax_box_size] [-N] [-P] lbm_file_list ani_file\n");
		return 1;
		}
	strcpy(out_fname,argv[argc-1]);
	if (!strchr(out_fname,'.'))
		strcat(out_fname,".ani");
	out=xcreate(out_fname,0x20);
	memcpy(ani_header.sign,"ANIM",4);
	ani_header.nr_of_frames=0;
	xwrite(out,&ani_header,sizeof(ani_header));
	list_h=xopenr(argv[0]);
	xfgets(list_h,pic_fname,80);
	rewind(list_h);
	last_pic=load_pic(pic_fname,&palette[0][0],64000);
	change_bright(130);

	convert_to_ega(255,0);
	if(!SysErr) f_memset(last_pic,0,64000);
	save_palette(255);

	if (!suppress_display) {
		video_mode(0x13);
		set_color_regs(0,256,palette);
		}

	for (i=0;;i++) {
		xfgets(list_h,pic_fname,80);
		if (!*pic_fname || SysErr==EOF) {
			norm_sys_err();
			break;
			}
		if(curr_pic) xfree(FP_SEG(curr_pic));
		curr_pic=load_pic(pic_fname,&palette[0][0],64000);
		if (!suppress_display)
			f_memcpy((uchar far *)0xa0000000,curr_pic,64000);
		nr_of_boxes=0;
		nr_offset=xseek(out,2L,1)-2;
		shrink_box(0,0,320,200);
		xseek(out,nr_offset,0);
		xwrite(out,&nr_of_boxes,2);
		xseek(out,0L,2);
		f_memcpy(last_pic,curr_pic,64000);
		ani_header.nr_of_frames++;
		}
	rewind(out);
	xwrite(out,&ani_header,sizeof(ani_header));
	if (!suppress_display) {
		xgetch();
		video_mode(3);
		}
	if (SysErr)
		xputs("An error occured during processing\n");
	return SysErr;
	}




