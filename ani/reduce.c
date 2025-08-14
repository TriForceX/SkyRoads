#include <def.h>
#include <str.h>
#include <dos.h>
#include <video.h>
#include <pack.h>
#include "..\lbm\convert.h"

#define SRC_X       190
#define SRC_Y       95

uchar far *src_pic1;
uchar far *src_pic2;
uchar far *src_pic3;
uchar far **seq[]={&src_pic1,&src_pic2,&src_pic3,&src_pic2};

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
uchar far *out_buf;

uint nr_of_boxes;

uint max_box_size=1000;

uint egacol1[256];

uint load_palette(void *pal){
register uint colors;
	rd_word();
	rd_word();
	colors=rd_byte();
	rd_mem((uchar *)pal,3*colors);
	rd_mem(egacol1,2*colors);
	return colors;
}

uchar far *load_picture(void){
uchar far *p;
	rd_mem(p,10);
	MK_FP(p,xalloc(320*200));
	if(SysErr) return;
	rd_mem(p,320*200);
	return p;
}

void open_picture(uchar *name){
	init_bit_i(xopenr(name),0,4096,0);
}

void reduce_pic(uchar far *dest,uchar far *src,uint size,uint beg_col)
{   uint x,y,max_freq,col,next_x,next_y,curr_x,curr_y,c;
	register uint xx,yy;
	uint freq[256];

	if (size == 100)
		f_memcpy(dest,src,64000);
	  else {
		f_memset(dest,beg_col,64000);
		for (y=0;y < 200;y++)
			for (x=0;x < 320;x++) {
				curr_x=x*100/size;
				curr_y=y*100/size;
				next_x=(x+1)*100/size;
				if (next_x == curr_x)
					next_x++;
				if (next_x >= SRC_X)
					break;
				next_y=(y+1)*100/size;
				if (next_y == curr_y)
					next_y++;
				if (next_y >= SRC_Y)
					break;
				zero(freq);
				max_freq=0;
				for (yy=curr_y;yy < next_y;yy++)
					for (xx=curr_x;xx < next_x;xx++)
						if (++freq[c=src[xx+320*yy]] > max_freq) {
							max_freq=freq[c];
							col=c;
							}
				dest[x+320*y]=col;
				}
		}
	}

void mix_pic(uchar far *dest,uchar far *src,uint transparent_col)
{
	_asm {
		push    ds
		lds     si,src
		les     di,dest
		mov     cx,64000
	 l1:mov     al,byte ptr ds:[si]
		inc     si
		jz      rt
		cmp     al,transparent_col
		je      j0
		mov     byte ptr es:[di],al
	 j0:inc     di
		jz      rt
		loop    l1
	 rt:pop     ds
		}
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
	}

uint remap_colors_3(uchar far *p1,uchar far *p2,uchar far *p3,
											uchar (*pal)[256][3],uint beg_color)
{   register uint i,j;
	uchar far *p;

	zero(freq);
	for (p=p1,i=0;i < 64000;i++,p++)
		freq[*p]++;
	for (p=p2,i=0;i < 64000;i++,p++)
		freq[*p]++;
	for (p=p3,i=0;i < 64000;i++,p++)
		freq[*p]++;

	for (i=0;i < 256;i++)
		remap[i]=beg_color+i;
	for (i=0;i < 256;i++)
		if (!freq[i])
			for (j=i+1;j < 256;j++)
				if (freq[j]) {
					freq[i]=freq[j];
					freq[j]=0;
					remap[j]=beg_color+i;
					memcpy((*pal)[i],(*pal)[j],3);
					break;
					}

	for (i=j=0;i < 256;i++)
		if (freq[i])
			j++;

	memcpy((*pal)[beg_color],(*pal)[0],256-beg_color);
	Picture=p1;
	remap_colors();
	Picture=p2;
	remap_colors();
	Picture=p3;
	remap_colors();

	return beg_color+j;
	}

uint main(uint argc,uchar **argv)
{   uint i,nr,size,colors,total_colors;
	ulong nr_offset;
	uchar palette2[256][3];
	uchar far *dest_pic;
	uchar far *background_pic;
	uchar out_fname[90];
	ani_header_t ani_header;

	get_ega_palette();
	open_picture(argv[1]);
	colors=load_palette(&palette2[0][0]);
	background_pic=load_picture();
	xputul(colors);
	xputch('\n');

	FP_SEG(out_buf)=xalloc(65536);
	FP_SEG(dest_pic)=xalloc(64000);
	FP_OFF(dest_pic)=0;
	FP_SEG(last_pic)=xalloc(64000);
	FP_OFF(last_pic)=0;

	src_pic1=load_lbm(argv[2],&palette[0][0],320*200/*SRC_Y+3200*/);
	src_pic2=load_lbm(argv[3],&palette[0][0],320*200/*SRC_Y+3200*/);
	src_pic3=load_lbm(argv[4],&palette[0][0],320*200/*SRC_Y+3200*/);

	if (SysErr) {
		xputs("Not enough memory\n");
		return 1;
		}

	total_colors=remap_colors_3(src_pic1,src_pic2,src_pic3,(uchar (*)[256][3])palette,colors);

	palette[255][0]=palette[255][1]=palette[255][2]=0;
	memcpy(palette,palette2,colors*3);
	convert_to_ega(total_colors,0);

	video_mode(0x13);
	set_color_regs(0,256,palette);

	nr=stou(argv[5]);

	strcpy(out_fname,argv[argc-1]);
	if (!strchr(out_fname,'.'))
		strcat(out_fname,".ani");
	out=xcreate(out_fname,0x20);
	memcpy(ani_header.sign,"ANIM",4);
	ani_header.nr_of_frames=nr;
	xwrite(out,&ani_header,sizeof(ani_header));
	save_palette(total_colors);

	//save_picture(background_pic,0,200,0,320);
	f_memcpy(last_pic,background_pic,64000);

	for (i=1;i <= nr;i++) {
		size=1000/(i*stou(argv[6])+1000/(320*100/SRC_X)+1);
		reduce_pic(dest_pic,*seq[i%lenof(seq)],size,colors);
		f_memcpy((void far *)0xa0000000,background_pic,64000);
		if (i < nr)
			mix_pic((uchar far *)0xa0000000+160-(SRC_X/2)*size/100+
									320*(43+57*size/100),dest_pic,colors);
		curr_pic=(uchar far *)0xa0000000;
		f_memcpy(dest_pic,curr_pic,64000);
		nr_of_boxes=0;
		nr_offset=xseek(out,2L,1)-2;
		shrink_box(0,0,320,200);
		xseek(out,nr_offset,0);
		xwrite(out,&nr_of_boxes,2);
		xseek(out,0L,2);
		f_memcpy(last_pic,dest_pic,64000);
		}

	video_mode(3);
	if (SysErr)
		xputs("An error occured during processing\n");

	return SysErr;
	}
