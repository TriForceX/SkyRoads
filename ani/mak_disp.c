#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>

typedef struct {
	uchar   sign[3];
	uint    nr_of_frames;
	} ani_header_t;

typedef struct {
	uint    offs;
	uchar   x_len;
	uchar   y_len;
	} box_header_t;

uint out_file;

uchar far *last_pic;
uchar far *curr_pic;
uchar far *out_buf;
uchar far *out_ptr;

uint nr_of_boxes;

uint max_box_size=0xffff;
uint suppress_display;

void load_lbm(uchar *name,uchar far *lbm,uint size){
uchar count,byt;
uchar id[4],*p;
register uint h;
ulong len;
	h=xopenr(name);
	xseek(h,12,0);
	while(!SysErr){
		if(xfgetch(h)) xseek(h,-1,1);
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
{   register uint i,j;
	box_header_t box_header;

	while (!line_changed(y_base,x_base,x_len) && y_len) {
		y_base++;
		y_len--;
		}
	while (!line_changed(y_base+y_len-1,x_base,x_len) && y_len)
		y_len--;
	if (!y_len)
		return;
	while (!row_changed(x_base,y_base,y_len) && x_len) {
		x_base++;
		x_len--;
		}
	while (!row_changed(x_base+x_len-1,y_base,y_len) && x_len)
		x_len--;
	if (!x_len)
		return;

	if (y_len >= 3) {
		for (i=y_len-2;i && line_changed(y_base+i,x_base,x_len);i--)
			;
		if (i) {
			shrink_box(x_base,y_base,x_len,i);
			shrink_box(x_base,y_base+i+1,x_len,y_len-i-1);
			return;
			}
		}
	if (x_len >= 3) {
		for (i=x_len-2;i && row_changed(x_base+i,y_base,y_len);i--)
			;
		if (i) {
			shrink_box(x_base,y_base,i,y_len);
			shrink_box(x_base+i+1,y_base,x_len-i-1,y_len);
			return;
			}
		}

	if (x_len*y_len > max_box_size || x_len > 255)
		if (y_len > x_len) {
			shrink_box(x_base,y_base,x_len,y_len/2);
			shrink_box(x_base,y_base+y_len/2,x_len,y_len-y_len/2);
			return;
			}
		  else {
			shrink_box(x_base,y_base,x_len/2,y_len);
			shrink_box(x_base+x_len/2,y_base,x_len-x_len/2,y_len);
			return;
			}

	// now 1 <= x_len,y_len <= 255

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
	for (j=0;j < x_len;j++)
		if (curr_pic[320*i+x_base+j] == last_pic[320*i+x_base+j])
			out_ptr[j]=0;
		  else
			if (out_ptr[j] == 4)
				out_ptr[j]=2;
			  else
				out_ptr[j]=1;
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
	}

#define SEGMENTS    10

uint main(uint argc,uchar **argv)
{   register uint i;
	uint we;
	uchar out_fname[90];
	ani_header_t ani_header;

	while (--argc && **(++argv) == '-')
		switch (tolower((*argv)[1])) {
			case 'b'    :max_box_size=stou((*argv)+2);
						break;
			case 'n'    :suppress_display=1;
						break;
			}
	if (!max_box_size)
		max_box_size=1;

	if (argc < 3) {
		xputs("Usage: MAKE_ANI [-Bmax_box_size] [-N] lbm_file ... ani_file\n");
		return 1;
		}
	FP_SEG(last_pic)=xalloc(64000);
	FP_SEG(curr_pic)=xalloc(64000);
	FP_SEG(out_buf)=xalloc(65536);
	if (SysErr) {
		xputs("Not enough memory\n");
		return 1;
		}

	strcpy(out_fname,argv[argc-1]);
	if (!strchr(out_fname,'.'))
		strcat(out_fname,".ani");
	out_file=xcreate(out_fname,0x20);
	memcpy(ani_header.sign,"ANI",3);
	ani_header.nr_of_frames=argc-1;
	xwrite(out_file,&ani_header,sizeof(ani_header));

	load_lbm(argv[0],last_pic,64000);
	if (!suppress_display) {
		video_mode(0x13);
		f_memcpy((uchar far *)0xa0000000,last_pic,64000);
		}
	f_memcpy(out_buf,last_pic,64000);

	//pack_lzss(out_file,out_buf,64000,2,10,12);
	xseek(out_file,2*SEGMENTS,0);
	for (i=0;i < ani_header.nr_of_frames-1;i++) {
		load_lbm(argv[i+1],curr_pic,64000);
		if (!suppress_display)
			f_memcpy((uchar far *)0xa0000000,curr_pic,64000);
		nr_of_boxes=0;
		out_ptr=out_buf;
		shrink_box(0,0,320,200);
		FP_OFF(out_ptr)-=FP_OFF(out_buf);
		if (nr_of_boxes != 1) {
			xputs("picture error\n");
			exit(1);
			}
		we=xseek(out_file,0L,1)-2*SEGMENTS;
		xseek(out_file,2*i,0);
		xwrite(out_file,&we,2);
		xseek(out_file,we+2*SEGMENTS,0);
		//pack_lzss(out_file,out_buf,FP_OFF(out_ptr),2,10,12);
		xwritel(out_file,out_buf,FP_OFF(out_ptr));

		f_memcpy(last_pic,curr_pic,64000);
		}
	if (!suppress_display)
		video_mode(3);
	if (SysErr)
		xputs("An error occured during processing\n");
	return SysErr;
	}
