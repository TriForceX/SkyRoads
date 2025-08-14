#include <def.h>
#include <str.h>
#include <dos.h>

#define OLD_SX 1

#define PLAY 1

void stop(void);

struct {
	uchar   sign[3];
	uchar   version;        // version of Sound Club required
	uchar   smp_nr;         // number of separate instruments in file
	uchar   bnk_nr;         // number of bank instruments used
	uchar   Patterns;       // number of patterns in file
	uchar   order_len;      // length of pattern sequence
	uint    check_sum;      // checksum of all patterns (pat_check_sum())
	uchar   rep_ord;        // start of loop in pattern sequence
	uchar   g_vol;
	uchar   g_tempo;
	uchar   Ticks;
	uchar   Beats;
} sng_hdr;

typedef struct {
	uchar   note;
	uint    port:6;
	uint    balance:5;
	uint    volume:5;
} note_t;

typedef struct {
	uchar   tempo,chr;
} frame_t;

struct pat_t {
	uchar   name[16];
	uint    tracks;
	uint    len;
	frame_t far *notes;
	struct {
		uchar   ins;
		uchar   reserved;
	} track[32];
} pat[32];

uchar outbuf[20000],*outptr=outbuf;
uchar insbuf[16*20],*insptr=insbuf;

uchar ins_name[64][16];
uint ins_channel[64];

uchar order[200];

uint f;
ulong delay;

uint channel_used[11];
uint channel_ins[11];
uint channel_vol[11];

enum adl_commands   {DELAY=0,PROG_CHANGE,NOTE_ON,NOTE_OFF,VOL_CHANGE,SONG_END,
					LOOP_BEG,TIME_MARK};

void send_raw_cmd(enum adl_commands cmd,uint channel,uint data)
{
#if PLAY
	*outptr=cmd+(channel<<4);
	*(outptr+1)=data;
	outptr+=2;
#endif

	xfputch(f,cmd+(channel<<4));
	xfputch(f,data);
	}

void send_cmd(enum adl_commands cmd,uint channel,uint data)
{   register uint d;

	while (delay) {
		d=(delay > 0xff)?0xff:delay;
		send_raw_cmd(DELAY,0,d);
		delay-=d;
		}
	send_raw_cmd(cmd,channel,data);
	}


void add_silence(note_t n,uchar far *c)
{
	if (n.note == 0xff && *c != 0xff) {
		channel_used[*c]=0;
		send_cmd(NOTE_OFF,*c,0);
		*c=0xff;
		}
	}

void add_note(note_t n,uchar far *c,uint ins)
{   register uint i;

	if (n.note != 0xff) {
		if ((n.note&0x80) && *c == 0xff) {
			if (!ins_channel[ins]) {
				for (i=0;i < 6;i++)
					if (!channel_used[i] && channel_ins[i] == ins)
						break;
				if (i == 6)
					for (i=0;i < 6;i++)
						if (!channel_used[i] && channel_ins[i] == 0xffff)
							break;
				if (i == 6)
					for (i=0;i < 6;i++)
						if (!channel_used[i])
							break;
				if (i == 6) {
					xputs("Too many channels\n");
					exit(1);
					}
				}
			  else
				i=ins_channel[ins];
			if (channel_used[i]) {
				xputs("Two perc instruments\n");
				exit(1);
				}
			*c=i;
			channel_used[i]=1;
			if (channel_ins[i] != ins) {
				channel_ins[i]=ins;
				channel_vol[*c]=30;
				send_cmd(PROG_CHANGE,i,ins);
				}
			}
		if (ins_channel[ins])
#if OLD_SX
			n.volume/=30;
#else
			n.volume/=1;///30;
#endif
		if (channel_vol[*c] != n.volume) {
			channel_vol[*c]=n.volume;
			send_cmd(VOL_CHANGE,*c,n.volume);
			}
		if (n.note&0x80)
			send_cmd(NOTE_ON,*c,n.note&0x7f);
		}
	}

void send_mute(void)
{   uint i;

	for (i=0;i < 11;i++)
		if (channel_used[i]) {
			channel_used[i]=0;
			send_cmd(NOTE_OFF,i,0);
			}
	}

void main(uint argc,uchar *argv[]){
register uint j,k;
volatile uint i,h,tempo;
struct pat_t *p;
frame_t far *n;
uchar s[85];

	h=xopenr(argv[1]);
	xread(h,&sng_hdr,sizeof(sng_hdr));
	for(i=0;i < 25;i++)
		if(!xfgetch(h)) break;
	xread(h,order,sng_hdr.order_len);
	for(i=0;i<sng_hdr.Patterns;i++){
		xread(h,&pat[i],20);
		xread(h,&pat[i].track[0],2*pat[i].tracks);
		MK_FP(pat[i].notes,xalloc((pat[i].tracks*3+2)*pat[i].len));
		f_xread(h,pat[i].notes,(pat[i].tracks*3+2)*pat[i].len);
	}
	for (i=0;i < sng_hdr.smp_nr+sng_hdr.bnk_nr;i++)
		for(j=0;j<16;j++)
			if(!(ins_name[i][j]=xfgetch(h)))
				break;

	strcpy(s,argv[1]);
	if (strchr(s,'.'))
		*strchr(s,'.')=0;
	strcat(s,".adl");
	f=xcreate(s,0x20);

	i=sng_hdr.smp_nr+sng_hdr.bnk_nr;
	xwrite(f,&i,2);
	xseek(f,2L,1);
	for (i=0;i < sng_hdr.smp_nr+sng_hdr.bnk_nr;i++) {
		if (!memcmp(ins_name[i],"FM Cymbal",9))
			strcpy(ins_name[i],"cymbal1");
		if (!memcmp(ins_name[i],"FM Hihat",8))
			strcpy(ins_name[i],"hihat1");
		if (!memcmp(ins_name[i],"FM Snare Drum",13))
			strcpy(ins_name[i],"snare1");
		xputs(ins_name[i]);
		xputch(' ');
		ins_channel[i]=save_adl_ins(f,ins_name[i]);
		xputul(ins_channel[i]);
		xputch('\n');
		if (SysErr) {
			xputs("Error\n");
			exit(1);
			}
		}

	memset(channel_ins,0xff,sizeof(channel_ins));
	memset(channel_vol,0xff,sizeof(channel_ins));
	for (i=0;i < sng_hdr.order_len;i++) {
		if (i == sng_hdr.rep_ord)
			send_cmd(LOOP_BEG,0,0);
		p=&pat[order[i]];
		for (j=0;j < p->tracks;j++)
			p->track[j].reserved=0xff;
		n=p->notes;
		tempo=n->tempo;
		if (n->chr != ' ')
			send_cmd(TIME_MARK,0,n->chr);
		for (j=0;j < p->len;j++) {
			(uchar far *)n+=2;
			for (k=0;k < p->tracks;k++) {
				add_silence(*(note_t far *)n,&p->track[k].reserved);
				(uchar far *)n+=3;
				}
			(uchar far *)n-=3*p->tracks;
			for (k=0;k < p->tracks;k++) {
				add_note(*(note_t far *)n,&p->track[k].reserved,p->track[k].ins);
				(uchar far *)n+=3;
				}
#if !OLD_SX
			delay+=45*(sng_hdr.g_tempo+40)/(320-8*tempo);
#else
			delay+=90*(sng_hdr.g_tempo+10)/(160-4*tempo);
#endif
			}
		send_mute();
		xputch('.');
		}
	send_cmd(SONG_END,0,0);
	i=(uint)xseek(f,0L,2)-4;
	xseek(f,2L,0);
	xwrite(f,&i,2);

#if PLAY
	play(outbuf,insbuf);
	xgetch();
	xstop();
#endif
}
