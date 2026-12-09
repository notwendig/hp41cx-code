/**
 * @file
 * @brief Konsolenprogramm zur Ausgabe der NUT-Befehlstabelle.
 * @ingroup cli
 */

#include "register.h"
#include "NewTPhineas.h"
//#include "HP41TextDisplay.h"
#include "NewTCore.h"

#include <iostream>

using namespace std;
using namespace NEWT;

class newt : public NewT
{
public:
	newt()
		:NewT()
	{
	}

	void add_test( opcode op1)
	{
		rom_[Page0][Bank1].clear();
		rom_[Page0][Bank1][0] = op1;
		rom_[Page0][Bank1][1] = (opcode) 0;
	}

protected:
private:

	void	trace(bank_t bank, address_t addr) const
	{
		address_t oaddr = addr;
		cout << disassemble(bank, oaddr) << endl;
	}

	// NUN hw interface
	virtual bool op_DISOFF(const opcode& opc) // DISOFF
	{
		return false;
	}

	virtual bool op_DISTOG(const opcode& opc) // DISTOG
	{
		return false;
	}

	virtual bool op_C_equ_KEYS(const opcode& opc) // C=KEYS
	{
		return false;
	}

	virtual bool op_GOKEYS(const opcode& opc) // GOKEYS
	{
		return false;
	}

	virtual bool op_RSTKB(const opcode& opc) // RSTKB
	{
		return false;
	}

	virtual bool op_CHKKB(const opcode& opc) // CHKKB
	{
		return false;
	}

	virtual bool op_POWOFF(const opcode& opc) // POWOFF
	{
		return false;
	}
};

int main()
{
	newt nut;
	int set,col,row;

	cout << "NewT NUT Core instruction table." << endl;
	cout << "(c) 2014 GPL By Juergen Sievers <notwendig@augenpunkte.de>  " << endl;
	cout << "------------------------------------------------------------" << endl << endl;
	cout << "Opcode 10 bit. msb ... lsb rrrrccccss  r=row, c=col, s=set" << endl;

	for( set = 0; set < 4; set++)
	{
		cout << "Set " << hex << setw(2) << setfill(' ') << set << 'h' << endl;
		cout << " r/c ";
		for( col = 0; col < 0x10; col++)
			cout << "; " << left << hex << setw(21) << col;
		cout << endl << setw(17*22) << setfill('-') << '-' << endl;
		for(row = 0; row < 0x10; row++)
		{
			cout << right << hex << setw(4) << setfill(' ') << row << ' ';
			for( col = 0; col < 0x10; col++)
			{
				address_t addr = 0;
				opcode opc( set + (col << 2) + (row << 6));
				nut.add_test(opc);
				string line = nut.disassemble(NewT::Bank1, addr);
				size_t r =line.rfind(':');
				cout << ";" << setw(22) << setfill(' ') << left << line.substr(r+1);
			}
			cout << endl;
		}
		cout << endl;
	}
	return 0;
}

