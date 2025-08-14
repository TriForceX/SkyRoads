#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include <keydefs.h>
#include "public.h"

#if STAGE_EDITOR

#define SCRY 11
#define SCRX 7
#define DEFROOF  7

#define C               60

#define SLAB_FRONT      (uint)((59269L+407L*C)/1000)
#define SLAB_RIGHT      (uint)((30680L+693L*C)/1000)
#define SLAB_LEFT       C

#define WALL_FRONT      (uint)((59269L+407L*C)/1000)
#define WALL_RIGHT      (uint)((30680L+693L*C)/1000)
#define WALL_LEFT       C
#define WALL_INSIDE     C

#define TUNNEL_INSIDE   C
#define TUNNEL_FRONT    (uint)((59269L+407L*C)/1000)
#define TUNNEL_SIDE2    (uint)((91820L+82L*C)/1000)
#define TUNNEL_SIDE3    (uint)((56944L+431L*C)/1000)
#define TUNNEL_SIDE4    C

uint Edit_Y,Edit_X;
uchar pcolorkeys[]= " aesdfghrqwjtkl;";
uchar rcolorkeys[]="«AESDFGHRQWJTKL:";
uchar elementkeys[]="123456";

void get_palette(){
	_asm{
		xor     si,si
	 l1:mov     ax,1007h
		mov     bx,si
		int     10h
		shr     bx,8
		mov     ax,1015h
		push    si
		int     10h
		pop     si
		mov     bx,dx
		mov     ax,3
		mul     si
		mov     di,ax
		mov     byte ptr game_palette[di+0],bh
		mov     byte ptr game_palette[di+1],ch
		mov     byte ptr game_palette[di+2],cl

		inc     si
		cmp     si,STAGE_COLORS
		jb      l1
	}
}

uchar fixed_colors[]="\x2\x8\x9\xa\xc";

void shade(uint dest,uint src,uint factor){
	game_palette[dest][0]=game_palette[src][0]*factor/100;
	game_palette[dest][1]=game_palette[src][1]*factor/100;
	game_palette[dest][2]=game_palette[src][2]*factor/100;
}

void ray_trace(void)
{   register uint i;

	for (i=1;i < 16;i++) {
		shade(i+15,i,SLAB_FRONT);        // 1..15-slab roof
		shade(i+30,i,SLAB_RIGHT);
		shade(i+45,i,SLAB_LEFT);
		}
	shade(62,61,WALL_FRONT);             // 61-wall roof
	shade(63,61,WALL_RIGHT);
	shade(64,61,WALL_LEFT);
	shade(65,61,WALL_INSIDE);

	shade(67,68,TUNNEL_INSIDE);         // 68-tunnel side 1
	shade(66,68,TUNNEL_FRONT);
	shade(69,68,TUNNEL_SIDE2);
	shade(70,68,TUNNEL_SIDE3);
	shade(71,68,TUNNEL_SIDE4);

	wait_retrace();
	set_color_regs(0,STAGE_COLORS,(uchar (far *)[256][3])game_palette);
}

uint stage_len(){
	_asm{
		std
		mov  cx,MAX_STAGE_LEN*SCRX
		mov  di,offset Road_Dat+MAX_STAGE_LEN*SCRX*2-2
		push ds
		pop  es
		xor  ax,ax
		repz scasw
		cld
		sub  di,offset Road_Dat-2
		mov  ax,di
		xor  dx,dx
		mov  bx,SCRX*2
		div  bx
		inc  ax
	}
}

uchar copybuf[MAX_STAGE_LEN*7*2];
/*
uint sky1c[]={0,10,13,9,5,6,4,12,15,1,14,2,0,0,0,0x20f};

void convert_sky1_road(int nr){
uchar name[80]="convert\\road.0",*s;
uint ch,*d,i;
	utos(strchr(name,'.')+1,nr);
	ch=xopenr(name);
	xread(ch,copybuf,1200);
	xclose(ch);
	for(i=0,s=(uchar*)copybuf,d=(uint*)Road_Dat;i<1200;i++,s++,d++){
		*d=sky1c[*s&15];
		if(*s&16) *d|=0x100;
		if((i%6)==5) d++;
	}
}
*/

void save_stage(uchar *name){
roadfile_hdr_t hdr;
uint len,out,h,i,offs;

	h=xcreate(name,0);
	xwrite(h,&gravity,2);
	xwrite(h,&fuel_distance,2);
	xwrite(h,&oxy_time,2);
	xwrite(h,game_palette,STAGE_COLORS*3);
	xwrite(h,Road_Dat,stage_len()*7*2);
	xclose(h);


	/*
	h=xopenr("roads.lzs");
	xread(h,&hdr,sizeof(hdr));
	out=xcreate("$roadtmp.$$$",0);
	xwrite(out,&hdr,6+hdr.roads*2);
	hdr.offset[hdr.roads]=0xffff;
	for(i=0;i<hdr.roads;i++){
		offs=xseek(out,0,1);
		if(i==road){
			//convert_sky1_road(i);
			len=stage_len()*SCRX*2;
			xwrite(out,&len,2);
			pack_lzss(out,&Road_Dat[0][0],len,5,8,10);
		} else {
			xseek(h,hdr.offset[i],0);
			len=xread(h,copybuf,hdr.offset[i+1]-hdr.offset[i]);
			norm_sys_err();
			xwrite(out,copybuf,len);
		}
		hdr.offset[i]=offs;
	}
	hdr.id=ROAD_FILE_ID;
	rewind(out);
	xwrite(out,&hdr,6+hdr.roads*2);
	xclose(out);
	xclose(h);
	xdelete("roads.bak");
	xrename("roads.lzs","roads.bak");
	xrename("$roadtmp.$$$","roads.lzs");
	*/
}

void clear(uint x,uint y) {

	_asm {
		mov     ax,0a000h
		mov     es,ax
		mov     ax,320
		mul     y
		add     ax,x
		mov     dx,ax
		xor     ax,ax
		mov     bx,8

	 l1:mov     di,dx
		mov     cx,8
		rep     stosw
		add     dx,320
		dec     bx
		jnz     l1
		}
	}

uchar bk_palette[256][3];
uchar def_palette[256][3];

uint stage_editor(uchar *name){
uint c,col,*sptr,buildings=1;
uchar *s,tmp[6];
uchar far *bk;
extern uint Background_Seg;

	f_memset(VGA_SCREEN+138*320,0,320*(200-138));

	memcpy(bk_palette,game_palette,sizeof(game_palette));
	setvideomode();
	get_palette();
	ray_trace();
	memcpy(def_palette,game_palette,sizeof(game_palette));
	memcpy(game_palette,bk_palette,sizeof(game_palette));
	ray_trace();

	set_color_regs(0,256,(uchar (far *)[256][3])game_palette);

	FP_SEG(bk)=Background_Seg;
	FP_OFF(bk)=0;

	text(256,142,"  slab",11,0);
	text(256,150,"  tunnel",11,0);
	text(256,158,"  wall",11,0);
	text(256,166,"  arch",11,0);
	text(256,174,"  2*wall",11,0);
	text(256,182,"  2*arch",11,0);

	put_char(256,142,'1',10);
	put_char(256,150,'2',2);
	put_char(256,158,'3',10);
	put_char(256,166,'4',2);
	put_char(256,174,'5',10);
	put_char(256,182,'6',2);

	text(184,142,"supplies",11,0); put_char(168,142,'q',9);
	text(184,150,"speed +",11,0);  put_char(168,150,'w',10);
	text(184,158,"speed -",11,0);  put_char(168,158,'e',2);
	text(184,166,"slippery",11,0); put_char(168,166,'r',8);
	text(184,174,"burning",11,0);  put_char(168,174,'t',12);

	text(0,190,"Space,Esc,F1,F10,Ins,Del,Shift,Enter    ",15,3);

	put_char(120,142,'a',1);
	put_char(120,150,'s',3);
	put_char(120,158,'d',4);
	put_char(120,166,'f',5);
	put_char(120,174,'g',6);

	put_char(136,142,'h',7);
	put_char(136,150,'j',11);
	put_char(136,158,'k',13);
	put_char(136,166,'l',14);
	put_char(136,174,';',15);

	text(0,150,"Length:   ",11,0);
	text(0,158,"Position: ",11,0);

	text(0,166,"Grav +/-: ",13,0);
	text(0,174,"Fuel [/]: ",13,0);
	text(0,182,"Oxy  {/}: ",13,0);

	text(120,182,"R:   G:   B:",14,0);

redraw:
	text(80,166,set_strlen(utos(tmp,gravity),5),13,0);
	text(80,174,set_strlen(utos(tmp,fuel_distance),5),13,0);
	text(80,182,set_strlen(utos(tmp,oxy_time),5),13,0);

	while(1){
		text(80,158,"ÛÛÛÛÛ",0,0);
		text(80,158,utos(tmp,Edit_Y),11,0);
		text(80,150,"ÛÛÛÛÛ",0,0);
		text(80,150,utos(tmp,road_len=stage_len()),11,0);
		sptr=&Road_Dat[Edit_Y][Edit_X];

		if(((*sptr)>>8)==1) col=68;
		else if(*sptr&0xf00) col=61;
		else if(strchr(fixed_colors,*sptr&15)) col=STAGE_COLORS;
		else col=(*sptr&0xf);

		clear(136,182);
		clear(176,182);
		clear(216,182);
		text(136,182,(col==STAGE_COLORS)?"--":set_strlen(utos(tmp,game_palette[col][0]),2),14,0);
		text(176,182,(col==STAGE_COLORS)?"--":set_strlen(utos(tmp,game_palette[col][1]),2),14,0);
		text(216,182,(col==STAGE_COLORS)?"--":set_strlen(utos(tmp,game_palette[col][2]),2),14,0);

		if(!buildings){
			memcpy(copybuf,Road_Dat,sizeof(Road_Dat));
			_asm{
				mov  si,offset Road_Dat
				mov  cx,MAX_STAGE_LEN*SCRX
aa:             and  word ptr [si],15
				add  si,2
				loop aa
			}
		}
		video(Edit_X*46+46/2-13+109,Edit_Y*8,100,Cars,1,100,vga_buf_seg);
		if(!buildings) memcpy(Road_Dat,copybuf,sizeof(Road_Dat));

		f_segcpy(0xa000,vga_buf_seg,320*138/16);
		switch(c=xgetch()){
			case 4:     exec_shell();
						setvideomode();
						break;
			case CTRL_R:game_palette[col][0]--; goto setpal;
			case CTRL_G:game_palette[col][1]--; goto setpal;
			case CTRL_B:game_palette[col][2]--; goto setpal;
			case ALT_R: game_palette[col][0]++; goto setpal;
			case ALT_G: game_palette[col][1]++; goto setpal;
			case ALT_B: game_palette[col][2]++;
setpal:                 game_palette[col][0]&=63;
						game_palette[col][1]&=63;
						game_palette[col][2]&=63;
						ray_trace();
						break;
			case '*':   memcpy(game_palette,def_palette,sizeof(game_palette));
						ray_trace();
						break;
			case '/':   memcpy(game_palette,bk_palette,sizeof(game_palette));
						ray_trace();
						break;
			case '+':   gravity+=2;
			case '-':   gravity--;
						bound(gravity,4,20);
						goto redraw;
			case '[':   fuel_distance-=2;
			case ']':   fuel_distance++;
						bound(fuel_distance,1,1000);
						goto redraw;
			case '{':   oxy_time-=2;
			case '}':   oxy_time++;
						bound(oxy_time,1,800);
						goto redraw;
			case F1:    buildings^=1;
						break;
			case F10:   save_stage(name);
						break;
			case ESC:   quit();
			case RET:   return buildings;
			case DOWN:  if(Edit_Y) Edit_Y--;
						break;
			case UP:    if(Edit_Y < MAX_STAGE_LEN-SCRY) Edit_Y++;
						break;
			case LEFT:  if(Edit_X) Edit_X--; break;
			case RIGHT: if(Edit_X<(SCRX-1)) Edit_X++; break;
			case HOME:  Edit_Y=0;  break;
			case END:   Edit_Y=stage_len()-1;
						break;
			case DEL:   memcpy( &Road_Dat[Edit_Y][0],
								&Road_Dat[Edit_Y+1][0],
								(MAX_STAGE_LEN-Edit_Y-1)*SCRX*2);
						break;
			case INS:   memcpy( &Road_Dat[Edit_Y+1][0],
								&Road_Dat[Edit_Y][0],
								(MAX_STAGE_LEN-Edit_Y-1)*SCRX*2);
						memset(&Road_Dat[Edit_Y][0],0,SCRX*2);
						break;
			default:    if(s=strchr(pcolorkeys,c)){
							if ((*(uchar far *)0x417)&3 && !(s-pcolorkeys)) {
								*sptr &= 0xf0f;
								}
							  else {
								*sptr &= 0xff0;
								*sptr |= s-pcolorkeys;
								}
						}
						if(s=strchr(rcolorkeys,c)){
							*sptr &= 0xf0f;
							*sptr |= (s-rcolorkeys)<<4;
						}
						if(s=strchr(elementkeys,c)){
							*sptr &= 0x0ff;
							*sptr |= (s-elementkeys)<<8;
						}
						//if((*sptr & 0xf00) && !(*sptr & 0xf0))
						//    *sptr |= DEFROOF<<4;
						if(!(*sptr & 0xf00))
							*sptr &= 0xf;
		}
	}


}
#endif
