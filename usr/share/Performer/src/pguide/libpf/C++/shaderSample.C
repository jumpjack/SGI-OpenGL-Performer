//
// Copyright 2004, Silicon Graphics, Inc.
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
// shaderSample.C:  Demonstrate use of pfShaderObject and pfShaderProgram
//                  geostate attributes.
//
//                  This program will cause the existing geostates to get
//                  replaced with a geostate which contains the associated
//                  shader _only_.
//
// To run this program you must specify first the filename of the model to
// load, followed by 1 or more GLSL source files and (optionally) a 
// .uniform file which looks something like this:
// 
// f3 1 SurfaceColor 0.75, 0.75, 0.75
// f1 1 DiffuseWarm 0.45
// f1 1 DiffuseCool 0.45
//
// where f1 specifies a PFUNI_FLOAT1 variable, the 1 specifies that there
// is only one value of this type, followed by it's name and finally the
// value for this variable (current parser will only support one variables
// of "size" 1. The .uniform parsing is *FAR* from being complete.
//
// typical usage:
//  
//    ./shaderSample2 cow.obj gooch.frag gooch.vert gooch.uniform
//
// $Revision: 1.1 $ 
// $Date: 2004/10/29 23:12:57 $
//



#include <stdlib.h>
#include <stdio.h>

#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfNode.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pr/pfGeoState.h>
#include <Performer/pr/pfShaderObject.h>
#include <Performer/pr/pfShaderProgram.h>

#include <Performer/pfutil.h>
#include <Performer/pfdu.h>

pfShaderObject *loadShaderObject(char *fname) {

   FILE *fp = fopen(fname,"r");
   if(!fp)
     return NULL;


    fseek(fp, 0, SEEK_END);
    size_t size = ftell(fp);
    rewind(fp);
   
    if(size <= 0) {
      fclose(fp);
      return NULL;
   }

   char *buf = (char *)malloc(sizeof(char) * (size+1));
   if(!buf) {
     fclose(fp);
     return NULL;
   }
   buf[size] = '\0';

   fread(buf, size, 1, fp); // suck in the whole file
   fclose(fp);

   char *pgmEnd = strrchr(buf,'}');
   if(pgmEnd) {
     pgmEnd[1] = '\0';
   }

   pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Read shader %s, size = %d",fname,size);

   pfShaderObject *obj = new pfShaderObject();

   if(strstr(fname,".vert")) {
     pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Loading vertex shader ... ");
     obj->setShaderType(PFSHD_VERTEX_SHADER);
   } else if(strstr(fname,".frag")) {
     pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Loading fragment shader ... ");
     obj->setShaderType(PFSHD_FRAGMENT_SHADER);
   } else {
     pfNotify(PFNFY_WARN,PFNFY_PRINT,"UNKNOWN SHADER TYPE!!!");
   }
   // else ...

   obj->setSource(buf);
   free(buf);

   return obj;
}

void loadUniforms(pfShaderProgram *sp,const char *fname)
{
  FILE *fp = fopen(fname,"r");
  if(!fp)
    return;

  char buf[1024];
  GLfloat f[4];
  GLint   i[4];
  GLfloat m[4*4];  
  char name[1024];

  while(fgets(buf, 1024, fp)) {

    int vecSize = atoi(&(buf[1]));
    int numValues = atoi(&(buf[3]));
    int uniType = -1;

    switch(buf[0]) {
    case 'f':
      if(buf[1] == '1') { uniType = PFUNI_FLOAT1; sscanf(&(buf[5]),"%s %f",name,&(f[0])); }
      else if(buf[1] == '2') { uniType = PFUNI_FLOAT2; sscanf(&(buf[5]),"%s %f, %f",name,&(f[0]),&(f[1])); }
      else if(buf[1] == '3') { uniType = PFUNI_FLOAT3; sscanf(&(buf[5]),"%s %f, %f, %f",name,&(f[0]),&(f[1]),&(f[2])); }
      else if(buf[1] == '4') { uniType = PFUNI_FLOAT4; sscanf(&(buf[5]),"%s %f, %f, %f, %f",name,&(f[0]),&(f[1]),&(f[2]),&(f[3])); }
      sp->addUniform(name,uniType,numValues,(void *)f);

      break;
    case 'i':
      if(buf[1] == '1') { uniType = PFUNI_INT1; sscanf(&(buf[5]),"%s %d",name,&(i[0])); }
      else if(buf[1] == '2') { uniType = PFUNI_INT2; sscanf(&(buf[5]),"%s %d, %d",name,&(i[0]),&(i[1])); }
      else if(buf[1] == '3') { uniType = PFUNI_INT3; sscanf(&(buf[5]),"%s %d, %d, %d",name,&(i[0]),&(i[1]),&(i[2])); }
      else if(buf[1] == '4') { uniType = PFUNI_INT4; sscanf(&(buf[5]),"%s %d, %d, %d, %d",name,i[0],i[1],i[2],i[3]); }
      sp->addUniform(name,uniType,numValues,(void *)i);
      break;

    case 'm':
      if(buf[1] == '2') { uniType = PFUNI_MAT2; sscanf(&(buf[5]),"%s %f, %f, %f, %f",name,&(m[0]),&(m[1]),&(m[2]),&(m[3])); }
      else if(buf[1] == '3') { uniType = PFUNI_MAT3; sscanf(&(buf[5]),"%s %f, %f, %f, %f, %f, %f, %f, %f, %f",
			 	name,&(m[0]),&(m[1]),&(m[2]),&(m[3]), &(m[4]),&(m[5]),&(m[6]),&(m[7]), &(m[8])  ); }
      else if(buf[1] == '4') { uniType = PFUNI_MAT4; sscanf(&(buf[5]),"%s %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f",
			 	name,&(m[0]),&(m[1]),&(m[2]),&(m[3]), &(m[4]),&(m[5]),&(m[6]),&(m[7]), &(m[8]), &(m[9]), &(m[10]),
				&(m[11]), &(m[12]), &(m[13]), &(m[14]), &(m[15])); }
      sp->addUniform(name,uniType,numValues,(void *)m);

      break;

    case 'b':
      if(buf[1] == '1') { uniType = PFUNI_BOOL1; sscanf(&(buf[5]),"%s %d",name,&(i[0])); }
      else if(buf[1] == '2') { uniType = PFUNI_BOOL2; sscanf(&(buf[5]),"%s %d, %d",name,&(i[0]),&(i[1])); }
      else if(buf[1] == '3') { uniType = PFUNI_BOOL3; sscanf(&(buf[5]),"%s %d, %d, %d",name,&(i[0]),&(i[1]),&(i[2])); }
      else if(buf[1] == '4') { uniType = PFUNI_BOOL4; sscanf(&(buf[5]),"%s %d, %d, %d, %d",name,i[0],i[1],i[2],i[3]); }
      sp->addUniform(name,uniType,numValues,(void *)i);

      break;

    case 's':
      uniType = PFUNI_INT1; // SAMPLER ...
      sscanf(&(buf[5]),"%s %d",name,&(i[0]));
      sp->addUniform(name,uniType,numValues,(void *)i);

      break;

    default:
      break;
    }

    if(uniType != -1) {
    }
  }


  fclose(fp);
}


static int
cbSetShaderState(pfuTraverser *trav)
{
  pfNode *node = trav->node;

  if(node == NULL)
    return PFTRAV_TERM;

  // else:

  if(node->isOfType(pfGeode::getClassType())) {
    pfGeode *geode = (pfGeode *)node;
    int i, nGeoSets = geode->getNumGSets();

    for(i=0; i<nGeoSets; i++) {
      pfGeoSet *gSet = geode->getGSet(i);

      if(!gSet)
	continue;

      gSet->setGState((pfGeoState *)trav->data);
    }
  }
  return PFTRAV_CONT;
}

int
main (int argc, char *argv[])
{
    float t = 0.0f;
    int	  i;
    
    // Initialize Performer

    pfInit();
    
    // Use default multiprocessing mode based on number of
    // processors.

    pfMultiprocess( PFMP_DEFAULT );
        
    pfConfig();			

    // Append to Performer search path, PFPATH, files in 
    //	    /usr/share/Performer/data */

    pfFilePath(".:/usr/share/Performer/data");
    
    pfScene *scene = new pfScene;


    pfuTraverser trav;
    pfNode *node = pfdLoadFile(argv[1]);
    if(!node)
      return 0;

    scene->addChild(node);
      
    pfShaderProgram *sp = new pfShaderProgram();

    for(i=2; i<argc; i++) {
      if(!strstr(argv[i],".uniform")) {
        pfShaderObject *obj = loadShaderObject(argv[i]);
        if(obj)
          sp->addShader(obj);
      } else
        loadUniforms(sp, argv[i]);
    }

    pfuInitTraverser(&trav);

    pfGeoState *gState = new pfGeoState();

    gState->setMode(PFSTATE_ENSHADPROG, PF_ON);
    gState->setAttr(PFSTATE_SHADPROG, sp);

    trav.data = gState;
    trav.preFunc = cbSetShaderState;
    pfuTraverse(node, &trav);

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
    
    pfEarthSky *eSky = new pfEarthSky();
    eSky->setMode(PFES_BUFFER_CLEAR, PFES_SKY_GRND);
    eSky->setAttr(PFES_GRND_HT, -100.0f);
    chan->setESky(eSky);

    pfSphere bsphere;
    node->getBound(&bsphere);
    chan->setNearFar(1.0f, 10.0f * bsphere.radius);
    
    //pfdStoreFile(node, "hello.pfb");

    // Simulate for twenty seconds.
    while (t < 40.0f)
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
	view.hpr.set(45.0f*t, -10.0f, -0);
	view.xyz.set(2.0f * bsphere.radius * s, 
		     -2.0f * bsphere.radius *c, 
		     0.5f * bsphere.radius);
	chan->setView(view.xyz, view.hpr);
    }
    
    // Terminate parallel processes and exit
    pfExit();
    return 0;
}
