/*
 * Copyright 1997 Silicon Graphics, Inc.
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
 
/* pfuSystemTopology class
   *********************** 
   
   pfuSystemTopology class (libpfutil) helps getting system information 
   for real-time stuff on Prism (ProPack 4.x{2} only):
   - Total cpus
   - Isolate/Restrict cpus
   - Available cpus
   - Total pipes
   - optimize pipe<->cpu mapping
   - more (future)
*/

#include "pfuSystemTopology.h"

/* workaround for gcc linker error if user with ld 
   (ld -shared ->  undefined symbol: __dso_handle
    g++ -shared -> OK 
   when loading a shared lib which uses
   iostream the linker tells you that __dso_handle
   is undefined

extern "C"
{ 
void *__dso_handle = NULL;
}
*/


// Init Performer class 
pfType *pfuSystemTopology::classType = NULL; 

void
pfuSystemTopology::init(void)
{
    if (classType == NULL)
    {
        pfObject::init();
        classType =
            new pfType(pfObject::getClassType(), "pfuSystemTopology");
    }
} 
 
// Init performer pfuSystemTopology
void pfuInitSystemTopologyClass(void)
{
   if (pfuSystemTopology::classType)
    	return;
   if (pfIsConfiged())
        pfNotify(PFNFY_DEBUG, PFNFY_USAGE,
        "pfuInitSystemTopologyClass() should be called before pfConfig()"
        " for multiprocessed operation");
   pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuInitSystemTopologyClass- pfuSystemTopology::init");
   pfuSystemTopology::init();
}

pfuSystemTopology::pfuSystemTopology(){ 
	
	// init performer class type
	setType(classType);
	
	// Total system cpus
    	_InitTotalCpu();
    	pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuSystemTopology - Total CPUs:%d",TotalCpus);
    	
    	// Isolate cpus
    	_InitIsolateCpu();
    	pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuSystemTopology - Isolate CPUs:%d",IsolateCpus);
    	
    	// Available cpus (for now:TotalCpus-IsolateCpus)
    	_InitAvailableCpu();
    	pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuSystemTopology - Available CPUs:%d",AvailableCpus);
    	
    	// system graphics pipes
    	_InitPipeNumbers();
    	pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuSystemTopology - Total Pipes:%d",TotalPipes);
     	
    	// pipe<->cpu mapping 
    	_InitPipeCpuMapping();
}

pfuSystemTopology::~pfuSystemTopology(){
	// DEBUG - release/del allocate data?
};

void pfuSystemTopology::_InitTotalCpu(){
    int CPUs;
    pfQuerySys(PFQSYS_NUM_CPUS,&CPUs);
    TotalCpus=(unsigned int)CPUs;
}

void pfuSystemTopology::_InitIsolateCpu(){

#if defined(__linux_realtime_support__)
    DIR *dir;
    if ((dir = opendir("/dev/cpuset")) == NULL) {
    	IsolateCpus=0;
    	
    }
    else{
	    struct dirent *de;
	    // find isolate cpu dir info
	    while ((de = readdir(dir)) != NULL) {
	        if (!strncmp(de->d_name, "rtcpu", 5)){ 
			// get isolate cpu dir name
			string InputStr=de->d_name;
			// cut isolate string number   
			string CpuNumStr = InputStr.substr(5,6);
			// convert to "real" number
			unsigned int CpuNum = atoi(CpuNumStr.c_str());
			pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuSystemTopology::_InitIsolateCpu - CPU:%d is Isolate/Restrict",CpuNum);
			// add it to input cpu list
			IsolateCpuList.push_back(CpuNum);
			// inc conter
			IsolateCpus++;
		}
	    }
	    closedir(dir);
    }
#else
	IsolateCpus=0;
#endif
    
}

void pfuSystemTopology::_InitAvailableCpu(){
	int CPUs;
	pfQuerySys(PFQSYS_NUM_CPUS_AVAILABLE,&CPUs);
	AvailableCpus=(unsigned int)CPUs;
}	

void pfuSystemTopology::_InitPipeNumbers(){
    
#if defined(__linux_realtime_support__)
    DIR *dir;
    if ((dir = opendir("/dev/dri")) == NULL) {
        TotalPipes=1;
    }
    struct dirent *de;
    while ((de = readdir(dir)) != NULL) {
        if (!strncmp(de->d_name, "card", 4)) 
	    TotalPipes++;
    }
    closedir(dir);
#else
   TotalPipes=1;
#endif
}

void pfuSystemTopology::_InitPipeCpuMapping(){
  
    char cmdline[128];
    char TopologyFile[]="/tmp/pfuSystemTopology.txt";
    char line_buffer[256];
    unsigned int CpuNumbers=GetTotalCpus();
   
     
    // if number of cpus<=2 we don't really need to know
    // the mapping of cpu<->pipe
    if(CpuNumbers<=2){
    	_DefaultMapping(CpuNumbers);
    }
    else{
	    // get info from gfxtopology perl script
	    // and dump it to Topology file
	    // maybe in the future we can have something better
	    char *e=NULL;
	    
	    // env var to get full path+file name of gfxtopology 
	    e = getenv("PF_SYSTEM_TOPOLOGY_FILE");
	    if(e)
	    	sprintf(cmdline,"%s -v > %s",e,TopologyFile);
	    else
	    	sprintf(cmdline,"/usr/bin/gfxtopology -v > %s",TopologyFile);
	    pfNotify(PFNFY_DEBUG,PFNFY_INTERNAL,"pfuSystemTopology::pfInitTopology, command:%s",cmdline);
	    if(system(cmdline)<0){
	        pfNotify(PFNFY_FATAL,PFNFY_INTERNAL,"pfuSystemTopology::pfInitTopology - Fail to execute gfxtopology");
	        pfNotify(PFNFY_WARN,PFNFY_PRINT,
	        	"pfuSystemTopology-Forcing default CPU<->PIPE mapping which is not optimize!!");
	        _DefaultMapping(CpuNumbers);
	        
	    }
	    else{
	        // parsing TopologyFile and getting relevent data
	        // it base on "gfxtopology -v" and assume the
	        // following syntext: (This is VERY sensative but this is what we have now...)
	        //      pipe <X> g @ <pipeAddr> -> c @ <cpuAddr> (cpu x,..) (PCI:X:X:X) SG2
	        // for exmaple:
	        //      pipe 2  g @ 001c26/1 -> c @ 001c26/0 (cpu 10,11) (PCI:39:0:0)   SG2
	        //      pipe 11 g @ 001c30/2 -> c @ 001c30/0 (cpu 18,19) (PCI:107:0:0)  SG2
	   
	        ifstream examplefile(TopologyFile);
	        
	        if (! examplefile.is_open())
	        { 
	        	pfNotify(PFNFY_FATAL,PFNFY_PRINT,"pfuSystemTopology::pfInitTopology - Error opening file");
	        	pfNotify(PFNFY_WARN,PFNFY_PRINT,
	        		"pfuSystemTopology- Forcing default CPU<->PIPE mapping which is not optimize!!");
	        	_DefaultMapping(CpuNumbers);
	        	
	        }
	        while (! examplefile.eof() )
	        {
	                // read line by line 
	                examplefile.getline(line_buffer,100);
	                string temp(line_buffer);
	                if(temp.empty())
	                        ;// no need to parase 
	                else{
	                        // parse PIPE number
	                        int index1=temp.find('pipe');
	                        string pipe_string=temp.substr(index1+2,2);
	                        unsigned int pipe_number=atoi(pipe_string.c_str());
	                       	// DEBUG: check new
	                       	// new pipe
	                       	PipeInfo *NewPipe = new PipeInfo;
	                        NewPipe->number=pipe_number;     
	        
	                        // parse first CPU number
	                        int index_1=temp.find('cpu');
	                        int index_2=temp.find(',');
	                        // cut input line
	                        string cpu_string=temp.substr(index_1+1,(index_2-index_1)-1);
	                        // convert to "real" cpu number
	                        int cpu_number = atoi(cpu_string.c_str());
	                        // add cpu to the nearest pipe
	                        NewPipe->cpu.push_back(cpu_number);
	                        
	                        // create a new cpu & update pipe info 
	                        CpuInfo *NewCpu1 = new CpuInfo;
	                        NewCpu1->number=cpu_number;
	                        NewCpu1->pipe.push_back(pipe_number);
	                        // add new cpu to cpu list
	                        CpuList.push_back(NewCpu1);
	                        
	                        // parse second CPU number
	                        index_1=temp.find(',');
	                        index_2=temp.find(')');
	                        // cut input line
	                        cpu_string=temp.substr(index_1+1,(index_2-index_1)-1);
	                        // get real cpu number
	                        cpu_number = atoi(cpu_string.c_str());
	                        NewPipe->cpu.push_back(cpu_number);  
	                        // create a new cpu & update pipe info
	                        CpuInfo *NewCpu2 = new CpuInfo;
	                        NewCpu2->number=cpu_number;
	                        NewCpu2->pipe.push_back(pipe_number);
	                        // add new cpu to cpu list
	                        CpuList.push_back(NewCpu2);     
	                        
	                        // add new pipe to pipe list
	                        PipeList.push_back(NewPipe);	                           
	                }                                                       
	        }
        }
    }
}

void pfuSystemTopology::PrintCpuInfo(void){

	pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfuSystemTopology-Number of CPUs:%d",TotalCpus);	
	list<CpuInfo*>::iterator cList;
	for(cList=CpuList.begin();cList!=CpuList.end();cList++){
		pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfuSystemTopology-Cpu:%d nearest Pipes:",(*cList)->number);
		list<int>::iterator pList;
		for(pList=(*cList)->pipe.begin();pList!=(*cList)->pipe.end();pList++)
			pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfuSystemTopology-%d",(*pList));
	}		
}

void pfuSystemTopology::PrintPipeInfo(void){
	pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfuSystemTopology- Number of Pipes:%d",GetTotalPipes());
	list<PipeInfo*>::iterator pList;
	for(pList=PipeList.begin();pList!=PipeList.end();pList++){
		pfNotify(PFNFY_INFO,PFNFY_MORE,"pfuSystemTopology-Pipe:%d nearest Cpus:",(*pList)->number);
		list<int>::iterator cList;
		for(cList=(*pList)->cpu.begin();cList!=(*pList)->cpu.end();cList++)
			pfNotify(PFNFY_INFO,PFNFY_MORE,"pfuSystemTopology-%d ",(*cList));
	}

}  


void pfuSystemTopology::GetCpu(list<int> &pCpu,unsigned int Pipe){
	list<PipeInfo*>::iterator pList;
	// go over pipe list and search the given pipe
	for(pList=PipeList.begin();pList!=PipeList.end();pList++){
		if( ((*pList)->number)==Pipe ) {
			// go over cpu list in the pipe and update input list
			list<int>::iterator cList;
			for(cList=(*pList)->cpu.begin();cList!=(*pList)->cpu.end();cList++)
				pCpu.push_back((*cList));
			
			}
	}
};

void pfuSystemTopology::GetPipe(list<int> &pPipe,unsigned int Cpu){
	list<CpuInfo*>::iterator cList;
	// go over cpu list and search for given cpu
	for(cList=CpuList.begin();cList!=CpuList.end();cList++){
		if( (*cList)->number==Cpu ){
			// go over pipe list in  the cpu and update give list
			list<int>::iterator pList;
			for(pList=(*cList)->pipe.begin();pList!=(*cList)->pipe.end();pList++)
				pPipe.push_back((*pList));
			
		}
	}
}

unsigned int pfuSystemTopology::GetTotalCpus(void){
	return TotalCpus;
};

unsigned int pfuSystemTopology::GetTotalPipes(void){
	return TotalPipes;
};

unsigned int pfuSystemTopology::GetIsolateCpus(void){
	return IsolateCpus;
}

void pfuSystemTopology::GetIsolateCpus(list<int> &CpuList){
    CpuList=IsolateCpuList;    
}

unsigned int pfuSystemTopology::GetAvailableCpus(void){
	return AvailableCpus;
}
 

bool pfuSystemTopology::IsCpuAvailable(unsigned int cpu){
	
	// let's go over isolate cpu list and check 
	// the requestd cpu
	bool IsolateFlag=false;
	list<int>::iterator cList;
	for(cList=IsolateCpuList.begin();cList!=IsolateCpuList.end();cList++){
		if(*cList==cpu)
			return true;
	}

};

void pfuSystemTopology::_DefaultMapping(unsigned int TotalCpus){
	// default 1-1 mapping
	// not optimize for performance 
    	int i;
    	for(i=0;i<TotalCpus;i++){
    		// creating new pipe
    		PipeInfo *NewPipe = new PipeInfo;
	        NewPipe->number=i;
	        NewPipe->cpu.push_back(i);
	        // Adding new pipe to the list
	        PipeList.push_back(NewPipe);
	        // createing a new cpu
	        CpuInfo *NewCpu = new CpuInfo;
	        NewCpu->number=i;
	        NewCpu->pipe.push_back(i); 
	        // Adding new cpu to the list
	        CpuList.push_back(NewCpu);
	 }	
}
