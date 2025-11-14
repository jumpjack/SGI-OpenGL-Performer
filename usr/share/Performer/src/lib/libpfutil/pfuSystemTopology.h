/*
 * Copyright 2005, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * UNPUBLISHED -- Rights reserved under the copyright laws of the United
 * States.   Use of a copyright notice is precautionary only and does not
 * imply publication or disclosure.
 *
 * U.S. GOVERNMENT RESTRICTED RIGHTS LEGEND:
 * Use, duplication or disclosure by the Government is subject to restrictions
 * as set forth in FAR 52.227.19(c)(2) or subparagraph (c)(1)(ii) of the Rights
 * in Technical Data and Computer Software clause at DFARS 252.227-7013 and/or
 * in similar or successor clauses in the FAR, or the DOD or NASA FAR
 * Supplement.  Contractor/manufacturer is Silicon Graphics, Inc.,
 * 2011 N. Shoreline Blvd. Mountain View, CA 94039-7311.
 *
 * Permission to use, copy, modify, distribute, and sell this software
 * and its documentation for any purpose is hereby granted without
 * fee, provided that (i) the above copyright notices and this
 * permission notice appear in all copies of the software and related
 * documentation, and (ii) the name of Silicon Graphics may not be
 * used in any advertising or publicity relating to the software
 * without the specific, prior written permission of Silicon Graphics.
 *
 * THE SOFTWARE IS PROVIDED "AS-IS" AND WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS, IMPLIED OR OTHERWISE, INCLUDING WITHOUT LIMITATION, ANY
 * WARRANTY OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 *
 * IN NO EVENT SHALL SILICON GRAPHICS BE LIABLE FOR ANY SPECIAL,
 * INCIDENTAL, INDIRECT OR CONSEQUENTIAL DAMAGES OF ANY KIND, OR ANY
 * DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
 * WHETHER OR NOT ADVISED OF THE POSSIBILITY OF DAMAGE, AND ON ANY
 * THEORY OF LIABILITY, ARISING OUT OF OR IN CONNECTION WITH THE USE
 * OR PERFORMANCE OF THIS SOFTWARE.
 */
#ifndef _PFU_SYSTEM_TOPOLOGY_H
#define  _PFU_SYSTEM_TOPOLOGY_H

#ifdef __cplusplus

#include <iostream>
#include <fstream>
#include <string>
#include <list>
#include <dirent.h>

using namespace std;

#ifdef __cplusplus
extern "C" {
#endif
extern void pfuInitSystemTopologyClass(void);
#ifdef __cplusplus
}
#endif


#include <Performer/pf.h>
#include <Performer/pr/pfList.h>

 
// pfuSystemTopology is Singlton class
class pfuSystemTopology : public pfObject{
public:
        // Perfrmer pfObject 
        static void init();
	static pfType* getClassType() { return classType; }
	virtual const char* getTypeName(void) const { return "pfuSystemTopology"; }
 	
        virtual ~pfuSystemTopology();
        // a <list> of cpus nearest to the pipe
        void GetCpu(list<int> &pCpu,const unsigned int Pipe);
        
        // a <list> of pipes nearest to the cpu (if any)
        void GetPipe(list<int> &pPipe,unsigned int Cpu);
        
        // get number of total cpus
        unsigned int GetTotalCpus(void);
        
        // get number of isolate/restrict cpus
	unsigned int GetIsolateCpus(void);
	// get a list of isoalte/restrict cpus
	void GetIsolateCpus(list<int> &CpuList);
	
	// get number pf available cpus
	unsigned int GetAvailableCpus(void);
        
        // get total number of graphics pipes
        unsigned int GetTotalPipes(void);
	
	// check if cpu is available (not restricted/isolate)
	bool IsCpuAvailable(unsigned int cpu);
        
        // print cpu info
        void PrintCpuInfo(void);
        
        // print pipe info
        void PrintPipeInfo(void);
        
        // print restrict/isolate cpus
        void PrintIsolateCpuInfo(void);
        
        // Singelton
        static pfuSystemTopology& instance(){
                static pfuSystemTopology object;
                return object;
        }

private:
        static pfType *classType;
        // making a friend so we can init performer object 
        // from pfuInitBlablabla
        friend void pfuInitSystemTopologyClass();
        struct CpuInfo{
                int     number;                 // holds cpu number
                list<int>       pipe;           // hols the nearest gfx board
        };

        struct PipeInfo{
                int number;                     // holds gfx number
                list<int> cpu;                  // holds the nearest cpu
        };
        // making pfuSystemTopology singlton becouse
        // we don't want to have 2 or more instance
        // running/reading/parsing the same topology
        // file
        pfuSystemTopology();
        void _InitTotalCpu();	// get the number of system cpus
        void _InitIsolateCpu();	// get the number of isolate cpus	        
        void _InitPipeNumbers();	// get the number of graphics pipes
        void _InitAvailableCpu();	// get the number of available cpus
        void	_InitPipeCpuMapping(void);		// init pipe<->cpu mapping  
        void    _DefaultMapping(unsigned int CpuNumbers); // default cpu<->pipe mapping
        unsigned int TotalCpus;        // Total number of cpus in the system
        unsigned int TotalPipes;       // Total number of graphics pipes
	unsigned int AvailableCpus;	// number of available cpus 
	unsigned int IsolateCpus;	// number of isolate/restrict cpus	
        list<int> IsolateCpuList;	// list of Isolate/restricy cpus
        list<CpuInfo*> CpuList; 	// list<CpuInfo*> list of all the cpus in the
                                        // system and thier nearest pipes
                                        // (some of the cpu could be without
                                        //  any pipe)
                                                               
        list<PipeInfo*> PipeList; 	// list<PipeInfo*> list of all the pipe in the
                                        // system and thier nearest cpus
};

#endif /* __cplusplus */

#endif /* PFU_SYSTEM_TOPOLOGY_H */ 
