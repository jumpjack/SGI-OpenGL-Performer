//
// Copyright 2003, Silicon Graphics, Inc.
// ALL RIGHTS RESERVED
//
// This source code ("Source Code") was originally derived from a
// code base owned by Silicon Graphics, Inc. ("SGI")
// 
// LICENSE: SGI grants the user ("Licensee") permission to reproduce,
// distribute, and create derivative works from this Source Code,
// provided that: (1) the user reproduces this entire notice within
// both source and binary format redistributions and any accompanying
// materials such as documentation in printed or electronic format;
// (2) the Source Code is not to be used, or ported or modified for
// use, except in conjunction with OpenGL Performer; and (3) the
// names of Silicon Graphics, Inc.  and SGI may not be used in any
// advertising or publicity relating to the Source Code without the
// prior written permission of SGI.  No further license or permission
// may be inferred or deemed or construed to exist with regard to the
// Source Code or the code base of which it forms a part. All rights
// not expressly granted are reserved.
// 
// This Source Code is provided to Licensee AS IS, without any
// warranty of any kind, either express, implied, or statutory,
// including, but not limited to, any warranty that the Source Code
// will conform to specifications, any implied warranties of
// merchantability, fitness for a particular purpose, and freedom
// from infringement, and any warranty that the documentation will
// conform to the program, or any warranty that the Source Code will
// be error free.
// 
// IN NO EVENT WILL SGI BE LIABLE FOR ANY DAMAGES, INCLUDING, BUT NOT
// LIMITED TO DIRECT, INDIRECT, SPECIAL OR CONSEQUENTIAL DAMAGES,
// ARISING OUT OF, RESULTING FROM, OR IN ANY WAY CONNECTED WITH THE
// SOURCE CODE, WHETHER OR NOT BASED UPON WARRANTY, CONTRACT, TORT OR
// OTHERWISE, WHETHER OR NOT INJURY WAS SUSTAINED BY PERSONS OR
// PROPERTY OR OTHERWISE, AND WHETHER OR NOT LOSS WAS SUSTAINED FROM,
// OR AROSE OUT OF USE OR RESULTS FROM USE OF, OR LACK OF ABILITY TO
// USE, THE SOURCE CODE.
// 
// Contact information:  Silicon Graphics, Inc., 
// 1600 Amphitheatre Pkwy, Mountain View, CA  94043, 
// or:  http://www.sgi.com
//


#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <Performer/pf.h>
#include <Performer/pr/pfGeoState.h>
#include <Performer/pr/pfMaterial.h>

#include <Performer/pf/pfDisCurve3d.h>
#include <Performer/pf/pfNurbSurface.h>
#include <Performer/pf/pfCircle3d.h>
#include <Performer/pf/pfCircle2d.h>
#include <Performer/pf/pfSuperQuadCurve2d.h>
#include <Performer/pf/pfSuperQuadCurve3d.h>
#include <Performer/pf/pfLine2d.h>
#include <Performer/pf/pfNurbCurve2d.h>
#include <Performer/pf/pfNurbCurve3d.h>
#include <Performer/pf/pfHsplineCurve3d.h>
#include <Performer/pf/pfHsplineSurface.h>
#include <Performer/pf/pfCoonsSurface.h>
#include <Performer/pf/pfFrenetSweptSurface.h>
#include <Performer/pf/pfPlaneSurface.h>
#include <Performer/pf/pfTorusSurface.h>
#include <Performer/pf/pfSphereSurface.h>
#include <Performer/pf/pfCylinderSurface.h>
#include <Performer/pf/pfConeSurface.h>
#include <Performer/pf/pfRuledSurface.h>
#include <Performer/pf/pfScalars.h>

#include <Performer/pfdb/pfpfb.h>

// Viewing and object offsets
#define PF_VIEWDIST	-20.0f
#define PF_XDIST	7.0f

// Objects to draw
#define NURB		1
#define SPLINEC		0 /* XXX Alex */
#define TORUS	 	1
#define SPHERE 		1
#define CYL		1
#define CONE		1
#define RULED 		1
#define PLANE           1
#define COONS           1
#define HSPLINE         1
#define FSWEPT          1
#if 0
#define SUPERQUAD       1
#endif
#define CUBOID	        0 /* XXX Alex */

typedef struct {
  // Command line parameters
  int   count;
} SharedData;

static SharedData *shared = NULL;

// Helper function to make an appearance out of a color
static pfGeoState *makeColor(float r,float g,float b)
{
   pfMaterial	 *mtl = new pfMaterial;

   // Material color, the diffuse and specular coefficient
   mtl->setColor(PFMTL_SPECULAR, r, g, b);
   mtl->setColor(PFMTL_DIFFUSE, r, g, b);

   mtl->setShininess(16.0f);

   // Attach the material onto the appearance
   pfGeoState *gState = new pfGeoState();

   gState->setAttr(PFSTATE_FRONTMTL, mtl);
   // gState->setAttr(PFSTATE_BACKMTL,  mtl);
   gState->setMode(PFSTATE_ENLIGHTING, PF_ON);
   gState->setMode(PFSTATE_CULLFACE, PF_OFF);

   // Hand it back
   return gState;
}

// Scalar curve used by the swept surface primitive
static pfScalar *makeProfile( )
{
   //we want to define the function: 0.5*cos(t*5.0) + 1.25;
   //which will be used as  the profile function 
   pfReal c1[] = {0, 5.0};
   pfPolyScalar* p1 = new pfPolyScalar(1, c1);
   pfReal c2[] = {1.25, 0.5};
   pfPolyScalar* p2 = new pfPolyScalar(1, c2);
   pfCosScalar *co = new pfCosScalar();
   pfCompositeScalar *f1 = new pfCompositeScalar(co, p1);
   pfCompositeScalar *profile = new pfCompositeScalar(p2, f1);
   return profile;   
}

// A helper function which attaches a rep to a newely created shape
// and attaches that shape to the scene graph
static void setUpShape(pfGroup *p, pfParaSurface *rep, 
		       pfReal x, pfReal y, pfReal z )
{
   // Get the current origin of the object
   pfVec3 org;

   rep->getOrigin(org);

   // Add the incoming offest to it
   org[0] += x;
   org[1] += y;
   org[2] += z;

   // Now reset the origin to include the incoming offset
   rep->setOrigin( org );

   // Set the appearance of this shape to be a random color
   pfGeoState *c_app = 
      makeColor( (float)rand()/((2<<15) - 1.0f),
		 (float)rand()/((2<<15) - 1.0f),
		 (float)rand()/((2<<15) - 1.0f) );

   // Attach the geometry and appearance off of the shape
   rep->setGState(c_app);

   // Attach the shape to the scene graph
   p->addChild(rep);
}

pfGroup *makeObjects(pfGroup *root)
{

   // Loop induction variable: the number of copies of reps we want
   int nVersions;

   // Loop over the reps making "count" copies
   for ( nVersions = 0; nVersions < shared->count; nVersions++ )
   {
      //  The number of objects drawn, used to position the rep in X
      int numObject = 0;

      pfGroup *g = new pfGroup();
      root->addChild(g);

      // Global Y or row offset
      pfReal Y = nVersions * 7.0;

      // Now all of the reps
#if (NURB == 1)
      /////////////////////////////////
      // NURB
      ////////////////////////////////
      int i, j;
      pfNurbSurface *nurb = new pfNurbSurface;

      // Control hull dimensions
#define USIZE 4
#define VSIZE 5

      // Set up the control hull size because we know a priori how big
      // the nurb is.  The next two lines are used for space
      // efficiency but are functionally unnecessary.
      nurb->setControlHullUSize(USIZE);
      nurb->setControlHullVSize(VSIZE);

      // Make the control hull be an oscillating grid
      for ( i = 0; i < VSIZE; i++ )
      {
	 pfReal y = i/(float)(VSIZE - 1) * 2.0*PF_PI - PF_PI;
      
	 for ( j = 0; j < USIZE; j++ )
	 {
	    pfReal x = j/(float)(USIZE - 1) * 2.0*PF_PI - PF_PI;
	    pfReal val = 6*pow( (double) cos(sqrt(x*x + y*y)), 2.0); 

	    // Make the control hull a box, j maps to u and i maps to v
	    nurb->setControlHull( j, i, pfVec3( x, y, val));

	    // Add the weights
	    nurb->setWeight( j, i, 1.0 );
	 }
      }

      // Add the knot points
      nurb->setUknot( 0,  0.0 );
      nurb->setUknot( 1,  0.0 );
      nurb->setUknot( 2,  0.0 );
      nurb->setUknot( 3,  0.0 );
      nurb->setUknot( 4,  1.0 );
      nurb->setUknot( 5,  1.0 );
      nurb->setUknot( 6,  1.0 );
      nurb->setUknot( 7,  1.0 );

      nurb->setVknot( 0,  0.0 );
      nurb->setVknot( 1,  0.0 );
      nurb->setVknot( 2,  0.0 );
      nurb->setVknot( 3,  0.0 );
      nurb->setVknot( 4,  1.0 );
      nurb->setVknot( 5,  1.0 );
      nurb->setVknot( 6,  1.0 );
      nurb->setVknot( 7,  1.0 );

      // Only trim reps in the first row
      if ( nVersions <= 0 )
      {
	 // Add a super quadric trim curve 
	 pfSuperQuadCurve2d  *trimCircle0 = new pfSuperQuadCurve2d( 0.25, new pfVec2(0.25, 0.50), 2.0 );
	 nurb->addTrimCurve( 0, trimCircle0, NULL );

	 // make a 4-th order nurb trim curve
	 pfNurbCurve2d *l = new pfNurbCurve2d;

	 l->setKnot(0,0.0);
	 l->setKnot(1,0.0);
	 l->setKnot(2,0.0);
	 l->setKnot(3,0.0);
	 l->setKnot(4,1.0);
	 l->setKnot(5,1.0);
	 l->setKnot(6,1.0);
	 l->setKnot(7,1.0);
	 l->setControlHull(0,pfVec2(0.50,0.50));
	 l->setControlHull(1,pfVec2(0.90,0.10));
	 l->setControlHull(2,pfVec2(0.90,0.90));
	 l->setControlHull(3,pfVec2(0.50,0.50));

	 nurb->addTrimCurve( 1, l, NULL  );
      }

      setUpShape( g, nurb, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (SPLINEC == 1)
      /////////////////////////////////
      // Spline Curve
      ////////////////////////////////
      pfHsplineCurve3d *splinec = new pfHsplineCurve3d;
      pfDisCurve3d     *data    = new pfDisCurve3d;

      // Points to interpolate
#define SIZE 21

      pfReal pnts[SIZE][3];

      // Make the control hull be an spiral
      for ( i = 0; i < SIZE; i++ )
      {
	 pfReal theta = i/(float)(SIZE - 1) * PF_PI*2.0;
	 pfReal z = i/(float)(SIZE - 1) * 3.0;
	 pfReal x = cos(theta)*z;
	 pfReal y = sin(theta)*z;
	 
	 pnts[i][0] = x;
	 pnts[i][1] = y;
	 pnts[i][2] = z;
      }

      data->set( SIZE, &pnts[0][0] );
      data->computeTangents();

      for ( i = 0; i < SIZE; i++ )
      {
	 splinec->setPoint(   i, data->getPoint(i) );
	 splinec->setTangent( i, data->getTangent(i) );
	 splinec->setKnot(    i, (float)i );
      }
      delete data;
      data=NULL; 
      
      setUpShape( g, splinec, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (HSPLINE == 1)
      /////////////////////////////////
      // HSPLINE
      ////////////////////////////////

      // Use a portion of the nurb surface to define a Hermite spline
      // surface
#define      HS_U   5
#define      HS_V   3
#define      HS_DIM HS_V*HS_U*3

      pfReal hsPt[HS_DIM], hsDu[HS_DIM],
	     hsDv[HS_DIM], hsDuv[HS_DIM],
             hsUu[HS_U],   hsVv[HS_V];
      int    hsUstride = HS_U, 
	     hsVstride = HS_V;
      pfReal intervU = 0.20;
      pfReal intervV = 0.35;

      for ( i = 0; i < HS_U; i++ )
      {

          for ( j = 0; j < HS_V; j++ )
          {
              // Evaluate the nurb at sample points.
              pfVec3 nurbPt, nurbDu, nurbDv, nurbDuv;
              nurb->evalPt ( i*intervU, j*intervV, nurbPt );
              nurb->evalDu ( i*intervU, j*intervV, nurbDu );
              nurb->evalDv ( i*intervU, j*intervV, nurbDv );
              nurb->evalDuv( i*intervU, j*intervV, nurbDuv );

              // Copy the nurb data to the Hermite surface data.
              for ( int k = 0; k < 3; k++ )
              {
                  hsPt[3*(i*hsVstride + j) + k ] = nurbPt[k];
                  hsDu[3*(i*hsVstride + j) + k ] = nurbDu[k];
                  hsDv[3*(i*hsVstride + j) + k ] = nurbDv[k];
                  hsDuv[3*(i*hsVstride + j) + k ] = nurbDuv[k];
              }
         
              hsVv[j] = j * intervV;
          }

          hsUu[i] = i * intervU;
      }

      // Construct the Hermite surface.
      pfHsplineSurface *spline = new pfHsplineSurface( hsPt, hsDu,
						       hsDv, hsDuv,
						       hsUu, hsVv,
						       hsUstride, hsVstride );

      // Only trim reps in the first row
      if ( nVersions <= 0 )
      {
         // Add a super quadric trim curve
         pfSuperQuadCurve2d  *trimCircle1 = new pfSuperQuadCurve2d( 0.25, new pfVec2(0.25, 0.40), 2.0 );
         spline->addTrimCurve( 0, trimCircle1, NULL );

         // make a 4-th order nurb trim curve
         pfNurbCurve2d *l1 = new pfNurbCurve2d;

         l1->setKnot(0,0.0);
         l1->setKnot(1,0.0);
         l1->setKnot(2,0.0);
         l1->setKnot(3,0.0);
         l1->setKnot(4,1.0);
         l1->setKnot(5,1.0);
         l1->setKnot(6,1.0);
         l1->setKnot(7,1.0);
         l1->setControlHull(0,pfVec2(0.50,0.40));
         l1->setControlHull(1,pfVec2(0.90,0.20));
         l1->setControlHull(2,pfVec2(0.90,0.60));
         l1->setControlHull(3,pfVec2(0.50,0.40));

         spline->addTrimCurve( 1, l1, NULL  );
      }

      // No need to translate along x and z since we evaluate the
      // translated hspline surface.
      setUpShape( g, spline, PF_XDIST*numObject++, 0, 0 );
#endif

#if (TORUS == 1)
      /////////////////////////////////
      // TorusSurface
      /////////////////////////////////

      pfTorusSurface *torus = new pfTorusSurface( 2, 1 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 2.0, new pfVec2(3.0, 3.0) );
	 torus->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, torus, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (SPHERE == 1)
      /////////////////////////////////
      // Sphere
      /////////////////////////////////
      pfSphereSurface *sphere = new pfSphereSurface( 3 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2d = new pfCircle2d( 1.0, new pfVec2(PF_PI, PF_PI/2.0) );
	 sphere->addTrimCurve( 0, trimCircle2d, NULL );
      }

      setUpShape( g, sphere, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (CYL == 1)
      /////////////////////////////////
      // Cylinder
      /////////////////////////////////

      pfCylinderSurface *cyl = new pfCylinderSurface( 3, 4 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 1.0, new pfVec2(0.0,PF_PI) );
	 cyl->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, cyl, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (CONE == 1)
      /////////////////////////////////
      // ConeSurface
      /////////////////////////////////
      pfConeSurface *cone = new pfConeSurface( 3, 6 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 1.0, new pfVec2(0.5,PF_PI) );
	 cone->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, cone, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (RULED == 1)
      /////////////////////////////////
      // RuledSurface surface
      /////////////////////////////////
      pfCircle3d  *c1 = new pfCircle3d( 1, new pfVec3( -1.0, 0.5, -2.0) );
      pfCircle3d  *c2 = new pfCircle3d( 2, new pfVec3(  1.0, 0.5,  2.0) );

      pfRuledSurface *ruled = new pfRuledSurface( c1, c2 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 0.25, new pfVec2(0.5,0.5) );
	 ruled->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, ruled, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (PLANE == 1)
      /////////////////////////////////
      // A planar surface
      /////////////////////////////////
      pfPlaneSurface *plane = new pfPlaneSurface( -4., 0., -4., -1.5, -1.5,
					    -4., 0.,  4.,  2.0,
					    4., 0., -4.,  1.5 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 0.25, new pfVec2(0.5,0.5) );
	 plane->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, plane, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (COONS == 1)
      /////////////////////////////////
      // CoonsSurface surface
      /////////////////////////////////
      // Make four arcs 
      pfNurbCurve3d  *nc1 = new pfNurbCurve3d( );
      nc1->setControlHullSize(3);
      nc1->setControlHull( 0, pfVec3(1.0, -1.0, 0.0 ) );
      nc1->setControlHull( 1, pfVec3(1.0,  0.0, 5.0 ) );
      nc1->setControlHull( 2, pfVec3(1.0,  1.0, 0.0 ) );
      nc1->setWeight( 0, 1.0 );
      nc1->setWeight( 1, 1.0 );
      nc1->setWeight( 2, 1.0 );
      nc1->setKnot( 0, 0.00 );
      nc1->setKnot( 1, 0.00 );
      nc1->setKnot( 2, 0.00 );
      nc1->setKnot( 3, 1.00 );
      nc1->setKnot( 4, 1.00 );
      nc1->setKnot( 5, 1.00 );

      pfNurbCurve3d  *nc2 = new pfNurbCurve3d( );
      nc2->setControlHullSize(3);
      nc2->setControlHull( 0, pfVec3( 1.0, 1.0, 0.0 ) );
      nc2->setControlHull( 1, pfVec3( 0.0, 1.0, 5.0 ) );
      nc2->setControlHull( 2, pfVec3(-1.0, 1.0, 0.0 ) );
      nc2->setWeight( 0, 1.0 );
      nc2->setWeight( 1, 1.0 );
      nc2->setWeight( 2, 1.0 );
      nc2->setKnot( 0, 0.00 );
      nc2->setKnot( 1, 0.00 );
      nc2->setKnot( 2, 0.00 );
      nc2->setKnot( 3, 1.00 );
      nc2->setKnot( 4, 1.00 );
      nc2->setKnot( 5, 1.00 );

      pfNurbCurve3d  *nc3 = new pfNurbCurve3d( );
      nc3->setControlHullSize(3);
      nc3->setControlHull( 0, pfVec3(-1.0,  1.0, 0.0 ) );
      nc3->setControlHull( 1, pfVec3(-1.0,  0.0, 5.0 ) );
      nc3->setControlHull( 2, pfVec3(-1.0, -1.0, 0.0 ) );
      nc3->setWeight( 0, 1.0 );
      nc3->setWeight( 1, 1.0 );
      nc3->setWeight( 2, 1.0 );
      nc3->setKnot( 0, 0.00 );
      nc3->setKnot( 1, 0.00 );
      nc3->setKnot( 2, 0.00 );
      nc3->setKnot( 3, 1.00 );
      nc3->setKnot( 4, 1.00 );
      nc3->setKnot( 5, 1.00 );

      pfNurbCurve3d  *nc4 = new pfNurbCurve3d( );
      nc4->setControlHullSize(3);
      nc4->setControlHull( 0, pfVec3(-1.0, -1.0, 0.0 ) );
      nc4->setControlHull( 1, pfVec3( 0.0, -1.0, 5.0 ) );
      nc4->setControlHull( 2, pfVec3( 1.0, -1.0, 0.0 ) );
      nc4->setWeight( 0, 1.0 );
      nc4->setWeight( 1, 1.0 );
      nc4->setWeight( 2, 1.0 );
      nc4->setKnot( 0, 0.00 );
      nc4->setKnot( 1, 0.00 );
      nc4->setKnot( 2, 0.00 );
      nc4->setKnot( 3, 1.00 );
      nc4->setKnot( 4, 1.00 );
      nc4->setKnot( 5, 1.00 );

      pfCoonsSurface *coons = new pfCoonsSurface( nc1, nc3, nc4, nc2 );

      coons->setHandednessHint(1);

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 0.25, new pfVec2(0.5,0.5) );
	 coons->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, coons, PF_XDIST*numObject, Y, PF_VIEWDIST );

      // Make four arcs 
      nc1 = new pfNurbCurve3d( );
      nc1->setControlHullSize(3);
      nc1->setControlHull( 0, pfVec3(1.0, -1.0, 0.0 ) );
      nc1->setControlHull( 1, pfVec3(1.0,  0.0,-5.0 ) );
      nc1->setControlHull( 2, pfVec3(1.0,  1.0, 0.0 ) );
      nc1->setWeight( 0, 1.0 );
      nc1->setWeight( 1, 1.0 );
      nc1->setWeight( 2, 1.0 );
      nc1->setKnot( 0, 0.00 );
      nc1->setKnot( 1, 0.00 );
      nc1->setKnot( 2, 0.00 );
      nc1->setKnot( 3, 1.00 );
      nc1->setKnot( 4, 1.00 );
      nc1->setKnot( 5, 1.00 );

      nc2 = new pfNurbCurve3d( );
      nc2->setControlHullSize(3);
      nc2->setControlHull( 0, pfVec3( 1.0, 1.0, 0.0 ) );
      nc2->setControlHull( 1, pfVec3( 0.0, 1.0,-5.0 ) );
      nc2->setControlHull( 2, pfVec3(-1.0, 1.0, 0.0 ) );
      nc2->setWeight( 0, 1.0 );
      nc2->setWeight( 1, 1.0 );
      nc2->setWeight( 2, 1.0 );
      nc2->setKnot( 0, 0.00 );
      nc2->setKnot( 1, 0.00 );
      nc2->setKnot( 2, 0.00 );
      nc2->setKnot( 3, 1.00 );
      nc2->setKnot( 4, 1.00 );
      nc2->setKnot( 5, 1.00 );

      nc3 = new pfNurbCurve3d( );
      nc3->setControlHullSize(3);
      nc3->setControlHull( 0, pfVec3(-1.0,  1.0, 0.0 ) );
      nc3->setControlHull( 1, pfVec3(-1.0,  0.0,-5.0 ) );
      nc3->setControlHull( 2, pfVec3(-1.0, -1.0, 0.0 ) );
      nc3->setWeight( 0, 1.0 );
      nc3->setWeight( 1, 1.0 );
      nc3->setWeight( 2, 1.0 );
      nc3->setKnot( 0, 0.00 );
      nc3->setKnot( 1, 0.00 );
      nc3->setKnot( 2, 0.00 );
      nc3->setKnot( 3, 1.00 );
      nc3->setKnot( 4, 1.00 );
      nc3->setKnot( 5, 1.00 );

      nc4 = new pfNurbCurve3d( );
      nc4->setControlHullSize(3);
      nc4->setControlHull( 0, pfVec3(-1.0, -1.0, 0.0 ) );
      nc4->setControlHull( 1, pfVec3( 0.0, -1.0,-5.0 ) );
      nc4->setControlHull( 2, pfVec3( 1.0, -1.0, 0.0 ) );
      nc4->setWeight( 0, 1.0 );
      nc4->setWeight( 1, 1.0 );
      nc4->setWeight( 2, 1.0 );
      nc4->setKnot( 0, 0.00 );
      nc4->setKnot( 1, 0.00 );
      nc4->setKnot( 2, 0.00 );
      nc4->setKnot( 3, 1.00 );
      nc4->setKnot( 4, 1.00 );
      nc4->setKnot( 5, 1.00 );

      coons = new pfCoonsSurface( nc1, nc3, nc4, nc2 );

      if ( nVersions <= 0 )
      {
	 pfCircle2d  *trimCircle2 = new pfCircle2d( 0.25, new pfVec2(0.5,0.5) );
	 coons->addTrimCurve( 0, trimCircle2, NULL );
      }

      setUpShape( g, coons, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif

#if (FSWEPT == 1)
      /////////////////////////////////
      // A swept surface 
      /////////////////////////////////
      {
	 pfSuperQuadCurve3d  *cross = new pfSuperQuadCurve3d( 0.75, new pfVec3(0.0, 0.0, 0.0), 0.3 );
	 pfCircle3d          *path  = new pfCircle3d(         1.75, new pfVec3(0.0, 0.0, 0.0) );

	 pfFrenetSweptSurface *fswept = new pfFrenetSweptSurface( cross, path, makeProfile() );
	 // fswept->setHandednessHint( true );

	 if ( nVersions <= 0 )
	 {
	    pfCircle2d  *trimCircle2 = new pfCircle2d( 2.0, new pfVec2(3.0, 3.0) );
	    fswept->addTrimCurve( 0, trimCircle2, NULL );
	 }

	 setUpShape( g, fswept, PF_XDIST*numObject++, Y, PF_VIEWDIST );
      }
#endif



#if (SUPERQUAD == 1)
      /////////////////////////////////
      // A super quadric surface 
      /////////////////////////////////
      {
	 pfSuperQuadCurve3d  *cross = new pfSuperQuadCurve3d( 0.75, new pfVec3(0.0, 0.0, 0.0), 0.2 );
	 pfSuperQuadCurve3d  *path  = new pfSuperQuadCurve3d( 2.00, new pfVec3(0.0, 0.0, 0.0), 1.5);
	 
	 pfFrenetSweptSurface *fswept = new pfFrenetSweptSurface( cross, path, NULL );
	 // fswept->setHandednessHint( true );

	 if ( nVersions <= 0 )
	 {
	    pfCircle2d  *trimCircle2 = new pfCircle2d( 2.0, new pfVec2(3.0, 3.0) );
	    fswept->addTrimCurve( 0, trimCircle2, NULL );
	 }

	 setUpShape( g, fswept, PF_XDIST*numObject++, Y, PF_VIEWDIST );
      }
#endif

#if (CUBOID == 1)
      /////////////////////////////////
      // Cuboid
      /////////////////////////////////
      pfCuboid *cube    = new pfCuboid( 2.0, 3.0, 4.0 );
      setUpShape( g, cube, PF_XDIST*numObject++, Y, PF_VIEWDIST );
#endif
   }


   return root;
}

int main(int argc,char *argv[])
{
  pfInit();
  pfdInitConverter(argv[1]?argv[1]:"pfb");

  shared = (SharedData *)pfCalloc(1, sizeof(SharedData),
				  pfGetSharedArena());

  shared->count = 10;

  pfConfig();

  pfGroup *root = new pfGroup();
  makeObjects(root);
  pfdStoreFile(root, argv[1]?argv[1]:"repTest.pfb");

  pfExit();  
}
