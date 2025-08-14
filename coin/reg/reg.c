#include <lib.h>

uchar register_text[80];

uchar buf[4096];

void search_replace(uint h,uchar *key,uint key_len,void *data,uint data_len)
{   ulong offset;
	uint len;
	register uchar *p;

	for (offset=0UL;!SysErr;offset+=sizeof(buf)-key_len-10) {
		xseek(h,offset,0);
		len=xread(h,buf,sizeof(buf));
		if (!len)
			break;
		  else
			SysErr=0;

		for (p=buf;;p++) {
			p=memchr(p,*key,len-(p-buf));
			if (p) {
				if (p-buf < len-key_len && !memcmp(p,key,key_len)) {
					offset+=p-buf;
					goto found;
					}
				}
			  else
				break;
			}
		}

	found:

	if (SysErr) {
		xputs("no key found\n");
		exit(0);
		}

	xseek(h,offset+key_len,0);
	xwrite(h,data,data_len);
	}

void main(uint argc,uchar **argv)
{   uint i,h;

	if (argc != 2) {
		xputs(	"This program is used to set BIOS serial number in SkyRoads\n"
				" coin machine version (in file SKY_COIN.EXE).\n"
				"\n"
				"Usage: REG serial-number-text\n"
				"\n"
				"'REG nocheck' to disable the serial number checking\n"
				);
		return;
		}

	f_memcpy(register_text,0,sizeof(register_text));
	if (strlen(argv[1]) > 80-1)
		argv[1][80-1-1]=0;
	strcpy(register_text,argv[1]);

	h=xopenrw("sky_coin.exe");
	if (SysErr) {
		xputs("can't find file SKY_COIN.EXE!\n");
		return;
		}

	if (!strcmp(argv[1],"nocheck"))
		register_text[0]=0;

	for (i=0;i < sizeof(register_text);i++)
		register_text[i]^=0xaa;

	search_replace(h,"\x37\x22\x21\x13\x40",5,
									register_text,sizeof(register_text));

	if (SysErr)
		xputs("error\n");
	}
