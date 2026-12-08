
FILELIST
========
NUTCX.HEX		HP41CX OS 
XFUNS3-2D.HEX 	extended function
TIME-2C.HEX 	phineas timer module
XFUNS5-2D.HEX	extendet time function
PRINTER.HEX             HP 82143A printer, always loaded on ROM page 6

PRINTER.HEX was extracted from ncd/41c/82143a.mod in Nonpareil:
https://github.com/brouhaha/nonpareil
Source revision: c347bc1ab20170c253512042f7aac0d952f304ea
The module metadata states copyright "public domain", license "public domain".
The printer character generator is in NewT/PrinterFont.h, copyright Eric Smith,
GPL version 2. Program text tables are adapted from LIFUTILS (Leo Duran,
A. R. Duell), GPL version 2 or later:
https://github.com/bug400/lifutils
RAW memory linking follows V41 HP41File.cpp (Warren Furlow / Leo Duran):
https://www.hpcalc.org/details/3696

ROMFILES Format	<blank separeted>
=================================
bank offset opcode [optional comment] LF

INSTALL:
========
cat NUTCX.HEX XFUNS3-2D.HEX TIME-2C.HEX XFUNS5-2D.HEX > ~/.qtnewt_rom

Remark:
If your executable name is not qtnewt than you 
have to use "~/.<name>_rom" as output file-name

