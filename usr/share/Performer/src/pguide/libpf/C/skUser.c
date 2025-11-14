/*
 * Copyright 1995, Silicon Graphics, Inc.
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
 * skUser.c: Demonstrate the use of a user-function for pfGeoSet processing 
 *	     in the CULL_SIDEKICK process.
 *
 * $Revision: 1.8 $ $Date: 2004/10/29 00:45:19 $ 
 *
 */

#include <stdlib.h>
#include <math.h>
#include <Performer/pf.h>
#include <Performer/pfutil.h>
#include <Performer/pfdu.h>

extern float   getProjectedTriangle(int i, int j, int k);

typedef struct
{
    int 		exit_flag;
    unsigned int 	optimizationMask;
    pfuEventStream      events;
    int			extend_fov;
    int			policy;
    float		near, far;
    float		expand_rate;
    float		zoom;
    pfFrameStats	*frameStats;
    int			statsNumTris;
    float		translation;
    int			callUserFunc;
    float		vertex_jitter;
} ViewState;

ViewState	*view_state = NULL;

static void DrawChannel(pfChannel *chan, void *data);

/*==========================================================================*/
float   
getRand(void)
/*==========================================================================*/
{
    float r;
    r = (float) (random() % 10000);
    r = (r / 5000.0) - 1.0;
    return r;
}


/*==========================================================================*/
pfGeoSet *
myUserFunction(pfGeoSet *gset, pfDispListOptimizer *op, void *userData)
/*==========================================================================*/
{
    pfGeoSet	*new_gset;
    ushort 	*ilist;
    int		*len;
    float	*c;
    float 	*v;
    int		numVerts, numPrims, numColors;
    int		i;

    /* Modify geosets with line-strip/tri-strip primitives only. */

    if ((pfGetGSetPrimType(gset) == PFGS_LINESTRIPS) ||
        (pfGetGSetPrimType(gset) == PFGS_TRISTRIPS))
    {
	/* Clone geoset. We can modify the cloned geoset because it is  */
	/* temporary for this CULL process for this frame. */

	new_gset = pfDLOptimizerCloneGSet(op, gset, 
				PFSK_COORD3 | 
				/* PFSK_COLOR4 | */
				PFSK_NORMAL3 | 
				PFSK_TEXCOORD2 | 
				PFSK_ATTR_LENGTHS);


	pfGetGSetAttrLists(new_gset, PFGS_COLOR4, &c, &ilist);
	if (ilist) return gset; /* ignore indexed gsets */

	pfGetGSetAttrLists(new_gset, PFGS_COORD3, &v, &ilist);
	if (ilist) return gset; /* ignore indexed gsets */

	len = pfGetGSetPrimLengths(new_gset);
	numPrims = pfGetGSetNumPrims(new_gset);

	/* Count how many vertex entries in the COORD3 attribute. */

	numVerts = 0;
	for (i = 0 ; i < numPrims ; i ++)
	    numVerts += len[i];

	/* Count how many color entries in the COLOR4 attribute. */

	switch (pfGetGSetAttrBind(gset, PFGS_COLOR4))
	{
	    case PFGS_PER_VERTEX:
		numColors = numVerts;
		break;

	    case PFGS_PER_PRIM:
		numColors = numPrims;
		break;

	    case PFGS_OVERALL:
		numColors = 1;
		break;

	    case PFGS_OFF:
		numColors = 0;
		break;
        }

	/* Pick a random color for each color entry in the cloned color  */
	/* attribute array. */

	for (i = 0 ; i < numColors ; i ++)
	{
	    *(c++) = getRand();
	    *(c++) = getRand();
	    *(c++) = getRand();
	    *(c++) = 1.0;
	}

	for (i = 0 ; i < numVerts ; i ++)
        {
	    *(v++) += view_state -> vertex_jitter * getRand();
	    *(v++) += view_state -> vertex_jitter * getRand();
	    *(v++) += view_state -> vertex_jitter * getRand();
	}

	/* Send new geoset for frustum/backface culling. */

	return pfDLOptimizerOptimize(op, new_gset);
    }
    else
    {
	/* Not a line-strip/tri-strip - return untouched. */
	return gset;
    }

}


/*
 *	Usage() -- print usage advice and exit. This
 *      procedure is executed in the application process.
 */
/*==========================================================================*/
static void
Usage (void)
/*==========================================================================*/
{
    pfNotify(PFNFY_FATAL, PFNFY_USAGE, 
		"Usage: skUser -n <numSidekicks> -m <numModels> file.ext\n");
    exit(1);
}

void loadXFont(void);

/*==========================================================================*/
static void OpenPipeWin(pfPipeWindow *pw)
/*==========================================================================*/
{
    pfOpenPWin(pw);
    loadXFont();
}

/*==========================================================================*/
void
process_events(void)
/*==========================================================================*/
{
    int 		i;
    int 		j;
    int 		key;
    int 		dev;
    int 		val;
    int 		num_devs;
    pfuEventStream	*events;

    pfuGetEvents( &view_state -> events );

    events = &view_state -> events;

    num_devs = events->numDevs;
    for( j=0; j<num_devs; j++ ) 
    {
        dev = events->devQ[j];
        val = events->devVal[j];
        if( events->devCount[dev] > 0 ) 
	{
            switch( dev ) 
	    {
            case PFUDEV_REDRAW:
                events->devCount[dev] = 0;
                break;
            case PFUDEV_WINQUIT:
                view_state->exit_flag = 1;
                events->devCount[dev] = 0;
                break;
            case PFUDEV_KEYBD:
                for( i=0; i<events->numKeys; i++ ) 
		{
                    key = events->keyQ[i];
                    if( events->keyCount[key] ) 
		    {
                        switch( key ) 
			{
			    case 27:
				view_state->exit_flag = 1;
				break;

			    case 'a':
				view_state -> zoom *= 1.1;
				printf("zoom = %f\n", view_state -> zoom);
				break;

			    case 'z':
				view_state -> zoom *= 0.9;
				printf("zoom = %f\n", view_state -> zoom);
				break;

			    case 'A':
				view_state -> translation *= 1.1;
				printf("translation = %f\n", 
					view_state -> translation);
				break;

			    case 'Z':
				view_state -> translation *= 0.9;
				printf("translation = %f\n", 
					view_state -> translation);
				break;


			    case 'r':
				view_state -> zoom = 1.0;
				printf("zoom = %f\n", view_state -> zoom);
				break;

			    case '1':
			    case 'f':
				view_state->optimizationMask ^= 
						PFSK_FRUSTUM_CULL;
				break;

			    case '2':
			    case 'b':
				view_state->optimizationMask ^= 
						PFSK_BACKFACE_CULL;
				break;

			    case '3':
				view_state->callUserFunc = 
					1 - view_state->callUserFunc;
				break;

			    case 'x':
				view_state->extend_fov = 
					1 - view_state->extend_fov;
				break;

			    case 'p':
				switch (view_state->policy)
				{
				    case PFSK_CULL_FRAME_DONE:
					view_state->policy = 
						PFSK_CULL_DONE;
					break;
				    case PFSK_CULL_DONE:
					view_state->policy = 
						PFSK_SIDEKICK_DONE; 
					break;
				    case PFSK_SIDEKICK_DONE:
					view_state->policy = 
						PFSK_CULL_FRAME_DONE;
					break;
				}
				break;

			    default:
				break;
			}
                    }
                }
                events->devCount[dev] = 0;
                break;
            }
        }
    }
    events->numDevs = 0;
    events->numKeys = 0;
}



/*==========================================================================*/
int
main (int argc, char *argv[])
/*==========================================================================*/
{
    float	    t = 0.0f;
    pfScene	    *scene;
    pfNode	    *root;
    pfPipe	    *p;
    pfPipeWindow    *pw;
    pfChannel	    *chan;
    pfSphere	    bsphere;
    pfDCS	    *dcs;
    char	    *filename = NULL;
    int		    numSidekicks = 1;
    int		    numModels = 1;
    int		    i;
    unsigned int    qtmp[5];
    float 	    ftmp[5];

    if (argc < 2)
	Usage();

    for (i = 1 ; i < argc ; i ++)
    {
	if (argv[i][0] == '-')
	{
	    if (argv[i][1] == 'n')
	    {
		numSidekicks = atoi(argv[i+1]);
		i ++;
	    }
	    else
	    if (argv[i][1] == 'm')
	    {
		numModels = atoi(argv[i+1]);
		i ++;
	    }
	    else
		Usage();
	}
	else
	    filename = argv[i];
    }

    if (filename == NULL)
	Usage();

    /* Initialize Performer */
    pfInit();	

    /* Use default multiprocessing mode based on number of
     * processors.
     */
    pfMultiprocess( PFMP_APP_CULL_DRAW | PFMP_FORK_CULL_SIDEKICK );

    pfMultithread (0, PFPROC_CULL_SIDEKICK, numSidekicks);

    /* Load all loader DSO's before pfConfig() forks */
    pfdInitConverter(filename);

#ifdef DO_EVENTS 
    pfInitializeEvents();
#endif

    view_state = (ViewState*)pfCalloc( 1, sizeof(ViewState),
                                         pfGetSharedArena() );
    view_state -> exit_flag = 0;
    view_state -> optimizationMask = PFSK_FRUSTUM_CULL | PFSK_BACKFACE_CULL;
    view_state -> extend_fov = 1;
    view_state -> policy = PFSK_SIDEKICK_DONE;
    view_state -> expand_rate = 0.7;
    view_state -> zoom = 1.0;
    view_state -> translation = 5.0;
    view_state -> callUserFunc = 1;


    /* initiate multi-processing mode set in pfMultiprocess call 
     * FORKs for Performer processes,  CULL and DRAW, etc. happen here.
     */
    pfConfig();			


    /* pfMultithreadParami (-1, PFSK_POLICY, PFSK_SIDEKICK_DONE); */
    pfMultithreadParami (-1, PFSK_POLICY, view_state -> policy);

    pfMultithreadParami (-1, PFSK_OPTIMIZATION, 
				PFSK_FRUSTUM_CULL | PFSK_BACKFACE_CULL);

    /* Append to Performer search path, PFPATH, files in 
     *	    /usr/share/Performer/data */
    pfFilePath(".:/usr/share/Performer/data");

    dcs = pfNewDCS();

    for (i = 0 ; i < numModels ; i ++)
    {
	if ((root = pfdLoadFile(filename)) == NULL) 
	{
	    pfExit();
	    exit(-1);
	}
	pfAddChild(dcs, root);
    }

    /* Attach loaded file to a new pfScene. */
    scene = pfNewScene();
    pfAddChild(scene, dcs);

    /* Create a pfLightSource and attach it to scene. */
    pfAddChild(scene, pfNewLSource());
    
    /* Configure and open GL window */
    p = pfGetPipe(0);
    pw = pfNewPWin(p);
    pfPWinType(pw, PFPWIN_TYPE_X);
    pfPWinName(pw, "OpenGL Performer");
    pfPWinOriginSize(pw, 0, 0, 900, 900);
    pfPWinConfigFunc(pw, OpenPipeWin);
    pfConfigPWin(pw);
    
    /* Create and configure a pfChannel. */
    chan = pfNewChan(p);	
    pfChanScene(chan, scene);
    pfChanFOV(chan, 45.0f, 0.0f);
    pfChanTravFunc(chan, PFTRAV_DRAW, DrawChannel);

    pfChanLODAttr(chan, PFLOD_SCALE, 0.01);

    view_state -> frameStats = pfGetChanFStats(chan);
    pfFStatsClass(view_state -> frameStats, PFSTATS_ALL, PFSTATS_OFF);
    pfFStatsClass(view_state -> frameStats, PFSTATS_ENGFX, PFSTATS_ON);
    pfFStatsAttr(view_state->frameStats, PFFSTATS_UPDATE_FRAMES, 30.0f);

    /* determine extent of scene's geometry */
    pfGetNodeBSphere (root, &bsphere);
    pfChanNearFar(chan, 1.0f, 10.0f * bsphere.radius);
    view_state -> near = 1.0;
    view_state -> far = 10.0f * bsphere.radius;

    pfuInitInput( pw, PFUINPUT_X );

    view_state -> vertex_jitter = bsphere.radius * 0.025 ;

    bsphere.radius *= 1.1;

    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, "CULL_SIDEKICK demo program");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"===================================================");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"Press <x> to toggle extended viewport.");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"Press <1> to toggle frustum optimization.");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"Press <2> to toggle backface optimization.");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"Press <p> to toggle synchronization policy.");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"Press <ESC> to exit.");
    pfNotify (PFNFY_NOTICE, PFNFY_PRINT, 
			"===================================================");

#ifdef DO_EVENTS 
    pfEventSampleOn();
#endif

    while (! view_state->exit_flag)
    {
	pfCoord	   view;
	float      s, c;
	pfMatrix   m;

	pfMultithreadParami (-1, PFSK_OPTIMIZATION, 
				view_state -> optimizationMask);

	pfMultithreadParami (-1, PFSK_POLICY, view_state -> policy);

        if (view_state -> callUserFunc)
        {
	    pfMultithreadParam(-1, PFSK_USER_FUNC, myUserFunction);
	    pfMultithreadParam(-1, PFSK_USER_FUNC_DATA, NULL);
	}
	else
        {
	    pfMultithreadParam(-1, PFSK_USER_FUNC, NULL);
	    pfMultithreadParam(-1, PFSK_USER_FUNC_DATA, NULL);
	}

	/* Go to sleep until next frame time. */
	pfSync();		

	/* Initiate cull/draw for this frame. */
	pfFrame();
	
	/* Compute new view position. */
	t = pfGetTime();
#if 1
	/* Fix camera position */
	t = 20.0;
#endif

	pfSinCos(45.0f*t, &s, &c);
	pfSetVec3(view.hpr, 45.0f*t, -10.0f, 0);
	pfSetVec3(view.xyz, 2.0f * bsphere.radius * s * view_state -> zoom, 
		-2.0f * bsphere.radius *c * view_state -> zoom, 
		 0.5f * bsphere.radius * view_state -> zoom);
	pfChanView(chan, view.xyz, view.hpr);

	t = pfGetTime();
	pfSinCos(45.0f*t, &s, &c);

	pfMakeRotMat(m, s * 100.0, 1.0, 0.4, -0.7);
	pfPostTransMat(m, m, view_state -> translation, 0.0, 0.0);
	pfDCSMat(dcs, m);

	process_events();

	/*
	 *	Read Performer stats on number of visible triangles 
	 */
	qtmp[0] = PFFSTATS_BUF_PREV | PFSTATSVAL_GFX_GEOM_TRIS;
	qtmp[1] = NULL;
	pfMQueryFStats(view_state->frameStats, qtmp, ftmp, 0);

	view_state -> statsNumTris = ftmp[0];
    }
 
#ifdef DO_EVENTS 
    pfEventSampleOff();
    pfWriteEvents("sk.timefile");
#endif

    /* Terminate parallel processes and exit. */
    pfExit();
    return 0;
}

static char fontName[] ="-*-courier-bold-r-normal--14-*-*-*-m-90-iso8859-1";
static int fontDLHandle;
static XFontStruct *fontInfo;

#define FIRSTGLYPH      32
#define LASTGLYPH       128

/*==========================================================================*/
void loadXFont(void)
/*==========================================================================*/
{
    Display *xdisplay;

        /* get font from X Server */
    xdisplay = pfGetCurWSConnection();
    fontInfo = XLoadQueryFont(xdisplay, fontName);
    if(fontInfo == NULL){
        pfNotify(PFNFY_FATAL, PFNFY_USAGE, "loadXFont: Couldn't load X font\n");
        exit(1);
    }

        /* Create GL display lists for font */
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, "loadXFont: making X font display "
        "lists\n");
    fontDLHandle = glGenLists((GLuint) LASTGLYPH + 1);
    if(fontDLHandle == 0)
    {
        pfNotify(PFNFY_FATAL, PFNFY_USAGE, "loadXFont: Couldn't get %d "
            "display lists\n", LASTGLYPH + 1);
        exit(1);
    }
    glXUseXFont(fontInfo->fid, FIRSTGLYPH, LASTGLYPH - FIRSTGLYPH + 1,
        fontDLHandle + FIRSTGLYPH);
}


/*==========================================================================*/
void drawXFontString(char *s)
/*==========================================================================*/
{
    glPushAttrib(GL_LIST_BIT);
    glListBase(fontDLHandle);
    glCallLists(strlen(s), GL_UNSIGNED_BYTE, (GLubyte *)s);
    glPopAttrib();
}


/*==========================================================================*/
static void
DrawChannel (pfChannel *channel, void *data)
/*==========================================================================*/
{
    char	s[400];
    float 	v[4];

    /* clear framebuffer */

    v[0] = 0.3;
    v[1] = 0.3;
    v[2] = 0.0;
    v[3] = 1.0;
    pfClear(PFCL_COLOR | PFCL_DEPTH, v);

    if (view_state -> extend_fov)
    {
	/* Extend OpenGL frustum - expose triangles outside the  */
	/* original frustum that got culled out by CULL_SIDEKICK. */

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glFrustum(
		-view_state->expand_rate, 
		view_state->expand_rate, 
		-view_state->expand_rate, 
		view_state->expand_rate, 
		view_state -> near, 
		view_state -> far);
	glMatrixMode(GL_MODELVIEW);
    }

    /* invoke Performer draw-processing for this frame */
    pfDraw();

    /* Draw frustum rectangle */

    if (view_state -> extend_fov)
    {
	float	ratio;

	ratio = tanf(22.5 * M_PI / 180.0) / view_state->expand_rate;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-1.0, 1.0, -1.0, 1.0, 1.0, -1.0);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glColor4f(1.0, 1.0, 1.0, 1.0);

	glLineWidth(3.0);
  	glBegin(GL_LINE_LOOP);

	    glVertex3f(-ratio, -ratio, 0.0);
	    glVertex3f( ratio, -ratio, 0.0);
	    glVertex3f( ratio,  ratio, 0.0);
	    glVertex3f(-ratio,  ratio, 0.0);

	glEnd();
	glLineWidth(1.0);
    }

    /* Draw CULL_SIDEKICK stats */

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-10.0, 10.0, -10.0, 10.0, 1.0, -1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();


    glColor4f(1.0, 1.0, 1.0, 1.0);
    glRasterPos2f (-9.5f, -8.5f);

    sprintf (s, "Opt=<%s/%s>, Cull-tris=%5d, "
                "Removed=(%5dT, %5dL, %5dP, %5dV)",
                view_state -> optimizationMask & PFSK_FRUSTUM_CULL ?
                        "Frustum" : "-",
                view_state -> optimizationMask & PFSK_BACKFACE_CULL ?
                        "Backface" : "-",
                view_state -> statsNumTris,
                pfSKGetNumPrimsRemoved(0, PFSK_TRIS),
                pfSKGetNumPrimsRemoved(0, PFSK_LINES),
                pfSKGetNumPrimsRemoved(0, PFSK_POINTS),
                pfSKGetNumPrimsRemoved(0, PFSK_VERTS));

    drawXFontString(s);

    glRasterPos2f (-9.5f, -9.5f);

    sprintf (s, "Policy=<%s>",
		(view_state -> policy == PFSK_SIDEKICK_DONE) ? 
					"Sidekick done" : 
		(view_state -> policy == PFSK_CULL_DONE) ? 
					"CULL done" : 
		(view_state -> policy == PFSK_CULL_FRAME_DONE) ? 
					"CULL Frame done" : "Unknown");
 
    drawXFontString(s);

    glRasterPos2f (-9.5f, -7.5f);
    sprintf (s, "Time=%f",pfGetTime());
    drawXFontString(s);
}

