/**
 * @file
 * @brief NUT-Prozessorkern und Befehlsdekodierung.
 * @ingroup core
 */
#ifndef NEWTCORE_H
#define NEWTCORE_H

#include "NutRegister.h"
#include "NewTPeriphery.h"

#include <map>
#include <array>
#include <exception>
#include <cassert>

namespace NEWT {

using namespace std;

#define STACK_DEPTH 4
#define NUTVERSION "NewT 2.1.1"


typedef enum {
	PF_NONE,			//	00 No peripheral enabled
	PF_TIMER = 0xFB,	//  FB Timer
	PF_CARD  = 0xFC,	//  FC Card Reader
	PF_DISPLAY= 0xFD,	//	FD Display
	PF_WAND = 0xFE,		//	FE Wand
	PF_HNDDISPLAY =0x10,//	10 Special display for halfnut versions
}peripheryID_t;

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

/*! class opcode
 * 10 bit opcodes composed of the following parts
 * rrrrcCCCss
 * r  = row
 * cC = col
 * s  = set
 * C  = tef
 */
/**
 * @brief Dekodiersicht auf ein 10-Bit-NUT-Befehlswort.
 * @ingroup core
 * Das Layout besteht aus zwei Set-Bits, vier Spalten- und vier Zeilenbits;
 * das Time-Enable-Feld überlagert einen Teil der Spaltenbits.
 */
class opcode
{
public:
	/**
	 * @brief Initialisiert die Befehlsbits; der Aufrufer liefert gültige 10-Bit-Werte.
	 */
	opcode(uint16_t i=0):val(i){}

	/**
	 * @brief Liefert das Befehlsset 0..3.
	 */
	digit set() const { return set_;}
	/**
	 * @brief Liefert die Opcode-Spalte 0..15.
	 */
	digit col() const { return col_;}
	/**
	 * @brief Liefert die Opcode-Zeile 0..15.
	 */
	digit row() const { return row_;}
	/**
	 * @brief Liefert die Registerfeldauswahl der Arithmetikbefehle.
	 */
	tef_t tef() const { return (tef_t) tef_;}

	/**
	 * @brief Schreibt Opcode und Bitdarstellung für Tabellen und Diagnosen.
	 */
	friend ostream& operator << (ostream& os, const opcode& o);
	/**
	 * @brief Liest einen Hex-Opcode; Werte über 0x3FF setzen failbit.
	 */
	friend istream& operator >> (istream& is,       opcode& o);

	/**
	 * @brief Liefert das unveränderte gespeicherte Befehlswort.
	 */
	operator unsigned () const {return val;};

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
			:2,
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

#define PAGESIZE 4096

/* TODO:
 * CPU SPECIAL CASES
 * The bankswitching scheme has several special cases that are not well documented.
 * If the PC is in page 3 or page 5, and ENBANK2 is executed, page 5 bank 2 is enabled.
 * If an ENBANK is executed in pages 8 to F, it affects both banks of the current
 * port: 8-9 A-B, etc.
 * If a NCXQ instruction is executed and there is no ROM at that address, the PC is only
 * incremented by 2.
 * The HEPAX ROM uses ENBANK3 and ENBANK4. These are emulated for pages 5 to F.
 * When a POWOFF is executed, an ENBANK1 is effectively executed, the PC is set
 * to 0000 and the carry is set according to the state of the display. If the display
 * is ON, the CPU goes into light sleep and the carry is cleared. If the display is OFF,
 * the CPU goes into deep sleep and will not wake up unless the ON key is pressed.
 */
/**
 * @brief NUT-Prozessorkern mit Registersatz, Bussen und seitenweiser ROM-Bankwahl.
 * @ingroup core
 * Der Kern besitzt keine GUI, keinen Scheduler und keine angeschlossenen Geräte.
 * Abgeleitete Maschinen stellen ROM/RAM und Tastatur-/Anzeige-Hooks bereit.
 * @warning CPU-Schritte, Register- und Speicheränderungen sind nicht nebenläufig
 * geschützt; die einbettende Maschine muss diese Zugriffe serialisieren.
 * @note Einige Hardwarebefehle sind weiterhin Platzhalter; die Existenz eines
 * Opcode-Handlers bedeutet keine vollständige Emulation der Hardwarefunktion.
 */
class NewT
{
public:
	/**
	 * @brief Initialisiert Register, Zeiger, Rücksprungstack und ROM-Bankauswahl.
	 */
	NewT();
	/**
	 * @brief Zerstört den Kern; die Besitzer angeschlossener Geräte bleiben verantwortlich.
	 */
	virtual ~NewT();

	//! Bank selection type
	/**
	 * @brief Nullbasierte Bankindizes; Bank1 entspricht der ersten Hardwarebank.
	 */
	typedef enum { Bank1,  Bank2,  Bank3,  Bank4, MAX_BANK} bank_t;
	/**
	 * @brief Indizes der sechzehn 4096-Wort-Seiten im NUT-Programmadressraum.
	 */
	typedef enum { Page0,  Page1,  Page2,  Page3,  Page4, Page5,  Page6,  Page7,  Page8,
				   Page9,  Page10, Page11, Page12, Page13, Page14, Page15, MAX_PAGE } page_t;

	/**
	 * @brief Holt an pc() ein Wort aus der aktiven Bank und führt es aus.
	 * @return Historischer Dispatch-Rückgabewert von process(); die Folgeadresse
	 * ist stets über pc() abzufragen.
	 */
	address_t step(void);						// Do one staep at pc_
	/**
	 * @brief Liefert den aktuellen NUT-Programmzähler.
	 */
	address_t pc(void) const { return pc_;};	// current programm pointer
	/**
	 * @brief Dekodiert einen bereits geholten Opcode oder übergibt ihn an SELPF.
	 * @param opc Auszuführendes 10-Bit-Befehlswort.
	 * @return Normalerweise null, bei aktiver intelligenter Peripherie der aktuelle PC.
	 * @note Der Holeschritt hat pc_ bereits erhöht; Mehrwortbefehle holen weitere
	 * Wörter selbst. Direkte Aufrufer müssen diesen Kontext passend vorbereiten.
	 */
	address_t process(opcode opc);				// do the instruction given by opc

	// Stream out/in the object
	/**
	 * @brief Serialisiert den Kernregistersatz bis zum END-Marker, ohne RAM und Geräte.
	 */
	friend ostream& operator << (ostream& os, const NewT& nut);
	/**
	 * @brief Validiert und übernimmt einen Kernzustand; ungültige Daten setzen failbit.
	 */
	friend istream& operator >> (istream& is,       NewT& nut);

	//! diasassemble one istuction
	/**
	 * @brief Dekodiert einen Befehl aus einer ausdrücklich gewählten ROM-Bank.
	 * @param bank Zu lesende Bank, unabhängig von der aktuellen Seitenauswahl.
	 * @param[in,out] pc Startadresse; wird um die dekodierte Befehlslänge erhöht.
	 * @return Adresse, Befehlswörter und Mnemonic für eine Tabellen-/Trace-Zeile.
	 */
	string disassemble(bank_t bank, address_t &pc) const;

	// verion string
	/**
	 * @brief Versionskennung der NewT-Kernbibliothek.
	 */
	static const char nutversion_[];

	/**
	 * @brief Schreibt eine Diagnosezeile mit CPU-Registern und aktiver ROM-Adresse.
	 */
	void dumpnut(ostream& os) const;

protected:

#ifdef 	TRACEFILE
	// trace execution to an out-stream
	void trace(ostream& os);
#endif
	/**
	 * @brief Abgebildete RAM-Register; fehlende Adressen sind nicht automatisch RAM.
	 */
	map<address_t, Register > ram_;			// Register memory map
	/**
	 * @brief Nicht besitzende Zuordnung von Geräteadresse bzw. SELPF-Nummer zum Gerät.
	 */
	map<address_t, NewTPeriphery* > dev_;	// Periphery map
	/**
	 * @brief ROM-Wörter je Seite und Bank; fehlende Wörter lesen sich als null.
	 */
	map<address_t, opcode> rom_[MAX_PAGE][MAX_BANK];	// Rom map

	// Interators for the maps above.
	/**
	 * @brief Änderbarer Iterator in den Registerspeicher.
	 */
	typedef map<address_t, Register>::iterator hram_t;
	/**
	 * @brief Iterator in die nicht besitzende Gerätetabelle.
	 */
	typedef map<address_t, NewTPeriphery* >::iterator hperiphery_t;
	/**
	 * @brief Leseiterator in die ROM-Wörter einer Bank/Seite.
	 */
	typedef map<address_t, opcode >::const_iterator hrom_t;

	// access operations
	/**
	 * @brief Liest ein Wort mit expliziter Seite, Bank und Seitenoffset.
	 * @return Gespeichertes Wort oder Opcode null für eine nicht belegte Adresse.
	 */
	opcode rom(page_t page, bank_t bank, address_t addr) const;
	/**
	 * @brief Liest ein ROM-Wort anhand einer absoluten Adresse und expliziter Bank.
	 */
	opcode rom(bank_t bank, address_t pc) const;
	/**
	 * @brief Liest ein ROM-Wort aus der für diese Seite aktivierten Bank.
	 */
	opcode romActive(address_t pc) const;
	/**
	 * @brief Liefert die Bankauswahl der Seite, in der pc liegt.
	 */
	bank_t activeBank(address_t pc) const;
	/**
	 * @brief Ordnet eine Seite einer gemeinsam umzuschaltenden Modulgruppe zu.
	 * @param page Seitenindex 0..15.
	 * @param group Null für Einzelumschaltung, sonst gemeinsame Gruppenkennung.
	 */
	void setRomBankGroup(unsigned page, unsigned group);
	/**
	 * @brief Stellt alle Seiten wieder auf Bank1; wird auch beim Schlafübergang benutzt.
	 */
	void resetRomBanks();
	/**
	 * @brief Sucht ein Gerät, ohne es anzulegen; nullptr bedeutet nicht belegt.
	 */
	NewTPeriphery *dev(address_t addr);
	/**
	 * @brief Sucht ein RAM-Register; ram_.end() kennzeichnet eine nicht belegte Adresse.
	 */
	hram_t ram(address_t addr);

	// current chip or pheriphery selection
	/**
	 * @brief Zuletzt ausgewählte RAM-Adresse für indirekte Registerzugriffe.
	 */
	address_t reg_addr_;
	/**
	 * @brief Mit PFAD=C ausgewähltes Gerät oder nullptr.
	 */
	NewTPeriphery* device_;

	// extract time field from opcode
	/**
	 * @brief Liefert die textuelle TEF-Bezeichnung für den Disassembler.
	 */
	const char* timefield(opcode opc) const;

	// Decode partial operation range from opcodes
	/**
	 * @brief Berechnet die erste vom TEF betroffene Ziffer unter Berücksichtigung von P/Q.
	 */
	unsigned first(const opcode& opc) const;
	/**
	 * @brief Berechnet die inklusive letzte TEF-Ziffer; umgekehrtes PQ reicht bis Ziffer 13.
	 */
	unsigned last(const opcode& opc) const;


	bank_t	  bank_;		// current rom bank
	std::array<bank_t,MAX_PAGE> activeBanks_{};
	std::array<unsigned,MAX_PAGE> bankGroups_{};
	uint8_t   numbase_;		// the current number base dec/hex

	address_t stack_[STACK_DEPTH];	// returnstack used by subroutine calls
	unsigned  stacktop_;			// current top on call stack
	/**
	 * @brief Legt eine Adresse im vierstufigen zyklischen Rücksprungstack ab.
	 */
	void apush(address_t addr);		// push the given address on call-stack
	/**
	 * @brief Entnimmt eine Rücksprungadresse und löscht den freigegebenen Stackeintrag.
	 */
	address_t apop(void);			// pop address from call-stack.

	// Nut core internal multi purpose register set
	NutRegister a_;
	NutRegister b_;
	NutRegister c_;
	NutRegister m_;
	NutRegister n_;

	// Nut internal controll register
	digit       g_[2];

	address_t pc_;

	uint16_t    st_;
	uint8_t     fo_;
	uint8_t     carry_;

	enum { P, Q };
	unsigned    p() const {return pq_[P];}		// get p intex
	unsigned    q() const {return pq_[Q];}		// get q intex
	unsigned    pt()const {return pq_[pqsel_];}	// get current selected (p/q) index
	void        p(int n)  { pq_[P] = n;}		// set p index
	void        q(int n)  { pq_[Q] = n;}		// set q index
	void        pt(int n) { pq_[pqsel_] = n;}	// set current selected (p/q) index

	uint64_t	mcycles_;	// cycle counter

private:
	/**
	 * @brief Schaltet verfügbare Bänke der aktuellen Seite und ihrer Modulgruppe um.
	 */
	void switchRomBank(bank_t bank);

	// NUT Core Interface declaration
	// Called on each undefined opcode
	virtual bool op_invalid(const opcode& opc);

	/** \brief C=KEYS
	Load C From KEYS
	C=KEYS

	@param opc opcode included
		C<4:3> <= KEYS
	\return	 false  => (carry)
	\remarks	Dec/Hex     Independent
	\remarks	Turbo       Automatically executed at bus speed

	Assembly Syntax | Encoding     | Machine Cycle
	:--------------:|:------------:|:-----------:
		 C=KEYS     | 1000_1000_00 | 1
	*/
	virtual bool op_C_equ_KEYS(const opcode& opc)=0; // C=KEYS

	/** \brief GOKEYS
																		  Branch to Keys
	GOKEYS

	@param opc opcode included
		PC <= {PC[15:8], KEYS}
	\return	 false  => (carry)
	\remarks	Dec/Hex     Independent
	\remarks	Turbo       Automatically executed at bus speed

	Assembly Syntax | Encoding     | Machine Cycle
	:--------------:|:------------:|:-----------:
		 GOKEYS     | 1000_1100_00 | 1
	*/
	virtual bool op_GOKEYS(const opcode& opc)=0;	 // GOKEYS

	/** \brief RST KB
	Reset Keyboard
	RST KB

	@param opc opcode included
		KYF <= 0
	\return	 false  => (carry)
	\remarks	Dec/Hex 	Independent
	\remarks	Turbo         Automatically executed at bus speed

	Assembly Syntax | Encoding     | Machine Cycle
	:--------------:|:------------:|:-----------:
		  RSTKB     | 1111_0010_00 | 1

	\note	The keyboard flag is only cleared if the key has been released before this instruction
	is executed. If the key is still down while this instruction is executed the flag will remain
	set.
	*/
	virtual bool op_RSTKB(const opcode& opc)=0;		 // RSTKB

	/** \brief CHKKB
	Check Keyboard
	CHKKB

	@param opc opcode included
		CY <= KYF
	\return	 Set/Cleared  => (carry) according to the state of the keyboard flag
	\remarks	Dec/Hex     Independent
	\remarks	Turbo       Automatically executed at bus speed

	Assembly Syntax | Encoding     | Machine Cycle
	:--------------:|:------------:|:-----------:
		  CHKKB     | 1111_0011_00 | 1
	*/
	virtual bool op_CHKKB(const opcode& opc)=0;		 // CHKKB

	/** \brief DISOFF
																				   Display off
	DISOFF

	@param opc opcode included
		No operation
	\return	 false  => (carry)
	\remarks	Dec/Hex 	Independent
	\remarks	Turbo         Automatically fetched and executed at bus speed

	Assembly Syntax | Encoding     | Machine Cycle
	:--------------:|:------------:|:-----------:
		 DISOFF     | 1011_1000_00 | 1
	*/
	virtual bool op_DISOFF(const opcode& opc)=0;	 // DISOFF
	virtual bool op_DISTOG(const opcode& opc)=0;	 // DISTOG

	/** \brief POWOFF
	 *
		POWOFF Power Down
	 *
	@param opc opcode included
	 * \return	 false  => (carry)
	 * \remarks	Dec/Hex  	Independent
	 * \remarks	Turbo          Automatically fetched and executed at bus speed
	 *
	 * Assembly Syntax | Encoding     | Machine Cycle
	 * :--------------:|:------------:|:-----------:
	 *      POWOFF     | 0001_1000_00 | 2
	 *                 | 0000_0000_00 |
	 *
	 * \note This instruction is unique in that the sync signal is active during the fetch of the
	 * second word of the instruction. This does not cause problem with other devices on the bus
	 * because the system is now in the process of powering down.
	 */
	virtual bool op_POWOFF(const opcode& opc)=0;	 // POWOFF

	NewTPeriphery*	selpf_;				// See SELPF selected periphery -1 none
	int pqsel_;				// P or Q selector for accessing using pt indirection.
	unsigned pq_[2];		// P and Q index register

	// Index for partial register access.
	int tmap(digit i) const { assert( i != 7 && i != 15); return tmap_[i];}
	static const int tmap_[15];

	// map from register index to high opcode bits
	int itmap(digit i) const { assert( i < 14); return itmap_[i];}
	static const int itmap_[14];
	// Fetch rom-code at given address
	/**
	 * @brief Verknüpft die externen Statusmasken aller Geräte mit bitweisem ODER.
	 */
	uint16_t getst(void) const;
	// Output a trace line
	virtual void	trace(bank_t bank, address_t addr)const {};

	// NUT Core function implementation

	bool op_ABEX(const opcode& opc);			// ABEX
	bool op_ACEX(const opcode& opc);			// ACEX
	bool op_A_equ_0(const opcode& opc);			// A=0
	bool op_A_equ_A_add_1(const opcode& opc);	// A=A+1
	bool op_A_equ_A_add_B(const opcode& opc);	// A=A+B
	bool op_A_equ_A_add_C(const opcode& opc);	// A=A+C
	bool op_A_equ_A_sub_1(const opcode& opc);	// A=A-1
	bool op_A_equ_A_sub_B(const opcode& opc);	// A=A-B
	bool op_A_equ_A_sub_C(const opcode& opc);	// A=A-C
	bool op_A_equ_C(const opcode& opc);			// A=C
	bool op_ASL(const opcode& opc);				// ASL
	bool op_ASR(const opcode& opc);				// ASR
	bool op_BCEX(const opcode& opc);			// BCEX
	bool op_B_equ_0(const opcode& opc);			// B=0
	bool op_B_equ_A(const opcode& opc);			// B=A
	bool op_BSR(const opcode& opc);				// BSR
	bool op_C_equ_0(const opcode& opc);			// C=0
	bool op_C_equ_0_sbc_C_sub_1(const opcode& opc); // C=-C-1
	bool op_C_equ_0_sub_C(const opcode& opc);	// C=-C
	bool op_C_equ_A_add_C(const opcode& opc);	// C=A+C
	bool op_C_equ_A_sub_C(const opcode& opc);	// C=A-C
	bool op_C_equ_B(const opcode& opc);			// C=B
	bool op_C_equ_C_add_1(const opcode& opc);	// C=C+1
	bool op_C_equ_C_add_C(const opcode& opc);	// C=C+C
	bool op_C_equ_C_and_A(const opcode& opc);	// C=C&A
	bool op_C_equ_C_or_A(const opcode& opc);	// C=C|A
	bool op_C_equ_C_sub_1(const opcode& opc);	// C=C-1
	bool op_C_equ_DATA(const opcode& opc);		// C=DATA
	bool op_C_equ_G(const opcode& opc);			// C=G
	bool op_C_equ_M(const opcode& opc);			// C=M
	bool op_C_equ_N(const opcode& opc);			// C=N
	bool op_C_equ_REGN(const opcode& opc);		// C=REGN
	bool op_C_equ_ST(const opcode& opc);		// C=ST
	bool op_C_equ_STK(const opcode& opc);		// C=STK
	bool op_CGEX(const opcode& opc);			// CGEX
	bool op_CLRABC(const opcode& opc);			// CLRABC
	bool op_CLRDATA(const opcode& opc);			// CLRDATA
	bool op_CLRST(const opcode& opc);			// CLRST
	bool op_CMEX(const opcode& opc);			// CMEX
	bool op_CNEX(const opcode& opc);			// CNEX
	bool op_CSR(const opcode& opc);				// CSR
	bool op_CSTEX(const opcode& opc);			// CSTEX
	bool op_CXISA(const opcode& opc);			// CXISA
	bool op_DADD_equ_C(const opcode& opc);		// DADD=C
	bool op_DATA_equ_C(const opcode& opc);		// DATA=C
	bool op_DECPT(const opcode& opc);			// DECPT
	bool op_ENROM1(const opcode& opc);			// ENROM1
	bool op_ENROM2(const opcode& opc);			// ENROM2
	bool op_ENROM3(const opcode& opc);			// ENROM3
	bool op_ENROM4(const opcode& opc);			// ENROM4
	bool op_F_equ_SB(const opcode& opc);		// F=SB
	bool op_FEXSB(const opcode& opc);			// FEXSB
	bool op_G_equ_C(const opcode& opc);			// G=C
	bool op_GOC(const opcode& opc);				// GOC
	bool op_GOLC(const opcode& opc, const opcode& addr); // GOLC
	bool op_GOLNC(const opcode& opc, const opcode& addr); // GOLNC
	bool op_GONC(const opcode& opc);			// GONC
	bool op_GOTOC(const opcode& opc);			// GOTOC
	bool op_GSUBC(const opcode& opc, const opcode& addr); // GSUBC
	bool op_GSUBNC(const opcode& opc, const opcode& addr); // GSUBNC
	bool op_if_A_less_B(const opcode& opc);		// ?A<B
	bool op_if_A_less_C(const opcode& opc);		// ?A<C
	bool op_if_A_neq_0(const opcode& opc);		// ?A#0
	bool op_if_A_neq_C(const opcode& opc);		// ?A#C
	bool op_if_B_neq_0(const opcode& opc);		// ?B#0
	bool op_if_C_neq_0(const opcode& opc);		// ?C#0
	bool op_if_Fd_eq_1(const opcode& opc);		// ?Fd=1
	bool op_if_LLD(const opcode& opc);			// ?LLD
	bool op_if_P_eq_Q(const opcode& opc);		// ?P=Q
	bool op_if_PT_eq_D(const opcode& opc);		// ?PT=D
	bool op_if_SD_eq_1(const opcode& opc);		// ?SD=1
	bool op_INCPT(const opcode& opc);			// INCPT
	bool op_LC(const opcode& opc);				// LC
	bool op_LDI(const opcode& opc);				// LDI
	bool op_M_equ_C(const opcode& opc);			// M=C
	bool op_N_equ_C(const opcode& opc);			// N=C
	bool op_NOP(const opcode& opc);				// NOP
	bool op_PFAD_equ_C(const opcode& opc);		// PFAD=C
	bool op_PT_equ_D(const opcode& opc);		// PT=D
	bool op_RCRD(const opcode& opc);			// RCRD
	bool op_REGN_equ_C(const opcode& opc);		// REGN=C
	bool op_RTNC(const opcode& opc);			// RTNC
	bool op_RTN(const opcode& opc);				// RTN
	bool op_RTNNC(const opcode& opc);			// RTNNC
	bool op_SB_equ_F(const opcode& opc);		// SB=F
	bool op_SD_equ_0(const opcode& opc);		// SD=0
	bool op_SD_equ_1(const opcode& opc);		// SD=1
	bool op_SELP(const opcode& opc);			// SELP
	bool op_SELPF(const opcode& opc);			// SELPF
	bool op_SELQ(const opcode& opc);			// SELQ
	bool op_SETDEC(const opcode& opc);			// SETDEC
	bool op_SETHEX(const opcode& opc);			// SETHEX
	bool op_SPOPND(const opcode& opc);			// SPOPND
	bool op_ST_equ_C(const opcode& opc);		// ST=C
	bool op_STK_equ_C(const opcode& opc);		// STK=C
	bool op_WCMD(const opcode& opc);			// WCMD
	bool op_WROM(const opcode& opc);			// WROM

};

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
