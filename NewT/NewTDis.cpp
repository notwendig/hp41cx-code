#include"NewTCore.h"
#include <string>
#include <sstream>

namespace NEWT {

using namespace std;

const char* NewT::timefield(opcode opc) const
{
	static const char* tf[] = {
		"<PT>", //!< On Pointer
		"<X>",  //!< Exponent & Sign
		"<WPT>",//!< Word Through Pointer
		"<W>",  //!< Whole Word
		"<PQ>", //!< Pointer P through Pointer Q
		"<XS>", //!< Exponent Sign
		"<M>",  //!< Mantissa Only
		"<S>",  //!< Mantissa Sign
	};
	return tf[opc.row()&0x7];
}

string NewT::disassemble(bank_t bank, address_t&pc) const
{
	stringstream os;
	static const char no2[] = "                   ";

	opcode opc = rom(bank, pc++);
	opcode op2 = rom(bank, pc);

#define OP2 op2 << ' '

	os << bank << '-' << hex << setw(4) << setfill('0') << pc << ' ' << opc << ' ';

	switch(opc.set())
	{
	case 0:
		switch(opc.col())
		{
		case 0:
			switch (opc.row())
			{
			case 0:/* OPC_0000_0000_00 */ os << no2 << "NOP"; 	break; //NOP
			case 1:/* OPC_0001_0000_00 */ os << no2 << "WROM"; break; //WROM
			case 4:/* OPC_0100_0000_00 */ os << no2 << "ENROM 1"; break; //ENROM1
			case 5:/* OPC_0101_0000_00 */ os << no2 << "ENROM 3"; break; //ENROM3
			case 6:/* OPC_0110_0000_00 */ os << no2 << "ENROM 2"; break; //ENROM2
			case 7:/* OPC_0111_0000_00 */ os << no2 << "ENROM 4"; break; //ENROM4
			case 2:/* OPC_0010_0000_00 */
			case 3:/* OPC_0011_0000_00 */
			case 8:/* OPC_1000_0000_00 */
			case 9:/* OPC_1001_0000_00 */
			case 10:/* OPC_1010_0000_00 */
			case 11:/* OPC_1011_0000_00 */
			case 12:/* OPC_1100_0000_00 */
			case 13:/* OPC_1101_0000_00 */
			case 14:/* OPC_1110_0000_00 */
			case 15:/* OPC_1111_0000_00 */
			default:
				os << no2 << "???";
				break;
			}
			break;
		case 1:
		{
			if(7 != (opc.row() & 7)) 	// OPC_dddd_0001_00:
				 os << no2 << "S[" << dec << tmap(opc.row()) << "] = 0"; //SD=0
			else if(!(opc.row() & 8)) 	//OPC_0111_0001_00:
				 os << no2 << "???";
			else 					// OPC_1111_0001_00:
				 os << no2 << "CLRST";		//CLRST
		}
			break;
		case 2:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0010_00:
				os << no2 << "S[" << dec << tmap(opc.row()) << "] = 1"; //SD=1
			else if(!(opc.row() & 8))	// OPC_0111_0010_00:
				os << no2 << "???";
			else					// OPC_1111_0010_00:
				os << no2 << "RSTKB";		//RSTKB
		}
			break;
		case 3:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0011_00
				os << no2 << "?S[" << dec << tmap(opc.row()) << "] == 1";//?SD=1
			else if(!(opc.row() & 8))	// OPC_0111_0011_00
				os << no2 << "???";
			else					// OPC_1111_0011_00
				os << no2 << "?CHKKB";		//CHKKB
		}
			break;
		case 4:
		{
			// OPC_nnnn_0100_00:
			os << no2 << "LC " << dec << (int)opc.row(); //LC
		}
			break;
		case 5:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0101_00:
				os << no2 << "?PT == " << dec << tmap(opc.row());//?PT=D
			else if(!(opc.row() & 8))// OPC_0111_0101_00:
				os << no2 << "???";
			else// OPC_1111_0101_00:
				os << no2 << "DECPT";//DECPT
		}
			break;
		case 6:
			switch (opc.row())
			{
			case 0: /* OPC_0000_0110_00 */
			case 4: /* OPC_0100_0110_00 */
			case 8: /* OPC_1000_0110_00 */
			case 12:/* OPC_1100_0110_00 */ os << no2 <<  "???"; break;

			case 1: /* OPC_0001_0110_00 */ os << no2 <<  "G = C"; break;	//G=C
			case 2: /* OPC_0010_0110_00 */ os << no2 <<  "C = G"; break;	//C=G
			case 3: /* OPC_0011_0110_00 */ os << no2 <<  "CGEX"; break;	//CGEX
			case 5: /* OPC_0101_0110_00 */ os << no2 <<  "M = C"; break;	//M=C
			case 6: /* OPC_0110_0110_00 */ os << no2 <<  "C = M"; break;	//C=M
			case 7: /* OPC_0111_0110_00 */ os << no2 <<  "CMEX"; break;	//CMEX
			case 9: /* OPC_1001_0110_00 */ os << no2 <<  "F = SB"; break;	//F=SB
			case 10:/* OPC_1010_0110_00 */ os << no2 <<  "SB = F"; break;	//SB=F
			case 11:/* OPC_1011_0110_00 */ os << no2 <<  "FEXSB"; break;	//FEXSB
			case 13:/* OPC_1101_0110_00 */ os << no2 <<  "ST = C"; break;	//ST=C
			case 14:/* OPC_1110_0110_00 */ os << no2 <<  "C = ST"; break;	//C=ST
			case 15:/* OPC_1111_0110_00 */ os << no2 <<  "CSTEX"; break;	//CSTEX
			}
			break;
		case 7:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0111_00:
				os << no2 <<  "PT = " << dec << tmap(opc.row()); //PT=D
			else if(!(opc.row() & 8))	// OPC_0111_0111_00:
				os << no2 <<  "???";
			else					// OPC_1111_0111_00:
				os << no2 <<  "INCPT"; //INCPT
		}
			break;
		case 8:
			switch(opc.row())
			{
			case 0: /*OPC_0000_1000_00 */ os << no2 << "SPOPND"; break; //SPOPND
			case 1: /*OPC_0001_1000_00 */ os << OP2 << "POWOFF " << (int)rom(bank, pc++); break; //POWOFF
			case 2: /*OPC_0010_1000_00 */ os << no2 << "SELP"; break; //SELP
			case 3: /*OPC_0011_1000_00 */ os << no2 << "SELQ"; break; //SELQ
			case 4: /*OPC_0100_1000_00 */ os << no2 << "?P == Q"; break; //?P=Q
			case 5: /*OPC_0101_1000_00 */ os << no2 << "?LLD"; break; //?LLD
			case 6: /*OPC_0110_1000_00 */ os << no2 << "CLRABC"; break; //CLRABC
			case 7: /*OPC_0111_1000_00 */ os << no2 << "GOTOC"; break; //GOTOC
			case 8: /*OPC_1000_1000_00 */ os << no2 << "C = KEYS"; break; //C=KEYS
			case 9: /*OPC_1001_1000_00 */ os << no2 << "SETHEX"; break; //SETHEX
			case 10: /*OPC_1010_1000_00 */ os << no2 << "SETDEC"; break; //SETDEC
			case 11: /*OPC_1011_1000_00 */ os << no2 << "DISOFF"; break; //DISOFF
			case 12: /*OPC_1100_1000_00 */ os << no2 << "DISTOG"; break; //DISTOG
			case 13: /*OPC_1101_1000_00 */ os << no2 << "RTNC"; break; //RTNC
			case 14: /*OPC_1110_1000_00 */ os << no2 << "RTNNC"; break; //RTNNC
			case 15: /*OPC_1111_1000_00 */ os << no2 << "RTN"; break; //RTN
			}
			break;
		case 9:
		{
			// OPC_nnnn_1001_00:
			os << no2 << "SELPF " << dec << (int)opc.row(); //SELPF
		}
			break;
		case 10:
		{
			// OPC_nnnn_1010_00:
			os << no2 << "REG[" << dec << (int)opc.row() << "] =C"; //REGN=C
		}
			break;
		case 11:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_1011_00:
				os << no2 << "?F[" << dec << tmap(opc.row()) << "] == 1";  //?Fd=1
			else						// OPC_0111_1011_00: OPC_1111_1011_00:
				os << no2 << "???";
		}
			break;
		case 12:
			switch (opc.row())
			{
			case 0: /*OPC_0000_1100_00 */ os << no2 << "???"; break;	//
			case 1: /*OPC_0001_1100_00 */ os << no2 << "N = C"; break; //N=C
			case 2: /*OPC_0010_1100_00 */ os << no2 << "C = N"; break; //C=N
			case 3: /*OPC_0011_1100_00 */ os << no2 << "CNEX"; break;	//CNEX
			case 4: /*OPC_0100_1100_00 */ os << OP2 << "LDI " << dec << (int)rom(bank, pc++); break; //LDI
			case 5: /*OPC_0101_1100_00 */ os << no2 << "STK = C"; break; //STK=C
			case 6: /*OPC_0110_1100_00 */ os << no2 << "C = STK"; break; //C=STK
			case 7: /*OPC_0111_1100_00 */ os << no2 << "???"; break;	//
			case 8: /*OPC_1000_1100_00 */ os << no2 << "GOKEYS"; break; //GOKEYS
			case 9: /*OPC_1001_1100_00 */ os << no2 << "DADD = C"; break; //DADD=C
			case 10: /*OPC_1010_1100_00 */ os << no2 << "CLRDATA"; break; //CLRDATA
			case 11: /*OPC_1011_1100_00 */ os << no2 << "DATA = C"; break; //DATA=C
			case 12: /*OPC_1100_1100_00 */ os << no2 << "CXISA"; break; //CXISA
			case 13: /*OPC_1101_1100_00 */ os << no2 << "C = C | A"; break; //C=C|A
			case 14: /*OPC_1110_1100_00 */ os << no2 << "C = C_& A"; break; //C=C&A
			case 15: /*OPC_1111_1100_00 */ os << no2 << "PFAD = C"; break; // PFAD=c
			}
			break;
		case 13:
		{
			// OPC_nnnn_1101_00:
			os << no2 << "???";
		}
			break;
		case 14:
		{
			if(!opc.row())	// OPC_0000_1110_00:
				os << no2 << "C = DATA"; //C=DATA
			else			// OPC_nnnn_1110_00:
				os << no2 << "C = REG[" << dec << (int)opc.row() << "]"; //C=REGN
		}
			break;
		case 15:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_1111_00:
				os << no2 << "RCR " << dec << tmap(opc.row()); //RCRD
			else if(!(opc.row() & 8))	// OPC_0111_1111_00:
				os << no2 << "WCM " << dec << (int)opc.row(); //WCMD
			else					//OPC_1111_1111_00:
				os << no2 << "???";
		}
			break;
		}
		break;
	case 1:
	{
		// OPC_aaaa_aaaa_01
		opcode opc2 = rom(bank, pc++);
		unsigned addr = (opc2.row() << 12) | (opc2.col() << 8) | (opc.col() << 0) | (opc.row() << 4);
		switch(opc2.set())
		{
		case 3: // OPC_aaaa_aaaa_01:
			os << OP2 << "GOLC $" << hex << setw(4) << addr; //GOLC
			break;
		case 2: // OPC_aaaa_aaaa_01:
			os << OP2 << "GOLNC $" << hex << setw(4) << addr;  //GOLNC
			break;
		case 1: // OPC_aaaa_aaaa_01:
			os << OP2 << "GSUBC $" << hex << setw(4) << addr; //GSUBC
			break;
		case 0: // OPC_aaaa_aaaa_00:
			os << OP2 << "GSUBNC $" << hex << setw(4) << addr; //GSUBNC
			break;
		}
	}
		break;
	case 2:
		switch (opc.row())
		{
		case 0: // OPC_0000_0ttt_10:OPC_0000_1ttt_10
			os << no2 << (char) (!(8 & opc.col()) ?
						 'A' : //A=0
						 'B')
			   << timefield(opc) << " =  0"; //B=0
			break;
		case 1: // OPC_0001_0ttt_10:OPC_0001_1ttt_10
			if(!(8 & opc.col()))
				os << no2 << 'C'	<< timefield(opc) << " =  0"; //C=0
			else
				os << no2 << "ABEX"<< timefield(opc) ; //ABEX
			break;
		case 2: // OPC_0010_0ttt_10:OPC_0010_1ttt_10
			if(!(8 & opc.col())) //B=A
				os << no2 << 'B' << timefield(opc)
				   << " = A" << timefield(opc);
			else  //ACEX
				os << no2 << "ACEX" << timefield(opc);

			break;
		case 3: // OPC_0011_0ttt_10:OPC_0011_1ttt_10
			if(!(8 & opc.col())) //C=B
				os << no2 << 'C' << timefield(opc)
				   << " = B" << timefield(opc);
			else  //BCEX
				os << no2 << "BCEX" << timefield(opc);

			break;
		case 4: // OPC_0100_0ttt_10:OPC_0100_1ttt_10
			if(!(8 & opc.col()))//A=C
				os << no2 << 'A' << timefield(opc)
				   << " = C[" << timefield(opc);
			else //A=A+B
				os << no2 << 'A'	<< timefield(opc)
					  << " = A" << timefield(opc)
					  << " + B" << timefield(opc);

			break;
		case 5: // OPC_0101_0ttt_10:OPC_0101_1ttt_10
			if(!(8 & opc.col())) //A=A+C
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " + C" << timefield(opc);
			else //A=A+1
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " + 1";
			break;
		case 6: // OPC_0110_0ttt_10:OPC_0110_1ttt_10
			if(!(8 & opc.col())) //A=A-B
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " - B" << timefield(opc);
			else //A=A-1
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " - 1";
			break;
		case 7: // OPC_0111_0ttt_10:OPC_0111_1ttt_10
			if(!(8 & opc.col())) //A=A-C
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " - C" << timefield(opc);
			else //A=A+C
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " + C" << timefield(opc);

			break;
		case 8: // OPC_1000_0ttt_10:OPC_1000_1ttt_10
			if(!(8 & opc.col())) //A=A+C
				os << no2 << 'A' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " + C" << timefield(opc);
			else //C=C+1
				os << no2 << 'C' << timefield(opc)
					  << " = C" << timefield(opc)
					  << " + 1";
			break;
		case 9: // OPC_1001_0ttt_10:OPC_1001_1ttt_10
			if(!(8 & opc.col())) //C=A-C
				os << no2 << 'C' << timefield(opc)
					  << " = A" << timefield(opc)
					  << " - C" << timefield(opc);
			else //C=C-1
				os << no2 << 'C' << timefield(opc)
					  << " = C" << timefield(opc)
					  << " - 1";
			break;
		case 10: // OPC_1010_0ttt_10:OPC_1010_1ttt_10
			if(!(8 & opc.col())) //C=-C
				os << no2 << 'C' << timefield(opc)
				   << " = -C" << timefield(opc);
			else //C=-C-1
				os << no2 << 'C' << timefield(opc)
					  << " = -C" << timefield(opc)
					  << " - 1";
			break;
		case 11: // OPC_1011_0ttt_10:OPC_1011_1ttt_10 //?B#0 //?C#0
			os << no2 << (char) (!(8 & opc.col()) ? 'B':'C')
			   << timefield(opc) << " != 0";
			break;
		case 12: // OPC_1100_0ttt_10:OPC_1100_1ttt_10
			if(!(8 & opc.col()))  //?A<C
				os << no2 << "?A" << timefield(opc) << " < C["
					  << timefield(opc);
			else //?A<B
				os << no2 << "?A" << timefield(opc) << " < B["
					  << timefield(opc);
			break;
		case 13: // OPC_1101_0ttt_10:OPC_1101_1ttt_10
			if(!(8 & opc.col()))  //?A#0
				os << no2 << "?A" << timefield(opc) << " != 0";
			else //?A#C
				os << no2 << "?A" << timefield(opc) << " != C["
					  << timefield(opc);
			break;
		case 14: // OPC_1110_0ttt_10:OPC_1110_1ttt_10
			os << no2 << (char*) (!(8 & opc.col()) ? "ASR": "BSR")
			   << timefield(opc);
			break;
		case 15: // OPC_1111_0ttt_10:OPC_1111_1ttt_10
			os << no2 << (char*) (!(8 & opc.col()) ? "CSR" : "ASL")
			   << timefield(opc);
			break;
		}
		break;
	case 3:
	{
		// OPC_aaaa_aaa0_11:OPC_aaaa_aaa1_11
		int dis = ((int)opc >> 3) & 0x3f;
		if (opc.row() > 7)
			dis -= 64;
		os << no2 << (char*) (!(1 & opc.col()) ? "GONC $" : "GOC $")
		   << hex << setw(4) << (pc + dis -1) << "; dis=" << dec << dis;
		break;
	}
	}
	return os.str();
}

} // namespace NEWT
