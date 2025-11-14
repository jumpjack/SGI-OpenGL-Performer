/*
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
 // Permission to use, copy, distribute, and sell this software
 // and its documentation, as-is, for any purpose is hereby granted without
 // fee, provided that (i) the above copyright notices and this
 // permission notice appear in all copies of the software and related
 // documentation, and (ii) the name of Silicon Graphics may not be
 // used in any advertising or publicity relating to the software
 // without the specific, prior written permission of Silicon Graphics.
 // Permission to modify this software, and to use copy and distribute such
 // modified software, is hereby granted without fee, provided that (i) the
 // modified software is designed for use only in connection with the
 // Optimizer (tm) product, (ii) the modified software is not distributed,
 // incorporated, or otherwise included with any product that is
 // competitive with Optimizer (tm), (iii) the above copyright
 // notices and this permission notice appear in all copies of the software
 // and related documentation, and (iv) the name of Silicon Graphics may
 // not be used in any advertising or publicity relating to the software
 // without the specific, prior written permission of Silicon Graphics.
 //
 // THE SOFTWARE IS PROVIDED "AS-IS" AND WITHOUT WARRANTY OF ANY KIND,
 // EXPRESS, IMPLIED OR OTHERWISE, INCLUDING WITHOUT LIMITATION, ANY
 // WARRANTY OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 //
 // IN NO EVENT SHALL SILICON GRAPHICS BE LIABLE FOR ANY SPECIAL,
 // INCIDENTAL, INDIRECT OR CONSEQUENTIAL DAMAGES OF ANY KIND, OR ANY
 // DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
 // WHETHER OR NOT ADVISED OF THE POSSIBILITY OF DAMAGE, AND ON ANY
 // THEORY OF LIABILITY, ARISING OUT OF OR IN CONNECTION WITH THE USE
 // OR PERFORMANCE OF THIS SOFTWARE.
 //
 // #################################################################### 
 //
 */


#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef WIN32
#include <Performer/pfutil/getopt.h>
#else
#include <getopt.h>
#endif

#include <Performer/pf.h>
#include <Performer/pfdu.h>

typedef struct {
  float tol;
  pfBool oneColor, doTopo;
  pfTopo *topo;
  pfTessParaSurfaceAction *t;
} SharedData;

static SharedData *Shared = NULL;

#define TOPO_TEST_DEFAULT_CTOL_VALUE 0.01f
 	
/* pfNurbSurface input wrapper */
static pfNurbSurface *makeNurbSurface(int uknotcount, pfReal *uknots, 
				      int vknotcount, pfReal *vknots, 
				      int uorder, int vorder, 
				      int dimension, 
				      pfReal *ctlpoints, 
				      int ustride, int vstride);

/* pfNurbCurve2d input wrapper */
static pfCurve2d* makeNurbCurve2d(int knotcount, pfReal *knots, 
				  int order, int dimension,
				  pfReal *ctlpoints, int stride);

/* hardcode the first surface */
static pfNurbSurface *makeSurface0(void);

/* hardcode the second surface */
static pfNurbSurface *makeSurface1(void);

/* hardcode the third surface */
static pfNurbSurface *makeSurface2(void);

/* Helper function to make an appearance out of a color */
static pfGeoState *makeColor(float r,float g,float b);

/* A helper function which attaches a geostate to a newly created parasurface*/
static void setUpShape( pfParaSurface *sur, pfReal r, pfReal g, pfReal b );

static void setupTopology(pfParaSurface *nurb0,
			  pfParaSurface *nurb1,
			  pfParaSurface *nurb2)
{
  pfBoundary *b0, *b1, *b2;
  void *arena = pfGetSharedArena();

  /*
   * Set up topology
   */
  Shared->topo = pfNewTopo(arena);
  
  /* Add the surfaces into topology structure */
  pfTopoAddSurface(Shared->topo,nurb0);
  pfTopoAddSurface(Shared->topo,nurb1);
  pfTopoAddSurface(Shared->topo,nurb2);
  
  /* The first shared boundary:
     nurb1-trimCurve#1 matches nurb2-trimCurve#3, */
  b0 = pfNewBoundary(arena);
  pfTopoAddBoundary(Shared->topo, b0);
  pfBoundaryAddEdge(b0, 0, nurb0, 0, 1);
  pfBoundaryAddEdge(b0, 1, nurb2, 0, 3);
  pfEdgeBoundaryDir(pfGetParaSurfaceTrimCurve(nurb0, 0, 1), 1);
  pfEdgeBoundaryDir(pfGetParaSurfaceTrimCurve(nurb2, 0, 3), -1);
  
  /* The second shared boundary:
     nurb0-trimCurve#0 matches nurb1-trimCurve#2, */
  b1 = pfNewBoundary(arena);
  pfTopoAddBoundary(Shared->topo, b1);
  pfBoundaryAddEdge(b1, 0, nurb0, 0, 0);
  pfBoundaryAddEdge(b1, 1, nurb1, 0, 2);
  pfEdgeBoundaryDir(pfGetParaSurfaceTrimCurve(nurb0, 0, 0), 1);
  pfEdgeBoundaryDir(pfGetParaSurfaceTrimCurve(nurb1, 0, 2), -1);
  
  /* The third shared boundary:
     nurb1-trimCurve#1 matches nurb2-trimCurve#4 */
  b2 = pfNewBoundary(arena);
  pfTopoAddBoundary(Shared->topo, b2);
  pfBoundaryAddEdge(b2, 0, nurb1, 0, 1);
  pfBoundaryAddEdge(b2, 1, nurb2, 0, 4);
  pfEdgeBoundaryDir(pfGetParaSurfaceTrimCurve(nurb1, 0, 1), 1);
  pfEdgeBoundaryDir(pfGetParaSurfaceTrimCurve(nurb2, 0, 4), -1);
}

static
pfNode *makeObjects(void)
{
  pfNurbSurface *nurb0, *nurb1, *nurb2;
  pfGroup *sceneRootNode = NULL;
  void *arena = pfGetSharedArena();
  
  /*
   * Set up scene graph parameter
   */
  
  sceneRootNode = pfNewGroup();
  
  /*
   * Set the tolerance from the command line
   */
  
  Shared->t = pfNewTessParaSurfaceAction(arena);
  
  pfTessParaSurfaceActionChordalDevTol(Shared->t, Shared->tol);
  
  /*
   * Define the surfaces
   */
  nurb0 = makeSurface0();      
  nurb1 = makeSurface1();
  nurb2 = makeSurface2();
  
  pfAddChild(sceneRootNode, nurb0);
  pfAddChild(sceneRootNode, nurb1);
  pfAddChild(sceneRootNode, nurb2);
  
  /*
   * Sets appearence parameters
   */
  if(Shared->oneColor) {
    setUpShape((pfParaSurface *)nurb0, 1, 1, 1);
    setUpShape((pfParaSurface *)nurb1, 1, 1, 1);
    setUpShape((pfParaSurface *)nurb2, 1, 1, 1);
  } else {  
    setUpShape((pfParaSurface *)nurb0, 1, 0, 0);
    setUpShape((pfParaSurface *)nurb1, 0, 1, 0);
    setUpShape((pfParaSurface *)nurb2, 1, 1, 1);
  }
  
  /* setup topology, if specified via cmd line option (defaults to on) */
  if(Shared->doTopo)
    setupTopology((pfParaSurface *)nurb0, 
		  (pfParaSurface *)nurb1, 
		  (pfParaSurface *)nurb2);
  
  return (pfNode *)sceneRootNode;
}

/*
// Suppose we use c[i][j] denote the control points where
// i=0,...,numUControlPoints, j=0,...,numVControlPoints, and suppose
// c[i][j] corresponds to basis B_i[u] B_j[v],
// then 
// the control points are ordered in ctlpoints as following:
// c[i][j] = ctlpoints[ i*ustride + j*vstride].
//
// For example, if we put c[i][j] in ctlpoints like:
// c[0][0], c[0][1], c[0][2], ...., c[1][0], c[1][1], ...
// Then 
//    u_stride = numVControl_points * dimension 
//    v_stride = dimension 
//
// The dimension is 3 for irrational, 4 for rational
*/
static 
pfNurbSurface *makeNurbSurface(int uknotcount, pfReal *uknots, int vknotcount, 
			       pfReal *vknots, int uorder, int vorder, 
			       int dimension, pfReal *ctlpoints, int ustride, 
			       int vstride)
{
  pfNurbSurface *nurb = pfNewNurbSurface();
  int numUControlPoints = uknotcount - uorder;
  int numVControlPoints = vknotcount - vorder;
  int i,j;
  
  /* 
   * Set up the control hull size because we know a priori how big
   * the nurb is.  The next two lines are used for space
   * efficiency but are functionally unnecessary.
   */
  pfNurbSurfaceControlHullUSize(nurb, numUControlPoints);
  pfNurbSurfaceControlHullVSize(nurb, numVControlPoints);
  
  /* Sets the control hull */
  for ( i = 0; i < numUControlPoints; i++ ) {
    for ( j = 0; j < numVControlPoints; j++ ) {
      /* Notice that in pfNurbSurface, controlHull[i][j]
       * corresponds to basis B_i[u] B_j[v]. */
      pfVec3 v;
      pfReal *point = &(ctlpoints[i * ustride + j * vstride]);
      
      v[0] = point[0]; 
      v[1] = point[1]; 
      v[2] = point[2];
      /* Make the control hull a box, j maps to u and i maps to v */
      pfNurbSurfaceControlHull(nurb, i, j, v);
      
      /* Add the weights */
      if(dimension == 3)
	pfNurbSurfaceWeight(nurb, i, j, 1.0);
      else /* dimension is 4 */
	pfNurbSurfaceWeight(nurb, i, j, point[3]);
    }
  }

  /* Add the knot points */
  for ( i = 0; i < uknotcount; i++ )
    pfNurbSurfaceUknot(nurb, i, uknots[i]);
  for ( i = 0; i < vknotcount; i++ )
    pfNurbSurfaceVknot(nurb, i, vknots[i]);

  return nurb;
}

/* the i'th control point is ctlpoints[i*stride]
 * dimension is 2 for irrational, 3 for rational
 */
static pfCurve2d* makeNurbCurve2d(int knotcount, pfReal *knots, int order, 
				  int dimension,pfReal *ctlpoints, 
				  int stride)
{
  int i;
  pfNurbCurve2d *c = pfNewNurbCurve2d();

  pfCurve2dBeginT((pfCurve2d *)c,0.0);
  pfCurve2dEndT((pfCurve2d *)c, 1.0);

  /* control hull */
  pfNurbCurve2dControlHullSize(c, knotcount-order);
  for(i=0; i<knotcount - order; i++) {
    pfVec2 v;
    pfReal *point = &(ctlpoints[i*stride]);
    
    v[0] = point[0];
    v[1] = point[1];
    pfNurbCurve2dControlHull(c, i, v);
    if(dimension == 3)
      pfNurbCurve2dWeight(c, i, point[2]);
    else
      pfNurbCurve2dWeight(c, i, 1.0);
  }
  
  /* knots */
  for(i=0; i<knotcount; i++)
    pfNurbCurve2dKnot(c, i, knots[i]);

  return (pfCurve2d *)c;
}

/* hardcode the first surface */
static pfNurbSurface *makeSurface0(void)
{
  int uknotcount = 8;
  int vknotcount = 8;
  pfReal uknots[] = {0.000000, 0.000000, 0.000000, 0.000000, 
		     1.000000, 1.000000, 1.000000, 1.000000};
  pfReal vknots[] = {0.000000, 0.000000, 0.000000, 0.000000, 
		     1.000000, 1.000000, 1.000000, 1.000000};

  int uorder = 4;
  int vorder = 4;
  int dimension = 4;
  pfReal ctlpoints[] = {
    2245.399902, 534.385010, 128.220993, 1.000000,
    2232.209961, 535.632996, 128.483002, 1.000000,
    2218.560059, 536.471008, 127.068001, 1.000000,
    2206.560059, 536.640015, 121.078003, 1.000000,
    
    2245.600098, 541.369019, 131.072006, 1.000000,
    2234.229980, 542.741028, 130.475006, 1.000000, 
    2223.000000, 544.067017, 129.328003, 1.000000, 
    2212.600098, 544.976990, 124.885002, 1.000000,
    
    2245.870117, 548.521973, 133.651993, 1.000000,
    2237.030029, 549.848999, 132.677994, 1.000000,
    2228.939941, 550.820984, 130.828003, 1.000000,
    2220.699951, 552.039978, 128.225006, 1.000000,
    
    2246.449951, 556.013000, 134.653000, 1.000000,
    2240.909912, 556.570007, 133.682999, 1.000000,
    2235.409912, 556.989014, 132.419998, 1.000000,
    2229.979980, 557.247986, 130.886993, 1.000000
    };
				  
  /* trim curve */
  int defaultKnotCount = 4;
  pfReal defaultKnots[] = {0,0,1,1};
  int defaultOrder = 2;
  int defaultDimension = 2;
  
  pfReal trimCtlPoints0[] = {0, 0, 1, 0};
  pfReal trimCtlPoints1[] = {1, 0, 1, 1};
  pfReal trimCtlPoints2[] = {1, 1, 0, 1};
  pfReal trimCtlPoints3[] = {0, 1, 0, 0};

  pfNurbSurface *nurb = 
    makeNurbSurface(uknotcount, uknots, vknotcount, vknots, uorder, vorder, 
		    dimension, ctlpoints,
		    (vknotcount - vorder) * dimension, dimension);

  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints0, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints1, defaultDimension), 
		     NULL);

  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints2, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints3, defaultDimension), 
		     NULL);
  
  return nurb;
}

/* hardcode the second surface */
static pfNurbSurface *makeSurface1(void)
{
  int uknotcount = 8;
  int vknotcount = 9;
  pfReal uknots[] = {0.000000, 0.000000, 0.000000, 0.000000, 
		     1.000000, 1.000000, 1.000000, 1.000000};
  pfReal vknots[] = {0.000000, 0.000000, 0.000000, 0.000000, 
		     1.000000, 2.000000, 2.000000, 2.000000, 2.000000};

  int uorder = 4;
  int vorder = 4;
  int dimension = 4;
  pfReal ctlpoints[] = {
    2280.449951, 529.025024, 123.833000, 1.000000 ,
    2274.709961, 530.190979, 124.849998, 1.000000 ,
    2263.110107, 532.348999, 126.932999, 1.000000 ,
    2251.340088, 533.823975, 128.082993, 1.000000 ,
    2245.399902, 534.385010, 128.220993, 1.000000 ,
    
    2282.469971, 535.398987, 128.875000, 1.000000 ,
    2276.399902, 536.697998, 129.688995, 1.000000 ,
    2264.270020, 539.072998, 131.091003, 1.000000 ,
    2251.800049, 540.721985, 131.337997, 1.000000 ,
    2245.600098, 541.361023, 131.087997, 1.000000 ,
    
    2284.639893, 542.458008, 132.936996, 1.000000 ,
    2278.290039, 543.697998, 133.841003, 1.000000 ,
    2265.360107, 546.057007, 134.938004, 1.000000 ,
    2252.360107, 547.822021, 134.391006, 1.000000 ,
    2245.870117, 548.541016, 133.639999, 1.000000 ,
    
    2286.850098, 549.804993, 136.270996, 1.000000 ,
    2280.169922, 551.151001, 136.964996, 1.000000 ,
    2266.679932, 553.580017, 137.332993, 1.000000 ,
    2253.149902, 555.338013, 135.828003, 1.000000 ,
    2246.449951, 556.013000, 134.653000, 1.000000
    };
				  
  /* trim curve */
  int defaultKnotCount = 4;
  pfReal defaultKnots[] = {0,0,1,1};
  int defaultOrder = 2;
  int defaultDimension = 2;
  
  pfReal trimCtlPoints0[] = {0, 0, 1, 0};
  pfReal trimCtlPoints1[] = {1, 0, 1, 2};
  pfReal trimCtlPoints2[] = {1, 2, 0, 2};
  pfReal trimCtlPoints3[] = {0, 2, 0, 0};

  pfNurbSurface *nurb = 
    makeNurbSurface(uknotcount, uknots, vknotcount, vknots, uorder, vorder, 
		    dimension, ctlpoints,
		    (vknotcount - vorder) * dimension, dimension);
  
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints0, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints1, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints2, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints3, defaultDimension), 
		     NULL);

  return nurb;					
}

/* hardcode the third surface */
static pfNurbSurface *makeSurface2(void)
{
  int uknotcount = 8;
  int vknotcount = 8;
  pfReal uknots[] = {0.000000, 0.000000, 0.000000, 0.000000, 
		     1.000000, 1.000000, 1.000000, 1.000000};
  pfReal vknots[] = {0.000000, 0.000000, 0.000000, 0.000000, 
		     1.000000, 1.000000, 1.000000, 1.000000};

  int uorder = 4;
  int vorder = 4;
  int dimension = 4;
  pfReal ctlpoints[] = {
    2286.850098, 549.804993, 136.270996, 1.000000 ,
    2288.100098, 553.984985, 138.173996, 1.000000 ,
    2289.399902, 558.450012, 139.414993, 1.000000 ,
    2290.689941, 562.999023, 139.940994, 1.000000 ,
    
    2267.989990, 553.607971, 138.227997, 1.000000 ,
    2274.610107, 558.424988, 139.738007, 1.000000 ,
    2281.669922, 563.883972, 140.964996, 1.000000 ,
    2288.929932, 568.903015, 140.677994, 1.000000 ,
    
    2248.570068, 556.361023, 136.128998, 1.000000 ,
    2260.629883, 562.513977, 139.365005, 1.000000 ,
    2273.520020, 569.508972, 141.151993, 1.000000 ,
    2287.050049, 575.062012, 140.550995, 1.000000 ,
    
    2229.979980, 557.247986, 130.886993, 1.000000 ,
    2247.120117, 566.843018, 135.787003, 1.000000 ,
    2265.870117, 574.684998, 138.447006, 1.000000 ,
    2285.239990, 580.599976, 138.240005, 1.000000
    };

  /* trim curve */
  int defaultKnotCount = 4;
  pfReal defaultKnots[] = {0,0,1,1};
  int defaultOrder = 2;
  int defaultDimension = 2;
  
  pfReal trimCtlPoints0[] = {0, 0, 1, 0};
  pfReal trimCtlPoints1[] = {1, 0, 1, 1};
  pfReal trimCtlPoints2[] = {1, 1, 0, 1};
  pfReal trimCtlPoints3[] = {0, 1, 0, 0.707872};
  pfReal trimCtlPoints4[] = {0, 0.707872, 0, 0};

  /* flip uv contrl hull so that the orientation is cosistent with 
     surface1 and surface2. */
  pfNurbSurface *nurb = 
    makeNurbSurface(uknotcount, uknots, vknotcount, vknots, uorder, vorder, 
		    dimension, ctlpoints, dimension, 
		    (uknotcount - uorder) * dimension);

  
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints0, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints1, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints2, defaultDimension), 
		     NULL);
  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints3, defaultDimension), 
		     NULL);

  pfParaSurfaceAddTrimCurve((pfParaSurface *)nurb,
			    0, makeNurbCurve2d(defaultKnotCount, defaultKnots, 
					defaultOrder, defaultDimension,
					trimCtlPoints4, defaultDimension), 
		     NULL);

  return nurb;					
}

/* Helper function to make an appearance out of a color */
static pfGeoState *makeColor(float r,float g,float b)
{
   pfGeoState *app = NULL;
   pfMaterial	 *mtl = pfNewMtl(pfGetSharedArena());

   /* Material color, the diffuse and specular coefficient */
   pfMtlColor(mtl, PFMTL_SPECULAR, r, g, b );
   pfMtlColor(mtl, PFMTL_DIFFUSE, r, g, b);

   /* Specular power term in a scale of 0.0 to 1.0 */
   pfMtlShininess(mtl, 16.0f);

   /* Attach the material onto the appearance */
   app = pfNewGState(pfGetSharedArena());
   
   pfGStateAttr(app, PFSTATE_FRONTMTL, mtl);
   /* pfGStateAttr(app, PFSTATE_BACKMTL,  mtl); */
   pfGStateMode(app, PFSTATE_ENLIGHTING, PF_ON);

   /* Hand it back */
   return app;
}

/* A helper function which attaches a geostate to a newly created parasurface*/
static void setUpShape( pfParaSurface *sur , pfReal r, pfReal g, pfReal b)
{
  /* Set the appearance of this shape to be some color */
   pfGeoState *c_app = makeColor( (float)r, (float)g, (float)b );

   /* Attach the geometry and appearance off of the shape */
   pfParaSurfaceGState(sur, c_app);
}

int main(int argc, char *argv[])
{
  int opt;
  pfNode *obj = NULL;

  pfInit();

  Shared = (SharedData *)pfCalloc(1, sizeof(SharedData), pfGetSharedArena());
  Shared->oneColor = 0;
  Shared->doTopo = 1;
  Shared->topo = NULL;
  Shared->tol = TOPO_TEST_DEFAULT_CTOL_VALUE;
  Shared->t = NULL;

  while((opt = getopt(argc,argv,"t:cda")) != -1) {
    switch(opt) {
    case 'c': 
      pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Using single color for all surfaces");
      Shared->oneColor = 1; 
      break;
    case 't': 
      Shared->tol = atof(optarg); 
      pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Setting ctol to %g",Shared->tol);
      break;
    case 'd': 
      pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Disabling topology construction");
      Shared->doTopo = 0; 
      break;
    default:
      pfNotify(PFNFY_WARN,PFNFY_PRINT,
	       "Unknown cmd lineoption '%c'; ignoring",opt);
      break;
    }
  }

  pfdInitConverter("pfb");
  pfConfig();
  
  obj = makeObjects(); 

  if(obj == NULL) {
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,
	     "Unable to create scene graph objs. Exiting");
    pfExit();
  }

  if(Shared->tol > 0.0f) /* tessellate the surfaces ... */
    pfdTessellateGeometry(obj, Shared->t);
  else
    pfNotify(PFNFY_WARN,PFNFY_PRINT,
	     "ctol for tessellator is <= 0.0 (%g) skipping tessalltion step",
	     Shared->tol);

  pfdStoreFile(obj,"topoTest.pfb");

  pfExit();
  
  return 0;
}
