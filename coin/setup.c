#include <def.h>
#include <str.h>
#include <dos.h>
#include <pack.h>
#include <video.h>
#include <keydefs.h>
#include "public.h"

void str(int x,int y,char *s);
void fill(int x1,int y1,int x2,int y2,int f);
void bkgr(int x1,int y1,int x2,int y2,char c);
void window(int x1,int y1,int x2,int y2,char line,int c);
void init_video();
void hide_window();

char menu_text[14][60];
char time_text[30];
char life_text[30];

cfg_t cfg,def_cfg={5,4,4,4,0,3,3,4,5};

struct {
	int min,max;
	char ret;
	int *ptr;
} *mp,menu_info[14]={
	{0,0,1,0},                      //Pricing Options
	{0,0,1,0},                      //Save Setup
	{0,0,1,0},                      //Return to Game
	{0,0,1,0},                      //Exit Skyroads
	{0,10,0,&cfg.Game_Speed},       //Game Speed
	{1,80,0,&cfg.First_Credit},     //Price for First Credit
	{1,80,0,&cfg.Next_Credit},      //Price for Additional Credits
	{1,80,0,&cfg.Token_Value},      //Token Value
	{0,1,0,&cfg.Play_Mode},         //Play by
	{1,50,0,&cfg.First_Lives},      //Lives per First Credit
	{1,50,0,&cfg.Next_Lives},       //Lives per Additional Credits
	{1,40,0,&cfg.Free_Life_Points}, //Free Life Every x Points
	{1,30,0,&cfg.Credit_Time},      //Time per Credit
	{0,0,1,0},                      //Return to Main Menu
};

void usd_tos(char *s,uint usd){
	*s++='$';
	if(usd/100<10) *s++=' ';
	utos(s,usd/100);
	s=strchr(s,0);
	*s++='.';
	if(usd%100 < 10) *s++='0';
	utos(s,usd%100);
}

void ulfloat_tos(char *s,ulong nr){
	ultos(s,nr/100);
	nr%=100;
	s=strchr(s,0);
	*s++='.';
	if(nr<10) *s++='0';
	utos(s,nr);
}

void add_usd(uint i){
	set_strlen(menu_text[i],43);
	usd_tos(menu_text[i]+43,*menu_info[i].ptr*25);
}

void add_str(uint i,char *s,uint max){
	set_strlen(menu_text[i],49-max);
	set_strlen(menu_text[i],49-strlen(s));
	strcat(menu_text[i],s);
}

void add_num(uint i,uint nr){
char tmp[10];
	utos(tmp,nr);
	add_str(i,tmp,5);
}

void construct_menu(){
char *s;
int i;
char tmp[16];
	add_num(4,cfg.Game_Speed);
	add_usd(5);
	add_usd(6);
	add_usd(7);
	add_str(8,cfg.Play_Mode?time_text:life_text,max(strlen(time_text),strlen(life_text)));
	add_num(9,cfg.First_Lives);
	add_num(10,cfg.Next_Lives);
	add_num(11,cfg.Free_Life_Points*500);
	utos(tmp,cfg.Credit_Time);
	strcat(tmp," min");
	add_str(12,tmp,6);
}

int move_menu(uint beg,uint len,uint x,uint y,uint menulen,int cur){
int ocur=-1,i;
	if(cur==-1){
		window(x-1,y-1,x+menulen+1,y+len,2,0x1f20);
		cur=0;
	}
drw:construct_menu();
	for(i=0;i<len;i++)
		str(x+1,y+i,menu_text[beg+i]);
	while(1){
		if(cur!=ocur){
			if(ocur!=-1) bkgr(x,y+ocur,x+menulen,y+ocur,0x1f);
			bkgr(x,y+cur,x+menulen,y+cur,7);
			ocur=cur;
		}
		mp=&menu_info[beg+cur];
		switch(xgetch()){
			case UP:    cur--;
						if(cur<0) cur=len-1;
						break;
			case DOWN:  cur++;
						if(cur>=len) cur=0;
						break;
			case RET:   if(mp->ret) return cur;
			case RIGHT: if(mp->ptr){
							(*mp->ptr)++;
							if(*mp->ptr > mp->max) *mp->ptr=mp->min;
							goto drw;
						}
						break;
			case LEFT:  if(mp->ptr){
							(*mp->ptr)--;
							if(*mp->ptr < mp->min) *mp->ptr=mp->max;
							goto drw;
						}
						break;
		}
	}
}

void load_cfg(){
uint h;
	SysErr=0;
	h=xopenr("skyroads.set");
	xread(h,&cfg,sizeof(cfg));
	xclose(h);
	if(SysErr){
		SysErr=0;
		cfg=def_cfg;
	}
}

void save_cfg(){
uint h;
	SysErr=0;
	h=xcreate("skyroads.set",0);
	xwrite(h,&cfg,sizeof(cfg));
	xclose(h);
	SysErr=0;
}

void setup(){
uint h,i,main_cur;
	SysErr=0;
	h=xopenr("setup.mnu");
	for(i=0;i<14;i++)
		xfgets(h,menu_text[i],60);
	xfgets(h,time_text,29);
	xfgets(h,life_text,29);
	xclose(h);
	check_error();

	init_video();
	fill(0,0,79,24,0x1f00+176);
	main_cur=-1;
	while(1){
		switch(main_cur=move_menu(0,4,14,3,50,main_cur)){
			case 0: move_menu(4,10,14,12,50,-1);
					hide_window();
					break;
			case 1: save_cfg();
					break;
			case 2: return;
			case 3: quit();
		}
	}
}

/****************************************************************************/

uint VidSeg=0xb800,MaxY=24,Cur,Y;

uchar vtransl[]="ÄÄÄÅÂÁ×ÒÐÄÄ?´¿Ù¶·½?ÄÄÃÚÀÇÖÓÍÍÍØÑÏÎËÊÍÍ?µ¸¾¹»¼?ÍÍÆÕÔÌÉÈ";
uchar htransl[]="³³³ÅÃ´ØÆµ³³?ÁÀÙÏÔ¾?³³ÂÚ¿ÑÕ¸ººº×Ç¶ÎÌ¹ºº?ÐÓ½ÊÈ¼?ººÒÖ·ËÉ»";

void set_cursor(int x,int y){
	_asm{
		mov  ah,2
		mov  dh,y
		mov  dl,x
		xor  bh,bh
		int  10h
	}
}

void vline(int x,int y1,int y2,char chr){
int begaddr,endaddr;
	chr=(chr==1)?'³':'º';
	begaddr=y1*160+x*2;
	endaddr=y2*160+x*2;
	_asm{
		push es
		mov ax,0b800h
		mov es,ax
		mov di,begaddr
alg:    mov si,0
cmm:    mov al,vtransl[si]
		cmp al,'?'
		jz  cm1
		cmp al,es:[di-2]
		jnz false
cm1:    mov al,vtransl[si+1]
		cmp al,es:[di]
		jnz false
		mov al,vtransl[si+2]
		cmp al,'?'
		jz  find
		cmp al,es:[di+2]
		jz  find
false:  add si,9
		cmp si,9*6
		jnz cmm
		mov al,chr
		jmp f3

find:   mov bx,3
		cmp chr,'º'
		jnz f1
		add bx,3
f1:     cmp di,begaddr
		jnz f2
		inc bx
f2:     cmp di,endaddr
		jnz f4
		add bx,2
f4:     mov al,vtransl[si+bx]
f3:     mov es:[di],al
		add di,160
		cmp di,endaddr
		jbe alg
		pop es
	}
}

void hline(int x1,int x2,int y,char chr){
int begaddr,endaddr;
	chr=(chr==1)?'Ä':'Í';
	begaddr=y*160+x1*2;
	endaddr=y*160+x2*2;
	_asm{
		push es
		mov ax,0b800h
		mov es,ax
		mov di,begaddr
alg:    mov si,0
cmm:    mov al,htransl[si]
		cmp al,'?'
		jz  cm1
		cmp al,es:[di-160]
		jnz false
cm1:    mov al,htransl[si+1]
		cmp al,es:[di]
		jnz false
		mov al,htransl[si+2]
		cmp al,'?'
		jz  find
		cmp al,es:[di+160]
		jz  find
false:  add si,9
		cmp si,9*6
		jnz cmm
		mov al,chr
		jmp f3

find:   mov bx,3
		cmp chr,'Í'
		jnz f1
		add bx,3
f1:     cmp di,begaddr
		jnz f2
		inc bx
f2:     cmp di,endaddr
		jnz f4
		add bx,2
f4:     mov al,htransl[si+bx]
f3:     mov es:[di],al
		add di,2
		cmp di,endaddr
		jbe alg
		pop es
	}
}

void str(int x,int y,char *s){
	_asm{
		mov ax,y
		mov cl,160/16
		mul cl
		add ax,VidSeg
		mov es,ax
		mov di,x
		shl di,1
		mov si,s
	a:  lodsb
		or  al,al
		jz  b
		stosb
		inc di
		cmp di,160
		jb  a
	b:
	}
}

void fill(int x1,int y1,int x2,int y2,int f){
int addr;
	addr=y1*160+x1*2;
	_asm{
		mov es,VidSeg
		mov ax,f
		mov bx,y2
		sub bx,y1
		inc bx
f1:     mov di,addr
		mov cx,x2
		sub cx,x1
		inc cx
		rep stosw
		add addr,160
		dec bx
		jnz f1
	}
}

void bkgr(int x1,int y1,int x2,int y2,char c){
int addr;
	addr=y1*160+x1*2;
	_asm{
		push es
		mov ax,0b800h
		mov es,ax
		mov al,c
		mov bx,y2
		sub bx,y1
		inc bx
f1:     mov di,addr
		mov cx,x2
		sub cx,x1
		inc cx
f2:     inc di
		stosb
		loop f2
		add addr,160
		dec bx
		jnz f1
		pop es
	}
}

void box(int x1,int y1,int x2,int y2,char f){
	vline(x1,y1,y2,f);
	vline(x2,y1,y2,f);
	hline(x1,x2,y1,f);
	hline(x1,x2,y2,f);
}

char far *Free=(char far *)0xb8002000;

struct {
	int x1,y1,x2,y2;
	char far *addr;
} wins[5],*Wptr=wins;

void save_screen(int x1,int y1,int x2,int y2){
int addr;
	Wptr->x1=x1;
	Wptr->x2=x2;
	Wptr->y1=y1;
	Wptr->y2=y2;
	Wptr->addr=Free;
	addr=y1*160+x1*2;
	_asm{
		push es
		les di,Free
		mov bx,y2
		sub bx,y1
		inc bx
		mov si,addr
		mov cx,x2
		sub cx,x1
		inc cx
		push ds
		mov ds,word ptr Free+2
		mov dx,cx
f1:     mov cx,dx
		rep movsw
		sub si,dx
		sub si,dx
		add si,160
		dec bx
		jnz f1
		pop ds
		mov word ptr Free,di
		pop es
	}
	Wptr++;
}

void hide_window(){
int x1,y1,x2,y2,addr;
	Wptr--;
	x1=Wptr->x1;
	x2=Wptr->x2;
	y1=Wptr->y1;
	y2=Wptr->y2;
	Free=Wptr->addr;
	addr=y1*160+x1*2;
	_asm{
		push es
		les si,Free
		mov bx,y2
		sub bx,y1
		inc bx
f1:     mov di,addr
		mov cx,x2
		sub cx,x1
		inc cx
f2:     mov ax,es:[si]
		inc si
		inc si
		stosw
		loop f2
		add addr,160
		dec bx
		jnz f1
		pop es
	}
}

void window(int x1,int y1,int x2,int y2,char line,int c){
int xc;
	save_screen(x1,y1,x2+2,y2+1);
	bkgr(x2+1,y1+1,x2+2,y2+1,0x7);
	bkgr(x1+2,y2+1,x2+2,y2+1,0x7);
	xc=x1+(x2-x1)/2;
	fill(x1,y1,x2,y2,c);
	box(x1,y1,x2,y2,line);
}

void init_video(){
	_asm{
		mov  ax,3
		int  10h
		mov  ah,12h
		mov  bx,0ff10h
		int  10h
		inc  bh
		jz   noega
		push ds
		xor  ax,ax
		mov  ds,ax
		mov  al,byte ptr ds:[484h]
		pop  ds
		mov  MaxY,al
noega:  mov  ah,0fh
		int  10h
		cmp  al,7
		jnz  aa
		mov  VidSeg,0xb000
aa:
	}
	set_cursor(0,MaxY+1);
}


