#include <def.h>
#include <dos.h>
#include <str.h>

extern uchar *insptr;

typedef struct {
	uchar   ksl,multi,feed_back,attack,sustain_lev,sustain;
	uchar   decay,release,output,tremolo,vibrato,ksr;
} adlop_t;

struct {
	uchar   perc,perc_voice;
	adlop_t op1;
	uchar   fm;
	adlop_t op2;
	uchar   undefined;
	uchar   wave_form1,wave_form2;
} adl_ins;

struct {
	uchar   sign[8];
	uint    instruments;
	uint    total_room;
	ulong   name_offset;
	ulong   data_offset;
} bnk_hdr;

struct {
	uint    data_index;
	uchar   used;
	uchar   name[9];
} bnk_name;

typedef struct {
	uchar Mult:4;
	uchar KSR:1;
	uchar Sustainon:1;
	uchar Vibrato:1;
	uchar Tremolo:1;

	uchar Outlevel:6;
	uchar KSL:1;

	uchar Decay:4;
	uchar Attack:4;

	uchar Release:4;
	uchar Sustain:4;

	uchar Waveform:2;
	uchar tmp:6;
} op_t;

struct {
	op_t op1,op2;
	uchar Synth:1;
	uchar Feedback:3;
	uchar tmp:4;
	uchar tmp1[5];
} ins;

void convert_ins(){
	ins.op1.Mult=adl_ins.op1.multi;
	ins.op1.KSR=adl_ins.op1.ksr;
	ins.op1.Sustainon=adl_ins.op1.sustain;
	ins.op1.Vibrato=adl_ins.op1.vibrato;
	ins.op1.Tremolo=adl_ins.op1.tremolo;
	ins.op1.Outlevel=adl_ins.op1.output;
	ins.op1.KSL=adl_ins.op1.ksl;
	ins.op1.Decay=adl_ins.op1.decay;
	ins.op1.Attack=adl_ins.op1.attack;
	ins.op1.Release=adl_ins.op1.release;
	ins.op1.Sustain=adl_ins.op1.sustain_lev;
	ins.op1.Waveform=adl_ins.wave_form1;
	ins.op1.tmp=0;

	ins.op2.Mult=adl_ins.op2.multi;
	ins.op2.KSR=adl_ins.op2.ksr;
	ins.op2.Sustainon=adl_ins.op2.sustain;
	ins.op2.Vibrato=adl_ins.op2.vibrato;
	ins.op2.Tremolo=adl_ins.op2.tremolo;
	ins.op2.Outlevel=adl_ins.op2.output;
	ins.op2.KSL=adl_ins.op2.ksl;
	ins.op2.Decay=adl_ins.op2.decay;
	ins.op2.Attack=adl_ins.op2.attack;
	ins.op2.Release=adl_ins.op2.release;
	ins.op2.Sustain=adl_ins.op2.sustain_lev;
	ins.op2.Waveform=adl_ins.wave_form2;
	ins.op2.tmp=0;

	ins.Synth=!adl_ins.fm;
	ins.Feedback=adl_ins.op1.feed_back;
	ins.tmp=0;
}

uint save_adl_ins(uint f,uchar *name){
uint h,i;
	strupr(name);
	h=xopenr("rol.bnk");
	xread(h,&bnk_hdr,sizeof(bnk_hdr));
	xseek(h,bnk_hdr.name_offset,0);
	for(i=0;i<bnk_hdr.instruments;i++){
		xread(h,&bnk_name,sizeof(bnk_name));
		if (bnk_name.used)
			if (!strcmp(name,bnk_name.name))
				break;
		}
	if (i == bnk_hdr.instruments)
		sys_err(0x80);
	xseek(h,bnk_name.data_index*sizeof(adl_ins)+bnk_hdr.data_offset,0);
	xread(h,&adl_ins,sizeof(adl_ins));
	xclose(h);

	convert_ins();
	memcpy(insptr,&ins,16);
	insptr+=16;
	xwrite(f,&ins,sizeof(ins));
	return adl_ins.perc?adl_ins.perc_voice:0;
}
