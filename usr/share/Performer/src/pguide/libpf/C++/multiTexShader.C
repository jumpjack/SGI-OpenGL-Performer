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
// multiTexShader.C: Performer program to demonstrate how
//                   to create a pfGeoArray who's geostate has 
//                   multiple textures applied to it, using a single
//                   set of tex coords and a GLSL shader program
//                   which determines which texture to sample
//                   based on the u coordinate.
//
//                   The purpose of this program is to check
//                   the multitexture implementation of Performer
//                   and ensure it does effectively support n
//                   texture units along with provide a simple
//		     sample of how to use pfShaderObjects and
//		     pfShaderPrograms as pieces of state.
//
// to use this program simply provide n texture files as arguments
// to it eg:
//
//   ./multiTexShader brick.rgb bark.rgb cafe.rgb ch53.rgb
//
// which will create the file "multiTexShader.pfb" and the
// associated "multiTex.frag" fragment shader. The vertex
// shader is inlined into the pfb file. You can change the
// name of the output file by setting the environment variable
// OUTFILE.
//
// To view results simply load using perfly:
//
//   perfly multiTexShader.pfb
//
//
// $Revision: 1.3 $ 
// $Date: 2004/10/29 01:59:00 $ 
//
//

#include <stdlib.h>
#include <string.h>
#include <Performer/pr/pfGeoState.h>
#include <Performer/pr/pfGeoArray.h>
#include <Performer/pr/pfTexture.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pr/pfShaderObject.h>
#include <Performer/pr/pfShaderProgram.h>

#include <Performer/pfdu.h>

int main(int argc,char *argv[])
{
  int i;

  pfInit();
  pfdInitConverter("pfb");
  pfConfig();

  char *vertexShaderSource =
    "varying vec2 tc;\n\n"
    "void main() {\n"
    "  tc = gl_MultiTexCoord0.xy;\n"
    "  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
    "}\n";

  FILE *fp = fopen("multiTex.frag", "w");
  if(fp) {
    for(i=1; i<argc; i++) 
      fprintf(fp,"uniform sampler2D texture_%d;\n",i-1);
    fprintf(fp,"varying vec2 tc;\n");
    fprintf(fp,
	    "void main()\n"
	    "{\n");

    float stepSize = 1.0/(argc-1);

    fprintf(fp,"  float stepSize = %g;\n",stepSize);

    for(i=0; i<argc-1; i++) {
      fprintf(fp,
	      "  if(tc.x >= stepSize*%.1f && tc.x <= stepSize*%.1f)\n"
	      "    gl_FragColor = texture2D(texture_%d, vec2(tc.x*%.1f, tc.y));\n",
	      float(i), float(i+1), i, float(argc-1));
      if((i+1) != (argc-1))
	 fprintf(fp,"  else ");
    }
      
    fprintf(fp,"}\n");

    fclose(fp);
  } else {
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,
	     "Unable to open multiTex.frag for writing.");
    pfExit();
    return 1;
  }

  pfShaderObject *soV = new pfShaderObject();
  soV->setShaderType(PFSHD_VERTEX_SHADER);
  soV->setSource(vertexShaderSource);

  pfShaderObject *so = new pfShaderObject();
  so->setShaderType(PFSHD_FRAGMENT_SHADER);
  so->setName("multiTex.frag");  

  pfShaderProgram *sp = new pfShaderProgram();
  sp->addShader(so);
  sp->addShader(soV);

  pfGeoState *gs = new pfGeoState();
  gs->setMode(PFSTATE_ENSHADPROG, PF_ON);
  gs->setAttr(PFSTATE_SHADPROG, sp);

  for(i=1; i<argc; i++) {
    pfTexture *tex = new pfTexture();
    
    tex->loadFile(argv[i]);

    int uniValue = i-1;
    char name[64];
    sprintf(name,"texture_%d",i-1);
    sp->addUniform(name, PFUNI_SAMP2D, 1, &uniValue);

    pfNotify(PFNFY_NOTICE,PFNFY_PRINT,"Setting texture %d to %s, named %s",
	     i-1,argv[i],name);

    gs->setMultiAttr(PFSTATE_TEXTURE, i-1, tex);    
  }

  pfVec3 *verts = (pfVec3 *)pfMalloc(sizeof(pfVec3) * 4);
  
  PFSET_VEC3(verts[0], 0.f, 0.f, 0.f );
  PFSET_VEC3(verts[1], (argc-1)*1.f, 0.f, 0.f );
  PFSET_VEC3(verts[2], (argc-1)*1.f, 0.f, 1.f );
  PFSET_VEC3(verts[3], 0.f, 0.f, 1.f );

  pfVec2 *tCoords = (pfVec2 *)pfMalloc(sizeof(pfVec2) * 4);
  PFSET_VEC2(tCoords[0], 0.f, 0.f);
  PFSET_VEC2(tCoords[1], 1.f, 0.f);
  PFSET_VEC2(tCoords[2], 1.f, 1.f);
  PFSET_VEC2(tCoords[3], 0.f, 1.f);

  int lengths[1] = { 4 };

  pfGeoArray *ga = new pfGeoArray();
  ga->setNumPrims(1);
  ga->setPrimType(PFGS_TRIFANS);
  ga->setPrimLengths(lengths);
  ga->setAttr(PFGA_COORD_ARRAY, 3, GL_FLOAT, 0, verts);
  // we can use the same set of tex coords for all ...
  ga->setAttr(PFGA_TEX_ARRAY, 2, GL_FLOAT, 0, tCoords);

  ga->setGState(gs);

  pfGeode *geode = new pfGeode();
  geode->addGSet(ga);

  pfdStoreFile(geode, getenv("OUTFILE")?getenv("OUTFILE"):"multiTexShader.pfb");

  pfExit();

  return 0;
}
