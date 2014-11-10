#include"NewTCore.h"
#include <string>
#include <sstream>

namespace NEWT {

using namespace std;

string NewT::disassemble(address_t&pc)
{
	stringstream os;
	opcode opc = rom(pc++);

	switch(opc.set())
	{
	case 0:
		switch(opc.col())
		{
		case 0:
			switch (opc.row())
			{
			case 0: os << "NOP"; 	break; //NOP
			case 1: os << "WROM"; 	break; //WROM
			case 4: os << "ENROM 1"; break; //ENROM1
			case 5: os << "ENROM 3"; break; //ENROM3
			case 6: os << "ENROM 2"; break; //ENROM2
			case 7: os << "ENROM 4"; break; //ENROM4
			case 2:
			case 3:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15: os << "???"; break; //
			}
			break;
		case 1:
		{
			if(7 != (opc.row() & 7)) 	// OPC_dddd_0001_00:
				 os << "SD[" << dec << setw(2) << (int) opc.row() << "] = 0"; //SD=0
			else if(!(opc.row() & 8)) 	//OPC_0111_0001_00:
				 os << "???";
			else 					// OPC_1111_0001_00:
				 os << "CLRST"; //CLRST
		}
			break;
		case 2:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0010_00:
				os << "SD[" << dec << setw(2) << (int) opc.row() << "] = 1"; //SD=1
			else if(!(opc.row() & 8))	// OPC_0111_0010_00:
				os << "???";
			else					// OPC_1111_0010_00:
				os << "RSTKB"; //RSTKB
		}
			break;
		case 3:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0011_00
				os << "?SD[" << dec << setw(2) << (int)opc.row() << "] == 1";//?SD=1
			else if(!(opc.row() & 8))	// OPC_0111_0011_00
				os << "???";
			else					// OPC_1111_0011_00
				os << "?CHKKB";//CHKKB
		}
			break;
		case 4:
		{
			// OPC_nnnn_0100_00:
			os << "LC " << dec << setw(2) << (int)opc.row(); //LC
		}
			break;
		case 5:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0101_00:
				os << "?PT == " << dec << (int)opc.row();//?PT=D
			else if(!(opc.row() & 8))// OPC_0111_0101_00:
				os << "???";
			else// OPC_1111_0101_00:
				os << "DECPT";//DECPT
		}
			break;
		case 6:
			switch (opc.row())
			{
			case 0: /* OPC_0000_0110_00 */
			case 4: /* OPC_0100_0110_00 */
			case 8: /* OPC_1000_0110_00 */
			case 12:/* OPC_1100_0110_00 */ os <<  "???"; break;

			case 1: /* OPC_0001_0110_00 */ os <<  "G = C"; break; //G=C
			case 2: /* OPC_0010_0110_00 */ os <<  "C = G"; break; //C=G
			case 3: /* OPC_0011_0110_00 */ os <<  "CGEX"; break; //CGEX
			case 5: /* OPC_0101_0110_00 */ os <<  "M = C"; break; //M=C
			case 6: /* OPC_0110_0110_00 */ os <<  "C = M"; break; //C=M
			case 7: /* OPC_0111_0110_00 */ os <<  "CMEX"; break; //CMEX
			case 9: /* OPC_1001_0110_00 */ os <<  "F = SB"; break; //F=SB
			case 10:/* OPC_1010_0110_00 */ os <<  "SB = F"; break; //SB=F
			case 11:/* OPC_1011_0110_00 */ os <<  "FEXSB"; break; //FEXSB
			case 13:/* OPC_1101_0110_00 */ os <<  "ST = C"; break; //ST=C
			case 14:/* OPC_1110_0110_00 */ os <<  "C = ST"; break; //C=ST
			case 15:/* OPC_1111_0110_00 */ os <<  "CSTEX"; break; //CSTEX
			}
			break;
		case 7:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0111_00:
				os <<  "PT = " << dec << (int)opc.row(); //PT=D
			else if(!(opc.row() & 8))	// OPC_0111_0111_00:
				os <<  "???";
			else					// OPC_1111_0111_00:
				os <<  "INCPT"; //INCPT
		}
			break;
		case 8:
			switch(opc.row())
			{
			case 0: /*OPC_0000_1000_00 */ os << "SPOPND"; break; //SPOPND
			case 1: /*OPC_0001_1000_00 */ os << "POWOFF" << rom(pc++); break; //POWOFF
			case 2: /*OPC_0010_1000_00 */ os << "SELP"; break; //SELP
			case 3: /*OPC_0011_1000_00 */ os << "SELQ"; break; //SELQ
			case 4: /*OPC_0100_1000_00 */ os << "?P == Q"; break; //?P=Q
			case 5: /*OPC_0101_1000_00 */ os << "?LLD"; break; //?LLD
			case 6: /*OPC_0110_1000_00 */ os << "CLRABC"; break; //CLRABC
			case 7: /*OPC_0111_1000_00 */ os << "GOTOC"; break; //GOTOC
			case 8: /*OPC_1000_1000_00 */ os << "C = KEYS"; break; //C=KEYS
			case 9: /*OPC_1001_1000_00 */ os << "SETHEX"; break; //SETHEX
			case 10: /*OPC_1010_1000_00 */ os << "SETDEC"; break; //SETDEC
			case 11: /*OPC_1011_1000_00 */ os << "DISOFF"; break; //DISOFF
			case 12: /*OPC_1100_1000_00 */ os << "DISTOG"; break; //DISTOG
			case 13: /*OPC_1101_1000_00 */ os << "RTNC"; break; //RTNC
			case 14: /*OPC_1110_1000_00 */ os << "RTNNC"; break; //RTNNC
			case 15: /*OPC_1111_1000_00 */ os << "RTN"; break; //RTN
			}
			break;
		case 9:
		{
			// OPC_nnnn_1001_00:
			os << "SELPF " << dec << (int)opc.row(); //SELPF
		}
			break;
		case 10:
		{
			// OPC_nnnn_1010_00:
			os << "REG[" << dec << (int)opc.row() << "] =C"; //REGN=C
		}
			break;
		case 11:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_1011_00:
				os << "?F[" << dec << (int)opc.row() << "] == 1";  //?Fd=1
			else 					// OPC_0111_1011_00: OPC_1111_1011_00:
				os << "???";
		}
			break;
		case 12:
			switch (opc.row())
			{
			case 0: /*OPC_0000_1100_00 */ os << "???"; break; //
			case 1: /*OPC_0001_1100_00 */ os << "N = C"; break; //N=C
			case 2: /*OPC_0010_1100_00 */ os << "C = N"; break; //C=N
			case 3: /*OPC_0011_1100_00 */ os << "CNEX"; break; //CNEX
			case 4: /*OPC_0100_1100_00 */ os << "LDI " << rom(pc++); break; //LDI
			case 5: /*OPC_0101_1100_00 */ os << "STK = C"; break; //STK=C
			case 6: /*OPC_0110_1100_00 */ os << "C = STK"; break; //C=STK
			case 7: /*OPC_0111_1100_00 */ os << "???"; break; //
			case 8: /*OPC_1000_1100_00 */ os << "GOKEYS"; break; //GOKEYS
			case 9: /*OPC_1001_1100_00 */ os << "DADD = C"; break; //DADD=C
			case 10: /*OPC_1010_1100_00 */ os << "CLRDATA"; break; //CLRDATA
			case 11: /*OPC_1011_1100_00 */ os << "DATA = C"; break; //DATA=C
			case 12: /*OPC_1100_1100_00 */ os << "CXISA"; break; //CXISA
			case 13: /*OPC_1101_1100_00 */ os << "C = C | A"; break; //C=C|A
			case 14: /*OPC_1110_1100_00 */ os << "C = C_& A"; break; //C=C&A
			case 15: /*OPC_1111_1100_00 */ os << "PFAD = C"; break; // PFAD=c
			}
			break;
		case 13:
		{
			// OPC_nnnn_1101_00:
			os << "???";
		}
			break;
		case 14:
		{
			if(!opc.row())	// OPC_0000_1110_00:
				os << "C = DATA"; //C=DATA
			else			// OPC_nnnn_1110_00:
				os << "C = REGN"; //C=REGN
		}
			break;
		case 15:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_1111_00:
				os << "RCR << " << dec << (int)opc.row(); //RCRD
			else if(!(opc.row() & 8))	// OPC_0111_1111_00:
				os << "WCM << " << dec << (int)opc.row(); //WCMD
			else					//OPC_1111_1111_00:
				os << "???";
		}
			break;
		}
		break;
	case 1:
	{
		// OPC_aaaa_aaaa_01
		opcode opc2 = rom(bank_| pc++);
		unsigned addr = ((opc2.row() << 4) + (opc2.col())) << 8;
		switch(opc2.set())
		{
		case 3: // OPC_aaaa_aaaa_01:
			os << "GOLC " << addr + (((int)opc.row() << 4) | opc.col()); //GOLC
			break;
		case 2: // OPC_aaaa_aaaa_01:
			os << "GOLNC " << addr + (((int)opc.row() << 4) | opc.col());  //GOLNC
			break;
		case 1: // OPC_aaaa_aaaa_01:
			os << "GSUBC " << addr + (((int)opc.row() << 4) | opc.col()); //GSUBC
			break;
		case 0: // OPC_aaaa_aaaa_00:
			os << "GSUBNC " << addr + (((int)opc.row() << 4) | opc.col()); //GSUBNC
			break;
		}
	}
		break;
	case 2:
		switch (opc.row())
		{
		case 0: // OPC_0000_0ttt_10:OPC_0000_1ttt_10
			os << (char) (!(8 & opc.col()) ?
						 'A' : //A=0
						 'B')
			   << '[' << (int)first(opc) << ':' << (int)last(opc) << "] =  0"; //B=0
			break;
		case 1: // OPC_0001_0ttt_10:OPC_0001_1ttt_10
			if(!(8 & opc.col()))
				os << "C["	<< first(opc) << ':' << last(opc) << "] =  0"; //C=0
			else
				os << "ABEX["<< first(opc) << ':' << last(opc) << ']'; //ABEX
			break;
		case 2: // OPC_0010_0ttt_10:OPC_0010_1ttt_10
			if(!(8 & opc.col())) //B=A
				os << "B[" << first(opc) << ':' << last(opc)
				   << "] = A[" << first(opc) << ':' << last(opc);
			else  //ACEX
				os << "ACEX" << '[' << first(opc) << ':' << last(opc);
			os << ']';
			break;
		case 3: // OPC_0011_0ttt_10:OPC_0011_1ttt_10
			if(!(8 & opc.col())) //C=B
				os << "C[" << first(opc) << ':' << last(opc)
				   << "] = B[" << first(opc) << ':' << last(opc);
			else  //BCEX
				os << "BCEX" << '[' << first(opc) << ':' << last(opc);
			break;
		case 4: // OPC_0100_0ttt_10:OPC_0100_1ttt_10
			if(!(8 & opc.col()))//A=C
				os << "A[" << first(opc) << ':' << last(opc)
				   << "] = C[" << first(opc) << ':' << last(opc);
			else //A=A+B
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] + B["<< first(opc) << ':' << last(opc);
			break;
		case 5: // OPC_0101_0ttt_10:OPC_0101_1ttt_10
			if(!(8 & opc.col())) //A=A+C
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] + C["<< first(opc) << ':' << last(opc);
			else //A=A+1
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] + 1";
			break;
		case 6: // OPC_0110_0ttt_10:OPC_0110_1ttt_10
			if(!(8 & opc.col())) //A=A-B
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] - B["<< first(opc) << ':' << last(opc);
			else //A=A-1
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] - 1";
			break;
		case 7: // OPC_0111_0ttt_10:OPC_0111_1ttt_10
			if(!(8 & opc.col())) //A=A-C
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] - C["<< first(opc) << ':' << last(opc);
			else //A=A+C
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] + C["<< first(opc) << ':' << last(opc);
			break;
		case 8: // OPC_1000_0ttt_10:OPC_1000_1ttt_10
			if(!(8 & opc.col())) //A=A+C
				os << "A["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] + C["<< first(opc) << ':' << last(opc);
			else //C=C+1
				os << "C["<< first(opc) << ':' << last(opc)
					  << "] = C["<< first(opc) << ':' << last(opc)
					  << "] + 1";
			break;
		case 9: // OPC_1001_0ttt_10:OPC_1001_1ttt_10
			if(!(8 & opc.col())) //C=A-C
				os << "C["<< first(opc) << ':' << last(opc)
					  << "] = A["<< first(opc) << ':' << last(opc)
					  << "] - C["<< first(opc) << ':' << last(opc);
			else //C=C-1
				os << "C["<< first(opc) << ':' << last(opc)
					  << "] = C["<< first(opc) << ':' << last(opc)
					  << "] - 1";
			break;
		case 10: // OPC_1010_0ttt_10:OPC_1010_1ttt_10
			if(!(8 & opc.col())) //C=-C
				os << "C["<< first(opc) << ':' << last(opc)
				   << "] = -C["<< first(opc) << ':' << last(opc) << ']';
			else //C=-C-1
				os << "C["<< first(opc) << ':' << last(opc)
					  << "] = -C["<< first(opc) << ':' << last(opc)
					  << "] - 1";
			break;
		case 11: // OPC_1011_0ttt_10:OPC_1011_1ttt_10 //?B#0 //?C#0
			os << (char) (!(8 & opc.col()) ? 'B':'C')
			   << '[' << first(opc) << ':' << last(opc) << "] != 0";
			break;
		case 12: // OPC_1100_0ttt_10:OPC_1100_1ttt_10
			if(!(8 & opc.col()))  //?A<C
				os << "?A["<< first(opc) << ':' << last(opc) << "] < C["
					  << first(opc) << ':' << last(opc) << ']';
			else //?A<B
				os << "?A["<< first(opc) << ':' << last(opc) << "] < B["
					  << first(opc) << ':' << last(opc) << ']';
			break;
		case 13: // OPC_1101_0ttt_10:OPC_1101_1ttt_10
			if(!(8 & opc.col()))  //?A#0
				os << "?A["<< first(opc) << ':' << last(opc) << "] != 0";
			else //?A#C
				os << "?A["<< first(opc) << ':' << last(opc) << "] != C["
					  << first(opc) << ':' << last(opc) << ']';
			break;
		case 14: // OPC_1110_0ttt_10:OPC_1110_1ttt_10
			os << (char*) (!(8 & opc.col()) ? "ASR": "BSR")
			   << '[' << first(opc) << ':' << last(opc) << ']';
			break;
		case 15: // OPC_1111_0ttt_10:OPC_1111_1ttt_10
			os << (char*) (!(8 & opc.col()) ? "CSR" : "ASL")
			   << '[' << first(opc) << ':' << last(opc) << ']';
			break;
		}
		break;
	case 3:
	{
		// OPC_aaaa_aaa0_11:OPC_aaaa_aaa1_11
		os << (char*) (!(1 & opc.col()) ? "GONC" : "GOC")
		   << (((int)opc.row() << 4) | opc.col());
		break;
	}
	}
	return os.str();
}

} // namespace NEWT
