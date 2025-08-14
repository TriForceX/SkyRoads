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

uchar far *box_data;
uchar far *box_ptr;

void disp_image(uchar far *anim,uint offs,uint x_size,uint y_size);

uint main(uint argc,uchar **argv)
{   register uint i,j;
	uint nr_of_boxes,vga,pause,times,k,l;
	ulong displayed_pixels;
	uchar in_fname[90];
	ani_header_t ani_header;
	box_header_t box_header;

	vga=is_vga();
	pause=0;
	times=1;
	while (--argc && **(++argv) == '-')
		switch (tolower((*argv)[1])) {
			case 'e'    :vga=0;
						break;
			case 'p'    :pause=1;
						break;
			case 't'    :times=11;
						break;
			}

	if (!argc) {
		xputs("Usage: DISP_ANI [-e] [-p] [-t] ani_file\n");
		return 1;
		}
	FP_SEG(box_data)=xalloc(65536);
	if (SysErr) {
		xputs("Not enough memory\n");
		return 1;
		}

	strcpy(in_fname,argv[0]);
	if (!strchr(in_fname,'.'))
		strcat(in_fname,".ani");
	init_bit_i(xopenr(in_fname),0,0xffff,0);
	rd_mem(&ani_header,sizeof(ani_header));
	if (memcmp(ani_header.sign,"ANI",3)) {
		xputs("Not an ANI file\n");
		return 1;
		}
	//extr_lzss(box_data,64000);
	rd_mem(box_data,64000);
	if (vga) {
		video_mode(0x13);
		f_memcpy((uchar far *)0xa0000000,box_data,64000);
		}
	  else {
		ega_init();
		disp_image(box_data,0,320,200);
		}
	displayed_pixels=0;
	for (i=1;i < ani_header.nr_of_frames;i++) {
		if (pause)
			xgetch();
		nr_of_boxes=rd_word();
		//extr_lzss(box_data,rd_word());
		rd_mem(box_data,rd_word());
		for (j=0,box_ptr=box_data;j < nr_of_boxes;j++) {
			f_memcpy(&box_header,box_ptr,sizeof(box_header));
			box_ptr+=sizeof(box_header);
			for (l=0;l < times;l++)
				if (vga)
					for (k=0;k < box_header.y_len;k++)
						f_memcpy((uchar far *)0xa0000000+box_header.offs+320*k,
								box_ptr+k*box_header.x_len,box_header.x_len);
				  else
					disp_image(box_ptr,box_header.offs,box_header.x_len,
														box_header.y_len);
			box_ptr+=box_header.x_len*box_header.y_len;
			displayed_pixels+=box_header.x_len*box_header.y_len;
			}
		}
	if (pause)
		xgetch();
	video_mode(3);
	xputs("Total displayed pixels: ");
	xputul(displayed_pixels);
	if (SysErr)
		xputs("An error occured during processing\n");
	return SysErr;
	}
