#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include <keydefs.h>
#include "public.h"

#define TITLES              7

#define DEMO_ROAD_COLOR     0
#define FLASH_COLOR         50
#define TEXT_FADE_COLOR     160
#define MAIN_MENU_COLOR     190

#define CTRL_MENU_COLOR     200
#define CTRL_CURSOR_COLOR   250
#define HELP_MENU_COLOR     200

#define GO_MENU_COLOR       0
#define WORLD_COLOR         0
#define GO_MENU_CUR_COLOR   240

#define DASH_Y              129

#define FADE_TIME           36

#define LOGOSPEED           18
#define FRAME_TIME          2
#define MAX_FRAMES          300

void fade(void *p,uint on,uint time);
void load_cfg();
void order_info(uchar *name);

uchar ega_pal[]={0,1,2,3,4,5,/*0x14*/6,7,0x38,0x39,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,0};

uint egapal[256];
pic_t Dash_Pic;
uint Alloc[MAX_FRAMES+50],Segs,Esc,Break;
uint Playing_Song=-1;
struct {
	uint  frame;
	pic_t pic;
} ani[MAX_FRAMES];


uint alloc(ulong bytes){
register uint i;
	i=Alloc[Segs]=xalloc(bytes);
	Segs++;
	return i;
}

void start_alloc(){
	Alloc[Segs]=1;
	Segs++;
}

void free_memory(){
	Segs--;
	while(Alloc[Segs]!=1){
		xfree(Alloc[Segs]);
		Segs--;
	}
}

void free(){
	Segs--;
	xfree(Alloc[Segs]);
}

uint load_palette(void *pal,uint offset){
register uint colors;
	rd_word();
	rd_word();
	colors=rd_byte();
	if(!SysErr) rd_mem((uchar *)pal+3*offset,3*colors);
	rd_mem(egapal,2*colors);
	return colors;
}

uint load_palette_t(register pal_t *pal,uint offset){
void far *r;
	rd_word();
	rd_word();
	pal->begcol=offset;
	pal->colors=rd_byte();
	MK_FP(r,pal->seg=alloc(pal->colors*3));
	if(!SysErr){
		rd_mem(r,3*pal->colors);
		rd_mem(egapal,2*pal->colors);
	}
	return pal->colors;
}

void move_colors(uchar far *p,ulong len,uint offs){
	_asm{
		push ds
		mov  cx,len
		mov  ax,offs
		lds  bx,p
l1:     cmp  byte ptr [bx],0
		jz   l1a
		add  [bx],al
l1a:    inc  bx
		jz   l3
l2:     loop l1
		dec  word ptr len+2
		jns  l1
		pop  ds
		jmp short l4

l3:     mov  dx,ds
		add  dx,1000h
		mov  ds,dx
		jmp short l2
l4:
	}
}

void load_picture(register pic_ptr p,uint begcol){
uint len;
void far *r;
	rd_word();
	rd_mem(p,sizeof(pic_t));
	MK_FP(r,p->seg=alloc(len=p->lines*p->len));
	check_error();
	extr_lzss(r,len);
	//
	if(!Vga){
		convert_col(p->seg,p->lines,p->len,(p->addr&1)^((p->addr/320)&1));
		/*xputs("\nSeg: "); xputul(p->seg);
		xputs("   Lines: "); xputul(p->lines);
		xputs("   Len: "); xputul(p->len);
		xgetch();*/
	}
	else move_colors(r,len,begcol);

}

void open_picture(uchar *name){
	init_bit_i(xopenr(name),0,4096,0);
}

void close_picture(){
	xclose(file);
	check_error();
}

void clear_keybuf(){
	while(xkbhit()){
		xgetch();
		if(Break) Esc=1;
	}
}

uint Bk_Seg;
uint Dest_Seg;
uint Src_Seg;
uint Line_Len;
uchar Trans_Cols,Prot_Cols;

void init_mix(uint bk_seg,uint dest_seg,uint tcols,uint pcols){
	Bk_Seg=bk_seg;
	Dest_Seg=dest_seg;
	Trans_Cols=tcols;
	Prot_Cols=pcols;
}

void mix_line(uint dest,uint src,uint begspace,uint endspace){
	_asm{
		push ds
		mov  al,Prot_Cols
		mov  byte ptr cs:pcfix+1,al
		mov  ah,Trans_Cols
		mov  dx,Bk_Seg
		mov  bx,Src_Seg
		mov  es,Dest_Seg
		mov  di,dest
		mov  si,di
		mov  ds,dx
		mov  cx,begspace
		rep  movsb
		mov  si,src
		mov  cx,ss:Line_Len
		sub  cx,begspace
		sub  cx,endspace
		mov  ds,bx
		jmp  short l0
prcol:  inc  di
		jmp  short l2
trcol:  mov  ds,dx
		mov  al,[di]
		mov  ds,bx
		jmp  short l1
l0:     lodsb
pcfix:  cmp  al,99          ; coloreid < Prot_Cols ei pane yldse desti
		jb   prcol
		cmp  al,ah          ; coloreid < Trans_Cols v•tame backgroundist
		jb   trcol
l1:     stosb
l2:     loop l0
		mov  ds,dx
		mov  cx,endspace
		mov  si,di
		rep  movsb
		pop  ds
	}
}

void mix_picture(register pic_ptr p){
register uint i;
uint paddr,vaddr;
	Src_Seg=p->seg;
	Line_Len=p->len;
	if((Dest_Seg & 0xa000)==0xa000 && !Vga) mix_image(p->addr,p->lines);
	else {
		vaddr=p->addr;
		for(paddr=i=0;i < p->lines;i++){
			mix_line(vaddr,paddr,0,0);
			vaddr+=320;
			paddr+=p->len;
		}
	}
}

void set_palette(register pal_ptr p){
uchar far *r;
	if(Vga){
		MK_FP(r,p->seg);
		set_color_regs_wait(p->begcol,p->colors,(uchar (far *)[256][3])r);
	}
}

void draw_picture(register pic_ptr p){
register uint i;
uchar far *paddr;
uchar far *vaddr;
	if(Vga){
		vaddr=VGA_SCREEN+p->addr;
		FP_SEG(paddr)=p->seg;
		FP_OFF(paddr)=0;
		for(i=0;i < p->lines;i++){
			f_memcpy(vaddr,paddr,p->len);
			vaddr+=320;
			paddr+=p->len;
		}
	} else disp_image(p->seg,p->addr,p->len,p->lines);
}

void fade_palette(pal_t *pal1,pal_t *pal2,uint time){
int i,j;
uchar far *p1,far *p2;
uchar *p;
	if(!Vga) return;
	Time=0;
	do{
		if(time) j=Time*100/time;
		else j=100;
		if(j>100 || Esc) j=100;
		p=Tmpheap; MK_FP(p1,pal1->seg); MK_FP(p2,pal2->seg);
		for(i=0;i<pal1->colors*3;i++,p++,p1++,p2++)
			*p=*p1+((int)(*p2-*p1))*j/100;
		set_color_regs_wait(pal1->begcol,pal1->colors,(uchar (far *)[256][3])Tmpheap);
		clear_keybuf();
	} while(j!=100);
}

void delay(uint ticks){
	Time=0;
	while(Time<ticks && !Esc)
		clear_keybuf();
}

void copy_to_pal(void *ptr,register pal_ptr pal){
uchar far *p;
	MK_FP(p,pal->seg);
	f_memcpy((uchar*)ptr+pal->begcol*3,p,pal->colors*3);
}

void put_char(uint x,uint y,uint chr,uint color){
	Fontptr=Fontptrl;
	if(chr&0x80){
		chr&=0x7f;
		Fontptr=Fontptrh;
	}
	if(Vga) putv_char(x,y,chr,color);
	else pute_char(x,y,chr,15);
}

void text(uint x,uint y,uchar *s,uint color){
	while(*s){
		put_char(x,y,*s++,color);
		x+=8;
	}
}

pic_t tmpp={0,0,8,8};

void del_chars(uint x,uint y,uint nr){
	tmpp.addr=y*320+x;
	tmpp.len=nr*8;
	ega_init();
	mix_picture(&tmpp);
}

uchar name[80]="skyroads.cfg";

	/*

void ask_name(uint seg){
uint curx=192,c,i=0;
uchar pal[3]={63,63,63};
	init_mix(tmpp.seg=seg,0xa000,255,0);
	if(Vga) set_color_regs_wait(255,1,(uchar (far *)[256][3])pal);
	text(64,160,"Enter your name:_",255);
	while(1){
		c=xgetch();
		if(c==RET && i) break;
		if(c==8 && i){
			del_chars(curx-8,160,2);
			curx-=8;
			put_char(curx,160,'_',255);
			name[--i]=0;
		}
		if(!fname_char(c) || i>=8) continue;
		del_chars(curx,160,1);
		put_char(curx,160,c,255);
		curx+=8;
		put_char(curx,160,'_',255);
		name[i]=c;
		name[++i]=0;
	}
	del_chars(64,160,30);
	strcat(name,".cfg");
	load_cfg();
}
	*/

/*void dysin_logo(){
int i;
uint frames,boxes,j;
pal_t anipal;
	start_alloc();
	play_song(0);
	open_picture("dysin.lzs");
	rd_word();
	rd_word();
	frames=rd_word();
	load_palette_t(&anipal,0);
	set_palette(&anipal);
	ega_init();
	Time=0;
	Esc=0;
	Break=1;
	for(i=0;i<frames;i++){
		boxes=rd_word();
		start_alloc();
		for(j=0;j<boxes;j++)
			load_picture(&ani[j].pic,0);
		while(Time<FRAME_TIME);
		Time=0;
		for(j=0;j<boxes;j++)
			draw_picture(&ani[j].pic);
		free_memory();
		clear_keybuf();
		if(Esc) break;
	}
	delay(24);
	Break=0; Esc=0;
	free_memory();
} */

uint intro(){
int i;
uint line,c;
uint vgaptr,picptr;
pic_t bkgrpic,menupic,flashpic,titpic[TITLES];
pal_t bkgrpal,flashpal1,flashpal2,flashpal3,menupal1,menupal2,anipal,
	  titpal1[TITLES],titpal2[TITLES];
uint b,pics,j,frames,lframe=-1;
void far *p;
extern uchar Event;
	start_alloc();
	play_song(0);

	open_picture("intro.lzs");
	load_palette_t(&bkgrpal,DEMO_ROAD_COLOR);
	load_picture(&bkgrpic,DEMO_ROAD_COLOR);
	load_palette_t(&flashpal1,FLASH_COLOR);
	load_palette_t(&flashpal2,FLASH_COLOR);
	load_picture(&flashpic,FLASH_COLOR);
	for(i=0;i<TITLES;i++){
		load_palette_t(&titpal1[i],TEXT_FADE_COLOR);
		load_palette_t(&titpal2[i],TEXT_FADE_COLOR);
		load_picture(&titpic[i],TEXT_FADE_COLOR);
	}
	close_picture();

	open_picture("anim.lzs");
	rd_word();
	rd_word();
	frames=rd_word();
	load_palette_t(&anipal,0);
	for(i=pics=0;i<frames;i++){
		b=rd_word();
		for(j=0;j<b;j++){
			ani[pics].frame=i;
			load_picture(&ani[pics].pic,0);
			pics++;
			if(pics==MAX_FRAMES){
				SysErr=64;
				check_error();
			}
		}
	}
	close_picture();
	MK_FP(p,Sample_Seg);
	f_xread(file=xopenr("intro.snd"),p,SMP_LEN);
	close_picture();

	Esc=0;
	Break=1;
	ega_init();
	memset(menu_palette,0,sizeof(menu_palette));
	fade(menu_palette,0,0);
	copy_to_pal(menu_palette,&anipal);
	draw_picture(&bkgrpic);
	fade(menu_palette,1,FADE_TIME);

	delay(24);
	if(!Esc) sbdma(p,90,SMP_LEN);
	delay(64-18-9);

	if(!Esc){
		Time=0;                 // show anim
		for(i=0;i<pics;i++){
			if(ani[i].frame!=lframe){
				while(Time<FRAME_TIME);
				Time=0;
				lframe=ani[i].frame;
			}
			draw_picture(&ani[i].pic);
			clear_keybuf();
			if(Esc){
				draw_picture(&bkgrpic);
				break;
			}
		}
	}
	Line_Len=320;
	Src_Seg=flashpic.seg;
	init_mix(bkgrpic.seg,0xa000,1,0);
	delay(36*2);
	//while(!Event && !Esc) clear_keybuf();
	if(Vga){                    // flash title
		set_palette(&flashpal1);
		Time=0;
		do{
			i=319-Time*319/LOGOSPEED;
			if(i<0 || Esc) i=0;
			vgaptr=flashpic.addr;
			for(picptr=line=0;line<flashpic.lines;line+=2){
				mix_line(vgaptr,picptr,i,0);
				mix_line(vgaptr+320,picptr+320+i,0,i);
				vgaptr+=2*320;
				picptr+=flashpic.len*2;
			}
		} while(i);
		memcpy(&flashpal3,&flashpal1,sizeof(flashpal3));
		MK_FP(p,flashpal3.seg=alloc(flashpal1.colors*3));
		check_error();
		f_memset(p,63,flashpal1.colors*3);
		if(!Esc){
			fade_palette(&flashpal1,&flashpal3,5);
			delay(9);
			fade_palette(&flashpal3,&flashpal2,70);
		} else fade_palette(&flashpal1,&flashpal2,5);
	} else mix_picture(&flashpic);
	for(j=0;j<1;j++)                // show titles
		for(i=2-SHOW_CD_LOGO;i<TITLES && !Esc;i++){
			set_palette(&titpal1[i]);
			init_mix(bkgrpic.seg,0xa000,1,0);
			mix_picture(&titpic[i]);
			fade_palette(&titpal1[i],&titpal2[i],50);
			delay(50);
			if(!Vga) delay(100);
			fade_palette(&titpal2[i],&titpal1[i],50);
			Trans_Cols=255;
			mix_picture(&titpic[i]);
		}
	i=Esc;
	Break=Esc=0;
	if(!i){
		copy_to_pal(menu_palette,&bkgrpal);
		copy_to_pal(menu_palette,&flashpal2);
		fade(menu_palette,0,FADE_TIME);
	}
	free_memory();
	return i;
}

pic_t menu_pic,cur_pic[10];

void draw_controls_cursor(uint cur,uint tcol){
register pic_t *p=&cur_pic[cur];
register uint i;
	init_mix(menu_pic.seg,0xa000,tcol,1);
	mix_picture(p);
}

void draw_selected_cursors(){
register uint c,i;
	for(i=0;i<5;i++){
		c=255;
		if(i==cfg.control_device || i==cfg.silence+3) c=1;
		draw_controls_cursor(i+5,c);
	}
}

void make_palette(pal_ptr pal,void *p){
uchar far *r;
	MK_FP(r,pal->seg=alloc(3*256));
	check_error();
	f_memcpy(r,p,3*256);
	pal->begcol=0;
	pal->colors=256;
}

void fade(void *p,uint on,uint time){
pal_t pal,blackpal;
	memset(Tmpheap,0,3*256);
	if(Vga){
		start_alloc();
		make_palette(&pal,p);
		make_palette(&blackpal,Tmpheap);
		if(on) fade_palette(&blackpal,&pal,time);
		else fade_palette(&pal,&blackpal,time);
		free_memory();
	} else {
		wait_retrace();
		set_ega_palette(on?ega_pal:Tmpheap);
		wait_retrace();
	}
}

void controls_menu(){
uint cur=0,lcur=0,i;
	start_alloc();
	open_picture("setmenu.lzs");
	load_palette(menu_palette,CTRL_MENU_COLOR);
	load_picture(&menu_pic,CTRL_MENU_COLOR);
	load_palette(menu_palette,CTRL_CURSOR_COLOR);
	for(i=0;i<10;i++)
		load_picture(&cur_pic[i],CTRL_CURSOR_COLOR);
	close_picture();

	draw_picture(&menu_pic);
	draw_selected_cursors();
	draw_controls_cursor(0,1);
	fade(menu_palette,1,FADE_TIME);

	while(1){
		if(cur!=lcur){
			draw_controls_cursor(lcur,255);
			draw_controls_cursor(lcur=cur,1);
		}
		switch(xgetch()){
			case ESC:   goto end;
			case RET:   if(cur<=MOUSE) cfg.control_device=cur;
						else cfg.silence=cur-3;
						if(cfg.silence){
							stop();
							Playing_Song=-1;
						}
						else play_song(1);
						draw_selected_cursors();
						break;
			case LEFT:  if(cur) cur--;
						break;
			case RIGHT: if(cur<4) cur++;
						break;
			case UP:    if(cur==3) cur=0;
						if(cur==4) cur=1;
						break;
			case DOWN:  if(cur==0) cur=3;
						else if(cur<3) cur=4;
						break;
		}
	}
end:free_memory();
	save_cfg();
}

uint disp_help_page(){
pic_t help_pic;
register uint c;
	start_alloc();
	load_palette(menu_palette,HELP_MENU_COLOR);
	load_picture(&help_pic,HELP_MENU_COLOR);
	draw_picture(&help_pic);
	fade(menu_palette,1,FADE_TIME);
	free_memory();
	c=xgetch();
	fade(menu_palette,0,FADE_TIME);
	return c!=ESC;
}

void help_menu(){
	open_picture("helpmenu.lzs");
	if(disp_help_page())
#if !FRENCH_VERSION
#if DEMO_VERSION && !GERMAN_VERSION
		if(disp_help_page())
#endif
			disp_help_page();
#endif
	close_picture();
}

uint main_menu(uint draw){
pic_t menu[3],bkgrpic,flashpic,fadepic;
pal_t fadepal1,fadepal2;
register uint i;
	start_alloc();
	play_song(1);
	open_picture("mainmenu.lzs");
	load_palette(menu_palette,MAIN_MENU_COLOR);
	for(i=0;i<3;i++)
		load_picture(&menu[i],MAIN_MENU_COLOR);
	close_picture();

	open_picture("intro.lzs");
	load_palette(menu_palette,DEMO_ROAD_COLOR);
	load_picture(&bkgrpic,DEMO_ROAD_COLOR);
	start_alloc();
	load_palette(menu_palette,FLASH_COLOR);
	load_palette(menu_palette,FLASH_COLOR);
	load_picture(&flashpic,FLASH_COLOR);
	load_palette_t(&fadepal1,TEXT_FADE_COLOR);
	load_palette_t(&fadepal2,TEXT_FADE_COLOR);
	load_picture(&fadepic,TEXT_FADE_COLOR);
	close_picture();
	init_mix(bkgrpic.seg,bkgrpic.seg,1,0);
	mix_picture(&flashpic);
	ega_init();
	if(Vga && !draw){
		set_color_regs_wait(MAIN_MENU_COLOR,3,(uchar (far *)[256][3])
											menu_palette[MAIN_MENU_COLOR]);
	}
	if(draw){
		draw_picture(&bkgrpic);
		fade(menu_palette,1,FADE_TIME);
	}
	//if(!*name) ask_name(bkgrpic.seg);
	set_palette(&fadepal1);
	init_mix(0,0xa000,0,1);
	if(Vga){
		mix_picture(&fadepic);
		fade_palette(&fadepal1,&fadepal2,50);
	}
	free_memory();


	i=0;
	while(1){
		init_mix(bkgrpic.seg,0xa000,1,0);
		mix_picture(&menu[i]);
		switch(xgetch()){
			case UP:    if(i) i--;
						break;
			case DOWN:  if(i<2) i++;
						break;
			case ESC:
#if DEMO_VERSION && !GERMAN_VERSION && !SONY_VERSION
						order_info("order_qu.lzs");
#endif
#if DEMO_VERSION && SONY_VERSION && !GERMAN_VERSION
						order_info("order.lzs");
#endif


						quit();
			case RET:   fade(menu_palette,0,FADE_TIME);
						if(!i) goto end;
						if(i==1){
							controls_menu();
							fade(menu_palette,0,FADE_TIME);
						}
						else help_menu();
						draw_picture(&bkgrpic);
						fade(menu_palette,1,FADE_TIME);
		}
	}
end:free_memory();
}

#define CURLEN 48

void draw_road_cursor(uint nr,uint on,uint bkseg){
uchar far *p;
pic_t cur;
uint i;
	start_alloc();
	MK_FP(p,alloc(CURLEN*9));
	check_error();
	f_memset(p,Vga?WORLD_COLOR+1:12,CURLEN*9);
	for(i=CURLEN+1;i<8*CURLEN;i+=CURLEN)
		f_memset(p+i,0,CURLEN-2);
	cur.seg=FP_SEG(p);
	cur.lines=9;
	cur.len=CURLEN;
	cur.addr=((nr/3)%5)*320*39+12*320+62+(nr%3)*9*320;
	if(nr>=15) cur.addr+=160;
	init_mix(bkseg,0xa000,on?0:255,1);
	mix_picture(&cur);
	free_memory();
}

#if DEMO_VERSION

uchar menu_palette1[256][3];

void order_info1(uchar *name){
pic_t order_pic;
	start_alloc();
	open_picture(name);
	load_palette(menu_palette1,0);
	load_picture(&order_pic,0);
	draw_picture(&order_pic);
	fade(menu_palette1,1,FADE_TIME);
	close_picture();
	free_memory();
	xgetch();
	fade(menu_palette1,0,FADE_TIME);
}

void order_info(uchar *name){
	fade(menu_palette,0,FADE_TIME);
	order_info1(name);
}

#endif

uint Cur;

uint gomenu(){
pic_t bkgr,curpic;
pal_t pal;
register uint i,j;
uint lcur=1000,ret;
	start_alloc();
	play_song(1);
	open_picture("gomenu.lzs");
	load_palette(menu_palette,GO_MENU_COLOR);
	load_picture(&bkgr,GO_MENU_COLOR);
	load_palette(menu_palette,GO_MENU_CUR_COLOR);
	load_picture(&curpic,GO_MENU_CUR_COLOR);
	close_picture();
	ega_init();
	init_mix(0,bkgr.seg,0,0);
	for(i=0;i<WORLDS*3;i++){
		j=i%15;
		curpic.addr=(j/3)*39*320+(j%3)*9*320+14*320+112;
		if(i>=15) curpic.addr+=160;
		for(j=0;j<cfg.road_completed[i] && j<7;j++,curpic.addr+=7)
			mix_picture(&curpic);
	}
redraw:
	draw_picture(&bkgr);
	fade(menu_palette,1,FADE_TIME);
	while(1){
		if(Cur>=WORLDS*3) Cur=WORLDS*3-1;
		if(Cur!=lcur){
			if(lcur<1000) draw_road_cursor(lcur,0,bkgr.seg);
			draw_road_cursor(lcur=Cur,1,bkgr.seg);
		}
		switch(xgetch()){
			case LEFT:  if(Cur>=5*3) Cur-=5*3;
						else Cur=0;
						break;
			case RIGHT: Cur+=5*3;
						break;
			case UP:    if(Cur) Cur--;
						break;
			case DOWN:  Cur++;
						break;
			case ESC:   ret=1;
						goto end;
			case RET:   ret=0;
#if DEMO_VERSION
#if !GERMAN_VERSION
#if XMAS_VERSION
						if(Cur>=6){
							order_info("order_xm.lzs");
#else
						if(Cur>=3){
#if !SONY_VERSION
							order_info("order_pl.lzs");
#else
							order_info("order.lzs");
#endif
#endif
#else
#if !SONY_VERSION

						if(Cur>=3*5){
							order_info("order_ge.lzs");
#else
						if(Cur>=3){
							order_info("order_ge.lzs");
#endif

#endif
							lcur=0;
							goto redraw;
						}
#endif
						goto end;
		}
	}
end:fade(menu_palette,0,FADE_TIME);
	free_memory();
	return ret;
}

void load_background(uint world){
pic_t bkgr_pic;
register uint i;
uchar name[40];
uchar far *p;
	strcpy(name,"world");
	utos(name+5,world);
	strcat(name,".lzs");
	open_picture(name);
	load_palette(game_palette,BACKGROUND_COLOR);
	load_picture(&bkgr_pic,BACKGROUND_COLOR);
	close_picture();
	Background_Seg=bkgr_pic.seg;
	xresize(bkgr_pic.seg,320*200/16);
	if(!SysErr){
		MK_FP(p,bkgr_pic.seg);
		f_memset(p+DASHBOARD_Y*320,0,(200-DASHBOARD_Y)*320);
		init_mix(Background_Seg,Background_Seg,0,1);
		Line_Len=320;
		Src_Seg=Dash_Pic.seg;
		for(i=0;i<(200-DASH_Y)*320;i+=320)
			mix_line(i+DASH_Y*320,i,0,0);
		if(!Vga){
			disp_image(Background_Seg,0x20000,320,200);
			//!!!free_p(bkgr_pic);
			Background_Seg=0xa400;
		}
	}
}

void load_display_dat(uchar *name,uint *table,uint offs,uchar far **dat){
register uint h,i;
	h=xopenr(name);
	i=xseek(h,0L,2)-offs*2;
	rewind(h);
	MK_FP(*dat,alloc(i));
	check_error();
	xread(h,table,offs*2);
	f_xread(h,*dat,i);
	xclose(h);
}

void load_data(){
register uint h;
	load_display_dat("oxy_disp.dat",oxy_display_offset,lenof(oxy_display_offset),&oxy_display_dat);
	load_display_dat("ful_disp.dat",fuel_display_offset,lenof(fuel_display_offset),&fuel_display_dat);
	load_display_dat("speed.dat",speed_display_offset,lenof(speed_display_offset),&speed_display_dat);
	h=xopenr("demo.rec");
	xread(h,demo_controls,sizeof(demo_controls));
	norm_sys_err();
	xclose(h);
}

void load_game_data(){
pic_t cars_pic;
uchar far *p;
	open_picture("cars.lzs");
	load_palette(game_palette,CAR_COLOR);
	load_picture(&cars_pic,CAR_COLOR);
	MK_FP(Cars,cars_pic.seg);
	close_picture();

	open_picture("dashbrd.lzs");
	load_palette(game_palette,DASHBOARD_COLOR);
	if(!Vga) start_alloc();
	load_picture(&Dash_Pic,DASHBOARD_COLOR);
	if(!Vga){
		free_memory();
		load_picture(&Dash_Pic,DASHBOARD_COLOR);
	}
	close_picture();

	MK_FP(p,Sample_Seg);
	f_xread(file=xopenr("sfx.snd"),p,SMP_LEN);
	norm_sys_err();
	close_picture();
}

uint load_road(uint nr){
uint h,len,offs;
extern uchar *fname;
#if STAGE_EDITOR
	h=xopenr(fname);
	xread(h,&gravity,2);
	xread(h,&fuel_distance,2);
	xread(h,&oxy_time,2);
	xread(h,game_palette,STAGE_COLORS*3);
	len=xread(h,Road_Dat,sizeof(Road_Dat));
	norm_sys_err();
	xclose(h);
#else
	memset(Road_Dat,0,sizeof(Road_Dat));
	h=xopenr("roads.lzs");
	xseek(h,nr*4,0);
	xread(h,&offs,2);
	xread(h,&len,2);
	xseek(h,offs,0);
	init_bit_i(h,0,4096,0);
	gravity=rd_word();
	fuel_distance=rd_word();
	oxy_time=rd_word();
	rd_mem(game_palette,STAGE_COLORS*3);
	extr_lzss(Road_Dat,len);
	xclose(h);
#endif
	return len/7/2;
}

uint make_crc(){
uint *u,crc=0,i;
	u=(uint *)&cfg;
	for(i=1,u++;i<sizeof(cfg)/2;i++)
		crc+=*u^i;
	if(crc==cfg.crc) return 0;
	cfg.crc=crc;
	return 1;
}

#if CDROM_VERSION

void set_cfg_name(){
uchar far *e;
uint h;
	e=get_env("CDTMP");
	if(e){
		f_memcpy(name,e,sizeof(name));
		if(*(strchr(name,0)-1)!='\\')  strcat(name,"\\");
	} else {
		*name=0;
		h=xcreate("sky.tmp",0);
		xwrite(h,&cfg,sizeof(cfg));
		xclose(h);
		xdelete("sky.tmp");
		if(SysErr){
			SysErr=0;
			strcpy(name,"c:\\jec\\skyroads\\");
			mkdirs(name);
			SysErr=0;
		}
	}
	strcat(name,"skyroads.cfg");
}
#endif

void load_cfg(){
uint h;
#if CDROM_VERSION
	set_cfg_name();
#endif
	h=xopenr(name);
	xread(h,&cfg,sizeof(cfg));
	xclose(h);
	if(SysErr || make_crc())
		memset(&cfg,0,sizeof(cfg));
	SysErr=0;
}

void save_cfg(){
uint h;
	make_crc();
	h=xcreate(name,0);
	xwrite(h,&cfg,sizeof(cfg));
	xclose(h);
	SysErr=0;
}

uchar musbuf[16000];

void play_song(uint songnr){
struct {
	uint offset,intruments,songlen;
} hdr;
	if(Playing_Song!=songnr){
		stop();
		if(!cfg.silence){
			file=xopenr("muzax.lzs");
			xseek(file,songnr*sizeof(hdr),0);
			xread(file,&hdr,sizeof(hdr));
			xseek(file,hdr.offset,0);
			init_bit_i(file,0,4096,0);
			if(hdr.songlen>=sizeof(musbuf)) sys_err(255);
			else extr_lzss(musbuf,hdr.songlen);
			close_picture();
			if(!SysErr){
				play(musbuf+hdr.intruments*16,musbuf);
				Playing_Song=songnr;
			}
		}
	}
}
