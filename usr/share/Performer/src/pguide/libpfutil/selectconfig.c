/*
 * Copyright 2005, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * This source code ("Source Code") was originally derived from a
 * code base owned by Silicon Graphics, Inc. ("SGI")
 * 
 * LICENSE: SGI grants the user ("Licensee") permission to reproduce,
 * distribute, and create derivative works from this Source Code,
 * provided that: (1) the user reproduces this entire notice within
 * both source and binary format redistributions and any accompanying
 * materials such as documentation in printed or electronic format;
 * (2) the Source Code is not to be used, or ported or modified for
 * use, except in conjunction with OpenGL Performer; and (3) the
 * names of Silicon Graphics, Inc.  and SGI may not be used in any
 * advertising or publicity relating to the Source Code without the
 * prior written permission of SGI.  No further license or permission
 * may be inferred or deemed or construed to exist with regard to the
 * Source Code or the code base of which it forms a part. All rights
 * not expressly granted are reserved.
 * 
 * This Source Code is provided to Licensee AS IS, without any
 * warranty of any kind, either express, implied, or statutory,
 * including, but not limited to, any warranty that the Source Code
 * will conform to specifications, any implied warranties of
 * merchantability, fitness for a particular purpose, and freedom
 * from infringement, and any warranty that the documentation will
 * conform to the program, or any warranty that the Source Code will
 * be error free.
 * 
 * IN NO EVENT WILL SGI BE LIABLE FOR ANY DAMAGES, INCLUDING, BUT NOT
 * LIMITED TO DIRECT, INDIRECT, SPECIAL OR CONSEQUENTIAL DAMAGES,
 * ARISING OUT OF, RESULTING FROM, OR IN ANY WAY CONNECTED WITH THE
 * SOURCE CODE, WHETHER OR NOT BASED UPON WARRANTY, CONTRACT, TORT OR
 * OTHERWISE, WHETHER OR NOT INJURY WAS SUSTAINED BY PERSONS OR
 * PROPERTY OR OTHERWISE, AND WHETHER OR NOT LOSS WAS SUSTAINED FROM,
 * OR AROSE OUT OF USE OR RESULTS FROM USE OF, OR LACK OF ABILITY TO
 * USE, THE SOURCE CODE.
 * 
 * Contact information:  Silicon Graphics, Inc., 
 * 1600 Amphitheatre Pkwy, Mountain View, CA  94043, 
 * or:  http://www.sgi.com
 *
 * selectconfig.c: sample showing usage of pfuSelectFBConfig 
 *
 * $Revision: 1.1 $ $Date: 2005/01/14 21:15:22 $ 
 *
 */

#include <stdlib.h>
#include <Performer/pf.h>
#include <Performer/pfutil.h>
#include <Performer/pfdu.h>

/*
 *	Usage() -- print usage advice and exit. This
 *      procedure is executed in the application process.
 */
static void
usage(char *args[])
{
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"Usage: %s [arguments] file.ext\n", args[0]);
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    An argument is either a constraint with a single value and ");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    weight, of the form:");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        <constraint> <value> <weight>");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    or a range of two values and an under and over penalty for");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    that constraint, of the form:");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        <constraint> <minValue> <maxValue> <underPenalty> <overPenalty>");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    Constraints for single values are:");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -a     Alpha Channel bits");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -b     Blue Channel bits");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -g     Green Channel bits");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -m     Number of multisamples");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -r     Red Channel bits");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -s     Stencil buffer depth");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"        -z     Z buffer depth");
	
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    Constraints for ranges are the same, plus an 'r'");
    pfNotify(PFNFY_ALWAYS, PFNFY_USAGE, 
    	"    (e.g., -ar for alpha channel range)");
    exit(1);
}


int
main (int argc, char *argv[])
{
    float t = 0.0f;
    pfScene *scene;
    pfNode *root;
    pfPipe *p;
    pfPipeWindow *pw;
    pfChannel *chan;
    pfSphere bsphere;
    
    pfFBConfig fbc;
    pfuFBConfigConstraint constraints[50];
    int numConstraints, loop;

    if (argc < 2)
	usage(argv);
	
    constraints[0] = pfuFBConstraintValue(PFFB_USE_GL, TRUE, 100.0f);
    constraints[1] = pfuFBConstraintValue(PFFB_RGBA, TRUE, 10.0f);
    constraints[2] = pfuFBConstraintValue(PFFB_DOUBLEBUFFER, TRUE, 10.0f);
    numConstraints = 3;
    
    for (loop = 1; loop < argc - 1; loop ++)
    {
    	if (strcmp(argv[loop], "-a") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_ALPHA_SIZE, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
	}
	else if (strcmp(argv[loop], "-ar") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_ALPHA_SIZE, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else if (strcmp(argv[loop], "-b") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_BLUE_SIZE, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
	}
	else if (strcmp(argv[loop], "-br") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_BLUE_SIZE, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else if (strcmp(argv[loop], "-g") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_GREEN_SIZE, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
	}
	else if (strcmp(argv[loop], "-gr") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_GREEN_SIZE, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else if (strcmp(argv[loop], "-m") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_SAMPLES, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
	}
	else if (strcmp(argv[loop], "-mr") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_SAMPLES, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else if (strcmp(argv[loop], "-r") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_RED_SIZE, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
	}
	else if (strcmp(argv[loop], "-rr") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_RED_SIZE, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else if (strcmp(argv[loop], "-s") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_STENCIL_SIZE, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
	}
	else if (strcmp(argv[loop], "-sr") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_STENCIL_SIZE, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else if (strcmp(argv[loop], "-z") == 0)
	{
	    if (argc < loop + 4)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintValue(PFFB_DEPTH_SIZE, atoi(argv[loop + 1]), 
		atof(argv[loop + 2]));
	    numConstraints ++;
	    
	    loop += 2;
    	}
	else if (strcmp(argv[loop], "-zr") == 0)
	{
	    if (argc < loop + 6)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		    "Invalid constraint string for constraint %s.", 
		    argv[loop]);
	    	usage(argv);
	    }
	    
	    constraints[numConstraints] = 
	    	pfuFBConstraintRange(PFFB_DEPTH_SIZE, atoi(argv[loop + 1]), 
		atoi(argv[loop + 2]), atof(argv[loop + 3]), 
		atof(argv[loop + 4]));
	    numConstraints ++;
	    
	    loop += 4;
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_USAGE,
	    	"Unsupported constraint %s", argv[loop]);
	    usage(argv);
	}
    }

    /* Initialize Performer */
    pfInit();	

    /* Use default multiprocessing mode based on number of
     * processors.
     */
    pfMultiprocess( PFMP_DEFAULT );			

    /* Load all loader DSO's before pfConfig() forks */
    pfdInitConverter(argv[argc - 1]);

    /* initiate multi-processing mode set in pfMultiprocess call 
     * FORKs for Performer processes,  CULL and DRAW, etc. happen here.
     */
    pfConfig();			

    /* Append to Performer search path, PFPATH, files in 
     *	    /usr/share/Performer/data */
    pfFilePath(".:/usr/share/Performer/data");

    /* Read a single file, of any known type. */
    if ((root = pfdLoadFile(argv[argc - 1])) == NULL) 
    {
	pfExit();
	exit(-1);
    }

    /* Attach loaded file to a new pfScene. */
    scene = pfNewScene();
    pfAddChild((pfGroup*) scene, root);
    /* Create a pfLightSource and attach it to scene. */
    pfAddChild((pfGroup*) scene, pfNewLSource());
    
    /* Configure and open GL window */
    p = pfGetPipe(0);
    pw = pfNewPWin(p);
    
    /* Open and configure the GL window. */
    
    fbc = pfuSelectFBConfig(NULL, pfGetPWinScreen(pw), constraints, 
    	numConstraints, pfGetSharedArena());
    
    if (fbc)
    {
#ifdef WIN32 
	pfPWinFBConfigId(pw, fbc);
#else
	pfPWinFBConfig(pw, fbc);
#endif
    }
    else
    {
    	pfNotify(PFNFY_FATAL, PFNFY_RESOURCE, 
	    "pfuSelectFBConfig was unable to find any suitable visuals.");
    }
	
    pfPWinOriginSize(pw, 0, 0, 500, 500);
    pfuGLXWinopen(p, pw, "OpenGL Performer");
    
    /* Create and configure a pfChannel. */
    chan = pfNewChan(p);	
    pfChanScene(chan, scene);
    pfChanFOV(chan, 45.0f, 0.0f);

    /* determine extent of scene's geometry */
    pfGetNodeBSphere (root, &bsphere);
    pfChanNearFar(chan, 1.0f, 10.0f * bsphere.radius);

    /* Simulate for twenty seconds. */
    while (t < 20.0f)
    {
	pfCoord	   view;
	float      s, c;

	/* Go to sleep until next frame time. */
	pfSync();		

	/* Initiate cull/draw for this frame. */
	pfFrame();
	
	/* Compute new view position. */
	t = pfGetTime();
	pfSinCos(45.0f*t, &s, &c);
	pfSetVec3(view.hpr, 45.0f*t, -10.0f, 0);
	pfSetVec3(view.xyz, 2.0f * bsphere.radius * s, 
		-2.0f * bsphere.radius *c, 
		 0.5f * bsphere.radius);
	pfChanView(chan, view.xyz, view.hpr);
    }

    /* Terminate parallel processes and exit. */
    pfExit();
    return 0;
}

