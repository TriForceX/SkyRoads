files in this archive are:

	read_me.txt	- this file

	sky_coin.exe	\
	setup.mnu	-- update files. just copy them over the old files
	skyroads.set	/	with the same names. keep in mind that the
				other files that were in the original release
				are still neccessary to run the game, it's
				just that we didn't see any reason to include
				them in the update, as we didn't make any
				changes to them.

	reg.exe		- utility to set up the bios serial number checking.
			the release that you will have after copying the
			update files doesn't check any serial number.
			type REG without any parameters to get help on
			its usage.
----------------------------------------------------------------------------
update details:

	the overall game speed: can be changed from 2 times slower to 2 times
faster than normal. the 'Game Speed' setting in setup menu has values
0..10, with 0 being the slowest and 10 being the fastest. 5 is the normal
speed. most of the game and animation follows the speed setting.

	free life every x points: can be changed from 1000 to 20 000.
currently the option can not be turned off, it can only be set to maximum
value which results in 2 free lives in the whole game.
	free lives are granted upon completion of each road (if you have
enough points, of course). when this happens, the text 'Extra Life Granted!'
is displayed below the usual 'Road Completed' etc. texts.

	mouse control: the mode can be changed in the game by pressing the
'N' key. this toggles between keyboard and mouse control. the text
'Tracking Active' (or 'Tracking Off') is also displayed, and the game will
continue.

	bios serial number checking: there are some problems regarding this
feature. first of all, the serial number is not encoded in some standard
place in system bios. so the game merely searches the whole bios for
the serial number. this is ok in 99% of cases. however, there is actually
no guarantee that the serial number will be at all in the bios as plain
text. it is possible that some bios makers encode the serial number in
some proprietary way, so that the game will not find it and will give
a false alarm. another danger to this checking scheme are 386 memory
managers, such as qemm386. these may hide some parts of the system rom
so that the game will not find the serial number as in the previous example.
it is known that emm386, the memory manager that comes with dos, does not
do this, but qemm386 does it, especially in its stealth mode. if the
game has to be run with such a computer setup, then you must either
disable this feature of the memory manager or install the game without
serial number checking.
	if the serial number is incorrect, the game will run 15 times
faster than normal, so it's impossible to play :)

	if there are any technical problems regarding the update or the
exact way we implemented these changes, the fastest way to solve the
problem is to contact me by email (ahti@win.goodwin.ee) or Jaan Tallinn
by fax. the fax number is (372) 2 427 372.

					ahti heinla
					programmer
					bluemoon software inc.
