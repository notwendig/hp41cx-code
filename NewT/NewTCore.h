#ifndef NEWTCORE_H
#define NEWTCORE_H

#include "NutRegister.h"
#include <stdlib.h>
#include <cassert>

namespace NEWT {

using namespace std;

#define STACK_DEPTH 4
#define CSROM_MAX   4	// Maximal ROM (bank) selekt value

#define NUTVERSION "NewT 1.0.0"


/*! \enum tef_t
 * \brief <b>Time Enable Field</b>
 *
 * The CPU does not automatically operate on the entire floating-point number. Rather, soft-
 * ware must handle individual fields explicitly. Hence the need for the Time Enable Field,
 * or TEF. Most operations on the general-purpose registers include a TEF, to specify
 * exactly which digits will be affected by the operation. All digits not selected by the TEF
 * are unchanged. Eight different TEF values are encoded into those instructions that use this
 * function according to the following table.
 *
 *                     Encoding        Mnemonic       Meaning
 *                       000             PT           On Pointer
 *                       001              X           Exponent & Sign
 *                       010             WPT          Word Through Pointer
 *                       011              W           Whole Word
 *                       100             PQ           Pointer P through Pointer Q
 *                       101             XS           Exponent Sign
 *                       110              M           Mantissa Only
 *                       111              S           Mantissa Sign
*/
typedef enum {
	PT, //!< On Pointer
	X,  //!< Exponent & Sign
	WPT,//!< Word Through Pointer
	W,  //!< Whole Word
	PQ, //!< Pointer P through Pointer Q
	XS, //!< Exponent Sign
	M,  //!< Mantissa Only
	S,  //!< Mantissa Sign
} tef_t;

class opcode
{
public:
	opcode():val(0){}
	opcode(uint16_t i):val(i){}

	digit set() const { return set_;}
	digit col() const { return col_;}
	digit row() const { return row_;}
	digit tef() const { return tef_;}

	friend ostream& operator << (ostream& os, const opcode& o);
	friend istream& operator >> (istream& is,       opcode& o);
	operator unsigned () const {return (unsigned)val;};
	operator address_t () const {return val;};
	operator regvalue_t () const {return val;};

protected:
	union {
	uint16_t val;
	struct {
	uint16_t
		set_:2,
		col_:4,
		row_:4;
	};
	struct {
		uint16_t
			_x_:2,
			tef_:3;
		};
	};
};

/*
 * The buses ran at about 355KHz, but each machine cycle was 56
 * clock pulses long; the machine would execute about 6300 machine
 * instructions per second. Needless to say
 *
 * The calculator had just 12K of 10bit words worth of ROM (20K for the
 * HP41CX, since it included the x-functions and the time modules).
 */

class NewT
{
public:
	NewT();
	virtual ~NewT();

	address_t step(void);	// Do one staep at pc_
	address_t run();		// run untile run_ is true.
	address_t pc(void) const { return pc_;};	// current programm pointer

	address_t process(opcode opc);	// do the instruction given by opc

	// Stream out/in the object
	friend ostream& operator << (ostream& os, const NewT& nut);
	friend istream& operator >> (istream& is,       NewT& nut);

	string disassemble(address_t bank, address_t &pc);

	// verion string
	static const char nutversion_[];


protected:

#ifdef 	TRACEFILE
	// trace execution to an out-stream
	void trace(ostream& os);
#endif

	// get opcode at the given address
	opcode ropc(address_t addr);

	const char* timefield(opcode opc);

	// Decode partial operation range from opcodes
	unsigned first(const opcode& tef) const;
	unsigned last(const opcode& tef) const;

	address_t bank_;	// current rom bank
	uint8_t   numbase_;		// the current number base dec/hex
	uint8_t   nop_ret_;		// flag for nop as subrotine target, will be interpreted as return

	address_t stack_[STACK_DEPTH];	// returnstack used by subroutine calls
	unsigned  stacktop_;			// current top on call stack
	void apush(address_t addr);		// push the given address on call-stack
	address_t apop(void);			// pop address from call-stack.

	// Nut core internal multi purpose register set
	NutRegister a_;
	NutRegister b_;
	NutRegister c_;
	NutRegister m_;
	NutRegister n_;

	// Nut internal controll register
	digit       g_[2];
	address_t   pc_;
	uint16_t    st_;
	uint8_t     fo_;
	uint8_t     carry_;

	unsigned    p() const {return pq_[0];}
	unsigned    q() const {return pq_[1];}
	unsigned    pt()const {return pq_[pqsel_];}
	void        p(int n)  { pq_[0] = n;}
	void        q(int n)  { pq_[1] = n;}
	void        pt(int n) { pq_[pqsel_] = n;}

	uint64_t	mcycles_;	// cycle counter

private:

	int pqsel_;				// P or Q selector for accessing using pt indirection.
	unsigned pq_[2];		// P and Q index register

	// Index for partial register access.
	int tmap(digit i) const { assert( i != 7 && i != 15); return tmap_[i];}
	static const int tmap_[16];

	// Fetch rom-code at given address
	virtual opcode	 rom(address_t bank, address_t addr) = 0;
	virtual uint16_t getst(void) const = 0;
	// Output a trace line
	virtual void	trace(address_t addr, const opcode& opc){};

	// NUT Core Interface declaration
	virtual bool op_invalid(const opcode& opc)=0;
	virtual bool op_PFAD_equ_C(const opcode& opc)=0; // PFAD=C
	virtual bool op_REGN_equ_C(const opcode& opc)=0; // REGN=C
	virtual bool op_C_equ_REGN(const opcode& opc)=0; // C=REGN
	virtual bool op_C_equ_DATA(const opcode& opc)=0; // C=DATA
	virtual bool op_DADD_equ_C(const opcode& opc)=0; // DADD=C
	virtual bool op_DATA_equ_C(const opcode& opc)=0; // DATA=C
	virtual bool op_C_equ_KEYS(const opcode& opc)=0; // C=KEYS
	virtual bool op_GOKEYS(const opcode& opc)=0;	 // GOKEYS
	virtual bool op_RSTKB(const opcode& opc)=0;		 // RSTKB
	virtual bool op_CHKKB(const opcode& opc)=0;		 // CHKKB
	virtual bool op_DISOFF(const opcode& opc)=0;	 // DISOFF
	virtual bool op_DISTOG(const opcode& opc)=0;	 // DISTOG
	virtual bool op_POWOFF(const opcode& opc)=0;	 // POWOFF

	// NUT Core function implementation
	bool op_ABEX(const opcode& opc); // ABEX
	bool op_ACEX(const opcode& opc); // ACEX
	bool op_A_equ_0(const opcode& opc); // A=0
	bool op_A_equ_A_add_1(const opcode& opc); // A=A+1
	bool op_A_equ_A_add_B(const opcode& opc); // A=A+B
	bool op_A_equ_A_add_C(const opcode& opc); // A=A+C
	bool op_A_equ_A_sub_1(const opcode& opc); // A=A-1
	bool op_A_equ_A_sub_B(const opcode& opc); // A=A-B
	bool op_A_equ_A_sub_C(const opcode& opc); // A=A-C
	bool op_A_equ_C(const opcode& opc); // A=C
	bool op_ASL(const opcode& opc); // ASL
	bool op_ASR(const opcode& opc); // ASR
	bool op_BCEX(const opcode& opc); // BCEX
	bool op_B_equ_0(const opcode& opc); // B=0
	bool op_B_equ_A(const opcode& opc); // B=A
	bool op_BSR(const opcode& opc); // BSR
	bool op_C_equ_0(const opcode& opc); // C=0
	bool op_C_equ_0_sbc_C_sub_1(const opcode& opc); // C=-C-1
	bool op_C_equ_0_sub_C(const opcode& opc); // C=-C
	bool op_C_equ_A_add_C(const opcode& opc); // C=A+C
	bool op_C_equ_A_sub_C(const opcode& opc); // C=A-C
	bool op_C_equ_B(const opcode& opc); // C=B
	bool op_C_equ_C_add_1(const opcode& opc); // C=C+1
	bool op_C_equ_C_add_C(const opcode& opc); // C=C+C
	bool op_C_equ_C_and_A(const opcode& opc); // C=C&A
	bool op_C_equ_C_or_A(const opcode& opc); // C=C|A
	bool op_C_equ_C_sub_1(const opcode& opc); // C=C-1
	bool op_C_equ_G(const opcode& opc); // C=G
	bool op_C_equ_M(const opcode& opc); // C=M
	bool op_C_equ_N(const opcode& opc); // C=N
	bool op_C_equ_ST(const opcode& opc); // C=ST
	bool op_C_equ_STK(const opcode& opc); // C=STK
	bool op_CGEX(const opcode& opc); // CGEX
	bool op_CLRABC(const opcode& opc); // CLRABC
	bool op_CLRDATA(const opcode& opc); // CLRDATA
	bool op_CLRST(const opcode& opc); // CLRST
	bool op_CMEX(const opcode& opc); // CMEX
	bool op_CNEX(const opcode& opc); // CNEX
	bool op_CSR(const opcode& opc); // CSR
	bool op_CSTEX(const opcode& opc); // CSTEX
	bool op_CXISA(const opcode& opc); // CXISA
	bool op_DECPT(const opcode& opc); // DECPT
	bool op_ENROM1(const opcode& opc); // ENROM1
	bool op_ENROM2(const opcode& opc); // ENROM2
	bool op_ENROM3(const opcode& opc); // ENROM3
	bool op_ENROM4(const opcode& opc); // ENROM4
	bool op_F_equ_SB(const opcode& opc); // F=SB
	bool op_FEXSB(const opcode& opc); // FEXSB
	bool op_G_equ_C(const opcode& opc); // G=C
	bool op_GOC(const opcode& opc); // GOC
	bool op_GOLC(const opcode& opc, const opcode& addr); // GOLC
	bool op_GOLNC(const opcode& opc, const opcode& addr); // GOLNC
	bool op_GONC(const opcode& opc); // GONC
	bool op_GOTOC(const opcode& opc); // GOTOC
	bool op_GSUBC(const opcode& opc, const opcode& addr); // GSUBC
	bool op_GSUBNC(const opcode& opc, const opcode& addr); // GSUBNC
	bool op_if_A_less_B(const opcode& opc); // ?A<B
	bool op_if_A_less_C(const opcode& opc); // ?A<C
	bool op_if_A_neq_0(const opcode& opc); // ?A#0
	bool op_if_A_neq_C(const opcode& opc); // ?A#C
	bool op_if_B_neq_0(const opcode& opc); // ?B#0
	bool op_if_C_neq_0(const opcode& opc); // ?C#0
	bool op_if_Fd_eq_1(const opcode& opc); // ?Fd=1
	bool op_if_LLD(const opcode& opc); // ?LLD
	bool op_if_P_eq_Q(const opcode& opc); // ?P=Q
	bool op_if_PT_eq_D(const opcode& opc); // ?PT=D
	bool op_if_SD_eq_1(const opcode& opc); // ?SD=1
	bool op_INCPT(const opcode& opc); // INCPT
	bool op_LC(const opcode& opc); // LC
	bool op_LDI(const opcode& opc); // LDI
	bool op_M_equ_C(const opcode& opc); // M=C
	bool op_N_equ_C(const opcode& opc); // N=C
	bool op_PT_equ_D(const opcode& opc); // PT=D
	bool op_RCRD(const opcode& opc); // RCRD
	bool op_RTNC(const opcode& opc); // RTNC
	bool op_RTN(const opcode& opc); // RTN
	bool op_RTNNC(const opcode& opc); // RTNNC
	bool op_SB_equ_F(const opcode& opc); // SB=F
	bool op_SD_equ_0(const opcode& opc); // SD=0
	bool op_SD_equ_1(const opcode& opc); // SD=1
	bool op_SELP(const opcode& opc); // SELP
	bool op_SELPF(const opcode& opc); // SELPF
	bool op_SELQ(const opcode& opc); // SELQ
	bool op_SETDEC(const opcode& opc); // SETDEC
	bool op_SETHEX(const opcode& opc); // SETHEX
	bool op_SPOPND(const opcode& opc); // SPOPND
	bool op_ST_equ_C(const opcode& opc); // ST=C
	bool op_STK_equ_C(const opcode& opc); // STK=C
	bool op_WCMD(const opcode& opc); // WCMD
	bool op_WROM(const opcode& opc); // WROM
	bool op_NOP(const opcode& opc); // NOP
};

/**
 *
 */
#if 0
static ofstream cloge("enter.txt");
static ofstream clogl("leave.txt");
#else
#define cloge cout
#define clogl cout
#endif
#include <unistd.h>
class ___TRACE
{
	NewT * parent_;
	const char *func_;
public:
	___TRACE(opcode opc, const char* func, NewT* parent)
		:parent_(parent)
		,func_(func)
	{
		cloge << hex << setw(4) << parent->pc()-1 << ": " << opc << ": " << func_ << endl << *parent_ << endl;
		usleep(10);
//        clogl << opc << " : " << flush;
	}
	~___TRACE()
	{
//        cloge             << " :" << func_ << endl;
		clogl << *parent_ << endl;
		usleep(10);
	}
};

} // namespace NEWT
#endif // NEWTCORE_H
