#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include <keydefs.h>
#include "public.h"

#define TITLES              8

#define DEMO_ROAD_COLOR     0
#define FLASH_COLOR         50
#define TEXT_FADE_COLOR     160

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
char coin_text[80];

uint Text_Bk_Seg;
uint egapal[256];
pic_t Dash_Pic;
uint Alloc[MAX_FRAMES+50],Segs;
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
		if(j>100 || BREAK) j=100;
		p=Tmpheap; MK_FP(p1,pal1->seg); MK_FP(p2,pal2->seg);
		for(i=0;i<pal1->colors*3;i++,p++,p1++,p2++)
			*p=*p1+((int)(*p2-*p1))*j/100;
		set_color_regs_wait(pal1->begcol,pal1->colors,(uchar (far *)[256][3])Tmpheap);
	} while(j!=100);
}

void delay(uint ticks){
	Time=0;
	while(Time<ticks && !BREAK)
		;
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

void cent_bkgr_txt(uint y,char *s,uint color){
uint x;
	Fontptr=Fontptrl;
	x=160-strlen(s)*4;
	while(*s){
		putvb_char(x,y,*s++,color,Text_Bk_Seg);
		x+=8;
	}
}

int disp_coins(){
long money;
int ret=0;
	money=Coins*cfg.Token_Value;
	if(money < cfg.First_Credit){
		strcpy(coin_text,"Insert ");
		usd_tos(strchr(coin_text,0),(cfg.First_Credit-Coins*cfg.Token_Value)*25);
		strcat(coin_text," to start");
	} else {
		money-=cfg.First_Credit;
		strcpy(coin_text,"Credits ");
		ulfloat_tos(strchr(coin_text,0),money*100/cfg.Next_Credit+100);
		set_strlen(coin_text,16);
		strcat(coin_text,"Press JUMP to start");
		ret=1;
	}
	cent_bkgr_txt(190,coin_text,255);
	return ret;
}

void ask_coins(){
uint last_coins=Coins;
uint run;
	run=disp_coins();
	while(!BREAK){
		if(last_coins!=Coins){
			last_coins=Coins;
			run=disp_coins();
		}
		if(xkbget()==' ' && run)
			break;
	}
}

void intro(){
int i;
uint line,c;
uint vgaptr,picptr;
pic_t bkgrpic,menupic,flashpic,titpic[TITLES];
pal_t bkgrpal,flashpal1,flashpal2,flashpal3,menupal1,menupal2,anipal,
	  titpal1[TITLES],titpal2[TITLES];
uint b,pics,j,frames,lframe=-1;
void far *p;
char hitxt[12];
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

	ega_init();
	memset(menu_palette,0,sizeof(menu_palette));
	fade(menu_palette,0,0);
	copy_to_pal(menu_palette,&anipal);
	draw_picture(&bkgrpic);
	menu_palette[255][0]=menu_palette[255][1]=menu_palette[255][2]=63;
	fade(menu_palette,1,FADE_TIME);
	delay(24);
	if(!BREAK) sbdma(p,90,SMP_LEN);
	delay(64-18-9);

	if(!BREAK){
		Time=0;                 // show anim
		for(i=0;i<pics;i++){
			if(ani[i].frame!=lframe){
				while(Time<FRAME_TIME);
				Time=0;
				lframe=ani[i].frame;
			}
			draw_picture(&ani[i].pic);
			if(BREAK){
				draw_picture(&bkgrpic);
				break;
			}
		}
	}
	Text_Bk_Seg=bkgrpic.seg;
	disp_coins();
	Line_Len=320;
	Src_Seg=flashpic.seg;
	init_mix(bkgrpic.seg,0xa000,1,0);
	delay(36*2);
	if(Vga){                    // flash title
		set_palette(&flashpal1);
		Time=0;
		do{
			i=319-Time*319/LOGOSPEED;
			if(i<0 || BREAK) i=0;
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
		if(!BREAK){
			fade_palette(&flashpal1,&flashpal3,5);
			delay(9);
			fade_palette(&flashpal3,&flashpal2,70);
		} else fade_palette(&flashpal1,&flashpal2,5);
	} else mix_picture(&flashpic);
	for(j=0;j<1;j++)                // show titles
		for(i=1;i<TITLES && !BREAK;i++){
			set_palette(&titpal1[i]);
			init_mix(bkgrpic.seg,0xa000,1,0);
			mix_picture(&titpic[i]);
			fade_palette(&titpal1[i],&titpal2[i],50);
			if(i==TITLES-1){
				ultos(hitxt,Hiscore);
				cent_bkgr_txt(150,hitxt,255);
				delay(50);
				cent_bkgr_txt(150,"                ",255);
			} else delay(50);
			if(!Vga) delay(100);
			fade_palette(&titpal2[i],&titpal1[i],50);
			Trans_Cols=255;
			mix_picture(&titpic[i]);
		}
	if(Coins){
		In_Intro=0;
		ask_coins();
	}
	copy_to_pal(menu_palette,&bkgrpal);
	copy_to_pal(menu_palette,&flashpal2);
	fade(menu_palette,0,FADE_TIME);
	free_memory();
}

pic_t menu_pic,cur_pic[10];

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

void disp_help_page(){
}

void help_menu(){
pic_t help_pic;
	if(BREAK) return;
	open_picture("coinhelp.lzs");
	start_alloc();
	load_palette(menu_palette,HELP_MENU_COLOR);
	load_picture(&help_pic,HELP_MENU_COLOR);
	draw_picture(&help_pic);
	fade(menu_palette,1,FADE_TIME);
	free_memory();
	close_picture();
	while(!BREAK)
		if(xkbget()==' ') break;
	fade(menu_palette,0,FADE_TIME);
}

uint Cur;

uint gomenu(){
pic_t bkgr,curpic;
pal_t pal;
register uint i,j;
uint lcur=1000,ret;
	start_alloc();
	play_song(2);
	open_picture("gomenu.lzs");
	load_palette(menu_palette,GO_MENU_COLOR);
	load_picture(&bkgr,GO_MENU_COLOR);
	load_palette(menu_palette,GO_MENU_CUR_COLOR);
	load_picture(&curpic,GO_MENU_CUR_COLOR);
	close_picture();
	ega_init();
	init_mix(0,bkgr.seg,0,0);
	for(i=0;i<Cur;i++){
		j=i%15;
		curpic.addr=(j/3)*36*320+(j%3)*9*320+13*320+112;
		if(i>=15) curpic.addr+=160;
		mix_picture(&curpic);
	}
redraw:
	draw_picture(&bkgr);
	fade(menu_palette,1,FADE_TIME);
	while(!BREAK)
		if(xkbget()==' ') break;
	fade(menu_palette,0,FADE_TIME);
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

	open_picture(cfg.Play_Mode?"time_dsh.lzs":"life_dsh.lzs");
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

uchar musbuf[16000];

void play_song(uint songnr){
struct {
	uint offset,intruments,songlen;
} hdr;
	if(Playing_Song!=songnr){
		stop();
		//if(!cfg.silence){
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
		//}
	}
}
