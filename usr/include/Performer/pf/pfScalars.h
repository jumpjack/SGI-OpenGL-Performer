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


#ifndef __pfScalars_H__
#define __pfScalars_H__

#ifndef PF_CPLUSPLUS_API
#define PF_CPLUSPLUS_API 1
#else
#if !PF_CPLUSPLUS_API
#error "Cannot include C++ API header with PF_CPLUSPLUS_API disabled."
#endif
#endif

#include <Performer/pf/pfScalar.h>

#define PFCOMPOSITESCALAR ((pfCompositeScalar*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFCOMPOSITESCALARBUFFER ((pfCompositeScalar*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfCompositeScalar : public pfScalar
{
public:
  pfCompositeScalar( );
  //CAPI:private
  pfCompositeScalar(pfScalar *outFun, pfScalar *inFun);
  //CAPI:public
  virtual ~pfCompositeScalar();
  
  pfScalar *getOutF() const {return outF;}
  pfScalar *getInF() const {return inF;}
  void      setOutF(pfScalar *outF);
  void      setInF(pfScalar *inF);

  pfReal eval(pfReal u);

  static void init();
  static pfType* getClassType() { return classType; }
  
  virtual int compare(const pfMemory *_mem) const;
  virtual int copy(const pfMemory *_src);

 protected:
  pfScalar *outF, *inF; /* inside and outside functions */

 private:
  static pfType *classType;
};

#define PFCOSSCALAR ((pfCosScalar*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFCOSSCALARBUFFER ((pfCosScalar*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfCosScalar : public pfScalar
{
public:
  pfCosScalar( );
  virtual ~pfCosScalar();
  pfReal eval(pfReal u);
  
  static void init();
  static pfType* getClassType() { return classType; }
  
private:
  static pfType *classType;
};


#define PFSINSCALAR ((pfSinScalar*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFSINSCALARBUFFER ((pfSinScalar*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfSinScalar : public pfScalar
{
public:
   pfSinScalar( );
   virtual ~pfSinScalar();
   pfReal eval(pfReal u);

  static void init();
  static pfType* getClassType() { return classType; }

private:
  static pfType *classType;
};

#define PFPOLYSCALAR ((pfPolyScalar*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFPOLYSCALARBUFFER ((pfPolyScalar*)buf->pf_indexUpdatable(this))

class DLLEXPORT pfPolyScalar : public pfScalar
{
public:
  pfPolyScalar();
  //CAPI:private
  pfPolyScalar(int degree,pfReal* coef);
  //CAPI:public
  virtual ~pfPolyScalar();
  
  void set(int degree,pfReal* coef);
  int getDegree() const {return degree;}
  pfReal getCoef(int i) {return coef[i];}
  pfReal eval(pfReal u);
  
  static void init();
  static pfType* getClassType() { return classType; }
  
  virtual int compare(const pfMemory *_mem) const;
  virtual int copy(const pfMemory *_src);

protected:
  int degree; // the degree of the polynomial
  pfReal *coef; // the coefficients of the polynomial.

private:
  static pfType *classType;
};

#endif
