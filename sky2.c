#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include "public.h"

#define ROAD_MUSICS 12

#define ISDEMO (control_device==DEMO)
#define NOTDEMO (control_device!=DEMO)

extern uint PicDatSegments[];

uchar game_palette[256][3];
uchar menu_palette[256][3];

uint road_len,gravity,oxy_time,fuel_distance;
car_t far *Cars;
uint Vga=1;
uint vga_buf_seg,Background_Seg,Sample_Seg;
cfg_t cfg;
uint show_level_only;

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

#if !XMAS_VERSION && DEMO_VERSION
#include "xmasbans.h"
#endif

#if GERMAN_VERSION && DEMO_VERSION
#if !SONY_VERSION
#include "germansi.h"
#else
#include "sony_ger.h"
#endif
#endif

void quit(){
	video_mode(3);
#if GERMAN_VERSION && DEMO_VERSION
	f_memcpy((uchar far *)0xb8000000,IMAGEDATA,sizeof(IMAGEDATA));
	_asm{
		mov ah,2
		mov bh,0
		mov dx,25*256
		int 10h
	}
	xgetch();
	_asm{
		mov ah,2
		mov bh,0
		mov dx,23*256
		int 10h
	}
#endif
	deinit_timer_interrupt();
	stop();
	sbstop();
	exit(0);
}

void check_error(){
	if(SysErr){
		video_mode(3);
		deinit_timer_interrupt();
		stop();
		if(SysErr==NO_MEM)
#if GERMAN_VERSION
			xputs("Nicht genug Speicher!");
#elif FRENCH_VERSION
			xputs("Pas assez de memoire");
#else
			xputs("Not enough memory");
#endif
		else {
#if GERMAN_VERSION
			xputs("Kann Datendateien nicht laden\nError code = ");
#elif FRENCH_VERSION
			xputs("Impossible de charger les donnees\nError code = ");
#else
			xputs("Error loading data files\nError code = ");
#endif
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

void main(uint argc,uchar **argv){
register uint h,i;
uint last_muzak=-1;
uint from_intro=0;
extern uint Cur;
#if STAGE_EDITOR
	fname=argv[1];
#endif
	if(!is_vga()){
		Vga=0;
		if(!is_ega256k()){

#if GERMAN_VERSION
			xputs("\nDieses Spiel ben”tigt eine EGA oder VGA Grafikkarte\n");
#elif FRENCH_VERSION
			xputs("\nCe jeu requiert une charte EGA ou VGA\n");
#else
			xputs("\nThis game requires EGA or VGA graphics adapter\n");
#endif
			return;
		}
	}
	sbinit();
	init();
	init_timer_interrupt();
	adjust_jumps=1;
	setvideomode();
	load_cfg();
	play_song(0);
	load_data();
	load_trekdat();
	check_error();
	initvid();
dem:from_intro=1;
	//dysin_logo();
	if(!intro()) control_device=DEMO;
	else {
mm:     control_device=cfg.control_device;
		main_menu(!from_intro);
	}
	from_intro=0;
	start_alloc();
	load_game_data();
	while(1){
demo:   start_alloc();
		if(ISDEMO){
			road_len=load_road(0);
			load_background(0);
		} else {
			if(gomenu()){
				free_memory();
				free_memory();
				goto mm;
			}
			control_device=cfg.control_device;

			i=rnd()%ROAD_MUSICS;
			if(i==last_muzak)
				i=(i+1)%ROAD_MUSICS;
			last_muzak=i;
			play_song(2+i);
			road_len=load_road(Cur+1);
			load_background(Cur/3);
		}
		if(Vga) vga_buf_seg=alloc(320*DASHBOARD_Y);
		check_error();
#if STAGE_EDITOR
		if(Vga && NOTDEMO && argc>1) stage_editor(argv[1]);
#endif
		//exec_shell();
		init_controls();
		for(i=h=0;i<WORLDS*3;i++)
			if(cfg.road_completed[i]) h++;
		do{
			clear_keybuf();
#if DEMO_VERSION
			show_level_only=Cur>=3;
			i=game(0);
			if(show_level_only){
				free_memory();
				ega_init();
#if GERMAN_VERSION
				order_info1("order_ge.lzs");
#else
				order_info1("order_xm.lzs");
#endif
				goto demo;
			}
#else
			i=game(!cfg.road_completed[Cur] && h==WORLDS*3-1);
#endif
			if(ISDEMO){
				free_memory();
				free_memory();
				if(i==ABORT) goto mm;
				goto dem;
			}
			if(i==NO_CRASH){
				cfg.road_completed[Cur]++;
				Cur++;
				save_cfg();
			}
		} while(i!=ABORT && i!=NO_CRASH);
		free_memory();
	}
}
