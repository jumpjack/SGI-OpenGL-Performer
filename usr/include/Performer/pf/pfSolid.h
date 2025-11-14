 //
 // Copyright 1996,1997,1998 Silicon Graphics, Inc.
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
 // ####################################################################



// $Revision: 1.9 $
// $Date: 2004/06/14 17:23:33 $


#ifndef _pfSolid_h_
#define _pfSolid_h_

#ifndef PF_CPLUSPLUS_API
#define PF_CPLUSPLUS_API 1
#else
#if !PF_CPLUSPLUS_API
#error "Cannot include C++ API header with PF_CPLUSPLUS_API disabled."
#endif
#endif

#include <Performer/pf/pfDVector.h>
#include <Performer/pf/pfParaSurface.h>

class pfParaSurface;

#define PFSOLID ((pfSolid*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFSOLIDBUFFER ((pfSolid*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfSolid : public pfObject
{
public:
   pfSolid();
  ~pfSolid();

   static void init();
   static pfType *getClassType() { return classType; }

   void addSurface( pfParaSurface* sur );
   pfParaSurface* getSurface( int i) {return surfaces[i];}
   int getSurfaceCount( ) {return surfaces.getLen(); }
   void setSolidId(int _solidId) { solidId = _solidId;}
   // hidden -- used in pfTopo.C, treated as private

   int getSolidId()         { return solidId;}

protected:

   // List of surfaces that make up the solid.
   pfDVector<pfParaSurface*> surfaces;

   // The index of the solid in the solid list of the topology.
   int solidId;

   // Flag indicating whether a solid is closed or not.
   pfLoop      shell;
 private:
   static pfType *classType;
};
#endif
