//
// Copyright 2003, Silicon Graphics, Inc.
// ALL RIGHTS RESERVED
//
// UNPUBLISHED -- Rights reserved under the copyright laws of the United
// States.   Use of a copyright notice is precautionary only and does not
// imply publication or disclosure.
//
// U.S. GOVERNMENT RESTRICTED RIGHTS LEGEND:
// Use, duplication or disclosure by the Government is subject to restrictions
// as set forth in FAR 52.227.19(c)(2) or subparagraph (c)(1)(ii) of the Rights
// in Technical Data and Computer Software clause at DFARS 252.227-7013 and/or
// in similar or successor clauses in the FAR, or the DOD or NASA FAR
// Supplement.  Contractor/manufacturer is Silicon Graphics, Inc.,
// 2011 N. Shoreline Blvd. Mountain View, CA 94039-7311.
//
// THE CONTENT OF THIS WORK CONTAINS CONFIDENTIAL AND PROPRIETARY
// INFORMATION OF SILICON GRAPHICS, INC. ANY DUPLICATION, MODIFICATION,
// DISTRIBUTION, OR DISCLOSURE IN ANY FORM, IN WHOLE, OR IN PART, IS STRICTLY
// PROHIBITED WITHOUT THE PRIOR EXPRESS WRITTEN PERMISSION OF SILICON
// GRAPHICS, INC.
//
// pfGProgramParms.h
//
// $Id: pfGProgramParms.h,v 1.5 2004/06/14 17:23:33 naaman Exp $
// 


// Overview: pfGProgramParms: manages Parameters for Graphics/GPU shader Programs

//  Local Parameters (may) have to be reloaded every time a program
//  is bound. When the program is bound, if there are also LocP's
//  attached, that's when dirty checking and reloading occurs.

// 	-bill t. 2003.


#ifndef __PF_GPROGPARMS_H__
#define __PF_GPROGPARMS_H__

#ifndef PF_CPLUSPLUS_API
#define PF_CPLUSPLUS_API 1
#else
#if !PF_CPLUSPLUS_API
#error "Cannot include C++ API header with PF_CPLUSPLUS_API disabled."
#endif
#endif


#include <Performer/pr/pfObject.h>
#include <Performer/pr/pfState.h>

// this class handles these program types currently

extern "C" { 	// EXPORT to CAPI
/* this is the list of types, for now only float4's allowed */
#define PF_GPP_FLOAT_1  101
#define PF_GPP_FLOAT_2  102
#define PF_GPP_FLOAT_3  103
#define PF_GPP_FLOAT_4  104
#define PF_GPP_INT_1
#define PF_GPP_INT_2
#define PF_GPP_INT_3
#define PF_GPP_INT_4
#define PF_GPP_MATRIX_2x2
#define PF_GPP_MATRIX_3x3
#define PF_GPP_MATRIX_4x4
/* _T is for transpose (what is std c/pf) */
#define PF_GPP_MATRIX_2x2_T
#define PF_GPP_MATRIX_3x3_T
#define PF_GPP_MATRIX_4x4_T
}

#define PFGPROGRAMPARMS ((pfGProgramParms*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFGPROGRAMPARMSBUFFER ((pfGProgramParms*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfGProgramParms : public pfObject
{
public:
    // CAPI:basename GPParams
    pfGProgramParms(int _ptype);
    virtual ~pfGProgramParms();
public:
    // per class functions;
    static void	   init();
    static pfType* getClassType() { return classType; }

public:
    // virtual functions
    virtual int compare(const pfMemory *_mem) const;
    virtual int copy(const pfMemory *_src);
    virtual int print(uint _travMode, uint _verbose, char *_prefix, FILE *_file);
    void apply(void);

public: 
    // sets and gets
    void setParameters(int index, int type, int count, void* ptr);
    // future: (OpenGL shader object)
    // index = (int) setNamedParameters(char *name, int type, int count, (void*) ptr);

    // need update();
    
    void update() { dirty++; }
    
    void freeIndex(int ix);
    int  getNumParameters(void);
    void getParameters(int i, int *ix, int *type, int *count, void **v);
    void getParametersByIndex(int ix, int *type, int *count, void **v);
    int getType();
    
	    


private:
    int dirty;
    int index;
    unsigned short gpFlags;	// misc bits
    unsigned short gpType;
    void *table;		// internal table

private:
    static pfType	*classType;
};




#endif // .h
