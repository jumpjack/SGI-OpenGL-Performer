 // Copyright 1996,1997,1998 Silicon Graphics, Inc.
 // ALL RIGHTS RESERVED
 // UNPUBLISHED -- Rights reserved under the copyright laws of the United
 // States.   Use of a copyright notice is precautionary only and does not
 // imply publication or disclosure.
 // U.S. GOVERNMENT RESTRICTED RIGHTS LEGEND:
 // Use, duplication or disclosure by the Government is subject to restrictions
 // as set forth in FAR 52.227.19(c)(2) or subparagraph (c)(1)(ii) of the Rights
 // in Technical Data and Computer Software clause at DFARS 252.227-7013 and/or
 // in similar or successor clauses in the FAR, or the DOD or NASA FAR
 // Supplement.  Contractor/manufacturer is Silicon Graphics, Inc.,
 // 2011 N. Shoreline Blvd. Mountain View, CA 94039-7311.
 // THE CONTENT OF THIS WORK CONTAINS CONFIDENTIAL AND PROPRIETARY
 // INFORMATION OF SILICON GRAPHICS, INC. ANY DUPLICATION, MODIFICATION,
 // DISTRIBUTION, OR DISCLOSURE IN ANY FORM, IN WHOLE, OR IN PART, IS STRICTLY
 // PROHIBITED WITHOUT THE PRIOR EXPRESS WRITTEN PERMISSION OF SILICON
 // GRAPHICS, INC.
 // ####################################################################


#ifndef _PF_DISCURVE2D_H_
#define _PF_DISCURVE2D_H_

#ifndef PF_CPLUSPLUS_API
#define PF_CPLUSPLUS_API 1
#else
#if !PF_CPLUSPLUS_API
#error "Cannot include C++ API header with PF_CPLUSPLUS_API disabled."
#endif
#endif

#include <Performer/pf/pfRep.h>
#include <Performer/pf/pfDVector.h>

#define PFDISCURVE2D ((pfDisCurve2d*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFDISCURVE2DBUFFER ((pfDisCurve2d*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfDisCurve2d : public pfRep
{
public:

    inline void set(int nPoints, pfReal *points)  {
        PFDISCURVE2D->nb_set(nPoints, points);
    }

    inline pfRVec2 getBeginPt() const  {
        return PFDISCURVE2D->nb_getBeginPt();
    }

    inline pfRVec2 getEndPt()  {
        return PFDISCURVE2D->nb_getEndPt();
    }

    inline pfLoop getClosed()  {
        return PFDISCURVE2D->nb_getClosed();
    }

    inline void setClosed(pfLoop c)  {
        PFDISCURVE2D->nb_setClosed(c);
    }

    inline void setPoint(int i, const pfRVec2& pnt)  {
        PFDISCURVE2D->nb_setPoint(i, pnt);
    }

    inline pfRVec2 getPoint(int i) const  {
        return PFDISCURVE2D->nb_getPoint(i);
    }

    inline int getPointCount()  {
        return PFDISCURVE2D->nb_getPointCount();
    }

    inline pfRVec2 getTangent(int i) const  {
        return PFDISCURVE2D->nb_getTangent(i);
    }

    inline pfRVec2 getNormal(int i) const  {
        return PFDISCURVE2D->nb_getNormal(i);
    }

    inline pfReal getCurvature(int i) const  {
        return PFDISCURVE2D->nb_getCurvature(i);
    }

    inline pfRVec2* getPointByAddr(int i)  {
        return PFDISCURVE2D->nb_getPointByAddr(i);
    }

    inline void computeTangents()  {
        PFDISCURVE2D->nb_computeTangents();
    }

    inline void computeNormals()  {
        PFDISCURVE2D->nb_computeNormals();
    }

    inline void computeCurvatures()  {
        PFDISCURVE2D->nb_computeCurvatures();
    }

    inline void computeDerivatives()  {
        PFDISCURVE2D->nb_computeDerivatives();
    }
public:
   //CAPI:updatable
   //CAPI:newargs
   pfDisCurve2d();
   //CAPI:private
   pfDisCurve2d(int nPoints,pfReal* points);
   virtual ~pfDisCurve2d();

protected:
   pfDisCurve2d(pfBuffer* buf);
   pfDisCurve2d(const pfDisCurve2d* prev, pfBuffer* buf);

public:
   // per class functions
   static void init();
   static pfType* getClassType() { return classType; }

public:     // pfMemory virtual functions

PFINTERNAL:     // pfUpdatable virtual functions
   virtual void         pf_applyUpdate(const pfUpdatable *prev, int  upId);
   virtual pfUpdatable* pf_bufferClone(pfBuffer *buf);

PFINTERNAL:     // pfNode virtual functions
   virtual pfNode*  nb_clone();
   virtual int      nb_flatten(pfTraverser* trav);

PFINTERNAL:     // class specific sets and gets

   // Accessor functions
   void nb_set(int nPoints, pfReal *points);
   //CAPI:private
   pfRVec2 nb_getBeginPt() const { return p(0);}
   //CAPI:private
   pfRVec2 nb_getEndPt() { return p[p.getLen()-1];}
   //CAPI:public
   pfLoop nb_getClosed();
   void nb_setClosed(pfLoop c);
   void nb_setPoint(int i, const pfRVec2& pnt) {p[i] = pnt;}
   //CAPI:private
   pfRVec2 nb_getPoint(int i) const {return p(i);}
   //CAPI:public
   int nb_getPointCount() {return p.getLen();}
   //CAPI:private
   pfRVec2 nb_getTangent(int i) const {return t(i);}
   //CAPI:private
   pfRVec2 nb_getNormal(int i) const {return n(i);}
   //CAPI:public
   pfReal nb_getCurvature(int i)  const {return c(i);}

   pfRVec2 *nb_getPointByAddr(int i) { return &(p[i]); }

#if (PF_MAJOR_VERSION == 3) && (PF_MINOR_VERSION == 3)
#error "change pf_computeXXX to nb_computeXXX and remove this #if statement"
#else
   void nb_computeTangents()    { pf_computeTangents(); }
   void nb_computeNormals()     { pf_computeNormals();  }
   void nb_computeCurvatures()  { pf_computeCurvatures(); }
   void nb_computeDerivatives() { pf_computeDerivatives(); }
#endif

   // Evaluators
   void pf_computeTangents();
   void pf_computeNormals();
   void pf_computeCurvatures();
   void pf_computeDerivatives();


public:
   // Data members
   pfDVector<pfRVec2>  p;
   pfDVector<pfRVec2>  t;
   pfDVector<pfRVec2>  n;
   pfDVector<pfReal>  c;
   pfDVector<pfReal>  u;
   pfDVector<pfReal>  ds;
   pfReal           arcLength;
   pfLoop           closed;

private:
   static pfType*      classType;
};
#endif
