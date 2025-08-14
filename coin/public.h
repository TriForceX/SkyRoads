#define STAGE_EDITOR        0
#define DEMO_VERSION        0
#define COIN_VER            1

#define MAX_SONGS           10

#define BREAK               (Run_Setup || (Coins && In_Intro))

#define ROAD_FILE_ID        ('R'+((ulong)'O'<<8)+((ulong)'A'<<16)+((ulong)'D'<<24))
#define MAX_ROADS           100
#define MAX_STAGE_LEN       500
#define STAGE_COLORS        72

#define CAR_COLOR           72
#define DASHBOARD_COLOR     92
#define BACKGROUND_COLOR    142
#define DASHBOARD_Y         138

#define SPEED_DIVISIONS     34
#define OXY_DIVISIONS       10
#define FUEL_DIVISIONS      10

#define WORLDS              10

#define SMP_LEN             32100

enum game_result    {NO_CRASH=0,WALL_CRASH,EXPLOSION,HOLE,FUEL_OUT,OXY_OUT,
					TUNNEL_MISSED,ABORT,GAME_OVER};
enum control_devices {KEYBOARD=0,JOYSTICK,MOUSE,DEMO};

typedef uchar car_t[24*30];

typedef struct {
	ulong id;
	uint roads;
	uint offset[MAX_ROADS];
} roadfile_hdr_t;

typedef struct {
	uchar ver:2;
	uchar hor:2;
	uchar jump:1;
} demo_controls_t[6398];

typedef struct {
	//uchar far *ptr;
	uint  seg,begcol,colors;
} pal_t,*pal_ptr;

typedef struct {
	//uchar far *ptr;
	uint  seg,addr,lines,len;
} pic_t,*pic_ptr;

typedef struct {
	uint Game_Speed,First_Credit,Next_Credit,Token_Value;
	uint Play_Mode,First_Lives,Next_Lives,Free_Life_Points,Credit_Time;
} cfg_t;

extern cfg_t cfg;

extern uint road_len;       // slabs
extern uint gravity;        // 4..20   norm=8 20=no jump
extern uint oxy_time;       // 1..800  norm=42      seconds
extern uint fuel_distance;  // 1..1000 norm=200     slabs
extern uint control_device,adjust_jumps;
extern ulong Score;
extern demo_controls_t demo_controls;
extern car_t far *Cars;
extern uint speed_display_offset[SPEED_DIVISIONS];
extern uchar far *speed_display_dat;
extern uint oxy_display_offset[OXY_DIVISIONS];
extern uchar far *oxy_display_dat;
extern uint fuel_display_offset[FUEL_DIVISIONS];
extern uchar far *fuel_display_dat;
extern uint Road_Dat[MAX_STAGE_LEN][7];
extern uint vga_buf_seg,Background_Seg,Vga,Sample_Seg;
extern uint Game_Time,Time,*Sound_FX_Ptr;
extern ulong Time_Step;
extern uchar game_palette[256][3];
extern uchar menu_palette[256][3];

void video(uint x,uint y,uint z,void far *car_ptr,uint car_inside_tunnel,
							uint surface_relative_z,uint video_page_seg);
void disp_image(uint seg,ulong offs,uint xs,uint ys);
void mix_image(uint addr,uint lines);
uint alloc(ulong len);

void play_song(uint songnr);
void sbdma(void far *buf,uint len,uint smprate);

extern uchar far *Fontptr,far *Fontptrl,far *Fontptrh;

extern uint Run_Setup,Coins,In_Intro;
extern long Hiscore;

