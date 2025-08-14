#include <math.h>
#include <def.h>
#include <str.h>
#include <io.h>
#include <fcntl.h>
#include <sys\types.h>
#include <sys\stat.h>

#define PHASES              8///
#define ROWS                11
#define VIRTUAL_ROWS        (ROWS+2)
#define COLS                (7/2+1)
#define ELEMENTS            20
#define EDGEPOINT           (ROWS-3)
#define GROUNDY             (yy[(EDGEPOINT-1)*PHASES+1])

#define PI                  (float)3.1415926
#define YMIN                (float)2.0
#define YMAX                (float)126.0
#define W0                  (float)1.0
#define W_                  (float)(46.0*(YMAX-YMIN)/(GROUNDY-YMIN))
#define H_                  (float)(20.0*(YMAX-YMIN)/(GROUNDY-YMIN))
#define D_                  (float)(7.0*(YMAX-YMIN)/(GROUNDY-YMIN))
#define LEN0                (float)1.25
#define ARCHCONST           (float)0.07

#define ROUND(x)            ((uint)(x+.9999))
#define SKIP                {x1=x2=0; return;}
#define LIM(yi,yf)          if (y<ROUND(yi)||y>=ROUND(yf)) SKIP
#define LINE(xi,yi,xf,yf)   ROUND(((xf)-(xi))/((yf)-(yi))*(y-(yi))+xi)


typedef struct  {
		uchar   index;
		uchar   color;
		uint    (*elfunc)();
		} elm_t;


uint    y,x1,x2,Phase,Row,Col,Elm,NoFront;
float   x01,x02,x11,x12,y00,y01,y02,y03,y10,y11,y12,y13;
float   tx0,ty0,tx1,ty1;

uint    Index[VIRTUAL_ROWS*COLS*6];
uchar   ElDat[40000];
float   yy[PHASES*ROWS];
float   W,H,D;
uchar   xlim[(uint)YMAX]={
	0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,
	0,160-71,160-49,160-37,160-27,160-22,160-17,160-12,160-7,160-2,
	160,160,160,160,160,160,160,160,160,160,
	160,160,160,160,160,160,160,160,160,160,
};

int  printf();
void plateroof(void);
void plateside(void);
void platefront(void);
void inside(void);
void wallroof(void);
void wallside(void);
void wallfront(void);
void archfront1(void);
void archfront2(void);
void tunnelroof1(void);
void tunnelroof2(void);
void tunnelroof3(void);
void tunnelroof4(void);
void tunnelroof5(void);
void tunnelroof6(void);
void tunnelfront1(void);
void tunnelfront2(void);
void dwallroof(void);
void dwallside(void);
void dwallfront(void);
void pack_lzss(uint handle,void far *p,uint len,uint len_bits,uint pos_bits1,uint pos_bits2);

elm_t   El[ELEMENTS]={
			1,01,plateroof   ,//0000
			0,31,plateside   ,//0001
			0,16,platefront  ,//0002
			1,65,inside      ,//0100
			1,61,wallroof    ,//0200
			0,63,wallside    ,//0201
			1,62,wallfront   ,//0300
			0,62,archfront1  ,//0301
			0,62,archfront2  ,//0302
			1,68,tunnelroof1 ,//0400
			0,69,tunnelroof2 ,//0401
			0,70,tunnelroof3 ,//0402
			0,71,tunnelroof4 ,//0403
			0,72,tunnelroof5 ,//0404
			0,73,tunnelroof6 ,//0405
			0,66,tunnelfront1,//0406
			0,66,tunnelfront2,//0407
			1,61,dwallroof   ,//0500
			0,63,dwallside   ,//0501
			0,62,dwallfront  ,//0502
			};

float   alpha[COLS]={
			(PI/2-PI/12),
			PI/3,
			PI/4,
			PI/12,
			};


uint smallellips(float xi,float yi,float xf,float yf) {
float   d;

	if (Col == COLS-1)
		xi=-xf;
	d=(xf-xi)*ARCHCONST;
	xi+=d;
	xf-=d;
	d=(yf-yi)*ARCHCONST;
	yi+=2*d;
	if (y < (float)yi)
		return ROUND((xf+xi)/2);
	return ROUND((xf+xi)/2+(xf-xi)/2*pow(1.0-pow((double)(yf-y)/(yf-yi),2.0),.5));
	}

uint ellips(float xi,float yi,float xf,float yf) {

	if (Col == COLS-1)
		xi=-xf;
	if (y < (float)yi)
		return ROUND((xf+xi)/2);
	return ROUND((xf+xi)/2+(xf-xi)/2*pow(1.0-pow((double)(yf-y)/(yf-yi),2.0),.5));
	}

void inityy(void) {
uint    n;

	for (n=0;n < ROWS*PHASES;n++) {
		yy[n]=YMAX-
				(YMAX-YMIN)*(atan(LEN0+EDGEPOINT-((float)(int)(n-1))/PHASES)-atan(LEN0))
				/(atan(LEN0+EDGEPOINT)-atan(LEN0));
		}
	}

void elfunc(void) {

	El[Elm].elfunc();
	if (x1 < xlim[y])
		x1=xlim[y];
	if (x2 > 160)
		x2=160;
	if (x2 < x1)
		x2=x1;
	}

void calcxy(void) {
float xx0,xx1,dif0,dif1;
static float UpperY,LowerY;

	if (Row < ROWS) {
		y02=(!Row) ? YMIN : yy[(Row-1)*PHASES+1+Phase];
		y12=(Row == ROWS-1) ? yy[ROWS*PHASES-1] : yy[Row*PHASES+1+Phase];
		if (y02 < GROUNDY && y12 >= GROUNDY) {
			UpperY=y02;
			LowerY=y12;
			}
		NoFront=0;
		}
	  else {
		y02=(Row==ROWS) ? UpperY : GROUNDY;
		y12=(Row==ROWS) ? GROUNDY : LowerY;
		NoFront=(Row==ROWS && Phase);
		}

	if (Col == COLS-1) {
		xx0=(float)(W0/2);
		xx1=(float)(W/2);
		x01=x11=(float)0;
		x02=(xx1-xx0)*(y02-YMIN)/(YMAX-YMIN)+xx0;
		x12=(xx1-xx0)*(y12-YMIN)/(YMAX-YMIN)+xx0;
		dif0=(x02-x01)*2;
		dif1=(x12-x11)*2;
		}
	  else {
		xx0=(float)((COLS-Col-1.5)*W0);
		xx1=(float)((COLS-Col-1.5)*W);
		x01=(xx1-xx0)*(y02-YMIN)/(YMAX-YMIN)+xx0;
		x11=(xx1-xx0)*(y12-YMIN)/(YMAX-YMIN)+xx0;
		xx0+=W0;
		xx1+=W;
		x02=(xx1-xx0)*(y02-YMIN)/(YMAX-YMIN)+xx0;
		x12=(xx1-xx0)*(y12-YMIN)/(YMAX-YMIN)+xx0;
		dif0=(x02-x01);
		dif1=(x12-x11);
		}
	y00=y02-2*dif0/W*H;
	y01=y02-dif0/W*H;
	y03=y02+dif0/W*D;
	y10=y12-2*dif1/W*H;
	y11=y12-dif1/W*H;
	y13=y12+dif1/W*D;
	if (!ROUND(y13-y12) && (ROUND(y13)-ROUND(y12)))
		y12=(float)ROUND(y13)-(float)0.9999;
	if (y00 < (float)0)
		printf("YMIN Error!\n");
	}

void main(void) {
uint    i,j,h,ylim,ElPtr=0,LastElPtr=0,InPtr=0;

	inityy();
	W=W_;
	H=H_;
	D=D_;

	h=open("trekdat.lzs",O_BINARY | O_WRONLY | O_CREAT | O_TRUNC,S_IREAD | S_IWRITE);
	for (Phase=0;Phase < PHASES;Phase++) {
		for (Row=0;Row < VIRTUAL_ROWS;Row++) {
			printf("\rProcessing: %d of %d",Phase*VIRTUAL_ROWS+Row+1,PHASES*VIRTUAL_ROWS);
			for (Col=0;Col < COLS;Col++) {
				calcxy();
				for (Elm=0;Elm < ELEMENTS;Elm++) {
					if (El[Elm].index)
						Index[InPtr++]=ElPtr+sizeof(Index);
					ylim=ROUND(y13);
					if (y12 > y02)
						for (y=ROUND(y00);y < ylim && y < (uint)YMAX;y++) {
							elfunc();                   //compute x1 , x2
							if (x1-x2)
								break;
							}
					ElDat[ElPtr++]=El[Elm].color;
					*(uint *)&ElDat[ElPtr]=y*320+160;
					ElPtr+=2;
					LastElPtr=ElPtr;
					if (y12 > y02)
						while (y < ylim && y < (uint)YMAX/*&& x2-x1*/) {
							ElDat[ElPtr++]=(uchar)x2;
							ElDat[ElPtr++]=(uchar)(x2-x1);
							ElDat[ElPtr++]=0;
							y++;
							if (x2-x1)
								LastElPtr=ElPtr;
							elfunc();                   //compute x1 , x2
							}
					ElPtr=LastElPtr;
					ElDat[ElPtr++]=0xff;
					}
				}
			}

		for (i=j=0;i < ElPtr;) {
			ElDat[j++]=ElDat[i++];
			ElDat[j++]=ElDat[i++];
			ElDat[j++]=ElDat[i++];
			while((ElDat[j++]=ElDat[i++]) != 0xff) {
				ElDat[j++]=ElDat[i++];
				i++;
				}
			}

		ElPtr+=sizeof(Index);
		write(h,(uchar *)&ElPtr,2);
		ElPtr=j+sizeof(Index);
		write(h,(uchar *)&ElPtr,2);

		f_memcpy(ElDat+sizeof(Index),ElDat,sizeof(ElDat)-sizeof(Index));
		memcpy(ElDat,Index,sizeof(Index));
		pack_lzss(h,ElDat,ElPtr,4,10,13);


		//write(h,(uchar *)Index,sizeof(Index));
		//write(h,(uchar *)ElDat,ElPtr-sizeof(Index));
		ElPtr=InPtr=0;
		}
	close(h);
	}

void roof(float y1,float y2) {

	LIM(y1,y2);
	x1=LINE(x01,y1,x11,y2);
	x2=LINE(x02,y1,x12,y2);
	}

void plateroof(void) {

	roof(y02,y12);
	}

void plateside(void) {

	LIM(y02,y13);
	if (y >= ROUND(y03))
		x1=LINE(x01,y03,x11,y13);
	  else
		x1=ROUND(x01);
	if (y < ROUND(y12))
		x2=LINE(x01,y02,x11,y12);
	  else
		x2=ROUND(x11);
	}

void platefront(void) {

	if (NoFront)
		SKIP;
	LIM(y12,y13);
	x1=ROUND(x11);
	x2=ROUND(x12);
	}

void inside(void) {

	LIM(y11,y12);
	x1=LINE(x02-(x02-x01)*ARCHCONST,y02,x12-(x12-x11)*ARCHCONST,y12);
	if (x1 < smallellips(x12,y11,x11,y12))
		x1=smallellips(x12,y11,x11,y12);
	if (y < ROUND(y02) && x1 < smallellips(x01,y01,x02,y02))
		x1=smallellips(x01,y01,x02,y02);
	x2=smallellips(x11,y11,x12,y12);

	}

void wallroof(void) {

	roof(y01,y11);
	}

void wallside(void) {

	LIM(y01,y12);
	if (y >= ROUND(y02))
		x1=LINE(x01,y02,x11,y12);
	  else
		x1=ROUND(x01);
	if (y < ROUND(y11))
		x2=LINE(x01,y01,x11,y11);
	  else
		x2=ROUND(x11);
	}

void wallfront(void) {

	if (NoFront)
		SKIP;
	LIM(y11,y12);
	x1=ROUND(x11);
	x2=ROUND(x12);
	}

void archfront1(void) {

	if (NoFront)
		SKIP;
	LIM(y11,y12);
	x1=smallellips(x11,y11,x12,y12);
	x2=ROUND(x12);
	}

void archfront2(void) {

	if (NoFront)
		SKIP;
	LIM(y11,y12);
	x1=ROUND(x11);
	x2=smallellips(x12,y11,x11,y12);
	}

void lefttroof(float angle0,float angle1) {
static  float   xi0,xf0,yi0,yf0,xi1,xf1,yi1,yf1;
static  uint    angleadjust=0,lastElm,Skip=0;

	if (Elm != lastElm) {
		lastElm=Elm;
		Skip=0;
		if (angle0 < alpha[Col]) {
			if (angle1 >= alpha[Col])
				angleadjust=1;
			if (angle1 < PI/2-.0001) {
				Skip=1;
				SKIP;
				}
			}
		if (angleadjust) {
			angle0=alpha[Col];
			angleadjust=0;
			}

		xi0=(Col < COLS-1) ? (x01+x02)/2+(x02-x01)/2*(float)cos(angle0) :
							 (x02-x01)*(float)cos(angle0);
		xf0=(Col < COLS-1) ? (x01+x02)/2+(x02-x01)/2*(float)cos(angle1) :
							 (x02-x01)*(float)cos(angle1);
		yi0=y02-(y02-y01)*(float)sin(angle0);
		yf0=y02-(y02-y01)*(float)sin(angle1);
		xi1=(Col < COLS-1) ? (x11+x12)/2+(x12-x11)/2*(float)cos(angle0) :
							 (x12-x11)*(float)cos(angle0);
		xf1=(Col < COLS-1) ? (x11+x12)/2+(x12-x11)/2*(float)cos(angle1) :
							 (x12-x11)*(float)cos(angle1);
		yi1=y12-(y12-y11)*(float)sin(angle0);
		yf1=y12-(y12-y11)*(float)sin(angle1);

		if (angle0 == alpha[Col]) {
			tx0=xi0;
			ty0=yi0;
			tx1=xi1;
			ty1=yi1;
			}
		}

	if (Skip)
		SKIP;

	LIM(yf0,yi1);

	if (y < ROUND(yf1))
		x1=LINE(xf0,yf0,xf1,yf1);
	  else
		x1=ellips(x11,y11,x12,y12);

	if (y < ROUND(yi0))
		x2=ellips(x01,y01,x02,y02);
	  else
		x2=LINE(xi0,yi0,xi1,yi1);
	}

void rightroof(float angle0,float angle1) {
static  float   xi0,xf0,yi0,yf0,xi1,xf1,yi1,yf1;
static  angleadjust=0,lastElm;

	if (Col == COLS-1)
		SKIP;

	if (Elm != lastElm) {
		lastElm=Elm;

		xi0=(x01+x02)/2+(x02-x01)/2*(float)cos(angle0);
		xf0=(x01+x02)/2+(x02-x01)/2*(float)cos(angle1);
		yi0=y02-(y02-y01)*(float)sin(angle0);
		yf0=y02-(y02-y01)*(float)sin(angle1);
		xi1=(x11+x12)/2+(x12-x11)/2*(float)cos(angle0);
		xf1=(x11+x12)/2+(x12-x11)/2*(float)cos(angle1);
		yi1=y12-(y12-y11)*(float)sin(angle0);
		yf1=y12-(y12-y11)*(float)sin(angle1);
		}

	LIM(yi0,yf1);

	if (y < ROUND(yf0))
		x1=ellips(x02,y01,x01,y02);
	  else
		x1=LINE(xf0,yf0,xf1,yf1);

	if (y < ROUND(yi1))
		x2=LINE(xi0,yi0,xi1,yi1);
	  else
		x2=ellips(x12,y11,x11,y12);
	}

void tunnelroof1(void) {

	lefttroof(0,PI/6);
	}

void tunnelroof2(void) {

	lefttroof(PI/6,PI/3);
	}

void tunnelroof3(void) {

	lefttroof(PI/3,PI/2);
	}

void tunnelroof4(void) {

	rightroof(PI/2,PI/2+PI/6);
	}

void tunnelroof5(void) {

	rightroof(PI/2+PI/6,PI/2+PI/3);
	}

void tunnelroof6(void) {

	rightroof(PI/2+PI/3,PI/2+PI/2);
	}

void tunnelfront1(void) {

	if (NoFront)
		SKIP;
	LIM(y11,y12);
	x1=smallellips(x11,y11,x12,y12);
	x2=ellips(x11,y11,x12,y12);
	if (x2 > LINE(tx0,ty0,tx1,ty1))
		x2=LINE(tx0,ty0,tx1,ty1);
	}

void tunnelfront2(void) {

	if (NoFront)
		SKIP;
	LIM(y11,y12);
	x1=ellips(x12,y11,x11,y12);
	x2=smallellips(x12,y11,x11,y12);
	}

void dwallroof(void) {

	roof(y00,y10);
	}

void dwallside(void) {

	LIM(y00,y11);
	if (y >= ROUND(y01))
		x1=LINE(x01,y01,x11,y11);
	  else
		x1=ROUND(x01);
	if (y < ROUND(y10))
		x2=LINE(x01,y00,x11,y10);
	  else
		x2=ROUND(x11);
	}

void dwallfront(void) {

	if (NoFront)
		SKIP;
	LIM(y10,y11);
	x1=ROUND(x11);
	x2=ROUND(x12);
	}

