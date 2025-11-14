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
// cubeMap.C: simple Performer program for programmer's guide
//
// $Revision: 1.1 $ 
// $Date: 2003/09/24 17:39:31 $
//



#include <stdlib.h>

#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pf/pfNode.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pr/pfMaterial.h>
#include <Performer/pf/pfSCS.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pr/pfGeoSet.h>
#include <Performer/pr/pfGeoState.h>
#include <Performer/pr/pfTexture.h>

#include <Performer/pfutil.h>
#include <Performer/pfdu.h>


pfTexture *makeCubeTexture(int xsize, int ysize, int comp)
{
    pfTexture *tex;
    float     val, *image, *ptr;
    int       index, x, y;
    pfVec3    center, vecx, vecy, vec, light;

    tex = new pfTexture;

    if(comp == 3)
    {
	tex->setFormat(PFTEX_IMAGE_FORMAT, GL_RGB);
	tex->setFormat(PFTEX_INTERNAL_FORMAT, PFTEX_RGB_8); // 8-bit integer
	//tex->setFormat(PFTEX_INTERNAL_FORMAT, PFTEX_RGB_32); // 32-bit float
    }
    else
    {
	tex->setFormat(PFTEX_IMAGE_FORMAT, GL_RGBA);
	tex->setFormat(PFTEX_INTERNAL_FORMAT, PFTEX_RGBA_8); // 8-bit integer
	//tex->setFormat(PFTEX_INTERNAL_FORMAT, PFTEX_RGBA_32); // 32-bit float
    }

    tex->setFormat(PFTEX_EXTERNAL_FORMAT, GL_FLOAT);

    tex->setFormat(PFTEX_CUBE_MAP, 1); // IMPORTANT!

    tex->setRepeat(PFTEX_WRAP, PFTEX_CLAMP);

    light.set(-1,-2,1);
    light.normalize();

    // cube map textures are indexed 0-5 in the order positive_x, negative_x,
    // positive_y, negative_y, positive_z, negative_z
    for(index = 0; index < 6; index++)
    {
        center.set(0,0,0); // will be set to the face center

	if(index < 2)
	{
	    center[0] = index * 2 - 1;
	    vecy.set(0,1,0);              // up vector in the face
	}
	else if(index < 4)
	{
	    center[1] = ((index-2)*2 - 1);
	    vecy.set(0,0, -center[1]);    // up vector in the face
	}
	else 
	{
	  center[2] = -((index-4)*2 - 1); // looks like z is flipped
	    vecy.set(0,1,0);              // up vector in the face
	}

	vecx.cross(center, vecy);
	
	// xsize must be equal to ysize!
	image = (float *)pfMalloc(xsize * ysize * comp *sizeof(float),
				  pfGetSharedArena());
    
	ptr = image;


	for(y=0; y<ysize; y++)
	    for(x=0; x<xsize; x++)
	    {
	        // compute vector from (0,0,0) to each texel
		vec = center
		    + vecx * ((float)(x) / (float)(xsize-1) - 0.5) * 2
		    + vecy * ((float)(y) / (float)(ysize-1) - 0.5) * 2;
		    
		vec.normalize();

		val = vec.dot(light);
		if(val < 0.05)
		  val = 0.05;

		if(index >= 6)
		{
		    *(ptr++) = 1;
		    val = 0;
		}
		else
		    *(ptr++) = val;
		*(ptr++) = val;
		*(ptr++) = val;
		if(comp>3)
		    *(ptr++) = 1;
	    }
	    

	tex->setMultiImage((unsigned int*)image, index,
			   comp, xsize, ysize, 1);
    }

    return tex;
}

pfNode *buildObject(float x_trans, float y_trans, float z_trans)
{
    int		i, face;
    pfGeoSet	*gset;
    pfGeoState	*gstate;
    pfGeode	*geode;
    pfTexture	*tex;
    pfTexEnv	*tev;
    pfTexGen	*tgen;
    pfSCS	*scs;
    pfMatrix	mat0, mat1;
    float	r;
    pfMaterial  *material;

    material = new pfMaterial;
    material->setColor(PFMTL_AMBIENT,  0.8f, 0.8f, 0.8f);
    material->setColor(PFMTL_DIFFUSE,  0.8f, 0.8f, 0.8f);
    material->setColor(PFMTL_SPECULAR, 0.0f, 0.0f, 0.0f);
    material->setShininess(0.0f);
    material->setColorMode(PFMTL_FRONT, PFMTL_CMODE_OFF);


    gstate = new pfGeoState;
    gstate->setMode(PFSTATE_CULLFACE, PFCF_OFF);
    gstate->setMode(PFSTATE_ENLIGHTING, PF_OFF);
    
    gstate->setAttr(PFSTATE_FRONTMTL, material);
    gstate->setAttr(PFSTATE_BACKMTL, material);

    tex = makeCubeTexture(256, 256, 4);

    tev = new pfTexEnv;

    tgen = new(_pfSharedArena) pfTexGen;
#if 0
    tgen->setMode(PF_S, PFTG_REFLECTION_MAP);
    tgen->setMode(PF_T, PFTG_REFLECTION_MAP);
    tgen->setMode(PF_R, PFTG_REFLECTION_MAP);
#else
    tgen->setMode(PF_S, PFTG_NORMAL_MAP);
    tgen->setMode(PF_T, PFTG_NORMAL_MAP);
    tgen->setMode(PF_R, PFTG_NORMAL_MAP);
#endif

    gstate->setMode (PFSTATE_ENTEXTURE, 1);
    gstate->setMode (PFSTATE_ENTEXGEN, 1);
    gstate->setAttr (PFSTATE_TEXTURE, tex);
    gstate->setAttr (PFSTATE_TEXENV, tev);
    gstate->setAttr (PFSTATE_TEXGEN, tgen);

    geode = new pfGeode;
    geode->addGSet (pfdNewSphere(200, pfGetSharedArena ()));
    geode->getGSet(0)->setGState(gstate);

    mat0.makeScale(0.5, 0.5, 0.5);

    mat1.postTrans(mat0, x_trans, y_trans, z_trans);

    scs = new pfSCS(mat1);
    scs->addChild (geode);

    return ((pfNode *) scs);
}

/////////////////////////////////////////////////////////////////////////////
int
main (int argc, char *argv[])
{
    float t = 0.0f;
    
    
    // Initialize Performer
    pfInit();
    
    
    // Use default multiprocessing mode based on number of
    // processors.
    //
    pfMultiprocess( PFMP_DEFAULT );			
    
    // initiate multi-processing mode set in pfMultiprocess call 
    // FORKs for Performer processes,  CULL and DRAW, etc. happen here.
    //
    pfConfig();			
    
    // Append to Performer search path, PFPATH, files in 
    //	    /usr/share/Performer/data */
     pfFilePath(".:/usr/share/Performer/data");
    
    pfNode *root = buildObject(0,0,0);
    
    // Attach loaded file to a new pfScene
    pfScene *scene = new pfScene;
    scene->addChild(root);
    
    // Create a pfLightSource and attach it to scene
    scene->addChild(new pfLightSource);
    
    
    // Configure and open GL window
    pfPipe *p = pfGetPipe(0);
    pfPipeWindow *pw = new pfPipeWindow(p);
    pw->setWinType(PFPWIN_TYPE_X);
    pw->setName("OpenGL Performer");
    pw->setOriginSize(0,0,500,500);
    pw->open();
    
    // Create and configure a pfChannel.
    pfChannel *chan = new pfChannel(p);
    chan->setScene(scene);
    chan->setFOV(45.0f, 0.0f);
    
    
    // determine extent of scene's geometry
    pfSphere bsphere;
    root->getBound(&bsphere);
    chan->setNearFar(1.0f, 10.0f * bsphere.radius);
    
    
    // Simulate for twenty seconds.
    while (t < 20.0f)
    {
	pfCoord	   view;
	float      s, c;
	
	// Go to sleep until next frame time.
	pfSync();		
	
	// Initiate cull/draw for this frame.
	pfFrame();
	
	// Compute new view position.
	t = pfGetTime();
	pfSinCos(45.0f*t, &s, &c);
	view.hpr.set(45.0f*t, -10.0f, 0);
	view.xyz.set(2.0f * bsphere.radius * s, 
		     -2.0f * bsphere.radius *c, 
		     0.5f * bsphere.radius);
	chan->setView(view.xyz, view.hpr);
    }
    
    // Terminate parallel processes and exit
    pfExit();
    return 0;
}
