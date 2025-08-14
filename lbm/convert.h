#define STAGE_COLORS        72
#define CAR_COLORS          20
#define DASHBOARD_COLORS    50
#define BACKGROUND_COLORS  114

#define DASH_Y 129
#define FULL_DASH_Y 138

extern uchar palette[256*2][3];
extern uchar remap[256];
extern uint egacol[256],out;
extern uint freq[256];
extern uchar far *Picture;

uchar far *load_lbm(uchar *name,uchar *pal,uint size);
void get_ega_palette();
uint align_colors();
void save_palette(uint nr);
void save_picture(uchar far *ptr,uint begline,uint lines,
				  uint begx,uint len);
uint reduce_colors(uint colors,uint skipcolors,uint notmix);
void convert_to_ega(uint cols,uint notmix);
