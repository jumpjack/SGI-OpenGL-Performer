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

#ifndef _pfOrientedLine3d_h_
#define _pfOrientedLine3d_h_

#ifndef PF_CPLUSPLUS_API
#define PF_CPLUSPLUS_API 1
#else
#if !PF_CPLUSPLUS_API
#error "Cannot include C++ API header with PF_CPLUSPLUS_API disabled."
#endif
#endif

#include <Performer/pf/pfLine3d.h>


#define PFORIENTEDLINE3D ((pfOrientedLine3d*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFORIENTEDLINE3DBUFFER ((pfOrientedLine3d*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfOrientedLine3d : public pfLine3d
{
public:

    inline void setUpPoint(pfReal ux,pfReal uy,pfReal uz)  {
        PFORIENTEDLINE3D->nb_setUpPoint(ux, uy, uz);
    }

    inline void getUpPoint(pfReal *ux,pfReal *uy,pfReal *uz) const  {
        PFORIENTEDLINE3D->nb_getUpPoint(ux, uy, uz);
    }

    inline void evalNorm(pfReal t,pfRVec3 &norm)  {
        PFORIENTEDLINE3D->nb_evalNorm(t, norm);
    }
public:
  //CAPI:basename OrientedLine3d
  //CAPI:updatable
  //CAPI:newargs
  pfOrientedLine3d();
  //CAPI:verb NewOrientedLine3dWithArgs
  pfOrientedLine3d(pfReal x1,pfReal y1,pfReal z1,pfReal t1,pfReal x2,pfReal y2,pfReal z2,pfReal t2,pfReal ux,pfReal uy,pfReal uz);
  virtual ~pfOrientedLine3d();

protected:
   pfOrientedLine3d(pfBuffer *buf);
   pfOrientedLine3d(const pfOrientedLine3d* prev,pfBuffer *buf);

public:
   static pfType* getClassType() { return classType; }
   static void init();

PFINTERNAL:
   virtual void pf_applyUpdate(const pfUpdatable *prev,int upId);
   virtual pfUpdatable *pf_bufferClone(pfBuffer *buf);

PFINTERNAL:
   virtual pfNode *nb_clone();
   virtual int nb_flatten(pfTraverser *);

public:
   void nb_setUpPoint(pfReal ux,pfReal uy,pfReal uz);
   void nb_getUpPoint(pfReal *ux,pfReal *uy,pfReal *uz) const;
   void nb_evalNorm(pfReal t,pfRVec3 &norm);


protected:
   pfRVec3 up;

private:
  static pfType *classType;
};
#endif
