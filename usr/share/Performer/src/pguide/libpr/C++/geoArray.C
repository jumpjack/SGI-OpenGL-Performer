//
// Copyright 1995, Silicon Graphics, Inc.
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
//
// geoArray.C: simple Performer program to demonstrate geoarrays.
//
// $Revision: 1.5 $ 
// $Date: 2004/08/31 00:08:47 $ 
//
//

#include <Performer/pf.h>
#include <Performer/pr/pfWindow.h>
#include <Performer/pr/pfGeoSet.h>
#include <Performer/pr/pfGeoArray.h>
#include <Performer/pr/pfGeoState.h>
#include "math.h"

const int uLen = 1000;
const int vLen = 500;	// one Mtri
const int gRep = 1;	// repeat count
const float tmax = 10.0f;

// arrays for indexed data
float *verts;
float *norms;
unsigned int *color;
float *tex1;

// for non-indexed data
float *v2,*n2, *t2;
unsigned int *c2;
float *c3;

#ifdef WIN32
#define fsin(x)  sinf(x)
#endif

int *len;
unsigned int *_index;

void
/* make two uLen x vLen grids, one indexed, one not */
make_data1(){

    int u,v,i;

    verts = (float *)pfMalloc(uLen*vLen*3*sizeof(float));
    norms = (float *)pfMalloc(uLen*vLen*3*sizeof(float));
    tex1 = (float *)pfMalloc(uLen*vLen*2*sizeof(float));
    color = (unsigned int *)pfMalloc(uLen*vLen*sizeof(unsigned int));

    // non-indexed array data
    v2 = (float *)pfMalloc(2*uLen*(vLen-1)*3*sizeof(float));
    n2 = (float *)pfMalloc(2*uLen*(vLen-1)*3*sizeof(float));
    t2 = (float *)pfMalloc(2*uLen*(vLen-1)*2*sizeof(float));
    c2 = (unsigned int *)pfMalloc(2*uLen*(vLen-1)*sizeof(unsigned int));
    c3 = (float *)pfMalloc(2*uLen*(vLen-1)*4*sizeof(float));

    for(v = 0; v < vLen; v++){
	for(u = 0; u< uLen; u++){
	    verts[3*(v*uLen + u)+0] = -1.0f + 2*float(u)/uLen;
	    verts[3*(v*uLen + u)+1] = -1.0f + 2*float(v)/float(vLen);
	    verts[3*(v*uLen + u)+2] = 0.1f*fsin(20*float(u)/uLen) + 0.1f*fsin(20*float(v)/vLen);
		  
		   
	    norms[3*(v*uLen + u)+0] = 0.0f;
	    norms[3*(v*uLen + u)+1] = 0.0f;
	    norms[3*(v*uLen + u)+2] = 1.0f;

	    // color[v*uLen + u] = 0xffaa88ff;
	    color[(v*uLen+u)] = (int(256.0*u/uLen))<<24| 
		(int(256.0*v/vLen))<<16|
		(int(256.0*(vLen-v)/vLen))<<8|
		0x80;
	    if(u == uLen -1) { color[(v*uLen+u)] = 0xffffffff;}
	    else if(u == 0) { color[(v*uLen+u)] = 0xff00ffff;}
	    else if(v == 0) { color[(v*uLen+u)] = 0xffff00ff;}
	    else if(v == vLen-1) { color[(v*uLen+u)] = 0xFFFF00FF; }
	    else if(u == uLen/2 || v == vLen/2){color[(v*uLen+u)] = 0xFFFF00FF; }
		  
	    tex1[2*(v*uLen + u)] = 2.0f*u/float(uLen);
	    tex1[2*(v*uLen + u)+1] = 2.0f*v/float(vLen);
	}
    }

    /* setup indices and lengths */
    len = (int *)pfMalloc((vLen-1)*sizeof(int));
    _index = (unsigned int *)pfMalloc(2*uLen*(vLen-1)*sizeof(unsigned int));

    for(v=0; v<vLen-1; v++) // vLen-1 primitives
    {
	len[v] = (uLen)*2;
    }
    for(v=0; v<vLen-1; v++)  // vLen-1 primitives
    {
	for(u=0; u<uLen; u++){
	    _index[0+2*(v*uLen + u)] =  v*uLen + u;
	    _index[1+2*(v*uLen + u)] =  (v+1)*uLen + u;
	}
    }

    /* --- create non-indexed array version --- */
    for(i=0; i<uLen*(vLen-1)*2; i++)
    {
	v2[3*i] = verts[3*_index[i]]; v2[3*i+1] = verts[3*_index[i]+1]; v2[3*i+2] = verts[3*_index[i]+2];
	n2[3*i] = norms[3*_index[i]]; n2[3*i+1] = norms[3*_index[i]+1]; n2[3*i+2] = norms[3*_index[i]+2];
	c2[i]   = color[_index[i]];
	t2[2*i] = tex1 [2*_index[i]]; t2[2*i+1] = tex1 [2*_index[i]+1];

	// len array should work for this, too;
    }
  
    // geoSets like colors as 4 floats...
    for(i=0; i<uLen*(vLen-1)*2; i++){
	unsigned int k = color[_index[i]];
	c3[4*i + 0] = ((k>>24)&0xff)/255.0;
	c3[4*i + 1] = ((k>>16)&0xff)/255.0;
	c3[4*i + 2] = ((k>>8)&0xff)/255.0;
	c3[4*i + 3] = (k&0xff)/255.0;
    }
}


int main (void)
{
    float t = 0.0f;
    int a;

    // Initialize Performer
    pfInit();
    pfInitState(NULL);

    // setup data
    make_data1();
	
    // Initialize GL
    pfWindow *win = new pfWindow;
    win->setOriginSize(50, 50, 800, 800);
    win->setName("GeoArrays ");
    win->setWinType(PFWIN_TYPE_X);
    win->open();

    // set up the window
    pfFrustum *frust = new pfFrustum;
    frust->apply();
    delete frust;

    // pfAntialias(PFAA_ON);
    pfCullFace(PFCF_OFF);
   
    // now create a geoArray
    pfGeoArray *geoa = new pfGeoArray();
    
    geoa->setAttr(PFGA_COORD_ARRAY, 3, GL_FLOAT, 3 * sizeof(float), verts);
    geoa->setAttr(PFGA_COLOR_ARRAY, 4, GL_UNSIGNED_BYTE, 0, color);
    //geoa->setAttr(PFGA_NORMAL_ARRAY, 3, GL_FLOAT, 0, norms);
    //geoa->setAttr(PFGA_TEX_ARRAY, 2, GL_FLOAT, 0, tex1);

    // geometry organization
    geoa->setPrimType(PFGS_TRISTRIPS);
    geoa->setNumPrims(vLen - 1);
    geoa->setPrimLengths(len);
    geoa->setIndexArray(_index);			// this one uses index's

    // Set up the geostate, backface removal turned off
    pfGeoState *gstate = new pfGeoState;
    gstate->setMode(PFSTATE_CULLFACE, PFCF_OFF);
    gstate->setMode(PFSTATE_ENWIREFRAME, PF_OFF);
    geoa->setGState(gstate);

    pfPushIdentMatrix();
    pfTranslate (0.0f, 0.0f, -4.0f);

    //geoa->allowCache(0); // disable use of vertex buffer objects

    // Simulate for twenty seconds.
    pfInitClock (0.0f);
    int k = 0;
    while (t < tmax)
    {
        static pfVec4 clr(0.1f, 0.0f, 0.4f, 1.0f);

	t = pfGetTime();
	pfClear(PFCL_COLOR | PFCL_DEPTH, &clr);
	for(a = 0; a<gRep; a++){
	    geoa->draw();
	}
	pfRotate (PF_Y, 0.1f);
		
	win->swapBuffers();
	k++;
    }
    t = pfGetTime();
    printf("GeoArrays (indexed)     %d frames in %f secs, %g fps\n", k, t, k/t);

    pfGeoArray *geob = new pfGeoArray;
    geob->setAttr(PFGA_COORD_ARRAY, 3, GL_FLOAT, 3 * sizeof(float), v2);
    geob->setAttr(PFGA_COLOR_ARRAY, 4, GL_UNSIGNED_BYTE, 0, c2);
    // geob->setAttr(PFGA_NORMAL_ARRAY, 3, GL_FLOAT, 0, n2);
    // geob->setAttr(PFGA_TEX_ARRAY, 2, GL_FLOAT, 0, t2);

    // geometry organization
    geob->setPrimType(PFGS_TRISTRIPS);
    geob->setNumPrims(vLen-1);
    geob->setPrimLengths(len);
    geob->setGState(gstate);
	
    pfPopMatrix();
    pfPushIdentMatrix();
    pfTranslate (0.0f, 0.0f, -4.0f);
    pfInitClock (0.0f);
    t = 0; k = 0;

    while (t < tmax)
    {
        static pfVec4 clr(0.4f, 0.2f, 0.1f, 1.0f);

	t = pfGetTime();
	pfClear(PFCL_COLOR | PFCL_DEPTH, &clr);
 
	for(a = 0; a<gRep; a++){
	    geob->draw();
	}
	pfRotate (PF_Y, 0.1f);
		
		
	win->swapBuffers();
	k++;
    }
    t = pfGetTime();

    printf("GeoArrays (non-indexed) %d frames in %g secs, %g fps\n", k, t, k/t);

    /* --- both VA's at once --- */
    pfPopMatrix();
    pfPushIdentMatrix();
    pfTranslate (0.0f, 0.0f, -4.0f);
    pfInitClock (0.0f);
    t = 0; k = 0;

    while (t < tmax)
    {
        static pfVec4 clr(0.4f, 0.2f, 0.1f, 1.0f);

	t = pfGetTime();
	pfClear(PFCL_COLOR | PFCL_DEPTH, &clr);
	for(a = 0; a<gRep; a++){
	    geoa->draw();
	    pfRotate (PF_Y, 60.0f);
	    geob->draw();
	    pfRotate (PF_Y, -60.0f);
	}
	pfRotate (PF_Y, 0.1f);
		
	win->swapBuffers();
	k++;
    }
    t = pfGetTime();
    printf("2 GeoArrays (one each) %d frames in %g secs, %g fps\n", k, t, k/t);

    /* for giggles, do same with a geoSet */
    pfGeoSet *gset = new pfGeoSet;
    gset->setAttr(PFGS_COORD3, PFGS_PER_VERTEX, v2, NULL);
    gset->setAttr(PFGS_COLOR4, PFGS_PER_VERTEX, c3, NULL);
    // gset->setAttr(PFGS_NORMAL3, PFGS_PER_VERTEX, n2, NULL);
    // gset->setAttr(PFGS_TEXCOORD2, PFGS_PER_VERTEX, t2, NULL);

    gset->setPrimType(PFGS_TRISTRIPS);
    gset->setNumPrims(vLen-1);
    gset->setPrimLengths(len);

    gset->setGState(gstate);
	
    pfPopMatrix();
    pfPushIdentMatrix();
    pfTranslate (0.0f, 0.0f, -4.0f);
    pfInitClock (0.0f);
    t = 0; k = 0;
    while (t < tmax)
    {
        static pfVec4 clr(0.1f, 0.1f, 0.1f, 1.0f);

	t = pfGetTime();
	pfClear(PFCL_COLOR | PFCL_DEPTH, &clr);
	for(a = 0; a<gRep; a++){
	    gset->draw();
	}
	pfRotate (PF_Y, 0.1f);
		
	win->swapBuffers();
	k++;
    }
    t = pfGetTime();
    printf("GeoSet(non-indexed)     %d frames in %g secs, %g fps\n", k, t, k/t);

    return 0;
}
