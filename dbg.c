/**
 * @file
 * @brief In den Prozessorkern eingebundenes Fragment für Diagnosezähler.
 * @ingroup core
 */
	static unsigned dd = 1;

//	static unsigned startstop [] = {
//		0x177, 0x178,
//		0x098, 0x09a,
//		0xe93, 0xea0,
//		0
//	};

//	static unsigned *ststidx = &startstop[sizeof(startstop) / sizeof(startstop[0]) -1];

//	// inside skip area
//	if(*ststidx && PC == *ststidx)
//		ststidx = &startstop[sizeof(startstop) / sizeof(startstop[0] -1)];

//	if(!*ststidx)
//	{
//		for( ststidx = startstop; *ststidx; ststidx++)
//			if(PC == *ststidx++)
//				break;
//	}

//	if(!*ststidx)
//		dd++;

//	if(PC == 0x5F1)
//		dd += 0;
