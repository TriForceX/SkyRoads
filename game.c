#if !COIN_VER
#include <def.h>
#include <str.h>
#include <video.h>
#include "public.h"
#define Game_Time Time
#endif

#define RECORD_DEMO     0

#define CENTER          (256*128)       // value of y when the center of the
										//  car image is displayed on screen y
										//  coordinate 160
#define BEG_X           (3*65536L)      // value of x in the beginning of the
										//  game
#define ROAD_END_LEN    (65536L/2)      // road is considered to be completed
										//  when car reaches the point
										//  road_len*65536L-ROAD_END_LEN
#define ROAD_END_TIME   (2*36)          // in non-volatile ticks; time to
										//  display the road after the car
										//  gets in the tunnel at the end
										//  of the road
#define TRACKING_DELAY  (1*36)          // in non-volatile ticks; time to
										//  display the 'Tracking ...'
										//  text
#define SHOW_LEVEL_TIME (4*36)          // time to show a level if
										//  show_level_only == 1
#define GROUND          (80*128)        // value of z for which the lowest
										//  line of the car image is displayed
										//  at slab level
#define STICKY_SINK_DEPTH (1*128)       // in pixels*128; decrement of z of
										//   the car on sticky slabs
#define LEFT_BORDER     (CENTER/128-SLAB_WIDTH*SLABS/2)
#define SLABS           7				// number of slabs in one line of road
#define SLAB_STEP       8               // number of different slab phases
										//  displayed by video()
#define SLAB_HEIGHT     7               // pixels
#define SLAB_WIDTH      46              // pixels
#define WALL_HEIGHT     20              // pixels
#define ROOF            (GROUND+WALL_HEIGHT*128)
#define DOUBLE_ROOF     (GROUND+2*WALL_HEIGHT*128)
#define CAR_WIDTH       29              // pixels, must be odd
#define CAR_HEIGHT      13              // pixels; the visual height of car
										//  at the center of the screen

						// values in Road_Dat:
#define BRAKE_SLAB      2
#define SLIPPERY_SLAB   8
#define SUPPLIES_SLAB   9
#define SPEED_SLAB      10
#define FIRE_SLAB       12
#define SLAB_MASK       0x00f
#define TYPE_MASK       0xf00
#define TUNNEL          0x100
#define WALL            0x200
#define ARCH            0x300
#define DOUBLE_WALL     0x400
#define DOUBLE_ARCH     0x500

#define TIME_STEP_DIV   (65536/5)       // value of Time_Step if Time and
										//  Game_Time speeds are same
#define TIMER_CONST     0x19e4          // value the 8253 is programmed with

#define MOUSE_X_SENS    10              // in pixels; mouse sensitivity for
										//  x-axis
#define MOUSE_Y_SENS    85              // in pixels; mouse sensitivity for
										//  y-axis
#define COORD_STEPS     5				// number of iteration steps in
										//  change_coordinates()
#define MAX_JUMP_ADJUST 6               // in tenths; max allowable change
										//  of vx and ay in adjust_jump()

#define MAX_OXY         30000			// value of oxy when tank is full
#define MAX_FUEL        30000			// value of fuel when tank is full
#define JUMP_FUELDEC    0//(MAX_FUEL/40)// per jump
#define CAR_PHASELEN    2               // in non-volatile ticks; time to
										//  display one phase of car anim
#define CRASH_PHASELEN  3               // in volatile ticks; time to
										//  display one phase of explosion
										//  animation
#define JUMP_CAR_VZ     (100*128/36)    // 128*pixels/volatile tick; min
										//  abs() value of vz by which the
										//  car is displayed with nose
										//  pointing up or down
#define CRASH_TIME      (3*36)          // in volatile ticks; time to
										//  continue to display road after
										//  the car has crashed (applicable
										//  only if the crash wasn't caused
										//  by an explosion)
#define EXPLOSION_IMAGES 14				// number of explosion images in Cars
#define TURN_IMAGES     7				// number of turning car images in Cars

#define MAX_SPEED       (6L*65536L/36)      // 65536*pixels/volatile tick
#define SPEED_ACC       (MAX_SPEED/(36*4))  // dvx/d(volatile tick);
											//  acceleration when up or down
											//  arrow is pressed
#define WALL_SLOWDOWN   (MAX_SPEED/(36*2))  // dvx/d(volatile tick);
											//  acceleration when rubbing
											//  against a wall
#define SLAB_SLOWDOWN   (MAX_SPEED/(36*1))  // dvx/d(volatile tick);
											//  acceleration when on a
											//  BRAKE_SLAB
#define SLAB_SPEEDUP    (MAX_SPEED/(36*1))  // dvx/d(volatile tick);
											//  acceleration when on a
											//  SPEED_SLAB
#define CRASH_SPEED     (MAX_SPEED/3)       // 65536*pixels/volatile tick;
											//  min speed to crash the car
											//  in collision with a wall
#define PUSH_Y          (CAR_WIDTH*128/4)   // 128*pixels; distance by which
											//  to push the car aside in
											//  collision with a wall

#define NORM_AY         29              // pixels/slab; normal moving angle
										//  when left or right arrow is pressed
#define STANDING_VX     (MAX_SPEED/7)   // 65536*pixels/volatile tick; vx to
										//  assume in vy computation if !vx
#define SINK_ACC        (5*128/36)      // dvy/d(volatile tick); vy when
										//  slipping down from something
#define STEER_ZONE_HEIGHT 30            // pixels; height of the zone in which
										//  the player can steer the car after
										//  jump

#define JUMP_HEIGHT     45              // pixels; height of normal jump if
										//  gravity == 8
#define JUMP_TIME       20              // volatile ticks; time of normal
										//  jump if gravity == 8
#define FALLDOWN_VZ     (-30*128/36)    // 128*pixels/volatile tick; min vz
										//  when falling down into a hole
#define EXPLOSION_Z_ACC (400L*128/36/36)// dvz/d(volatile tick); z_acc for
										//  exploding car
#define MAX_EXPLOSION_VZ (20*128/36)    // 128*pixels/volatile tick; max vz
										//  for exploding car
#define BOUNCE_FACTOR   5				// in tenths; amount of vz retained
										//  by bounce
#define MIN_BOUNCE_VZ   260             // 128*pixels/volatile tick; min
										//  abs(vz) by which the car will
										//  bounce if gravity == 8
#define MIN_BOUNCE_SINK_DIST 2          // in pixels; min sink_distance by
										//  which the car will bounce even if
										//  it starts to sink aside
#define MAX_GRAVITY     20				// max value of gravity; if
										//  gravity == MAX_GRAVITY, the car
										//  can't jump

#define DIST_DIVISIONS  29				// number of divisions in distance
										//  display
#define DIST_DISPLAY_X  42              // distance display start coordinates
#define DIST_DISPLAY_Y  143

#define FUELOUT_BLINK_PERIOD 9          // in non-volatile ticks; time period
										//  which fuel and oxy gauges will
										//  blink with when out of fuel/oxy

#define SOUND_FX_LEN    (8)             // in non-volatile ticks; max SB
										//  sound fx length

#define POINTS_FOR_LEVEL_COMPLETION     500
#define POINTS_FOR_SLAB                 10
#define FREE_LIFE_POINTS_STEP           500

#define UP_KEY          (!!(Scancode[0]&0x80))
#define DOWN_KEY        (!!(Scancode[1]&0x80))
#define LEFT_KEY        (!!(Scancode[2]&0x80))
#define RIGHT_KEY       (!!(Scancode[3]&0x80))
#define UPLEFT_KEY      (!!(Scancode[4]&0x80))
#define UPRIGHT_KEY     (!!(Scancode[5]&0x80))
#define DOWNLEFT_KEY    (!!(Scancode[6]&0x80))
#define DOWNRIGHT_KEY   (!!(Scancode[7]&0x80))

#define ESC_KEY         (!!(Scancode[8]&0x80))
#define SPACE_KEY       (!!(Scancode[9]&0x80))
#define PAUSE_KEY       (!!(Scancode[10]&0x80))
#define MOUSE_KEY		ESC_KEY

#define ANY_KEY         (UP_KEY||DOWN_KEY||LEFT_KEY||RIGHT_KEY||UPLEFT_KEY||\
						UPRIGHT_KEY||DOWNLEFT_KEY||DOWNRIGHT_KEY||ESC_KEY||\
						SPACE_KEY||PAUSE_KEY)

				// current coordinates
ulong x;        //   65536*slabs
uint y,z;		//   128*pixels
				// current speed:
slong vx;       //   65536*slabs/volatile tick
sint ay;        //   pixels/slab
sint sink_vy;   //   128*pixels/volatile tick
sint vz;        //   128*pixels/volatile tick
slong vx_adjust;// vx added by adjust_jump()

uint current_jump_adjusted; // 1 if current jump is adjusted by adjust_jump();
							//  will be set back again to 0 on landing

uint fuel,oxy;      // current amount of fuel and oxygene
uint crash_type;    // current status; normally NO_CRASH
uint crash_time;    // in volatile ticks; time passed from crash
uint burning_time;  // in volatile ticks; time passed from explosion

sint z_acc;         // dvz/d(volatile tick); gravity acceleration

uint cur_video_page;        // 0 or 1; applicable only in EGA
uint redraw_all_screen;     // 0 or 1; indicates whether next display()
							//  should redraw all the screen or draw just
							//  differences

							// current values for dashboard gauges
uint e_speed,e_oxy_disp,e_fuel_disp,e_distance,e_adjusting,e_fuelout_blink_on;

						// game() parameters:
uint adjust_jumps;		//  0 or 1
uint control_device;	//  KEYBOARD, JOYSTICK, ...

						// current control device status:
sint ver_control_status,hor_control_status;	// -1, 0, 1
uint jump_control_status;					// 0 or 1

sint car_hotspot[TURN_IMAGES]={-1,-1,-1,0,+1,+2,+4};

						// arrays to define the possible positions of the car
						//  in a tunnel or arch:
uint max_tunnel_z[SLAB_WIDTH/2+CAR_WIDTH/2+1]={
						16,16,16,16,15,14,13,11, 8, 7,
						 6, 5, 3, 3, 3, 3, 3, 3, 2, 1,
						 0, 0, 0, 0, 0, 0, 1, 2, 3, 3,
						 3, 3, 3, 3, 5, 6, 7, 8
						};

uint min_tunnel_z[SLAB_WIDTH/2+CAR_WIDTH/2+1]={
						32,32,32,32,32,32,32,32,32,32,
						32,32,32,32,32,32,32,31,31,31,
						31,31,30,30,30,29,29,29,28,27,
						26,25,24,22,20,18,17,14
						};

						// roof levels of walls and tunnels
uint block_roof[]={GROUND,ROOF,ROOF,ROOF,DOUBLE_ROOF,DOUBLE_ROOF};

uint speed_display_offset[SPEED_DIVISIONS];	// offsets in speed_display_dat
uchar far *speed_display_dat;				//  for each speed display division

uint oxy_display_offset[OXY_DIVISIONS];
uchar far *oxy_display_dat;

uint fuel_display_offset[FUEL_DIVISIONS];
uchar far *fuel_display_dat;

uint car_ani_sequence[]={0,1,2,1};			// sequence of car images in car
											//  animation

						// PC speaker sound effects; arrays contain values
						//  to program the 8253 with. 0 terminates the sound
uint explosion_sfx[]={  15000, 9000,17000,11000,10000,12000,17000,20000,25000,
						 7000, 6000,11000, 9000,0
						};
uint bounce_sfx[]={4000,1700,0};
uint push_sfx[]={15000,0};
uint fuelout_sfx[]={5000,5000,5000,5000,5000,0};
uint supplies_sfx[]={500,1000,500,1000,300,500,0};

uint sound_fx_time;     // non-volatile time passed from sound fx start

enum sfx {EXPLOSION_SFX=0,BOUNCE_SFX,PUSH_SFX,FUELOUT_SFX,SUPPLIES_SFX};
uint *sfx_index[]={explosion_sfx,bounce_sfx,push_sfx,fuelout_sfx,supplies_sfx};

demo_controls_t demo_controls;  // array of keypresses for demo
uint last_demo_controls;

uint joy_cent_x,joy_cent_y;

uint tmpheap_seg;               // base segment of Tmpheap

enum play_modes {LIVES=0,TIME};

#if COIN_VER
uint lives_to_grant,game_over;
ulong Score,Lives_Used,Total_Lives,Extra_Lives;
ulong Time_Used,Total_Time;     // in volatile ticks
#endif

ulong show_level_timer;

typedef enum {NO_FILL,ZERO_FILL,BLANK_FILL} fill_type_t;

#define COLON 10
#define BLANK 11

uchar digits_display_dat[][4*5]={
							{
							0,0,0,0,    // 0
							0,2,2,0,
							0,1,1,0,
							0,2,2,0,
							0,0,0,0,
							},
							{
							1,1,1,0,    // 1
							1,2,2,0,
							1,1,1,0,
							1,2,2,0,
							1,1,1,0
							},
							{
							0,0,0,0,    // 2
							1,2,2,0,
							0,0,0,0,
							0,2,2,1,
							0,0,0,0
							},
							{
							0,0,0,0,    // 3
							1,2,2,0,
							0,0,0,0,
							1,2,2,0,
							0,0,0,0
							},
							{
							0,1,1,0,    // 4
							0,2,2,0,
							0,0,0,0,
							1,2,2,0,
							1,1,1,0
							},
							{
							0,0,0,0,    // 5
							0,2,2,1,
							0,0,0,0,
							1,2,2,0,
							0,0,0,0
							},
							{
							0,1,1,1,    // 6
							0,2,2,1,
							0,0,0,0,
							0,2,2,0,
							0,0,0,0
							},
							{
							0,0,0,0,    // 7
							1,2,2,0,
							1,1,1,0,
							1,2,2,0,
							1,1,1,0
							},
							{
							0,0,0,0,    // 8
							0,2,2,0,
							0,0,0,0,
							0,2,2,0,
							0,0,0,0
							},
							{
							0,0,0,0,    // 9
							0,2,2,0,
							0,0,0,0,
							1,2,2,0,
							1,1,1,0
							}
#if COIN_VER
							,{
							1,1,1,1,    // COLON
							1,0,0,1,
							1,1,1,1,
							1,0,0,1,
							1,1,1,1
							},
							{
							1,1,1,1,    // BLANK
							1,2,2,1,
							1,1,1,1,
							1,2,2,1,
							1,1,1,1
							}
#endif
							};

uchar adjust_display_dat[][26*5]={
							{
#define O 0
#define _ 5
#define m 6

#if !FRENCH_VERSION
							_, m, _,_,_,O, m, O,O,O,_, m, O,_,_,_, m, O,O,O,O, m, _,_,_,_,
							_, m, _,_,_,O, m, O,m,m,O, m, O,m,m,_, m, O,m,m,_, m, _,m,m,_,
							_, m, _,_,_,O, m, O,_,_,O, m, O,_,_,_, m, O,O,O,_, m, _,_,_,_,
							_, m, _,_,_,O, m, O,m,m,O, m, O,m,m,_, m, O,m,m,_, m, _,m,m,_,
							_, m, _,_,_,O, m, O,O,O,_, m, O,O,O,O, m, O,O,O,O, m, _,_,_,_
							},
							{
							O, m, O,O,O,_, m, _,_,_,_, m, O,_,_,O, m, O,O,O,O, m, O,O,O,O,
							O, m, O,m,m,O, m, _,m,m,_, m, O,m,m,O, m, O,m,m,_, m, O,m,m,_,
							O, m, O,_,_,O, m, _,_,_,_, m, O,_,_,O, m, O,O,O,O, m, O,O,O,_,
							O, m, O,m,m,O, m, _,m,m,_, m, O,m,m,O, m, _,m,m,O, m, O,m,m,_,
							O, m, O,_,_,O, m, _,_,_,_, m, O,O,O,O, m, O,O,O,O, m, O,O,O,O
#else
							O, m, O,O,_,_,  _,O,_,_,  _,O,O,_, O,O,O,_, _,O,_,_, O,O,O,_,
							O, m, O,_,O,_,  O,_,O,_,  O,_,_,_, _,O,_,_, _,O,_,_, O,_,_,_,
							O, m, O,_,O,_,  O,_,O,_,  O,_,_,_, _,O,_,_, _,O,_,_, O,O,O,_,
							O, m, O,_,O,_,  O,O,O,_,  O,_,_,_, _,O,_,_, _,O,_,_, O,_,_,_,
							O, m, O,_,O,_,  O,_,O,_,  _,O,O,_, _,O,_,_, _,O,_,_, O,_,_,_
							},
							{
							_, m, _,O,O,_, _, _,O,O,O, _, _,O,O,O, _, _,O,_,_, _, O,O,O,O,
							_, m, O,_,_,O, _, O,_,_,_, _, _,_,O,_, _, _,O,_,_, _, O,_,_,_,
							_, m, O,_,_,O, _, O,_,_,_, _, _,_,O,_, _, _,O,_,_, _, O,O,O,O,
							_, m, O,O,O,O, _, O,_,_,_, _, _,_,O,_, _, _,O,_,_, _, O,_,_,_,
							_, m, O,_,_,O, _, _,O,O,O, _, _,_,O,_, _, _,O,_,_, _, O,_,_,_
#endif
#undef O
#undef _
#undef m
							}
							};

extern uchar Scancode[];

/*************************** Functions **************************************/

void gen_sound_fx(enum sfx nr)
{   uint len;
	uint far *p;
	extern uint sbport;

	sound_fx_time=Time;
#if !COIN_VER
	if (!cfg.silence) {
#endif
		if (sbport) {
			FP_SEG(p)=Sample_Seg;
			FP_OFF(p)=0;
			len=p[nr+1]-p[nr];
			FP_OFF(p)=p[nr];
			sbstop();
			sbdma((uchar far *)p+1,*(uchar far *)p,len-1);
			}
		  else {
			_asm {
				cli
				in      al,0x61
				or      al,3
				out     0x61,al
				sti
				}
			Sound_FX_Ptr=sfx_index[nr];
			}
#if !COIN_VER
		}
#endif
	}

uint sound_fx_playing(void)
{
	if (sbport)
		return Time < sound_fx_time+SOUND_FX_LEN;
	  else
		return !!*Sound_FX_Ptr;
	}

uint get_slab(ulong x,register uint y)
{
	y=y/128-LEFT_BORDER;
	if (y < SLABS*SLAB_WIDTH)	// this is not true with y<LEFT_BORDER neither
		return Road_Dat[x/(65536L/SLAB_STEP)/SLAB_STEP][y/SLAB_WIDTH];
	  else
		return 0;
	}

uint car_inside_tunnel(ulong x,uint y,uint z)
{   uint slab_type,a_deviation;

	slab_type=get_slab(x,y)&TYPE_MASK;
	if (slab_type==TUNNEL || slab_type==ARCH || slab_type==DOUBLE_ARCH) {
		a_deviation=(SLAB_WIDTH/2)-(y/128-LEFT_BORDER+SLAB_WIDTH)%SLAB_WIDTH;
		if (a_deviation > 0x7fff || !a_deviation)
			a_deviation=1-a_deviation;
		if (a_deviation <= SLAB_WIDTH/2+CAR_WIDTH/2)
			return (z+(CAR_HEIGHT-1)*128-GROUND)/128 <
				(min_tunnel_z[a_deviation]+max_tunnel_z[a_deviation])/2;
		}
	return 0;
	}

uint get_joy(uint mask)
{
	_asm {
		cli
		in      al,40h
		mov     ah,al
		in      al,40h
		xchg    al,ah
		mov     cx,ax
	 l1:in      al,40h
		mov     ah,al
		in      al,40h
		xchg    al,ah
		mov     bx,cx
		sub     bx,ax
		jnc     j2
		add     bx,TIMER_CONST
	 j2:cmp     bx,4000
		jb      l1
		sti
		nop

		cli
		in      al,40h
		mov     ah,al
		in      al,40h
		xchg    al,ah
		mov     cx,ax

		mov     dx,0x201
		out     dx,al
	 l0:
		in      al,40h
		mov     ah,al
		in      al,40h
		xchg    al,ah
		mov     bx,cx
		sub     bx,ax
		jnc     j0
		add     bx,TIMER_CONST
	 j0:cmp     bx,6000
		ja      err

		in      al,dx
		test    al,byte ptr mask
		jnz     l0

		in      al,40h
		mov     ah,al
		in      al,40h
		xchg    al,ah
		sub     cx,ax
		mov     ax,cx
		jnc     j1
		add     ax,TIMER_CONST
		jmp short j1

	err:mov     ax,joy_cent_x
		cmp     mask,1
		je      j1
		mov     ax,joy_cent_y
	 j1:sti
		}
	}

uint get_joy_but(void)
{
	_asm {
		mov     dx,0x201
		cli
		out     dx,al
		in      al,dx
		sti
		mov     ah,0
		shr     ax,4
		xor     ax,0x0f
		}
	}

void init_mouse(void)
{   _asm {
		mov     ax,0
		int     0x33
		mov     ax,1
		int     0x33
		mov     ax,2
		int     0x33
		}
	}

void set_mouse(uint x,uint y)
{   _asm {
		mov     ax,4
		mov     cx,x
		mov     dx,y
		int     0x33
		}
	}

uint get_mouse(uint func)
{   uint x,y,but;

	_asm {
		mov     ax,3
		int     0x33
		mov     but,bx
		mov     x,cx
		mov     y,dx
		}
	switch (func) {
		case 0  :return x;
		case 1  :return y;
		case 2  :return but;
		}
	}

#if COIN_VER
void init_controls(uint init)
{
	switch (control_device) {
		case MOUSE      :if (init)
							init_mouse();
						set_mouse(160,100);
						break;
		case JOYSTICK   :if (init) {
							joy_cent_x=get_joy(1);
							joy_cent_y=get_joy(2);
							}
						break;
		}
	}
#else
void init_controls(void)
{
	switch (control_device) {
		case MOUSE      :init_mouse();
						break;
		case JOYSTICK   :joy_cent_x=get_joy(1);
						joy_cent_y=get_joy(2);
						break;
		}
	}
#endif

void get_controls(void)             // evaluates ver_control_status,
{   register uint i;                //  hor_control_status,
	uint joy_x,joy_y;               //  jump_control_status

	switch (control_device) {
		case KEYBOARD   :hor_control_status=
							(RIGHT_KEY|UPRIGHT_KEY|DOWNRIGHT_KEY)-
							(LEFT_KEY|UPLEFT_KEY|DOWNLEFT_KEY);
						ver_control_status=
							(UP_KEY|UPLEFT_KEY|UPRIGHT_KEY)-
							(DOWN_KEY|DOWNLEFT_KEY|DOWNRIGHT_KEY);
						jump_control_status=SPACE_KEY;
#if RECORD_DEMO
						i=x/(65536L/40);
						do {
							demo_controls[i].ver=ver_control_status+1;
							demo_controls[i].hor=hor_control_status+1;
							demo_controls[i].jump=jump_control_status;
							} while (--i > last_demo_controls);
						last_demo_controls=x/(65536L/40);
#endif
						break;
		case MOUSE      :hor_control_status=(get_mouse(0)>160+MOUSE_X_SENS)-
											(get_mouse(0)<160-MOUSE_X_SENS);
						ver_control_status= (get_mouse(1)<100-MOUSE_Y_SENS)-
											(get_mouse(1)>100+MOUSE_Y_SENS);
#if !COIN_VER
						jump_control_status=get_mouse(2);
#else
						jump_control_status=SPACE_KEY;
#endif
						set_mouse(160,get_mouse(1));
						break;
		case JOYSTICK   :joy_x=get_joy(1);
						joy_y=get_joy(2);
						hor_control_status= (joy_x>3*joy_cent_x/2)-
											(joy_x<joy_cent_x/2);
						ver_control_status= (joy_y<joy_cent_y/2)-
											(joy_y>3*joy_cent_y/2);
						jump_control_status=get_joy_but();
						break;
		case DEMO       :ver_control_status=
									(uint)demo_controls[x/(65536L/40)].ver-1;
						hor_control_status=
									(uint)demo_controls[x/(65536L/40)].hor-1;
						jump_control_status=
									demo_controls[x/(65536L/40)].jump;
						break;
		}
	}

uint jump_car(sint vz,uint z)       // decides which car image to display
{
	if (vz <= -JUMP_CAR_VZ || z < GROUND)
		return 2;
	if (vz >= JUMP_CAR_VZ)
		return 1;
	return 0;
	}

uint turn_car(uint y)				// decides which car image to display
{   register sint yy;               //  returns 0..TURN_IMAGES-1

	yy=(sint)(y/128-LEFT_BORDER)/(SLABS*SLAB_WIDTH/TURN_IMAGES);
	bound(yy,0,TURN_IMAGES-1);
	return yy;
	}

uint surface_z(ulong x,uint y,uint inside_tunnel)
{   register uint slab,slab_type;   // returns the height of the world at
									//  given x,y
	slab=get_slab(x,y);
	slab_type=slab&TYPE_MASK;

	if (slab_type && !inside_tunnel)
		if (slab_type != TUNNEL)
			return block_roof[slab_type>>8];
		  else
			return 0;
	  else
		if (slab&SLAB_MASK)
			return GROUND;
		  else
			return 0;
	}

void display(uint sticky)                   // displays one frame with current
{   static ulong ex;						//  x,y,z, etc
	static uint ey,ez,ecar_nr,evid_page;
	register uint car_nr,a_deviation;
	uint inside_tunnel,left_surface_z,right_surface_z;

	inside_tunnel=car_inside_tunnel(x,y,z);

	if (burning_time) {
		car_nr=burning_time/CRASH_PHASELEN;
		if (car_nr >= EXPLOSION_IMAGES)
			car_nr=0xffff;
		}
	  else
		car_nr= EXPLOSION_IMAGES+
				3*(turn_car(y)*3+(inside_tunnel?0:jump_car(vz,z)))+
				(crash_type==FUEL_OUT?0:car_ani_sequence[(Time/CAR_PHASELEN)%
				lenof(car_ani_sequence)]);

	left_surface_z= surface_z(x,y-CAR_WIDTH/4*128,inside_tunnel);
	right_surface_z=surface_z(x,y+CAR_WIDTH/4*128,inside_tunnel);

	if (ex != x || ey != y || ez != z || ecar_nr != car_nr ||
				evid_page != cur_video_page) {
		ex=x;
		ey=y;
		ez=sticky?(z-STICKY_SINK_DEPTH):z;
		ecar_nr=car_nr;
		evid_page=cur_video_page;
		video(  y/128+car_hotspot[turn_car(y)],
				(uint)(x/(65536L/SLAB_STEP)),
				(car_nr != 0xffff)?ez/128:0,
				Cars[car_nr],
				redraw_all_screen,
				burning_time?0x7fff:
								(z-max(left_surface_z,right_surface_z))/128,
				Vga?vga_buf_seg:(0xa000+(!cur_video_page)*0x200));
		cur_video_page^=1;
		redraw_all_screen=0;
		}
	}

void switch_pages(void)             // makes last frame produced by display()
{                                   //  visible
	if (!Vga)
		_asm {                      // in EGA, switch display pages
			mov     al,byte ptr cur_video_page
			mov     ah,5
			int     10h
			}
	}

void wait_for_time_tick(void)
{   register uint e_Time;

	e_Time=Time;
	while (Time == e_Time)
		;
	}

uint display_road_end(void)
{
	z=0;
	Time=0;
	while (Time < ROAD_END_TIME) {
#if COIN_VER
		if (BREAK)
#else
		if (ESC_KEY)
#endif
			return ABORT;
		display(0);
		wait_for_time_tick();
		switch_pages();
		x+=vx;
		}
	return NO_CRASH;
	}

void xlat_to_tmpheap(void far *p,uint len,uint col1,uint col2)
{
	_asm {
		mov     es,tmpheap_seg
		xor     di,di

		push    ds
		lds     si,p

		mov     cx,len
	 l1:lodsb
		or      al,al
		jz      j0
		cmp     al,1
		mov     ax,col1
		je      j0
		mov     ax,col2
	 j0:stosb
		loop    l1
		pop     ds
		}
	 }

void fill_segment_division(uchar far *p,uint on)
{   register uint col1,col2;
	uint len;
	pic_t pic;

	typedef struct {
		uint offs;
		uchar x_size;
		uchar y_size;
		} seg_hdr_t;

	if (Vga) {
		col1=on?DASHBOARD_COLOR+2:DASHBOARD_COLOR+0;
		col2=on?DASHBOARD_COLOR+3:DASHBOARD_COLOR+1;
		}
	  else {
		col1=0;
		col2=on?5:8;
		}
	pic.seg=tmpheap_seg;
	pic.addr=((seg_hdr_t far *)p)->offs;
	pic.len=((seg_hdr_t far *)p)->x_size;
	pic.lines=((seg_hdr_t far *)p)->y_size;
	len=pic.len*pic.lines;
	xlat_to_tmpheap((seg_hdr_t far *)p+1,len,col1,col2);
	if (!Vga)
		ega_init();
	init_mix(0,0xa000,0,1);
	mix_picture(&pic);
	if (!Vga) {
		init_mix(0,0xa200,0,1);
		mix_picture(&pic);
		}
	}

void display_rectangle(uint x,uint y,uint x_len,uint y_len,void *p)
{   register uint col1,col2;
	pic_t pic;

	if (Vga) {
		col1=DASHBOARD_COLOR+5;
		col2=DASHBOARD_COLOR+6;
		}
	  else
		col1=col2=14;
	xlat_to_tmpheap(p,x_len*y_len,col1,col2);

	pic.seg=tmpheap_seg;
	pic.addr=x+320*y;
	pic.len=x_len;
	pic.lines=y_len;
	if (!Vga)
		ega_init();
	init_mix(0,0xa000,0,0);
	mix_picture(&pic);
	if (!Vga) {
		init_mix(0,0xa200,0,0);
		mix_picture(&pic);
		}
	}

#if !COIN_VER
void display_number(uint x,uint y,uint n,uint digits)
{   register uint i,val;
	static uint pow10[]={1,10,100,1000,10000};

	for (i=0;i < digits && (n || !i);i++) {
		val=(n/pow10[i])%10;
		display_rectangle(x+(digits-i-1)*5,y,4,5,digits_display_dat[val]);
		n-=val*pow10[i];
		}
	}
#else
void display_number(uint x,uint y,uint n,uint digits,fill_type_t fill_type)
{   register uint i,val;
	static uint pow10[]={1,10,100,1000,10000};

	for (i=0;i < digits && (n || !i || fill_type != NO_FILL);i++) {
		val=(n/pow10[i])%10;
		display_rectangle(x+(digits-i-1)*5,y,4,5,digits_display_dat
						[(n || !i || fill_type == ZERO_FILL)?val:BLANK]);
		n-=val*pow10[i];
		}
	}
#endif

uint get_pixel(uint x,uint y)
{
	if (Vga)
		return VGA_SCREEN[x+320*y];
	  else
		return gete_pixel(x,y);
	}

void put_pixel(uint x,uint y,uint col)
{
	if (Vga)
		VGA_SCREEN[x+320*y]=col;
	  else
		pute_pixel(x,y,col);
	}

void fill_dist_division(uint nr)
{   register uint x,y;
	uint cur_col;

	x=DIST_DISPLAY_X+nr;
	y=DIST_DISPLAY_Y;
	cur_col=get_pixel(x,y);
	while (get_pixel(x,y) == cur_col)
		y--;
	while (get_pixel(x,++y) == cur_col)
		put_pixel(x,y,Vga?DASHBOARD_COLOR+4:6);
	}

void exchange_colors(uint x,uint y,uint x_len,uint y_len,uint col1,uint col2)
{   register uint i,j;
	uint c;

	for (i=x;i < x+x_len;i++)
		for (j=y;j < y+y_len;j++) {
			c=get_pixel(i,j);
			if (c == col1)
				put_pixel(i,j,col2);
			  else
				if (c == col2)
					put_pixel(i,j,col1);
			}
	}

#if COIN_VER
void display_credits(void)
{   ulong lives_left,time_left;

	if (cfg.Play_Mode == TIME) {
		if (Time_Used > Total_Time)
			time_left=0;
		  else
			time_left=(Total_Time-Time_Used)/(36*Time_Step/TIME_STEP_DIV);
		if (control_device == DEMO)
			time_left=0;
		if (time_left > 100*60-1)
			time_left=100*60-1;
		display_number(203,156,time_left/60,2,ZERO_FILL);
		display_rectangle(213,156,4,5,digits_display_dat[COLON]);
		display_number(218,156,time_left%60,2,ZERO_FILL);
		}
	  else {
		lives_left=Total_Lives-Lives_Used;
		if (control_device == DEMO)
			lives_left=0;
		display_number(213,156,(lives_left<999)?lives_left:999,3,BLANK_FILL);
		}
	}
#endif

void display_controls(void)
{   register uint i,fuelout_blink_on;
	uint speed,oxy_disp,fuel_disp,distance;

	fuelout_blink_on=(Time%FUELOUT_BLINK_PERIOD > FUELOUT_BLINK_PERIOD/2);

	// display speed

	speed=(uint)((vx-vx_adjust)/(MAX_SPEED/SPEED_DIVISIONS));
	if (speed > SPEED_DIVISIONS)
		speed=SPEED_DIVISIONS;
	for (i=min(speed,e_speed);i < max(speed,e_speed);i++)
		fill_segment_division(speed_display_dat+speed_display_offset[i],
				(speed>e_speed));
	e_speed=speed;

	// display oxy

	oxy_disp=(oxy+MAX_OXY/OXY_DIVISIONS-1)/(MAX_OXY/OXY_DIVISIONS);
	if (oxy_disp > OXY_DIVISIONS)
		oxy_disp=OXY_DIVISIONS;
	for (i=min(oxy_disp,e_oxy_disp);i < max(oxy_disp,e_oxy_disp);i++)
		fill_segment_division(oxy_display_dat+oxy_display_offset[i],
				(oxy_disp>e_oxy_disp));
	e_oxy_disp=oxy_disp;
	if (crash_type == OXY_OUT && fuelout_blink_on != e_fuelout_blink_on) {
		exchange_colors(160,161,7,7,Vga?DASHBOARD_COLOR+7:15,
									Vga?DASHBOARD_COLOR+8:4);
		if (fuelout_blink_on)
			gen_sound_fx(FUELOUT_SFX);
		}

	// display fuel

	fuel_disp=(fuel+MAX_FUEL/FUEL_DIVISIONS-1)/(MAX_FUEL/FUEL_DIVISIONS);
	if (fuel_disp > FUEL_DIVISIONS)
		fuel_disp=FUEL_DIVISIONS;
	for (i=min(fuel_disp,e_fuel_disp);i < max(fuel_disp,e_fuel_disp);i++)
		fill_segment_division(fuel_display_dat+fuel_display_offset[i],
				(fuel_disp>e_fuel_disp));
	e_fuel_disp=fuel_disp;
	if (crash_type == FUEL_OUT && fuelout_blink_on != e_fuelout_blink_on) {
		exchange_colors(155,169,16,5,Vga?DASHBOARD_COLOR+7:15,
									 Vga?DASHBOARD_COLOR+8:4);
		if (fuelout_blink_on)
			gen_sound_fx(FUELOUT_SFX);
		}

	// display distance

	distance=(uint)((x-BEG_X)/((road_len*65536L-BEG_X)/(DIST_DIVISIONS+1)));
	if (distance > DIST_DIVISIONS)
		distance=DIST_DIVISIONS;
	for (i=e_distance;i < distance;i++)
		fill_dist_division(i);
	e_distance=distance;

#if COIN_VER
	display_credits();
#else
		if (e_adjusting != current_jump_adjusted)
		display_rectangle(203,156,26,5,
								adjust_display_dat[current_jump_adjusted]);
#endif
	e_adjusting=current_jump_adjusted;

	e_fuelout_blink_on=fuelout_blink_on;
	}

uint car_inside_building(uint slab,register uint y_deviation,uint z)
{   register uint relative_z;

	if (y_deviation > SLAB_WIDTH/2+CAR_WIDTH/2)
		return 0;
	relative_z=(z+(CAR_HEIGHT-1)*128-GROUND)/128;
	switch (slab&TYPE_MASK) {
		case WALL       :return (z < ROOF);
		case DOUBLE_WALL:return (z < DOUBLE_ROOF);
		case ARCH       :return (z < ROOF &&
							relative_z >= max_tunnel_z[y_deviation]);
		case DOUBLE_ARCH:return (z < DOUBLE_ROOF &&
							relative_z >= max_tunnel_z[y_deviation]);
		case TUNNEL     :return (relative_z < min_tunnel_z[y_deviation] &&
							relative_z >= max_tunnel_z[y_deviation]);
		}
	}

uint car_inside_something(ulong x,register uint y,register uint z)
{   uint slab,l_slab,r_slab;
	uint a_deviation,b_offset;

	r_slab=get_slab(x,y+CAR_WIDTH/2*128);
	l_slab=get_slab(x,y-CAR_WIDTH/2*128);

	// inside a slab
	if ((r_slab&SLAB_MASK || l_slab&SLAB_MASK) &&
				z < GROUND && z+(CAR_HEIGHT-1)*128 > GROUND-SLAB_HEIGHT*128)
		return 1;

	if (z+CAR_HEIGHT*128 > GROUND && (l_slab&TYPE_MASK || r_slab&TYPE_MASK)) {
		slab=get_slab(x,y);
		a_deviation=(SLAB_WIDTH/2)-(y/128-LEFT_BORDER+SLAB_WIDTH)%SLAB_WIDTH;
		b_offset=-SLAB_WIDTH*128;
		if (a_deviation > 0x7fff || !a_deviation) {
			a_deviation=1-a_deviation;
			b_offset=-b_offset;
			}
		if (car_inside_building(slab,a_deviation,z) ||
				car_inside_building(get_slab(x,y+b_offset),SLAB_WIDTH+1-a_deviation,z))
			return 1;
		}
	return 0;
	}

void change_coordinates(ulong target_x,uint target_y,uint target_z)
{   register uint i;
	register sint step;
	ulong lstep;

	if (x == target_x && y == target_y && z == target_z)
		return;
	for (i=1;i <= COORD_STEPS;i++)
		if (car_inside_something(   x+(slong)((target_x-x)*i)/COORD_STEPS,
									y+(sint)((target_y-y)*i)/COORD_STEPS,
									z+(sint)((target_z-z)*i)/COORD_STEPS
									))
			break;
	x+=(slong)((target_x-x)*(i-1))/COORD_STEPS;
	y+=(sint)((target_y-y)*(i-1))/COORD_STEPS;
	z+=(sint)((target_z-z)*(i-1))/COORD_STEPS;

	for (lstep=4096L;lstep;lstep/=16)
		for (;target_x-x>=lstep && !car_inside_something(x+lstep,y,z);x+=lstep)
			;
	for (step=(target_y > y)?125:-125;step;step/=5)
		for (;abs((sint)(target_y-y))>=abs(step) && !car_inside_something(x,y+step,z);y+=step)
			;
	for (step=(target_z > z)?125:-125;step;step/=5)
		for (;abs((sint)(target_z-z))>=abs(step) && !car_inside_something(x,y,z+step);z+=step)
			;
	}

void process_slab(uint slab)
{
	switch (slab&SLAB_MASK) {
		case FIRE_SLAB  :if (crash_type == NO_CRASH)
							crash_type=EXPLOSION;
						if (!burning_time) {
							burning_time=1;
							gen_sound_fx(EXPLOSION_SFX);
							}
						break;
		case SUPPLIES_SLAB:
						if (crash_type == NO_CRASH) {
							if (fuel<9*(MAX_FUEL/10) || oxy<9*(MAX_OXY/10))
								gen_sound_fx(SUPPLIES_SFX);
							fuel=MAX_FUEL;
							oxy=MAX_OXY;
							}
						break;
		case BRAKE_SLAB:if (!burning_time)
							vx-=SLAB_SLOWDOWN;
						break;
		case SPEED_SLAB:if (!burning_time)
							vx+=SLAB_SPEEDUP;
						break;
		}
	bound(vx,0,MAX_SPEED);
	}

uint slab_bad(ulong x,uint y)
{   register uint slab,slab_type;

	slab=get_slab(x,y);
	slab_type=slab&TYPE_MASK;
	if (slab_type)
		if (slab_type == TUNNEL)
			return 0;
		  else
			slab>>=4;
	slab&=SLAB_MASK;
	if ((!slab && !slab_type) || slab == FIRE_SLAB)
		return 1;
	  else
		return 0;
	}

uint simulate_jump(ulong x,register uint y,register uint z,slong vx,sint ay,sint vz)
{   uint e_y;
	ulong e_x;                          // returns 1 if jump successful

	do {
		e_y=y;
		e_x=x;
		vz+=z_acc;
		x+=vx;
		y+=(uint)((vx+STANDING_VX)*ay/(65536L/128))+sink_vy;
		if (y < LEFT_BORDER*128 || y > (LEFT_BORDER+SLABS*SLAB_WIDTH)*128)
			return 0;
		z+=vz;
		vx+=ver_control_status*SPEED_ACC;
		bound(vx,0,MAX_SPEED);
		} while (z > GROUND);
	if (slab_bad(e_x,e_y) || slab_bad(x,y))
		return 0;
	  else
		return 1;
	}

void adjust_jump(void)
{   slong orig_vx;
	register sint orig_ay,i;

	if (simulate_jump(x,y,z,vx,ay,vz))
		return;
	orig_vx=vx;
	orig_ay=ay;
	for (i=1;i <= MAX_JUMP_ADJUST;i++) {
		if (simulate_jump(x,y,z,vx,ay=orig_ay+(orig_ay*i)/10,vz))
			break;
		if (simulate_jump(x,y,z,vx,ay=orig_ay-(orig_ay*i)/10,vz))
			break;
		ay=orig_ay;

		vx=orig_vx+(orig_vx*i)/10;
		if (vx < MAX_SPEED)
			if (simulate_jump(x,y,z,vx,ay,vz))
				break;
		if (simulate_jump(x,y,z,vx=orig_vx-(orig_vx*i)/10,ay,vz))
			break;
		vx=orig_vx;
		}
	vx_adjust=vx-orig_vx;

	if (i <= MAX_JUMP_ADJUST)
		current_jump_adjusted=1;
	}

#if COIN_VER
void update_credits(void)
{   ulong additional_money;     // 0..80*65536

	additional_money=(ulong)cfg.Token_Value*Coins - cfg.First_Credit;

	Total_Lives=Extra_Lives+cfg.First_Lives+
				((ulong)cfg.Next_Lives*additional_money)/cfg.Next_Credit;

	Total_Time=((cfg.Credit_Time * Time_Step * 3)/TIME_STEP_DIV) *
			((36*60UL/3) + ((36*60UL/3)*additional_money)/cfg.Next_Credit);
	}
#endif

uint game_body(void)
{   uint computed_time,e_Game_Time;
	uint jump_adjusted,jumping,jump_z,on_ground,slippery,sticky,hole,slab,i;
	uint sink_distance;
	uint target_y,target_z;
	ulong target_x;
	sint sink_direction;

	/*!!!
	bpc - on_ground
	bp10 - sticky
	bpe - slippery
	bp6,bp8 - jumping,jump_adjusted
	bp2 - computed_time
	bp4 - e_Time
	bp12 - hole
	bp26/24 - cur_game_score
	*/

#if !COIN_VER
	if (control_device == MOUSE)
		set_mouse(160,100);
#else
	ulong cur_game_score;

	init_controls(0);

	cur_game_score=0;
	game_over=0;
#endif

	last_demo_controls=0;

	z_acc=-(sint)(JUMP_HEIGHT*128*(ulong)gravity/(JUMP_TIME*JUMP_TIME));

	x=BEG_X;
	y=CENTER;
	z=GROUND;
	vx=vz=ay=sink_vy=0;

	fuel=MAX_FUEL;
	oxy=MAX_OXY;

	crash_type=NO_CRASH;
	crash_time=0;
	burning_time=0;

	on_ground=1;
	slippery=sticky=0;
	vx_adjust=jumping=jump_adjusted=current_jump_adjusted=0;
	show_level_timer=computed_time=Game_Time=0;
	sound_fx_time=0;
	redraw_all_screen=0;
	while (1) {
		if (Game_Time < computed_time)
			computed_time=Game_Time=0;
		e_Game_Time=Game_Time;


#if !COIN_VER
		if (PAUSE_KEY) {
			while (PAUSE_KEY)
				;
			while (!ANY_KEY)
				;
			if (ESC_KEY)
				return ABORT;
			while (ANY_KEY)
				;
			Game_Time=e_Game_Time;
			}
		if (ESC_KEY)
			return ABORT;

#else

		if (BREAK)
			return ABORT;

		if (MOUSE_KEY && control_device != DEMO) {
			if (cur_video_page) {
				cur_video_page=0;
				switch_pages();
				}
			if (control_device != MOUSE) {
				text((40-15)/2*8,100,"Tracking Active",DASHBOARD_COLOR+7);
				control_device=MOUSE;
				}
			  else {
				text((40-12)/2*8,100,"Tracking Off",DASHBOARD_COLOR+7);
				control_device=KEYBOARD;
				}
			redraw_all_screen=1;
			for (i=0;i < TRACKING_DELAY;i++) {
				wait_for_time_tick();
				if (BREAK)
					return ABORT;
				}
			Game_Time=e_Game_Time;
			}

		update_credits();
#endif

		if ((!burning_time || burning_time >
					EXPLOSION_IMAGES*CRASH_PHASELEN) &&
					(crash_type == WALL_CRASH || crash_type == EXPLOSION ||
					(crash_type == HOLE && burning_time) ||
					crash_time >= CRASH_TIME)) {

			/************* process play by lives *************/
#if COIN_VER
			if (cfg.Play_Mode == LIVES && control_device != DEMO)
				Lives_Used++;
				if (Lives_Used >= Total_Lives)
					game_over=1;
#endif

			return crash_type;
			}

		display(sticky);
		display_controls();
		while (Game_Time == e_Game_Time)
			;
		switch_pages();

		if (!Vga)
			wait_retrace();

			// get_controls() for non-demo game
			//
			// sets ver_control_status,hor_control_status,jump_control_status

		if (control_device != DEMO)
			if (!show_level_only)
				get_controls();
			  else
				ver_control_status=hor_control_status=jump_control_status=0;

		for (;computed_time < Game_Time;computed_time++) {
			if (control_device == DEMO)
				get_controls();

			if (show_level_only)
				if (show_level_timer++ >= SHOW_LEVEL_TIME &&
											!crash_type && !burning_time) {
					crash_type=EXPLOSION;
					burning_time=1;
					gen_sound_fx(EXPLOSION_SFX);
					}

#if COIN_VER
			cur_game_score+=vx*vx/MAX_SPEED;

			/************* process play by time *************/

			if (cfg.Play_Mode == TIME && control_device != DEMO) {
				update_credits();
				Time_Used++;
				if (Time_Used >= Total_Time && !crash_type && !burning_time) {
					crash_type=EXPLOSION;
					burning_time=1;
					gen_sound_fx(EXPLOSION_SFX);
					game_over=1;
					}
				}
#endif

/*************************** Process current slab ***************************/

			slab=get_slab(x,y);
			hole=!slab;
			if (on_ground) {
				if (z > GROUND)
					if (z == block_roof[slab>>8])
						slab>>=4;
					  else
						slab=0;
				process_slab(slab);
				slippery=((slab&SLAB_MASK) == SLIPPERY_SLAB);
				sticky=((slab&SLAB_MASK) == BRAKE_SLAB);
				}
			  else
				sticky=0;
			if (x >= (road_len*65536L-ROAD_END_LEN) &&
						car_inside_tunnel(x,y,z) && crash_type == NO_CRASH) {

#if COIN_VER
				Score+=cur_game_score/(65536/POINTS_FOR_SLAB);
				Score+=POINTS_FOR_LEVEL_COMPLETION;
#endif
				return display_road_end();
				}

			if (z != target_z)
				if ((!sink_vy || sink_distance >= MIN_BOUNCE_SINK_DIST) &&
									abs(vz) >= MIN_BOUNCE_VZ*gravity/8 &&
									!burning_time) {
					if (crash_type == NO_CRASH && vz < 0 &&
														!sound_fx_playing())
						gen_sound_fx(BOUNCE_SFX);
					vz=-(BOUNCE_FACTOR*vz)/10;
					}
				  else
					vz=0;

/**************************** Change vx, ay, vz *****************************/

			if (crash_type == NO_CRASH) {
				vx+=ver_control_status*SPEED_ACC;
				bound(vx,0,MAX_SPEED);
				if (!slippery)
					if ((!jumping && !hole) ||
						(!ay && vz > 0 && z-jump_z < STEER_ZONE_HEIGHT*128)) {
						ay=NORM_AY*hor_control_status;
						}
				if (!jumping && !hole && jump_control_status &&
													gravity < MAX_GRAVITY) {
					vz=4*JUMP_HEIGHT*128/JUMP_TIME;
					fuel-=JUMP_FUELDEC;
					jumping=1;
					jump_z=z;
					}
				}
			if (adjust_jumps && jumping && !jump_adjusted &&
										z >= GROUND+STEER_ZONE_HEIGHT*128) {
				adjust_jump();                  // evaluates vx_adjust
				jump_adjusted=1;
				}
			if (!burning_time) {
				if (z >= GROUND)
					vz+=z_acc;
				  else
					if (vz > FALLDOWN_VZ)
						vz=FALLDOWN_VZ;
				}
			  else {
				if (vz < 0)
					vz=0;
				if (vz < MAX_EXPLOSION_VZ)
					vz+=EXPLOSION_Z_ACC;
				  else
					vz=MAX_EXPLOSION_VZ;
				}

/***************** Change x, y, z; react to obstacles ***********************/

			target_x=x+vx;
			target_y=y+(uint)((vx+(sticky?0:STANDING_VX))*ay/(65536L/128))+sink_vy;
			target_z=z+vz;
			if ((y < LEFT_BORDER*128 &&
						target_y > LEFT_BORDER*128+SLABS*SLAB_WIDTH*128) ||
						(target_y < LEFT_BORDER*128 &&
						y > LEFT_BORDER*128+SLABS*SLAB_WIDTH*128))
				target_y=y;
			change_coordinates(target_x,target_y,target_z);
			if (x != target_x && y == target_y &&
									car_inside_something(target_x,y,z)) {
				if (!car_inside_something(target_x,y-PUSH_Y,z)) {
					y-=PUSH_Y;
					target_x=x;
					gen_sound_fx(PUSH_SFX);
					}
				  else
					if (!car_inside_something(target_x,y+PUSH_Y,z)) {
						y+=PUSH_Y;
						target_x=x;
						gen_sound_fx(PUSH_SFX);
						}
				}
			if (x != target_x) {
				if (vx >= CRASH_SPEED && !burning_time) {
					burning_time=1;
					gen_sound_fx(EXPLOSION_SFX);
					if (crash_type == NO_CRASH)
						crash_type=WALL_CRASH;
					}
				  else
					if (x > target_x-vx)
						gen_sound_fx(PUSH_SFX);
				vx=0;
				}
			if (y != target_y) {
				ay=0;
				if ((sink_vy>0 && target_y>y) || (sink_vy<0 && target_y<y))
					sink_vy=0;
				vx-=WALL_SLOWDOWN;
				bound(vx,0,MAX_SPEED);
				}
			on_ground=0;
			if (z != target_z) {
				if (vz < 0) {
					jumping=jump_adjusted=current_jump_adjusted=0;
					on_ground=1;
					vx-=vx_adjust;
					bound(vx,0,MAX_SPEED);
					vx_adjust=0;

					sink_direction=0;
					for (i=1;i <= CAR_WIDTH/2;i++)
						if (!car_inside_something(x,y+i*128,z-1)) {
							sink_direction++;
							sink_distance=i;
							break;
							}
					for (i=1;i <= CAR_WIDTH/2;i++)
						if (!car_inside_something(x,y-i*128,z-1)) {
							sink_direction--;
							sink_distance=i;
							break;
							}
					if (sink_direction)
						sink_vy+=sink_direction*SINK_ACC;
					  else
						sink_vy=0;
					}
				}
			if (z > 0x7fff)
				z=0;

/******************* Decrement oxy and fuel *********************************/

			if (crash_type == NO_CRASH) {
				oxy-=MAX_OXY/(oxy_time*36);         // decrement oxy
				if (oxy > MAX_OXY)
					oxy=0;                          // decrement fuel
				fuel-=(uint)((MAX_FUEL/fuel_distance)*vx/65536L);
				if (fuel > MAX_FUEL)
					fuel=0;
				}

			if (crash_type == NO_CRASH) {
				if (z < GROUND)
					crash_type=HOLE;
				if (!fuel)
					crash_type=FUEL_OUT;
				if (!oxy)
					crash_type=OXY_OUT;
				}
			  else
				crash_time++;
			if (burning_time)
				burning_time++;
			}
		}
	}

void copy_ega_to_ega(uint dest,uint src)
{
	_asm {
		push    ds
		mov     dx,0x3ce
		mov     ax,5
		out     dx,ax
		mov     ax,0f01h
		out     dx,ax
		mov     ax,3
		out     dx,ax
		mov     ax,8
		out     dx,ax
		mov     ds,src
		mov     es,dest
		xor     si,si
		xor     di,di
		mov     cx,320*200/8
		rep     movsb
		pop     ds
		}
	}

#if COIN_VER

void disp_score(void)	// lives_to_grant must be already set
{	uchar s[20];

	if (control_device != DEMO) {

		text(80,100,"Current Score: ",DASHBOARD_COLOR+7);
		text(200,100,ultos(s,Score),DASHBOARD_COLOR+7);

		if (cfg.Play_Mode == LIVES && lives_to_grant)
			text(80,120,"Extra Life Granted!",DASHBOARD_COLOR+7);
		}
	}

void game_new_game(void)
{
	Lives_Used=Time_Used=Extra_Lives=Score=0;
	}

#endif

uint game(uint the_end)
{   register uint ret_val,h;
	uchar far *background_ptr;
	extern uchar Tmpheap[];

	_asm {
		mov     ax,offset Tmpheap
		add     ax,15
		shr     ax,4
		mov     bx,ds
		add     ax,bx
		mov     tmpheap_seg,ax
		}

#if !COIN_VER
	init_keyboard_interrupt();
#endif

	e_speed=e_oxy_disp=e_fuel_disp=e_distance=e_fuelout_blink_on=0;
	e_adjusting=0xffff;
	cur_video_page=0;

	if (Vga) {
		FP_SEG(background_ptr)=Background_Seg;
		FP_OFF(background_ptr)=0;
		f_memcpy(VGA_SCREEN+320*DASHBOARD_Y,background_ptr+320*DASHBOARD_Y,
													320*(200-DASHBOARD_Y));
		}
	  else {
		copy_ega_to_ega(0xa000,Background_Seg);
		copy_ega_to_ega(0xa200,Background_Seg);
		}

#if !COIN_VER
	display_number(96,156,(gravity-4+1)*100,4);
#else
	update_credits();
	display_credits();
	display_number(96,156,(gravity-4+1)*100,4,NO_FILL);
#endif

	video(  CENTER/128,
			(uint)(BEG_X/(65536L/SLAB_STEP)),
			GROUND/128,
			Cars[EXPLOSION_IMAGES+3*(turn_car(CENTER)*3+jump_car(0,GROUND))],
			1,
			0,
			Vga?vga_buf_seg:(0xa000+(!cur_video_page)*0x200));
	fade(game_palette,1,36);
	ret_val=game_body();
	if (cur_video_page) {
		cur_video_page=0;
		switch_pages();
		}

		// grant additional lives

#if COIN_VER
	lives_to_grant=Score/(cfg.Free_Life_Points*FREE_LIFE_POINTS_STEP)-
															Extra_Lives;
	Extra_Lives+=lives_to_grant;

	if (game_over) {
		ega_init();
		text(124,80,"Game Over",DASHBOARD_COLOR+7);
		disp_score();
		delay(36*2);
		ret_val=GAME_OVER;
		}
#endif

	if (ret_val == NO_CRASH) {
		ega_init();
		if (the_end)
			text(160-(7*8/2),80,
#if !GERMAN_VERSION
#if FRENCH_VERSION
								"Fin"
#else
								"The End"
#endif
#else
								"ENDE"
#endif
								,DASHBOARD_COLOR+7);
		  else
			text(160-(14*8/2),80,
#if !GERMAN_VERSION
#if FRENCH_VERSION
								"Route terminee"
#else
								"Road Completed"
#endif
#else
								"Straáe beendet"
#endif
								,DASHBOARD_COLOR+7);
#if COIN_VER
		disp_score();
#endif
		delay(36*3/4);
		}
	fade(game_palette,0,36);

#if !COIN_VER
	deinit_keyboard_interrupt();
#endif

#if RECORD_DEMO
	h=xcreate("demo.rec",0x20);
	xwrite(h,demo_controls,sizeof(demo_controls));
	xclose(h);
#endif

	return ret_val;
	}
