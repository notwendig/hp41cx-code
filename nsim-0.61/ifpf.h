// =============================================================================
// Qtnsim is a simulator for the processor used in the HP-41
// It is havily based on Eric Smith <eric@brouhaha.com> nsim-0.61 codes
// and was ported to c++ by Willi Sievers <notwendig@augenpunkte.de>
//
// Copyright 1995, 2014 Eric Smith <eric@brouhaha.com>
// Copyright 2014, ---- W.Sievers twitter @notwendig

// Qtnsim is free software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License version 2 as published by the Free
// Software Foundation.  Note that I am not granting permission to redistribute
// or modify NSIM under the terms of any later version of the General Public
// License.
//
// This program is distributed in the hope that it will be useful (or at least
// amusing), but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General
// Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// this program (in the file "COPYING"); if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
// =============================================================================

/*
 * ifpf.h
 *
 *  Created on: 14.08.2014
 *      Author: juergen
 */

#ifndef IFPF_H_
#define IFPF_H_
#include <ostream>
using namespace std;

#define MAX_PFAD 256

class if_pf
{
public:
	if_pf();
	virtual ~if_pf();

	virtual void rd_n_fcn (int) {};
	virtual void wr_n_fcn (int) {};
	virtual void wr_fcn   (void){};
	friend ostream& operator << (ostream & os, if_pf* pf);

	virtual void save_fcn (ostream &f){(void) f;};
    virtual bool load_fcn (char *buf){(void)buf;return 1; };
	const char *prefix;
};

#endif /* IFPF_H_ */
