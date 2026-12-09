/**
 * @file
 * @brief NUT-Prozessorkern und Befehlsdekodierung.
 * @ingroup core
 */
/*! \file NewTCore.cpp
 * Declaration file for the instruction NewT HP-CPU opcode emulator.
 * Copyright (C) 2014  Juergen Willi Sievers \@notwendig.
 * Includes possible all documented and and undocumented opcodes.
 *
 *
 * This file is part of HP's (Newt) NUT-Core instruction set emulator.
 *
 * libNewt.xx is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 * If you got some questions or find  bugs or parts that could be made better
 * don't hesitate to drop a line by email: <notwendig@augenpunkte.de> or also
 * by Twitter \@notwendig
 *
 * MANY THANKS TO Cristian Dinu thanks a lot your document has inspired me to go this way
 * by developing my own z80 instruction set simulator.
 *
 * An document by Cristian Dinu, compiled by using various sources of information
 * (see the acknowledgements section at http://www.z80.info/decoding.htm).
*/

#include "NewTCore.h"
#include <cassert>
#include <cstdarg>
#include <sstream>
#include <fstream>
#include <stdexcept>

namespace NEWT {

#if DEBUG && defined(OPCTRACE)
#define TRACE(opc) ___TRACE _t_(opc,__FUNCTION__, this)
#define FUCTRACE  TRACE(opc)
#else
#define TRACE(opc)
#define FUCTRACE
#endif

using namespace std;

const char NewT::nutversion_[] = NUTVERSION;

/*! class NewT
 */
NewT::NewT()
	:reg_addr_(0)
	,device_(0)
	,bank_(Bank1)
	,numbase_(16)
	,stack_{0,0,0,0}
	,stacktop_(0)
	,a_(0)
	,b_(0)
	,c_(0)
	,m_(0)
	,n_(0)
	,g_{0,0}
	,pc_{0}
	,st_(0)
	,fo_(0)
	,carry_(1)
	,mcycles_(0)
	,selpf_(0)
	,pqsel_(0)
	,pq_{0,0}
{
}

NewT::~NewT()
{
}

unsigned NewT::first(const opcode& opc) const
{
	switch(opc.tef())
	{
	case PT:    return pt();
	case X:     return 0;
	case WPT:   return 0;
	case W:     return 0;
	case PQ:    return p();
	case XS:    return 2;
	case M:     return 3;
	case S:     return 13;
	}
	assert(false);
	return 0;
}

unsigned NewT::last(const opcode& opc) const
{
	switch(opc.tef())
	{
	case PT:    return pt();
	case X:     return 2;
	case WPT:   return pt();
	case W:     return 13;
	case PQ:    return p() > q() ? 13: q();
	case XS:    return 2;
	case M:     return 12;
	case S:     return 13;
	}
	assert(false);
	return 0;
}


/** \brief NOP
	NOP No operation

@param opc opcode included \return	new carry value Cleared
\return		false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
		NOP     | 0000_0000_00 |     1

*/
bool NewT:: op_NOP(const opcode& opc) // NOP
{
	FUCTRACE;
	return false;
}

/** \brief SPOPND
	SPOPND Pop Stack

@param opc opcode included
	STK0 <= STK1
	STK1 <= STK2
	STK2 <= STK3
	STK3 <= 0000
\return		false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 SPOPND     | 0000_1000_00 |      1

*/
bool NewT:: op_SPOPND(const opcode& opc) // SPOPND
{
	apop();
	return false;
}


/** \brief A=0
Clear A
A=0

@param opc opcode included Time Enable Field
	A<time_enable_field> <= 0
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	A=0 TEF     | 0000_0TEF_10 |     1

 */
bool NewT:: op_A_equ_0(const opcode& opc) // A=0
{
	FUCTRACE;
	a_.set(first(opc),last(opc), Register(0));
	return false;
}

/** \brief	B=0
	B=0  Clear B

@param opc opcode included Time Enable Field

	B<time_enable_field> <= 0
  \return	 false  => (carry)
  \remarks	Dec/Hex     Independent
  \remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cyclee
  :---------------:|:------------:|:--------------:
	  B=0 TEF      |0000_1TEF_10  |      1

 */
bool NewT:: op_B_equ_0(const opcode& opc) // B=0
{
	FUCTRACE;
	b_.set(first(opc), last(opc), Register(0));
	return false;
}

/** \brief	WROM
	WROM Write ROM

@param opc opcode included
	no operation
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically fetched and executed at bus speed


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
WROM            | 0001_0000_00 | 1

\note	This instruction is a NOP as far as the processor is concerned, but is used in legacy
software to write to the program address space, similar to the WCMD Write to Logical
Address. The contents of the C register are used as follows: digits 6-3 are the logical
address and digits 2-0 are the data. The write is performed to the currently active bank in
the logical address page. This is different from the WCMD case, where the bank must be
explicitly specified.
Only twelve bits of data are available to be written to the memory. The other four bits are
always zero. This means that there is no way to control the Turbo mode tag bits in memory
when using this write.
   nibble          13    12    11   10     9    8     7     6       5     4        3   2    1     0
   Write ROM
*/
bool NewT:: op_WROM(const opcode& opc) // WROM
{
	// TODO:
	FUCTRACE;
	cerr << "WROM ToDo addr " << hex << setw(4) << c_.get(3,6) << ", val " << c_.get(0.2) << endl;
	return false;
}

/** \brief G=C
	G=C Load G From C

@param opc opcode included
	G <= C<ptr+:ptr>
\return	 false  => (carry)
\remarks	Dec/Hex  	Independent
\remarks	Turbo    	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
G=C             | 0001_0110_00 | 1

\note	There are several boundary conditions that can occur when the pointer is pointing at
the most significant nibble. These are detailed below:
1. If the active pointer was not changed to point at the most significant nibble
   immediately prior to this instruction, then: G <= {C<13>, C<0>}
2. If the active pointer was changed to point at the most significant nibble (using PT=13,
   INC PT or DEC PT) immediately prior to this instruction, then: G <= {C<13>, G<1>}
3. If the active pointer was changed from pointing at the most significant nibble (using
   DEC PT only) immediately prior to this instruction, then: G <= C<13:12> which is normal
   operation

   TODO: Check
*/
bool NewT:: op_G_equ_C(const opcode& opc) // G=C
{
	FUCTRACE;
	g_[0] = c_.get(pt());
	if (pt() == (REG_SIZE - 1))
	{
		g_[1] = 0;
#ifdef WARNING_G
		clog << "warning: c to g transfer with pt=13" << endl;
#endif
	}
	else
		g_[1] = c_.get(pt() + 1);
	return false;
}


/**N=C
  N=C Load Register N from C

@param opc none
\return	    false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent for valid register address; fetched and executed at bus speed
						for an unimplemented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
   N=C n        | 0001_1100_00 | 1

*/
bool NewT:: op_N_equ_C(const opcode& opc) // N=C
{
	FUCTRACE;
	n_ = c_;
	return false;
}

/** C=0
C=0 Clear C

@param opc opcode included Time Enable Field
	C<time_enable_field> <= 0
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	C=0 TEF     | 0001_0TEF_10 |    1

*/
bool NewT:: op_C_equ_0(const opcode& opc) // C=0
{
	FUCTRACE;
	c_.set(first(opc), last(opc), Register(0));
	return false;
}

/** ABEX
ABEX Exchange A and B

@param opc opcode included Time Enable Field
	fork
		A<time_enable_field> <= B<time_enable_field>
		B<time_enable_field> <= A<time_enable_field>
			   join
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
ABEX TEF        | 0001_1TEF_10 |      1

*/
bool NewT:: op_ABEX(const opcode& opc) // ABEX
{
	FUCTRACE;
	a_.swap(first(opc), last(opc),b_);
	return false;
}

/** C=G
C=G Load C From G

@param opc opcode included
	C<ptr+:ptr> <= G
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
		C=G     | 0010_0110_00 | 1

\note	There are several boundary conditions that can occur when the pointer is pointing at
the most significant nibble. These are detailed below:
	1. 	If the active pointer was not changed to point at the most significant nibble immediately
		prior to this instruction, then:
		C<13> <= G<1>
		C<0>  <= G<0>
	2. 	If the active pointer was changed to point at the most significant nibble (using PT=13,
		INC PT or DEC PT) immediately prior to this instruction, then:
		fork
		C<13> <= G<0>
		G     <= {G<0>, G<1>}
		join
	3.	If the active pointer was changed from pointing at the most significant nibble (using
		DEC PT only) immediately prior to this instruction, then:
		fork
		C<13:12> <= {G<0>, G<1>}
		C<0>     <= G<0>
		G        <= {G<0>, G<1>}
		join
	4.	If the active pointer was changed from pointing at the most significant nibble (using
		PT=d only) immediately prior to this instruction, then:
		fork
		C<ptr+:ptr> <= {G<0>, G<1>}
		C<0>        <= G<0>
		G           <= {G<0>, G<1>}
		join
*/
bool NewT:: op_C_equ_G(const opcode& opc) // C=G
{
	FUCTRACE;
	c_.set(pt(), g_[0]);
	if (pt() == (REG_SIZE - 1))
	{
		;
#ifdef WARNING_G
		cerr << "warning: g to c transfer with pt=13" << endl;
#endif
	}
	else
	{
		c_.set(pt() + 1, g_[1]);
	}
	return false;
}

/** SELP
SELP Select Pointer P

@param opc opcode included
	ptr = P
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   SELP     | 0010_1000_00 | 1

*/
bool NewT:: op_SELP(const opcode& opc) // SELP
{
	FUCTRACE;
	pqsel_ = P; // p
	return false;
}

/** C=N
C=N Load C From N

@param opc opcode included
	C <= N
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
		C=N     | 0010_1100_00 | 1

*/
bool NewT:: op_C_equ_N(const opcode& opc) // C=N
{
	FUCTRACE;
	c_ = n_;
	return false;
}

/** B=A
B=A Load B From A

@param opc opcode included Time Enable Field
	B<time_enable_field> <= A<time_enable_field>
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	B=A TEF     | 0010_0TEF_10 |      1

*/
bool NewT:: op_B_equ_A(const opcode& opc) // B=A
{
	FUCTRACE;
	b_.set(first(opc), last(opc), a_);
	return false;
}

/** BCEX
BCEX Exchange B and C

@param opc opcode included Time Enable Field
	fork
		B<time_enable_field> <= C<time_enable_field>
		C<time_enable_field> <= B<time_enable_field>
		join
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
   BCEX TEF     | 0011_1TEF_10 |    1

*/
bool NewT:: op_ACEX(const opcode& opc) // ACEX
{
	FUCTRACE;
	c_.swap(first(opc), last(opc),a_);
	return false;
}

/** CGEX
CGEX Exchange C and G

@param opc opcode included
	fork
		C<ptr+:ptr> <= G
		G <= C<ptr+,ptr>
		join
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   CGEX     | 0011_0110_00 | 1

\note	There are several boundary conditions that can occur when the pointer is pointing at
the most significant nibble. These are detailed below:
1. If the active pointer was not changed to point at the most significant nibble immediately
prior to this instruction, then:
	fork
	C<13> <= G<1>
	C<0> <= G<0>
	G     <= {C<13>, C<0>}
	join
*/
bool NewT:: op_CGEX(const opcode& opc) // CGEX
{
	FUCTRACE;
	digit t = g_[0];
	g_[0] = c_.get(pt());
	c_.set(pt(), t);
	if (pt() == (REG_SIZE - 1))
	{
		g_[1] = 0;
#ifdef WARNING_G
		clog << "warning: c exchange g with pt=13" << endl;
#endif
	}
	else
	{
		t = g_[1];
		g_[1] = c_.get(pt() + 1);
		c_.set(pt() + 1, t);
	}
	return false;
}

/** SELQ
SELQ Select Pointer Q

@param opc opcode included
	ptr = Q
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   SELQ     | 0011_1000_00 | 1

*/
bool NewT:: op_SELQ(const opcode& opc) // SELQ
{
	FUCTRACE;
	pqsel_ = Q; // Q;
	return false;
}

/** CNEX
CNEX Exchange C and N

@param opc opcode included
	fork
		C <= N
		N <= C
		join
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   CNEX     | 0011_1100_00 | 1

*/
bool NewT:: op_CNEX(const opcode& opc) // CNEX
{
	FUCTRACE;
	c_.swap(n_);
	return false;
}

/** C=B
C=B Load C From B

@param opc opcode included Time Enable Field
	C<time_enable_field> <= B<time_enable_field>
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  C=B TEF   | 0011_0TEF_10 |      1
*/
bool NewT:: op_C_equ_B(const opcode& opc) // C=B
{
	FUCTRACE;
	c_.set(first(opc), last(opc), b_);
	return false;
}

/** BCEX
BCEX Exchange B and C

@param opc opcode included Time Enable Field
	fork
		B<time_enable_field> <= C<time_enable_field>
		C<time_enable_field> <= B<time_enable_field>
		join
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	BCEX TEF    | 0011_1TEF_10 |      1

*/
bool NewT:: op_BCEX(const opcode& opc) // BCEX
{
	FUCTRACE;
	b_.swap(first(opc), last(opc),c_);
	return false;
}

/** ENROMx
	ENROMx Enable ROM bank x

@param opc opcode included
	No operation
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically fetched and executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	ENROM1      | 0100_0000_00 | 1
	ENROM2      | 0110_0000_00 | 1
	ENROM3      | 0101_0000_00 | 1
	ENROM4      | 0111_0000_00 | 1

\note	This instruction is a NOP for the processor, but is interpreted by either the on-chip
memory controller (if the current page is in system memory) or an external ROM module
(if the current page is in an external ROM module).
For the on-chip memory controller, the actual bank select changes at the end of the current
machine cycle. This means that the instruction following the ENROMx and all subsequent
instructions are fetched from the new bank. This operation in the original NUT is not spec-
ified, but the usual code to execute a bank change is duplicated in all of the banks that are
physically present. This makes the operation independent of the actual timing. The HP
documentation for the 12K ROM chip specifies that the bank changes at the end of the
current machine cycle.
*/
bool NewT:: op_ENROM1(const opcode& opc) // ENROM1
{
	FUCTRACE;
	switchRomBank(Bank1);
	return false;
}
bool NewT:: op_ENROM2(const opcode& opc) // ENROM2
{
	FUCTRACE;
	switchRomBank(Bank2);
	return false;
}
bool NewT:: op_ENROM3(const opcode& opc) // ENROM3
{
	FUCTRACE;
	switchRomBank(Bank3);
	return false;
}
bool NewT:: op_ENROM4(const opcode& opc) // ENROM4
{
	FUCTRACE;
	switchRomBank(Bank4);
	return false;
}

/** \brief ?P=Q
																	   Test P Equal To Q
?P=Q

@param opc opcode included
	CY <= (P == Q)
\return	 Set  => (carry) if P equals Q; cleared otherwise.
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	?P=Q        | 0100_1000_00 | 1

*/
bool NewT:: op_if_P_eq_Q(const opcode& opc) // ?P=Q
{
	FUCTRACE;
	return p() == q();
}

/** \brief LDI
																		  Load Immediate
LDI

@param opc opcode included immediate 10-bit value
	C<2:0> <= {2’b00, const}
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
 LDI const      | 0100_1100_00 | 2

\note	When executed at bus speed the sync signal is suppressed during the fetch of the
second word of the instruction to prevent external devices from incorrectly interpreting
the contents of the isa_bus during the second machine cycle as an instruction.
*/
bool NewT:: op_LDI(const opcode& opc) // LDI
{
	FUCTRACE;
	mcycles_++;
	uint16_t constante = romActive(pc_++);

	c_.set(0, 2, Register(constante));
	return false;
}

/** \brief A=C
																		  Load A From C
A=C

@param opc opcode included Time Enable Field
	A<time_enable_field> <= C<time_enable_field>
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
 A=C TEF        | 0100_0TEF_10 |       1

*/
bool NewT:: op_A_equ_C(const opcode& opc) // A=C
{
	FUCTRACE;
	a_.set(first(opc), last(opc),c_);
	return false;
}

/** \brief A=A+B
Load A With A + B
A=A+B

@param opc opcode included Time Enable Field
	{CY, A<time_enable_field>} <= A<time_enable_field> + B<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	A=A+B TEF   | 0100_1TEF_10 |      1

*/
bool NewT:: op_A_equ_A_add_B(const opcode& opc) // A=A+B
{
	FUCTRACE;
	return a_.adc(first(opc), last(opc), b_, numbase_);
}

/** \brief M from C
M=C

@param opc opcode included
	M <= C
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
		M=C     | 0101_0110_00 | 1
*/
bool NewT:: op_M_equ_C(const opcode& opc) // M=C
{
	FUCTRACE;
	m_ = c_;
	return false;
}

/** \brief ?LLD
Low Level Detect
?LLD

@param opc opcode included
	CY <= low_battery_status
\return	 Set  => (carry) if the lld input is Low, signaling a Low Battery; cleared otherwise.
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   ?LLD     | 0101_1000_00 | 1
*/
bool NewT:: op_if_LLD(const opcode& opc) // ?LLD
{
	FUCTRACE;
	// TODO: check batter
	return false;
}

/** \brief STK=C
															   Push C
STK=C

@param opc opcode included
	STK3 <= STK2
			 STK2 <= STK1
			 STK1 <= STK0
			 STK0 <= C<6:3>
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  STK=C     | 0101_1100_00 | 1
*/
bool NewT:: op_STK_equ_C(const opcode& opc) // STK=C
{
	FUCTRACE;
	apush(c_.get(3,6));
	return false;
}

/** \brief A=A+C
																			   Load A With A + C
A=A+C

@param opc opcode included Time Enable Field
	{CY, A<time_enable_field>} <= A<time_enable_field> + C<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	A=A+C TEF   | 0101_0TEF_10 |      1
*/
bool NewT:: op_A_equ_A_add_C(const opcode& opc) // A=A+C
{
	FUCTRACE;
	return a_.adc(first(opc), last(opc),c_,numbase_);
}

/** \brief A=A+1
Increment A
{CY, A<time_enable_field>} <= A<time_enable_field> + 1

@param opc opcode included Time Enable Field
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex      Decimal adjusted in Decimal Mode
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	A=A+1 TEF   | 0110_1TEF_10 |     1
*/
bool NewT:: op_A_equ_A_add_1(const opcode& opc) // A=A+1
{
	FUCTRACE;
	Register reg;
	return a_.adc(first(opc), last(opc),reg, numbase_,1);
}

/** \brief  C=M
													 Load C From M
C=M

@param opc opcode included
	C <= M
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
		C=M     | 0110_0110_00 |    1
*/
bool NewT:: op_C_equ_M(const opcode& opc) // C=M
{
	FUCTRACE;
	c_ = m_;
	return false;
}

/** CLRABC
	CLRABC Clear A, B and C

@param opc opcode included
   A <= 0
   B <= 0
   C <= 0

\return	 false  => (carry)
\remarks	Dec/Hex  Independent
\remarks	Turbo 	  Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 CLRABC     | 0110_1000_00 | 1
*/
bool NewT:: op_CLRABC(const opcode& opc) // CLRABC
{
	FUCTRACE;
	a_.clr();
	b_.clr();
	c_.clr();
	return false;
}

/** \brief C=STK	C=STK	Load C From STK

@param opc opcode included
	C<6:3> <= STK0
			   STK0 <= STK1
			   STK1 <= STK2
			   STK2 <= STK3
			   STK3 <= 0000
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  C=STK     | 0110_1100_00 | 1
*/
bool NewT:: op_C_equ_STK(const opcode& opc) // C=STK
{
	FUCTRACE;
	c_.set(3,6,Register(apop()<<12));
	return false;
}

/** \brief A=A-B
																			   Load A With A - B
A=A-B

@param opc opcode included Time Enable Field
	{CY, A<time_enable_field>} <= A<time_enable_field> - B<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
   A=A-B TEF    | 0110_0TEF_10 |       1
*/
bool NewT:: op_A_equ_A_sub_B(const opcode& opc) // A=A-B
{
	FUCTRACE;
	return a_.sbc(first(opc), last(opc),b_,numbase_);
}

/** \brief A=A-1
Decrement A
A=A-1

@param opc opcode included Time Enable Field
	{CY, A<time_enable_field>} <= A<time_enable_field> - 1
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex      Decimal adjusted in Decimal Mode
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
A=A-1 TEF       | 0110_1TEF_10 |     1
*/
bool NewT:: op_A_equ_A_sub_1(const opcode& opc) // A=A-1
{
	FUCTRACE;
	Register reg;
	return a_.sbc(first(opc), last(opc),reg, numbase_,1);
}

/** \brief CMEX
Exchange C and M
CMEX

@param opc opcode included
	fork
			   C <= M
			   M <= C
			   join
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   CMEX     | 0111_0110_00 | 1
*/
bool NewT:: op_CMEX(const opcode& opc) // CMEX
{
	FUCTRACE;
	c_.swap(m_);
	return false;
}

/** \brief GOTOC
Branch using C register
GOTOC

@param opc opcode included
	PC <= C<6:3>
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  GOTOC     | 0111_1000_00 | 1
*/
bool NewT:: op_GOTOC(const opcode& opc) // GOTOC
{
	FUCTRACE;
	pc_ = c_.get(3,6);
	return false;
}

/** \brief WCMD
Write Command
WCMD

@param opc opcode included
	no operation
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically fetched and executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   WCMD     | 0111_1111_00 | 1

\note	This instruction is a NOP as far as the processor is concerned, but is interpreted by
the Memory Management Unit or Turbo Control Unit. Writes automatically transfer the
contents of the C register to the destination. Reads latch the relevant data, which can then
be accessed via the on-chip I/O Port. The contents of digit 4 are interpreted as a command,
and some of the remaining digit contents are used for data. The write commands are:
						   Command                   Meaning
							  0                Write MMU (per bank)
							  2                Write Logical Address
							  4               Write Physical Address
							  6                Global MMU Disable
							  7                Global MMU Enable
							  8                 Disable Turbo Mode
							  9               Enable 2X Turbo Mode
							  A               Enable 5X Turbo Mode
							  B               Enable 10X Turbo Mode
							  C               Enable 20X Turbo Mode
							  D               Enable 50X Turbo Mode
							  E               Special MMU Disable
							  F               Special MMU Enable
The read commands are:
							  Command                      Meaning
								 1                  Read MMU (per bank)
								 3                Read from Logical Address
								 5                Read from Physical Address
The table below shows the format of the data used by these commands. Refer to the Mem-
ory Organization, Turbo Mode or I/O Port chapter for more details.
nibble                   13    12       11   10     9      8     7        6    5     4   3     2     1       0
Write MMU                                         page                        bank   0   en        ph addr
Read MMU                                          page                        bank   1
Write Logical Address                                   logical address       bank   2        write data
Read Logical Address                                    logical address       bank   3
Write Physical Address                        physical address                       4        write data
Read Physical Address                         physical address                       5
Global MMU Disable                                                                   6
Global MMU Enable                                                                    7
Disable Turbo Mode                                                                   8
Enable 2x Turbo Mode                                                                 9
Enable 5x Turbo Mode                                                                 A
Enable 10x Turbo Mode                                                                B
Enable 20x Turbo Mode                                                                C
Enable 50x Turbo Mode                                                                D
Special MMU Disable                                                                  E
Special MMU Enable                                                                   F
*/
bool NewT:: op_WCMD(const opcode& opc) // WCMD
{
	FUCTRACE;
	// TODO:
	return false;
}

/** \brief A=A-C
Load A With A - C
A=A-B

@param opc opcode included Time Enable Field
	{CY, A<time_enable_field>} <= A<time_enable_field> - C<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	A=A-C TEF   | 0111_0TEF_10 |      1
*/
bool NewT:: op_A_equ_A_sub_C(const opcode& opc) // A=A-C
{
	FUCTRACE;
	return a_.sbc(first(opc),last(opc),c_,numbase_);
}

/** \brief C=C+C
Load C With C + C
C=C+C

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= C<time_enable_field> + C<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
   C=C+C TEF    | 0111_1TEF_10 |     1
*/
bool NewT:: op_C_equ_C_add_C(const opcode& opc) // C=C+C
{
	FUCTRACE;
	return c_.adc(first(opc),last(opc),c_,numbase_);
}


/** \brief C=A+C
Load C With A + C
C=A+C

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= A<time_enable_field> + C<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 C=A+C TEF  | 1000_0TEF_10 |    1
*/
bool NewT:: op_C_equ_A_add_C(const opcode& opc) // C=A+C
{
	FUCTRACE;
	return c_.adc(first(opc),last(opc),a_,numbase_);
}

/** \brief C=C+1
																				 Increment C
C=C+1

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= C<time_enable_field> + 1
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 C=C+1 TEF  | 1000_1TEF_10 |      1
*/
bool NewT:: op_C_equ_C_add_1(const opcode& opc) // C=C+1
{
	FUCTRACE;
	NutRegister reg;
	return c_.adc(first(opc),last(opc),reg,numbase_,1);
}

/** \brief F=SB
Load Flag Out from Status Byte
F=SB

@param opc opcode included
	FO<7:0> <= ST[7:0]
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically executed a bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   F=SB     | 1001_0110_00 | 1

\note	The fo_bus output timing is not independent of the Turbo mode, so the timing is
identical to normal operation only during the execution of this instruction. Thus a timing
loop that times the duration of the fo_bus output should be tagged to execute at normal
bus speed.
*/
bool NewT:: op_F_equ_SB(const opcode& opc) // F=SB
{
	FUCTRACE;
	fo_ = st_;
	return false;
}

/** \brief SETHEX
													 Set Hexadecimal Mode
SETHEX

@param opc opcode included
	hex_mode = 1
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 SETHEX     | 1001_1000_00 | 1
*/
bool NewT:: op_SETHEX(const opcode& opc) // SETHEX
{
	FUCTRACE;
	numbase_ = 16;
	return false;
}

/** \brief C=A-C
																			   Load C With A - C
C=A-C

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= A<time_enable_field> - C<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	C=A-C TEF   | 1001_0TEF_10 |     1
*/
bool NewT:: op_C_equ_A_sub_C(const opcode& opc) // C=A-C
{
	FUCTRACE;
	NutRegister tmp(a_);
	bool cy = tmp.sbc(first(opc),last(opc),c_,numbase_);
	c_.set(first(opc),last(opc),tmp);
	return cy;
}

/** \brief C=C-1
																				 Decrement C
C=C-1

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= C<time_enable_field> - 1
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex     Decimal adjusted in Decimal Mode
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 C=C-1 TEF  | 1001_1TEF_10 |     1
*/
bool NewT:: op_C_equ_C_sub_1(const opcode& opc) // C=C-1
{
	FUCTRACE;
	Register reg;
	return c_.sbc(first(opc),last(opc),reg,numbase_,1);
}

/** \brief SB=F
Load Status Byte from Flag Out
SB=F

@param opc opcode included
	ST[7:0] <= FO[7:0]
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo       Automatically executed a bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   SB=F     | 1010_0110_00 | 1
*/
bool NewT:: op_SB_equ_F(const opcode& opc) // SB=F
{
	FUCTRACE;
	st_ = (st_ & ~0xFF) | fo_;
	return false;
}

/** \brief  * SETDEC
Set Decimal Mode
SETDEC

@param opc opcode included
	hex_mode = 0
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 SETDEC     | 1010_1000_00 | 1
*/
bool NewT:: op_SETDEC(const opcode& opc) // SETDEC
{
	FUCTRACE;
	numbase_ = 10;
	return false;
}

/** \brief CLRDATA
																			 Clear Registers
CLRDATA

@param opc opcode included
	No operation
\return	 false  => (carry)
\remarks	Dec/Hex  	Independent
\remarks	Turbo          Automatically fetched and executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	CLRDATA     | 1010_1100_00 | 1

\note	This instruction is a NOP for the processor. The original data storage chips used in
the HP-41 series cleared all 16 registers on the selected data storage chip as a result of this
instruction. Because the NEWT design uses standard parallel RAM devices this function
is not supported by the NEWT microprocessor.
*/
bool NewT:: op_CLRDATA(const opcode& opc) // CLRDATA
{
	FUCTRACE;
	// TODO:
	return false;
}

/** \brief C=-C
																					   Negate C
C=-C

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= 0 - C<time_enable_field>
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex       10’s complement in Decimal Mode, 16’s complement in Hexadecimal Mode
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 C=-C TEF   | 1010_0TEF_10 |     1
*/
bool NewT:: op_C_equ_0_sub_C(const opcode& opc) // C=-C
{
	FUCTRACE;
	NutRegister tmp;
	bool cy = tmp.sbc(first(opc),last(opc),c_,numbase_);
	c_.set(first(opc),last(opc),tmp);
	return cy;
}

/** \brief C=-C-1
Complement C
C=-C-1

@param opc opcode included Time Enable Field
	{CY, C<time_enable_field>} <= 0 - C<time_enable_field> - 1
\return	 Set/Cleared  => (carry) as a result of the operation
\remarks	Dec/Hex      9’s complement in Decimal Mode, 15’s complement in Hexadecimal Mode
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
   C=-C-1 TEF   | 1010_1TEF_10 |   1
*/
bool NewT:: op_C_equ_0_sbc_C_sub_1(const opcode& opc) // C=-C-1
{
	FUCTRACE;
	NutRegister reg;
	bool cy = reg.sbc(first(opc),last(opc),c_,numbase_,1);
	c_ .set(first(opc),last(opc),reg);
	return cy;
}

/** \brief FEXSB
													   Exchange Flag Out with Status Byte
FEXSB

@param opc opcode included
	fork
				 FO<7:0> <= ST[7:0]
				 ST[7:0] <= FO<7:0>
				 join
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  FEXSB     | 1011_0110_00 | 1
*/
bool NewT:: op_FEXSB(const opcode& opc) // FEXSB
{
	FUCTRACE;
	uint8_t tmp = st_;
	st_ = (st_ & ~0xFF) | fo_;
	fo_ = tmp;
	return false;
}


/** \brief ?B#0
																			Test B Equal To Zero
?B#0

@param opc opcode included Time Enable Field
	CY <= (B<time_enable_field> != 0)
\return	 Set  => (carry) if B is not zero at any time during the Time Enable Field; cleared otherwise.
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 ?B#0 TEF   | 1011_0TEF_10 |     1
*/
bool NewT:: op_if_B_neq_0(const opcode& opc) // ?B#0
{
	FUCTRACE;
	return b_.get(first(opc),last(opc)) != 0;
}

/** \brief ?C#0
																			Test B Equal To Zero
?B#0

@param opc opcode included Time Enable Field
	CY <= (C<time_enable_field> != 0)
\return	 Set  => (carry) if C is not zero at any time during the Time Enable Field; cleared otherwise.
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 ?C#0 TEF   | 1011_0TEF_10 |     1
*/
bool NewT:: op_if_C_neq_0(const opcode& opc) // ?C#0
{
	FUCTRACE;
	return c_.get(first(opc),last(opc)) != 0;
}

/** \brief CXISA
																   Exchange C and ISA
CXISA

@param opc opcode included
	mem_addr <= C<6:3>
		   C<2:0> <= ISA[mem_addr]
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  CXISA     | 1100_1100_00 | 2

\note	During the second machine cycle of this instruction the contents of C<6:3> are used
as a program memory address on isa_bus. The contents of this program memory location
are then loaded into C<2:0>, right-justified, with the two most significant bits set to 0.
*/
bool NewT:: op_CXISA(const opcode& opc) // CXISA
{
	FUCTRACE;
	mcycles_++;
	address_t a = c_.get(3,6);
	c_.set(0,2, Register((regvalue_t)romActive(a) & 0x3FFULL));
	return false;
}

/** \brief ?A<C
Test A Less Than C
?A<C

@param opc opcode included Time Enable Field
	CY <= (A<time_enable_field> < C<time_enable_field>)
\return	 Set  => (carry) if A is less than C, for the bits during the Time Enable Field; cleared otherwise
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 ?A<C TEF   | 1100_0TEF_10 |     1
*/
bool NewT:: op_if_A_less_C(const opcode& opc) // ?A<C
{
	FUCTRACE;
	return a_.get(first(opc), last(opc)) < c_.get(first(opc), last(opc)) ? 1:0;
}

/** \brief ?A<C
Test A Less Than C
?A<B

@param opc opcode included Time Enable Field
	CY <= (A<time_enable_field> < B<time_enable_field>)
\return	 Set  => (carry) if A is less than C, for the bits during the Time Enable Field; cleared otherwise
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  ?A<B TEF  | 1100_0TEF_10 |     1
*/
bool NewT:: op_if_A_less_B(const opcode& opc) // ?A<B
{
	FUCTRACE;
	return a_.get(first(opc), last(opc)) < b_.get(first(opc), last(opc)) ? 1:0;
}

/** \brief ST=C
Load Status from C
ST=C

@param opc opcode included
	ST[7:0] <= C<1:0>
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   ST=C     | 1101_0110_00 | 1
*/
bool NewT:: op_ST_equ_C(const opcode& opc) // ST=C
{
	FUCTRACE;
	st_ = (st_ & 0xFF00) | c_.get(0,1);
	return false;
}

/** \brief RTNC
Return from subroutine on Carry
RTNC

@param opc opcode included
	if (CY) begin
				PC <= STK0
				STK0 <= STK1
				STK1 <= STK2
				STK2 <= STK3
				STK3 <= 0000
				end
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   RTNC     | 1101_1000_00 | 1
*/
bool NewT:: op_RTNC(const opcode& opc) // RTNC
{
	FUCTRACE;
	if(carry_)
		pc_ = apop();
	return false;
}

/** \brief C=C|A
Load C With C OR A
C=C&A

@param opc opcode included
	C <= C | A
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  C=C|A     | 1110_1100_00 | 1

\note	In the original NUT implementation this instruction cannot immediately follow an
arithmetic (type 10) instruction. This restriction is not present in the NEWT implementa-
tion.
*/
bool NewT:: op_C_equ_C_or_A(const opcode& opc) // C=C|A
{
	FUCTRACE;
	c_.ored(0,REG_SIZE-1,a_);
	return false;
}

/** \brief ?A#0
																	  Test A Not Equal To Zero
?A#0

@param opc opcode included Time Enable Field
	CY <= (A<time_enable_field> != 0)
\return	 Set  => (carry) if A is not zero at any time during the Time Enable Field; cleared otherwise.
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 ?A#0 TEF   | 1101_0TEF_10 |      1
*/
bool NewT:: op_if_A_neq_0(const opcode& opc) // ?A#0
{
	FUCTRACE;
	return a_.get(first(opc),last(opc)) != 0;
}

/** \brief ?A#C
Test A Not Equal To C
?A#C

@param opc opcode included Time Enable Field
	CY <= (A<time_enable_field> != C<time_enable_field>)
\return	 Set  => (carry) if A is not equal to C at any time during the Time Enable Field; cleared otherwise.
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	?A#C TEF    | 1101_1TEF_10 |    1
*/
bool NewT:: op_if_A_neq_C(const opcode& opc) // ?A#C
{
	FUCTRACE;
	return a_.get(first(opc),last(opc)) != c_.get(first(opc),last(opc));
}

/** \brief C=ST
Load C From ST
C=ST

@param opc opcode included
	C<1:0> <= ST[7:0]
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	   C=ST     | 1110_0110_00 | 1
*/
bool NewT:: op_C_equ_ST(const opcode& opc) // C=ST
{
	FUCTRACE;
	c_.set(0,1,Register(st_));
	return false;
}

/** \brief RTNNC
									Return from subroutine on No Carry
RTNNC

@param opc opcode included
	if (!CY) begin
				PC <= STK0
				STK0 <= STK1
				STK1 <= STK2
				STK2 <= STK3
				STK3 <= 0000
				end
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  RTNNC     | 1110_1000_00 | 1
*/
bool NewT:: op_RTNNC(const opcode& opc) // RTNNC
{
	FUCTRACE;
	if(!carry_)
		pc_ = apop();
	return false;
}

/** \brief C=C&A
Load C With C AND A
C=C&A

@param opc opcode included
	C <= C & A
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	  C=C&A     | 1110_1100_00 | 1
*/
bool NewT:: op_C_equ_C_and_A(const opcode& opc) // C=C&A
{
	FUCTRACE;
	c_.anded(0,13,a_);
	return false;
}

/** \brief ASR
																				Shift Right A
ASR

@param opc opcode included Time Enable Field
	A<time_enable_field> <= A<time_enable_field> >> 1
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent (no decimal adjust)
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	ASR TEF     | 1110_0TEF_10 |    1
*/
bool NewT:: op_ASR(const opcode& opc) // ASR
{
	FUCTRACE;
	a_.sr(first(opc),last(opc));
	return false;
}

/** \brief BSR
Shift Right B
BSR

@param opc opcode included Time Enable Field
	B<time_enable_field> <= B<time_enable_field> >> 1
\return	 false  => (carry)
\remarks	Dec/Hex  	Independent (no decimal adjust)
\remarks	Turbo    	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
BSR TEF         | 1110_1TEF_10 |     1
*/
bool NewT:: op_BSR(const opcode& opc) // BSR
{
	FUCTRACE;
	b_.sr(first(opc),last(opc));
	return false;
}

/** \brief CLRST
														   Clear ST
CLRST

@param opc opcode included
	ST[7:0] <= 0
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
CLRST           | 1111_0001_00 | 1
*/
bool NewT:: op_CLRST(const opcode& opc) // CLRST
{
	FUCTRACE;
	st_ &= ~0xFF;
	return false;
}


/** \brief DECPT
Decrement Pointer
DECPT

@param opc opcode included
	ptr <= ptr-
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
DECPT           | 1111_0101_00 | 1
*/
bool NewT:: op_DECPT(const opcode& opc) // DECPT
{
	FUCTRACE;
//	static const digit dect[] =	{ 8,0,1,9,10,2,3,-1, 12, 4,5,13,14,6,11};
//	pt(dect[pt()]);
	if(pt())
		pt(pt()-1);
	else
		pt(REG_SIZE-1);
	return false;
}

/** \brief CSTEX
Exchange C and ST
CSTEX

@param opc opcode included
	fork
				 C<1:0> <= ST[7:0]
				 ST[7:0] <= C<1:0>
				 join
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
CSTEX           | 1111_0110_00 | 1
\note	In the original NUT implementation this instruction cannot immediately follow an
arithmetic (type 10) instruction. This restriction is not present in the NEWT implementa-
tion.
*/
bool NewT:: op_CSTEX(const opcode& opc) // CSTEX
{
	FUCTRACE;
	uint8_t t = c_.get(0,1);
	c_.set(0,1,Register(st_));
	st_ = (st_ & 0xFF00) | t;
	return false;
}

/** \brief INCPT
																		   Increment Pointer
INCPT

@param opc opcode included
	ptr <= ptr+
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
INCPT     | 1111_0111_00 | 1

\note	This is not a binary or decimal increment. The pointer increments to the next higher
digit position.
				 current ptr     next ptr        current digit -> next digit
					0000          0001             3 (Mantissa digit 0) -> 4
					0001          0010             4 (Mantissa digit 1) -> 5
					0010          0101             5 (Mantissa digit 2) -> 6
					0011          0110           10 (Mantissa digit 7) -> 11
					0100          1001             8 (mantissa digit 5) -> 9
					0101          1010             6 (Mantissa digit 3) -> 7
					0110          1101           11 (Mantissa digit 8) -> 12
					0111 Not used
					1000          0000          2 (Exponent Sign digit) -> 3
					1001          0011            9 (Mantissa digit 6) -> 10
					1010          0100             7 (Mantissa digit 4) -> 8
					1011          1110          13 (Mantissa sign digit) -> 0
					1100          1000            1 (Exponent digit 1) -> 2
					1101          1011           12 (Mantissa digit 9) -> 13
					1110          1100            0 (Exponent digit 0) -> 1
*/
bool NewT:: op_INCPT(const opcode& opc) // INCPT
{
	FUCTRACE;
//  0 > 1 > 2 > 5 > 10 > 4 > 9 > 3 > 6 > 13 > 11 > 14 > 12 > 8 > 0
//	static const digit inct[] =	{1,2,5,6,9,10,13,-1,0,3,4,14,8,11,12};
//	pt(inct[pt()]);
	pt((pt() + 1) % REG_SIZE);
	return false;
}

/** \brief RTN
													 Return from subroutine
RTN

@param opc opcode included
	PC <= STK0
			 STK0 <= STK1
			 STK1 <= STK2
			 STK2 <= STK3
			 STK3 <= 0000
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo 	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
RTN             | 1111_1000_00 | 1
*/
bool NewT:: op_RTN(const opcode& opc) // RTN
{
	FUCTRACE;
	pc_ = apop();
	return false;
}

/** \brief CSR
Shift Right C
CSR

@param opc opcode included Time Enable Field
	C<time_enable_field> <= C<time_enable_field> >> 1
\return	 false  => (carry)
\remarks	Dec/Hex  	Independent
\remarks	Turbo    	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
CSR TEF         | 1111_0TEF_10 |     1
*/
bool NewT:: op_CSR(const opcode& opc) // CSR
{
	FUCTRACE;
	unsigned f = first(opc);
	unsigned l = last(opc);
	c_.set(f, l, c_.get(f, l)>>4);
	return false;
}

/** \brief ASL
Shift Left A
ASL

@param opc opcode included Time Enable Field
	A<time_enable_field> <= A<time_enable_field> << 1
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent (no decimal adjust)
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
ASL TEF         | 1111_1TEF_10 |    1
*/
bool NewT:: op_ASL(const opcode& opc) // ASL
{
	FUCTRACE;
	a_.sl(first(opc),last(opc));
	return false;
}

/** \brief GOLC
																  Branch (Long) on Carry
GOLC

@param opc Erstes Befehlswort mit den unteren acht Adressbits.
@param addr Zweites Befehlswort mit den oberen acht Adressbits.
	if CY (PC <= jump_addr)
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GOLC jump_addr  | aaaa_aaaa_01 | 2
													 aaaa_aaaa_11
\note	The first word of the instruction contains bits 7-0 of the jump address, and the sec-
ond word of the instruction contains bits 15-8 of the jump address.
The sync signal is suppressed during the fetch of the second word of the instruction to pre-
vent external devices from incorrectly interpreting the contents of the isa_bus during the
second machine cycle as an instruction.
*/
bool NewT:: op_GOLC(const opcode& opc, const opcode& addr) // GOLC
{
	FUCTRACE;
	mcycles_++;
	if(carry_)
		pc_ = (addr.row() << 12) | (addr.col() << 8) | (opc.col() << 0) | (opc.row() << 4) ;

	return false;
}

/** \brief GOLNC
Branch (Long) on No Carry
GOLNC

@param opc Erstes Befehlswort mit den unteren acht Adressbits.
@param addr Zweites Befehlswort mit den oberen acht Adressbits.
	if !CY (PC <= jump_addr)
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GOLCNC jump_addr| aaaa_aaaa_01 | 2
													 aaaa_aaaa_10
\note	The first word of the instruction contains bits 7-0 of the jump address, and the sec-
ond word of the instruction contains bits 15-8 of the jump address.
The sync signal is suppressed during the fetch of the second word of the instruction to pre-
vent external devices from incorrectly interpreting the contents of the isa_bus during the
second machine cycle as an instruction.
*/
bool NewT:: op_GOLNC(const opcode& opc, const opcode& addr) // GOLNC
{
	FUCTRACE;
	mcycles_++;
	if(!carry_)
		pc_ = (addr.row() << 12) | (addr.col() << 8) | (opc.col() << 0) | (opc.row() << 4) ;
	return false;
}

/** \brief  GSUBC
														Branch (to Subroutine) on Carry
GSUBC

@param opc Erstes Befehlswort mit den unteren acht Adressbits.
@param addr Zweites Befehlswort mit den oberen acht Adressbits.
	if CY begin
				  STK3 <= STK2
				  STK2 <= STK1
				  STK1 <= STK0
				  STK0 <= PC
				  PC <= jump_addr
				  end
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GSUBC jump_addr | aaaa_aaaa_01 | 2
													 aaaa_aaaa_01
\note	The first word of the instruction contains bits 7-0 of the jump address, and the sec-
ond word of the instruction contains bits 15-8 of the jump address.
The sync signal is suppressed during the fetch of the second word of the instruction to pre-
vent external devices from incorrectly interpreting the contents of the isa_bus during the
second machine cycle as an instruction.
The PC pushed onto the return stack is the PC of the instruction following the second
word of this instruction.
If the instruction at jump_addr is NOP, it is automatically executed as RET to protect
against executing from a non-existent ROM.
*/
bool NewT:: op_GSUBC(const opcode& opc, const opcode& addr) // GSUBC
{
	FUCTRACE;
	mcycles_++;
	if(carry_)
	{
		apush(pc_);
		pc_ = (addr.row() << 12) | (addr.col() << 8) | (opc.col() << 0) | (opc.row() << 4) ;
		if(! (unsigned)romActive(pc_))
			pc_ = apop();
	}
	return false;
}

/** \brief GSUBNC
Branch (to Subroutine) on No Carry
GSUBNC

@param opc Erstes Befehlswort mit den unteren acht Adressbits.
@param addr Zweites Befehlswort mit den oberen acht Adressbits.
	if !CY begin
				  STK3 <= STK2
				  STK2 <= STK1
				  STK1 <= STK0
				  STK0 <= PC
				  PC <= jump_addr
				  end
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GSUB jump_addr  | aaaa_aaaa_01 | 2
													 aaaa_aaaa_00
\note	The first word of the instruction contains bits 7-0 of the jump address, and the sec-
ond word of the instruction contains bits 15-8 of the jump address.
The sync signal is suppressed during the fetch of the second word of the instruction to pre-
vent external devices from incorrectly interpreting the contents of the isa_bus during the
second machine cycle as an instruction.
The PC pushed onto the return stack is the PC of the instruction following the second
word of this instruction.
If the instruction at jump_addr is NOP, it is automatically executed as RET to protect
against executing from a non-existent ROM.
*/
bool NewT:: op_GSUBNC(const opcode& opc, const opcode& addr) // GSUBNC
{
	FUCTRACE;
	mcycles_++;
	if(!carry_)
	{
		apush(pc_);
		pc_ = (addr.row() << 12) | (addr.col() << 8) | (opc.col() << 0) | (opc.row() << 4) ;
		if(! (unsigned)romActive(pc_))
			pc_ = apop();
	}
	return false;
}

/** \brief GONC
Branch (Relative) on No Carry
GONC

@param opc opcode included relative offset
	if !CY (PC <= PC + rel_offset)
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GONC rel_offset | aaaa_aaa0_11 | 1
\note	The relative offset is a 7-bit 2’s complement number that is sign-extended to 16 bits
and added to the PC of this instruction if the CY flag is false. This allows a jump in the
range of -64 to +63 from the address of this instruction.
*/
bool NewT:: op_GONC(const opcode& opc) // GONC
{
	FUCTRACE;
	if(!carry_)
	{
		int dis = ((int)opc >> 3) & 0x3f;
		if (opc.row() > 7)
			dis -= 64;
		pc_ = pc_ + dis -1;
	}
	return false;
}

/** \brief GOC
																  Branch (Relative) on Carry
GOC

@param opc opcode included relative offset
	if CY (PC <= PC + rel_offset)
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GOC rel_offset  | aaaa_aaa1_11 | 1
\note	The relative offset is a 7-bit 2’s complement number that is sign-extended to 16 bits
and added to the PC of this instruction if the CY flag is true. This allows a jump in the
range of -64 to +63 from the address of this instruction.
*/
bool NewT:: op_GOC(const opcode& opc) // GOC
{
	FUCTRACE;
	int dis = ((int)opc >> 3) & 0x3f;
	if ((int)opc & 0x200)
		dis = dis - 64;
	if(carry_)
		pc_ = (int)pc_ + dis -1;
	return false;
}

bool NewT:: op_SD_equ_0(const opcode& opc) // SD=0
{
	FUCTRACE;
	st_ &= ~(1 << tmap(opc.row()));
	return false;
}
bool NewT:: op_SD_equ_1(const opcode& opc) // SD=1
{
	FUCTRACE;
	st_ |= (1 << tmap(opc.row()));
	return false;
}
bool NewT:: op_if_SD_eq_1(const opcode& opc) // ?SD=1
{
	FUCTRACE;
	return st_ & (1 << tmap(opc.row()));
}
bool NewT:: op_if_PT_eq_D(const opcode& opc) // ?PT=D
{
	FUCTRACE;
	return (int)pt() == tmap(opc.row());
}
bool NewT:: op_PT_equ_D(const opcode& opc) // PT=D
{
	FUCTRACE;
	pt(tmap(opc.row()));
	return false;
}
bool NewT:: op_if_Fd_eq_1(const opcode& opc) // ?Fd=1
{
	FUCTRACE;
	uint16_t flags = getst();
	return 	flags & (1 << tmap(opc.row()));
}
bool NewT:: op_RCRD(const opcode& opc) // RCRD
{
	FUCTRACE;
	int count, i, j;
	Register t;
	count = tmap(opc.row());
	for (i = 0; i < REG_SIZE; i++)
	{
		j = (i + count) % REG_SIZE;
		t.set(i, c_.get(j));
	}
	c_ = t;
	return false;
}

/** \brief LC
Load Constant
LC

@param opc opcode included immediate nibble
	C<ptr> <= nnnn
			   ptr <= ptr-1
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo   	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
LC n     | nnnn_0100_00 | 1
\note	The pointer decrements to the next lower digit position.
				 current ptr     next ptr       current digit -> next digit
					0000          1000            3 (Mantissa digit 0) -> 2
					0001          0000            4 (Mantissa digit 1) -> 3
					0010          0001            5 (Mantissa digit 2) -> 4
					0011          1001           10 (Mantissa digit 7) -> 9
					0100          1010            8 (mantissa digit 5) -> 7
					0101          0010            6 (Mantissa digit 3) -> 5
					0110          0011           11 (Mantissa digit 8) -> 10
					1000          1100          2 (Exponent Sign digit) -> 1
					1001          0100            9 (Mantissa digit 6) -> 8
					1010          0101            7 (Mantissa digit 4) -> 6
					1011          1101         13 (Mantissa sign digit) -> 12
					1100          1110            1 (Exponent digit 1) -> 0
					1101          0110           12 (Mantissa digit 9) -> 11
					1110          1011           0 (Exponent digit 0) -> 13
*/
bool NewT:: op_LC(const opcode& opc) // LC
{
	FUCTRACE;
	c_.set(pt(), opc.row());
	pt((pt() ? (int)pt():REG_SIZE) -1);
	return false;
}

/** \brief SELPF
																			   Select Peripheral
SELPF

@param opc opcode included peripheral number
	transfer control to peripheral n
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically fetched and executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
SELPF n         | nnnn_1001_00 | 2 or more

\note	This instruction transfers control from the CPU to an intelligent peripheral. The
CPU continues to fetch instructions, incrementing the PC with each fetch, but in general
ignores the instructions fetched from the isa_bus. Control is returned to the CPU when the
instruction fetched has the LSB set to one. All of these fetches are executed at normal bus
speed, including the first fetch after control is returned to the CPU.
Two instructions are available to transfer information from the peripheral back to the
CPU: First, the ?PFLGn=1 instruction transfers the contents of one of sixteen flags inter-
nal to the peripheral back to the CY flag during the first clock cycle of the following
instruction (which is executed by the CPU). Second, the C=DATAPn instruction sets the
data_bus as an input and the contents of the data_bus during the execution of this
instruction is loaded into the C register. With these two instructions, either status informa-
tion or data may be communicated from the peripheral to the CPU.

00 No peripheral enabled
FB Timer
FC Card Reader
FD Display
FE Wand
10 Special display for halfnut versions
*/

bool NewT::op_SELPF(const opcode& opc) // SELPF
{
	FUCTRACE;
	if(opc.row())
	{
		selpf_ = dev(opc.row());
		if(!selpf_)
			cerr << "SelPF " << opc << " no device!" << endl;
	}
	else
		selpf_ = 0;
	return false;
}



/** \brief REGN=C
																			 Load Register from C
REGN=C

@param opc opcode included register number
	reg_addr <= {reg_addr[11:4], nnnn}
	REG[reg_addr] <= C
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
			Independent for valid register address; fetched and executed at bus speed for an unimple-
\remarks	Turbo
			   mented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
REGN=C n        | nnnn_1010_00 | 1

\note	Bits 11-4 of the register address must have been previously loaded into reg_addr by
a DADD=C instruction. The data is actually written to the parallel memory bus using the
RAM chip select.
The value nnnn replaces the least significant four bits of the current value in the latched
register address reg_addr.
*/
bool NewT::op_REGN_equ_C(const opcode& opc) // REGN=C
{
	FUCTRACE;
	unsigned n = opc.row();
	reg_addr_ = (reg_addr_ & ~0xF) | n;
	hram_t    pRam = ram(reg_addr_);

	if (pRam != ram_.end() && device_)
		cerr << "warning: REGN=C conflicting write RAM " << reg_addr_
			 << " PF " << device_
			 << " reg " << n;

#ifdef WARN_STRAY_WRITE
	else
		if (!pRam && !device_)
			cerr << "warning: stray write RAM " << reg_addr_
				 << " PF " << device_
				 << " reg " << n;
#endif

	if(pRam != ram_.end())
		pRam->second = c_;
	if( device_)
		device_->set(n, c_);



	return false;
}

/** \brief C=REGN
																		   Load C From Register
C=REGN

@param opc opcode included register number
	reg_addr <= {reg_addr[11:4], nnnn}
			   C <= REG[reg_addr]
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
			Independent for valid register address; fetched and executed at bus speed for an unimple-
\remarks	Turbo
			   mented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
C=REGN n     | nnnn_1110_00 | 1
\note	Bits 11-4 of the register address must have been previously loaded into reg_addr by
a DADD=C instruction. The data is actually loaded from the parallel memory bus using
the RAM chip select.
As discussed in the Memory Organization chapter, there are unimplemented areas in the
register map in 41C mode. Accessing an unimplemented register causes the data_bus to
remain floating, allowing an external device to drive the data_bus.
Only fifteen encodings are valid for nnnn. The all zeros case is the C=DATA instruction,
with indirect register addressing.
*/
bool NewT::op_C_equ_REGN(const opcode& opc) // C=REGN
{
	FUCTRACE;
	unsigned n = opc.row();
	reg_addr_ = (reg_addr_ & ~0xF) | n;

	hram_t pRam = ram(reg_addr_);

	if (pRam != ram_.end() && device_)
	{
		cerr << "warning: C=REGN conflicting read RAM "
			 << reg_addr_
			 << " PF " << device_
			 << " reg " << n;
	}

	if(pRam != ram_.end())
		c_ = pRam->second;
	if( device_)
		c_ = device_->get(n);


	return false;
}

/** \brief C=DATA
	C=DATA Load C From Register (Indirect)

@param opc opcode
	C <= REG[reg_addr]
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent for valid register address; fetched and executed at bus speed for an unimplemented register or a peripheral register.


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 C=DATA     | 0000_1110_00 |      1

\note	The register address must have been previously loaded into reg_addr by a
DADD=C instruction. The data is actually loaded from the parallel memory bus using the
RAM chip select.
As discussed in the Memory Organization chapter, there are unimplemented areas in the
register map in 41C mode. Accessing an unimplemented register causes the data_bus to
remain floating, allowing an external device to drive the data_bus.
*/
bool NewT::op_C_equ_DATA(const opcode& opc) // C=DATA
{
	FUCTRACE;

	hram_t pRam = ram(reg_addr_);

	if (pRam != ram_.end() && device_)
	{
		cerr << "warning: C=DATA conflicting read RAM " << reg_addr_
			 << " PF " << device_;
	}

	if(pRam != ram_.end())
		c_ = pRam->second;
	if( device_)
		c_ = device_->get(0x10);

	return false;
}


/** \brief DADD=C
Load Register address from C
DADD=C

@param opc opcode included
	reg_addr <= C<2:0>
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
DADD=C     | 1001_1100_00 | 1
*/
//bool NewT:: op_DADD_equ_C(const opcode& opc) // DADD=C
//{
//}

bool NewT::op_DADD_equ_C(const opcode& opc) // DADD=C
{
	FUCTRACE;
	reg_addr_ = c_.get(0,2);
	device_ =  0;
	return false;
}

/** \brief DATA=C
																		   Load Register from C
DATA=C

@param opc opcode included
	REG[reg_addr] <= C
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent for valid register address; fetched and executed at bus speed for an unimple-
			  mented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
DATA=C     | 1011_1100_00 | 1
\note	The register address must have been previously loaded into reg_addr by a
DADD=C instruction. The data is actually written to the parallel memory bus using the
RAM chip select.
*/
bool NewT::op_DATA_equ_C(const opcode& opc) // DATA=C
{
	FUCTRACE;
	hram_t pRam = ram(reg_addr_);


	if (pRam != ram_.end() && device_)
		cerr << "warning: DATA=C conflicting write RAM " << reg_addr_
			 << " PF " << device_;

#ifdef WARN_STRAY_WRITE
	else
		if (!pRam && !device_)
			cerr << "warning: stray write RAM " << reg_addr_
				 << " PF " << device_;
#endif

	if(pRam != ram_.end())
		pRam->second =  c_;

	if( device_)
		device_->set(0x10, c_);

	return false;
}



/*
Note: This instruction is a NOP for the processor, but is interpreted by peripheral devices
to perform the chip select function. The peripheral chip select remains active until another
PFAD=C instruction selects a different peripheral. Peripheral devices decode the least-sig-
nificant byte on the data_bus according to the following table:
dev_addr_
	  0xF0 NEWT On-chip Port
	  0xFB Timer
	  0xFC Card Reader
	  0xFD LCD Display Driver
	  0xFE Wand
*/
bool NewT::op_PFAD_equ_C(const opcode& opc) // PFAD=C
{
	FUCTRACE;
	device_ = dev(c_.get(0, 1));
	return false;
}

bool NewT:: op_invalid(const opcode& opc)
{
	FUCTRACE;
	return false;
}



NewTPeriphery* 	NewT::dev(address_t addr)
{
	map<address_t, NewTPeriphery* >::iterator it;

	it = dev_.find(addr);
	return it != dev_.end() ? it->second : 0;
}

opcode NewT::rom(page_t page, bank_t bank, address_t addr) const
{
	hrom_t cit = rom_[page][bank].find(addr);
	return cit != rom_[page][bank].end() ? cit->second: opcode(0);
}

opcode NewT::rom(bank_t bank, address_t pc) const
{
	page_t page = (page_t) ( pc / PAGESIZE);
	return page < MAX_PAGE ? rom( page, bank, pc % PAGESIZE) : opcode(0);
}

NewT::bank_t NewT::activeBank(address_t pc) const
{
	return activeBanks_[pc / PAGESIZE];
}

opcode NewT::romActive(address_t pc) const
{
	return rom(activeBank(pc),pc);
}

void NewT::setRomBankGroup(unsigned page,unsigned group)
{
	if(page>=MAX_PAGE) throw std::out_of_range("ROM-Seite");
	bankGroups_[page]=group;
}

void NewT::resetRomBanks()
{
	activeBanks_.fill(Bank1);
	bank_=Bank1;
}

void NewT::switchRomBank(bank_t bank)
{
	bank_=bank;
	unsigned source=address_t(pc_-1)/PAGESIZE;
	unsigned target=source==3?5:source;
	unsigned group=bankGroups_[target];
	for(unsigned page=0;page<MAX_PAGE;++page)
		if((page==target || (group && bankGroups_[page]==group)) && !rom_[page][bank].empty())
			activeBanks_[page]=bank;
}

NewT::hram_t NewT::ram(address_t addr)
{
	return ram_.find(addr);
}


address_t NewT::step(void)
{
	trace(activeBank(pc_), pc_);
	return process(romActive(pc_++));
}

address_t NewT::apop(void)
{
	address_t res = stack_[stacktop_];
	stack_[stacktop_++] = 0;
	stacktop_ %= STACK_DEPTH;
	return res;
}

void NewT::apush(address_t addr)
{

	if(!stacktop_)
		stacktop_ = STACK_DEPTH;
	stacktop_--;
	stack_[stacktop_] = addr;
}

uint16_t NewT::getst(void) const
{
	uint16_t res = 0;
	map<address_t, NewTPeriphery* >::const_iterator it;
	for(it = dev_.begin(); it != dev_.end(); it++)
		res |= it->second->st(it->second == device_);
	return res;
}

/** \brief map from high opcode bits to register index */
//                            0  1  2   3  4  5   6   7  8  9 10  11 12  13 14  15
const int NewT::tmap_[15] =	{ 3, 4, 5, 10, 8, 6, 11, -1, 2, 9, 7, 13, 1, 12, 0 };
const int NewT::itmap_[14]= { 0xE, 0xC, 0x8, 0x0, 0x1, 0x2, 0x5, 0xA, 0x4, 0x9, 0x3, 0x6, 0xD, 0xB };

address_t NewT::process(opcode opc)
{
	mcycles_++;

	// conntrolled by periphery
	if( selpf_)
	{
		bool endctrl;
		carry_ = selpf_->ropc(endctrl, opc, c_);
		if(endctrl)
			selpf_ = 0;
#ifdef PERIPHERY_TRACE
		cerr << "periphery " << opc << "end=" << endctrl << ", cy " << carry_ << ", c " << c_ << endl;
#endif
		return pc_;
	}

	switch(opc.set())
	{
	case 0:
		switch(opc.col())
		{
		case 0:
			switch (opc.row())
			{
			case 0: /* OPC_0000_0000_00 */ carry_ = op_NOP(opc); 	break; //NOP
			case 1: /* OPC_0001_0000_00 */ carry_ = op_WROM(opc); 	break; //WROM
			case 2: /* OPC_0010_0000_00 */ carry_ = op_invalid(opc); break; //
			case 3: /* OPC_0011_0000_00 */ carry_ = op_invalid(opc); break; //
			case 4: /* OPC_0100_0000_00 */ carry_ = op_ENROM1(opc); break; //ENROM1
			case 5: /* OPC_0101_0000_00 */ carry_ = op_ENROM3(opc); break; //ENROM3
			case 6: /* OPC_0110_0000_00 */ carry_ = op_ENROM2(opc); break; //ENROM2
			case 7: /* OPC_0111_0000_00 */ carry_ = op_ENROM4(opc); break; //ENROM4
			case 8: /* OPC_1000_0000_00 */ carry_ = op_invalid(opc); break; //
			case 9: /* OPC_1001_0000_00 */ carry_ = op_invalid(opc); break; //
			case 10:/* OPC_1010_0000_00 */ carry_ = op_invalid(opc); break; //
			case 11:/* OPC_1011_0000_00 */ carry_ = op_invalid(opc); break; //
			case 12:/* OPC_1100_0000_00 */ carry_ = op_invalid(opc); break; //
			case 13:/* OPC_1101_0000_00 */ carry_ = op_invalid(opc); break; //
			case 14:/* OPC_1110_0000_00 */ carry_ = op_invalid(opc); break; //
			case 15:/* OPC_1111_0000_00 */ carry_ = op_invalid(opc); break; //
			}
			break;
		case 1:
		{
			if(7 != (opc.row() & 7)) 	// OPC_dddd_0001_00:
				carry_ = op_SD_equ_0(opc); //SD=0
			else if(!(opc.row() & 8)) 	//OPC_0111_0001_00:
				carry_ = op_invalid(opc);
			else 					// OPC_1111_0001_00:
				carry_ = op_CLRST(opc); //CLRST
		}
			break;
		case 2:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0010_00:
				carry_ = op_SD_equ_1(opc); //SD=1
			else if(!(opc.row() & 8))	// OPC_0111_0010_00:
				carry_ = op_invalid(opc);
			else					// OPC_1111_0010_00:
				carry_ = op_RSTKB(opc); //RSTKB
		}
			break;
		case 3:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0011_00
				carry_ = op_if_SD_eq_1(opc);//?SD=1
			else if(!(opc.row() & 8))	// OPC_0111_0011_00
				carry_ = op_invalid(opc);
			else					// OPC_1111_0011_00
				carry_ = op_CHKKB(opc);//CHKKB
		}
			break;
		case 4:
		{
			// OPC_nnnn_0100_00:
			carry_ = op_LC(opc); //LC
		}
			break;
		case 5:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0101_00:
				carry_ = op_if_PT_eq_D(opc);//?PT=D
			else if(!(opc.row() & 8))// OPC_0111_0101_00:
				carry_ = op_invalid(opc);
			else// OPC_1111_0101_00:
				carry_ = op_DECPT(opc);//DECPT
		}
			break;
		case 6:
			switch (opc.row())
			{
			case 0: /* OPC_0000_0110_00 */ carry_ = op_invalid(opc); break; //
			case 1: /* OPC_0001_0110_00 */ carry_ = op_G_equ_C(opc); break; //G=C
			case 2: /* OPC_0010_0110_00 */ carry_ = op_C_equ_G(opc); break; //C=G
			case 3: /* OPC_0011_0110_00 */ carry_ = op_CGEX(opc); break; //CGEX
			case 4: /* OPC_0100_0110_00 */ carry_ = op_invalid(opc); break; //
			case 5: /* OPC_0101_0110_00 */ carry_ = op_M_equ_C(opc); break; //M=C
			case 6: /* OPC_0110_0110_00 */ carry_ = op_C_equ_M(opc); break; //C=M
			case 7: /* OPC_0111_0110_00 */ carry_ = op_CMEX(opc); break; //CMEX
			case 8: /* OPC_1000_0110_00 */ carry_ = op_invalid(opc); break; //
			case 9: /* OPC_1001_0110_00 */ carry_ = op_F_equ_SB(opc); break; //F=SB
			case 10:/* OPC_1010_0110_00 */ carry_ = op_SB_equ_F(opc); break; //SB=F
			case 11:/* OPC_1011_0110_00 */ carry_ = op_FEXSB(opc); break; //FEXSB
			case 12:/* OPC_1100_0110_00 */ carry_ = op_invalid(opc); break; //
			case 13:/* OPC_1101_0110_00 */ carry_ = op_ST_equ_C(opc); break; //ST=C
			case 14:/* OPC_1110_0110_00 */ carry_ = op_C_equ_ST(opc); break; //C=ST
			case 15:/* OPC_1111_0110_00 */ carry_ = op_CSTEX(opc); break; //CSTEX
			}
			break;
		case 7:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_0111_00:
				carry_ = op_PT_equ_D(opc); //PT=D
			else if(!(opc.row() & 8))	// OPC_0111_0111_00:
				carry_ = op_invalid(opc);
			else					// OPC_1111_0111_00:
				carry_ = op_INCPT(opc); //INCPT
		}
			break;
		case 8:
			switch(opc.row())
			{
			case 0: /*OPC_0000_1000_00 */ carry_ = op_SPOPND(opc); break; //SPOPND
			case 1: /*OPC_0001_1000_00 */ carry_ = op_POWOFF(opc); break; //POWOFF
			case 2: /*OPC_0010_1000_00 */ carry_ = op_SELP(opc); break; //SELP
			case 3: /*OPC_0011_1000_00 */ carry_ = op_SELQ(opc); break; //SELQ
			case 4: /*OPC_0100_1000_00 */ carry_ = op_if_P_eq_Q(opc); break; //?P=Q
			case 5: /*OPC_0101_1000_00 */ carry_ = op_if_LLD(opc); break; //?LLD
			case 6: /*OPC_0110_1000_00 */ carry_ = op_CLRABC(opc); break; //CLRABC
			case 7: /*OPC_0111_1000_00 */ carry_ = op_GOTOC(opc); break; //GOTOC
			case 8: /*OPC_1000_1000_00 */ carry_ = op_C_equ_KEYS(opc); break; //C=KEYS
			case 9: /*OPC_1001_1000_00 */ carry_ = op_SETHEX(opc); break; //SETHEX
			case 10: /*OPC_1010_1000_00 */ carry_ = op_SETDEC(opc); break; //SETDEC
			case 11: /*OPC_1011_1000_00 */ carry_ = op_DISOFF(opc); break; //DISOFF
			case 12: /*OPC_1100_1000_00 */ carry_ = op_DISTOG(opc); break; //DISTOG
			case 13: /*OPC_1101_1000_00 */ carry_ = op_RTNC(opc); break; //RTNC
			case 14: /*OPC_1110_1000_00 */ carry_ = op_RTNNC(opc); break; //RTNNC
			case 15: /*OPC_1111_1000_00 */ carry_ = op_RTN(opc); break; //RTN
			}
			break;
		case 9:
		{
			// OPC_nnnn_1001_00:
			carry_ = op_SELPF(opc); //SELPF
		}
			break;
		case 10:
		{
			// OPC_nnnn_1010_00:
			carry_ = op_REGN_equ_C(opc); //REGN=C
		}
			break;
		case 11:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_1011_00:
				carry_ = op_if_Fd_eq_1(opc);  //?Fd=1
			else 					// OPC_0111_1011_00: OPC_1111_1011_00:
				carry_ = op_invalid(opc);
		}
			break;
		case 12:
			switch (opc.row())
			{
			case 0: /*OPC_0000_1100_00 */ carry_ = op_invalid(opc); break; //
			case 1: /*OPC_0001_1100_00 */ carry_ = op_N_equ_C(opc); break; //N=C
			case 2: /*OPC_0010_1100_00 */ carry_ = op_C_equ_N(opc); break; //C=N
			case 3: /*OPC_0011_1100_00 */ carry_ = op_CNEX(opc); break; //CNEX
			case 4: /*OPC_0100_1100_00 */ carry_ = op_LDI(opc); break; //LDI
			case 5: /*OPC_0101_1100_00 */ carry_ = op_STK_equ_C(opc); break; //STK=C
			case 6: /*OPC_0110_1100_00 */ carry_ = op_C_equ_STK(opc); break; //C=STK
			case 7: /*OPC_0111_1100_00 */ carry_ = op_invalid(opc); break; //
			case 8: /*OPC_1000_1100_00 */ carry_ = op_GOKEYS(opc); break; //GOKEYS
			case 9: /*OPC_1001_1100_00 */ carry_ = op_DADD_equ_C(opc); break; //DADD=C
			case 10: /*OPC_1010_1100_00 */ carry_ = op_CLRDATA(opc); break; //CLRDATA
			case 11: /*OPC_1011_1100_00 */ carry_ = op_DATA_equ_C(opc); break; //DATA=C
			case 12: /*OPC_1100_1100_00 */ carry_ = op_CXISA(opc); break; //CXISA
			case 13: /*OPC_1101_1100_00 */ carry_ = op_C_equ_C_or_A(opc); break; //C=C|A
			case 14: /*OPC_1110_1100_00 */ carry_ = op_C_equ_C_and_A(opc); break; //C=C&A
			case 15: /*OPC_1111_1100_00 */ carry_ = op_PFAD_equ_C(opc); break; // PFAD=c
			}
			break;
		case 13:
		{
			// OPC_nnnn_1101_00:
			carry_ = op_invalid(opc);
		}
			break;
		case 14:
		{
			if(!opc.row())	// OPC_0000_1110_00:
				carry_ = op_C_equ_DATA(opc); //C=DATA
			else			// OPC_nnnn_1110_00:
				carry_ = op_C_equ_REGN(opc); //C=REGN
		}
			break;
		case 15:
		{
			if(7 != (opc.row() & 7))	// OPC_dddd_1111_00:
				carry_ = op_RCRD(opc); //RCRD
			else if(!(opc.row() & 8))	// OPC_0111_1111_00:
				carry_ = op_WCMD(opc); //WCMD
			else					//OPC_1111_1111_00:
				carry_ = op_invalid(opc);
		}
			break;
		}
		break;
	case 1:
	{
		// OPC_aaaa_aaaa_01
		opcode addr = romActive(pc_++);
		switch(addr.set())
		{
		case 3: // OPC_aaaa_aaaa_01:
			carry_ = op_GOLC(opc,addr); //GOLC
			break;
		case 2: // OPC_aaaa_aaaa_01:
			carry_ = op_GOLNC(opc,addr);  //GOLNC
			break;
		case 1: // OPC_aaaa_aaaa_01:
			carry_ = op_GSUBC(opc,addr); //GSUBC
			break;
		case 0: // OPC_aaaa_aaaa_00:
			carry_ = op_GSUBNC(opc,addr); //GSUBNC
			break;
		}
	}
		break;
	case 2:
		switch (opc.row())
		{
		case 0: // OPC_0000_0ttt_10:OPC_0000_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_A_equ_0(opc): //A=0
						 op_B_equ_0(opc); //B=0
			break;
		case 1: // OPC_0001_0ttt_10:OPC_0001_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_C_equ_0(opc) : //C=0
						 op_ABEX(opc); //ABEX
			break;
		case 2: // OPC_0010_0ttt_10:OPC_0010_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_B_equ_A(opc) : //B=A
						 op_ACEX(opc); //ACEX
			break;
		case 3: // OPC_0011_0ttt_10:OPC_0011_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_C_equ_B(opc) : //C=B
						 op_BCEX(opc); //BCEX
			break;
		case 4: // OPC_0100_0ttt_10:OPC_0100_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_A_equ_C(opc) : //A=C
						 op_A_equ_A_add_B(opc); //A=A+B
			break;
		case 5: // OPC_0101_0ttt_10:OPC_0101_1ttt_10
			carry_ = false;
			carry_ = (!(8 & opc.col())) ?
						 op_A_equ_A_add_C(opc) : //A=A+C
						 op_A_equ_A_add_1(opc); //A=A+1
			break;
		case 6: // OPC_0110_0ttt_10:OPC_0110_1ttt_10
			carry_ = false;
			carry_ = (!(8 & opc.col())) ?
						 op_A_equ_A_sub_B(opc) : //A=A-B
						 op_A_equ_A_sub_1(opc);//A=A-1
			break;
		case 7: // OPC_0111_0ttt_10:OPC_0111_1ttt_10
			carry_ = false;
			carry_ = (!(8 & opc.col())) ?
						 op_A_equ_A_sub_C(opc) : //A=A-C
						 op_C_equ_C_add_C(opc);//C=C+C
			break;
		case 8: // OPC_1000_0ttt_10:OPC_1000_1ttt_10
			carry_ = false;
			carry_ = (!(8 & opc.col())) ?
						 op_C_equ_A_add_C(opc) : //C=A+C
						 op_C_equ_C_add_1(opc);//C=C+1
			break;
		case 9: // OPC_1001_0ttt_10:OPC_1001_1ttt_10
			carry_ = false;
			carry_ = (!(8 & opc.col())) ?
						 op_C_equ_A_sub_C(opc) : //C=A-C
						 op_C_equ_C_sub_1(opc); //C=C-1
			break;
		case 10: // OPC_1010_0ttt_10:OPC_1010_1ttt_10
			carry_ = false;
			carry_ = (!(8 & opc.col())) ?
						 op_C_equ_0_sub_C(opc) : //C=-C
						 op_C_equ_0_sbc_C_sub_1(opc); //f
			break;
		case 11: // OPC_1011_0ttt_10:OPC_1011_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_if_B_neq_0(opc) : //?B#0
						 op_if_C_neq_0(opc); //?C#0
			break;
		case 12: // OPC_1100_0ttt_10:OPC_1100_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_if_A_less_C(opc) : //?A<C
						 op_if_A_less_B(opc);//?A<B
			break;
		case 13: // OPC_1101_0ttt_10:OPC_1101_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_if_A_neq_0(opc) : //?A#0
						 op_if_A_neq_C(opc);//?A#C
			break;
		case 14: // OPC_1110_0ttt_10:OPC_1110_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_ASR(opc) : //ASR
						 op_BSR(opc); //BSR
			break;
		case 15: // OPC_1111_0ttt_10:OPC_1111_1ttt_10
			carry_ = (!(8 & opc.col())) ?
						 op_CSR(opc) : //CSR
						 op_ASL(opc); //ASL
			break;
		}
		break;
	case 3:
	{
		// OPC_aaaa_aaa0_11:OPC_aaaa_aaa1_11
		carry_ = !(1 & opc.col()) ?
					 op_GONC(opc) : //GONC
					 op_GOC(opc); //GOC
	}
		break;
	}
	return 0;
}


ostream& operator << (ostream& os, const NewT& nut)
{
#define LINEBRK << endl

	os << showbase
	   << "cy " << setw(1) << (unsigned)(nut.carry_)		LINEBRK
	   << "ra " << nut.a_									LINEBRK
	   << "rb " << nut.b_									LINEBRK
	   << "rc " << nut.c_									LINEBRK
	   << "rm " << nut.m_									LINEBRK
	   << "rn " << nut.n_									LINEBRK
	   << "rg " << (unsigned)nut.g_[0] << ' ' << (unsigned)nut.g_[1] LINEBRK
	   << "ba " << dec << setw(2) << (unsigned) nut.numbase_ LINEBRK
	   << "st 0x" << noshowbase << hex << setw(4) << setfill('0') << nut.st_ LINEBRK

	   << "sp " << dec << nut.stacktop_ << " 0x"
	   << hex << setw(4) << setfill('0') << nut.stack_[0] << " 0x"
	   << hex << setw(4) << setfill('0') << nut.stack_[1] << " 0x"
	   << hex << setw(4) << setfill('0') << nut.stack_[2] << " 0x"
	   << hex << setw(4) << setfill('0') << nut.stack_[3]	LINEBRK

	   << "fo " << hex << setw(2) << setfill('0') << (unsigned)nut.fo_ LINEBRK
	   << "pt " << (char)(nut.pqsel_ ? 'q' : 'p')			LINEBRK
	   << "px " << dec << setw(2) << setfill(' ') << (unsigned)nut.p()	LINEBRK
	   << "qx " << dec << setw(2) << setfill(' ') << (unsigned)nut.q()
	   << endl << "END" << endl;
		return os;
#undef LINEBRK
}

istream& operator >> (istream& is, NewT& nut)
{
	NutRegister a(nut.a_), b(nut.b_), c(nut.c_), m(nut.m_), n(nut.n_);
	unsigned carry = nut.carry_, g0 = nut.g_[0], g1 = nut.g_[1];
	unsigned base = nut.numbase_, status = nut.st_, top = nut.stacktop_;
	unsigned flags = nut.fo_, p = nut.p(), q = nut.q();
	address_t stack[STACK_DEPTH];
	memcpy(stack, nut.stack_, sizeof stack);
	char selected = nut.pqsel_ ? 'q' : 'p';
	string line;
	while(getline(is, line))
	{
		istringstream row(line);
		string name;
		if(!(row >> name)) continue;
		if(name == "END")
		{
			if(carry > 1 || g0 > 15 || g1 > 15 || (base != 10 && base != 16) ||
				status > 0x3FFF || top >= STACK_DEPTH || flags > 0xFF ||
				p >= REG_SIZE || q >= REG_SIZE || (selected != 'p' && selected != 'q'))
				break;
			nut.a_ = a; nut.b_ = b; nut.c_ = c; nut.m_ = m; nut.n_ = n;
			nut.carry_ = carry; nut.g_[0] = g0; nut.g_[1] = g1;
			nut.numbase_ = base; nut.st_ = status; nut.stacktop_ = top;
			nut.fo_ = flags; nut.p(p); nut.q(q); nut.pqsel_ = selected == 'q';
			memcpy(nut.stack_, stack, sizeof stack);
			return is;
		}
		if(name == "cy") row >> carry;
		else if(name == "ra") row >> a;
		else if(name == "rb") row >> b;
		else if(name == "rc") row >> c;
		else if(name == "rm") row >> m;
		else if(name == "rn") row >> n;
		else if(name == "rg") row >> hex >> g0 >> g1;
		else if(name == "ba") row >> base;
		else if(name == "st") row >> hex >> status;
		else if(name == "sp") row >> top >> hex >> stack[0] >> stack[1] >> stack[2] >> stack[3];
		else if(name == "fo") row >> hex >> flags;
		else if(name == "pt") row >> selected;
		else if(name == "px") row >> p;
		else if(name == "qx") row >> q;
		else break;
		if(!row) break;
	}
	is.setstate(ios::failbit);
	return is;
}

istream& operator >> (istream& is, opcode& o)
{
	unsigned value = 0;
	if(is >> hex >> value)
	{
		if(value > 0x3FF) is.setstate(ios::failbit);
		else o.val = value;
	}
	return is;
}

ostream& operator << (ostream &os, const opcode& opc)
{
	os	<< noshowbase << hex << setw(3) << setfill('0') << (unsigned) opc << " ; " << dec << setw(1)
		<< ((opc.row()>>3)&1)
		<< ((opc.row()>>2)&1)
		<< ((opc.row()>>1)&1)
		<< ((opc.row()>>0)&1) << '_'
		<< ((opc.col()>>3)&1)
		<< ((opc.col()>>2)&1)
		<< ((opc.col()>>1)&1)
		<< ((opc.col()>>0)&1) << '_'
		<< ((opc.set()>>1)&1)
		<< ((opc.set()>>0)&1);
	return os;
}

void NewT::dumpnut(ostream&os) const
{
	#define SSIZE 14
	int i;

#define PC pc_

#include "../dbg.c"

	os   << dec << setw(6) << dd
		 << " pc=" << hex << setw(4) << setfill('0') << (unsigned)pc_ << ' ' << setw(3) << (unsigned)romActive(pc_)
		 << " a=" << hex << setw(14) << setfill('0') << (regvalue_t) a_
		 << " b=" << hex << setw(14) << setfill('0') << (regvalue_t) b_
		 << " c=" << hex << setw(14) << setfill('0') << (regvalue_t) c_
		 << " m=" << hex << setw(14) << setfill('0') << (regvalue_t) m_
		 << " n=" << hex << setw(14) << setfill('0') << (regvalue_t) n_
		 << " pt=" << (char)(!pqsel_ ? 'p' : 'q')
		 << " p=" << hex << setw(2) << setfill('0') << (unsigned)pq_[P]
		 << " q=" << hex << setw(2) << setfill('0') << (unsigned)pq_[Q]
		 << " s=";

	for(i = SSIZE-1;i >= 0; i--)
		os << (char) (st_ & (1 << i) ? '1':'0');

	os   << " g=" << hex << setw(2) << setfill('0') << (unsigned)g_[0]
				  << hex << setw(2) << setfill('0') << (unsigned)g_[1]
		 << " fo=" << hex << setw(2) << setfill('0') << (unsigned)fo_
		 << " ab=" << hex << setw(2) << setfill('0') << (unsigned)numbase_
		 << " cy=" << hex << setw(2) << setfill('0') << (unsigned)carry_
		// << " st=" << hex << setw(1) << setfill('0') << (unsigned)stacktop_
			;

	for(i = 0; i < STACK_DEPTH; i++)
		os << ' ' << hex << setw(4) << setfill('0') << (unsigned)stack_[(i+stacktop_) % STACK_DEPTH];

	os << endl;

}

} // namespace NEWT
