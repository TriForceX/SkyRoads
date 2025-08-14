#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include <keydefs.h>
#include "public.h"

#define ROAD_MUSICS 9

#define ISDEMO (control_device==DEMO)

extern uint PicDatSegments[];

uchar game_palette[256][3];
uchar menu_palette[256][3];

uint road_len,gravity,oxy_time,fuel_distance;
car_t far *Cars;
uint Vga=1;
uint vga_buf_seg,Background_Seg,Sample_Seg;
uint Run_Setup;
uint Coins,In_Intro;
long Hiscore;

uint scan2key[]={UP,DOWN,LEFT,RIGHT,HOME,PGUP,END,PGDN,'N',' ','P',RET};
char Old_Scancode[lenof(scan2key)];
extern uchar Scancode[];

uint xgetch(){
uint i;
	while(1)
		for(i=0;i<lenof(scan2key);i++)
			if(Scancode[i]!=Old_Scancode[i])
				if((Old_Scancode[i]=Scancode[i])&0x80)
					return scan2key[i];
	return -1;
}

uint xkbget(){
uint i;
	for(i=0;i<lenof(scan2key);i++)
		if(Scancode[i]!=Old_Scancode[i])
			if((Old_Scancode[i]=Scancode[i])&0x80)
				return scan2key[i];
	return 0;
}

void setvideomode(){
	if(Vga) _asm mov  ax,13h;
	else _asm mov ax,0dh;
	_asm{
		int     10h

		mov     ax,1001h
		mov     bh,0
		int     10h

		push    bp
		mov     ax,1130h
		mov     bh,3
		int     10h
		mov     Fontptrl,bp
		mov     Fontptrl+2,es

		mov     ax,1130h
		mov     bh,4
		int     10h
		mov     Fontptrh,bp
		mov     Fontptrh+2,es
		pop     bp
	}
}

void quit(){
	video_mode(3);
	deinit_timer_interrupt();
	deinit_keyboard_interrupt();
	stop();
	sbstop();
	exit(0);
}

void check_error(){
	if(SysErr){
		video_mode(3);
		deinit_timer_interrupt();
		deinit_keyboard_interrupt();
		stop();
		if(SysErr==NO_MEM) xputs("Not enough memory");
		else {
			xputs("Error loading data files\nError code = ");
			xputul(SysErr);
		}
		abort();
	}
}

uint PicSegs;

void load_trekdat(){
uchar far *p;
uint memlen,disklen,h;
	h=xopenr("trekdat.lzs");
	init_bit_i(h,0,4096,0);
	for(PicSegs=0;!SysErr;PicSegs++){
		memlen=rd_word();
		disklen=rd_word();
		if(!SysErr){
			if(!Sample_Seg){
				Sample_Seg=alloc(SMP_LEN);
				if(((Sample_Seg+(SMP_LEN+15)/16)&0xf000) != (Sample_Seg&0xf000)){
					free();
					Sample_Seg=0;
				}
			}
			FP_SEG(p)=PicDatSegments[PicSegs]=alloc(memlen);
			FP_OFF(p)=0;
			FP_OFF(p)=*(uint far *)p=memlen-disklen;
			if(!SysErr) extr_lzss(p,disklen);
		}
	}
	norm_sys_err();
	xclose(h);
}

uint rnd(){
	_asm{
		in   al,40h
		mov  ah,al
		in   al,40h
		add  ah,al
		in   al,41h
		xor  ah,al
		in   al,41h
		add  al,ah
		mov  ah,0
	}
}

uchar *fname;

uint game_speeds[]={6554,7528,8648,9934,11411,13107,15056,17295,19867,22820,
																	26214};

void main(uint argc,uchar **argv){
register uint h,i;
uint last_muzak=-1;
extern uint Cur;
	load_cfg();
	h=xopenr("skyroads.hi");
	xread(h,&Hiscore,sizeof(Hiscore));
	xclose(h);
	if(SysErr) Hiscore=0;
	SysErr=0;

	if(!is_vga()){
		xputs("\nThis game requires VGA graphics adapter\n");
		return;
	}
	sbinit();
	init();
	init_timer_interrupt();
	init_keyboard_interrupt();
	adjust_jumps=1;
	setvideomode();
	play_song(0);
	load_data();
	load_trekdat();
	check_error();
	initvid();

begin:
	if(Run_Setup){
		setup();
		Run_Setup=0;
		setvideomode();
		Coins=0;
		goto begin;
	}
	Time_Step=game_speeds[cfg.Game_Speed];
	In_Intro=1;
	intro();
	if(!Coins) control_device=DEMO;
	else {
		control_device=KEYBOARD;
		help_menu();
		game_new_game();
		init_controls(1);
	}
	if(Run_Setup) goto begin;
	Cur=0;
	start_alloc();
	load_game_data();
	while(1){
		start_alloc();
		if(ISDEMO){
			road_len=load_road(0);
			load_background(0);
		} else {
			gomenu();
			if(Run_Setup){
				free_memory();
				free_memory();
				goto begin;
			}
			i=rnd()%ROAD_MUSICS;
			if(i==last_muzak)
				i=(i+1)%ROAD_MUSICS;
			last_muzak=i;
			play_song(1+i);

			road_len=load_road(Cur+1);
			load_background(Cur/3);
		}
		if(Vga) vga_buf_seg=alloc(320*DASHBOARD_Y);
		check_error();
		do {
			i=game(Cur==WORLDS*3-1);
			if(i==GAME_OVER) Coins=0;
			if(Score>Hiscore){
				Hiscore=Score;
				h=xcreate("skyroads.hi",0);
				xwrite(h,&Hiscore,sizeof(Hiscore));
				xclose(h);
				SysErr=0;
			}
			if(Run_Setup || ISDEMO || i==GAME_OVER){
				free_memory();
				free_memory();
				goto begin;
			}
		} while(i!=NO_CRASH);
		Cur++;
		free_memory();
	}
}
