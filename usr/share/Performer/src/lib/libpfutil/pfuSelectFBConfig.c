/*
 * Copyright 1993, 1994, 1995, Silicon Graphics, Inc.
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
 */


/*
 * file: pfuSelectFBConfig.C  
 * --------------
 * 
 * $Revision: 1.1 $
 *
*/


/* Includes *************************************/

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <Performer/pf.h>
#include <Performer/pfutil.h>

#ifdef WIN32
#include <windows.h>
#include <GL/gl.h>
#include <Performer/wglext.h>
#include "pfuPixelFormat.h"
typedef int XVisualInfo; /* This will be a pixelformat ID */
#endif

/* Functions ************************************/

/* Convert from PFFB constraint token values to WGL / GLX constraint token
 *  values 
 */
pfuFBConfigConstraint convertConstraint(pfuFBConfigConstraint _constraint)
{
#ifdef WIN32
    switch (_constraint.constraint)
    {
    case PFFB_USE_GL:
    	_constraint.constraint = WGL_SUPPORT_OPENGL_ARB;
	break;
    case PFFB_DOUBLEBUFFER:
    	_constraint.constraint = WGL_DOUBLE_BUFFER_ARB;
	break;
    case PFFB_STEREO:
    	_constraint.constraint = WGL_STEREO_ARB;
	break;
    case PFFB_RGBA:
    	_constraint.constraint = WGL_PIXEL_TYPE_ARB;
	_constraint.minValue = WGL_TYPE_RGBA_ARB;
	_constraint.maxValue = WGL_TYPE_RGBA_ARB;
	break;
    case PFFB_LEVEL:
    	_constraint.constraint = WGL_NUMBER_OVERLAYS_ARB;
	break;
    case PFFB_BUFFER_SIZE:
    	_constraint.constraint = WGL_COLOR_BITS_ARB;
    	break;
    case PFFB_AUX_BUFFERS:
    	_constraint.constraint = WGL_AUX_BUFFERS_ARB;
	break;
    case PFFB_RED_SIZE:
    	_constraint.constraint = WGL_RED_BITS_ARB;
    	break;
    case PFFB_GREEN_SIZE:
    	_constraint.constraint = WGL_GREEN_BITS_ARB;
	break;
    case PFFB_BLUE_SIZE:
    	_constraint.constraint = WGL_BLUE_BITS_ARB;
    	break;
    case PFFB_ALPHA_SIZE:
    	_constraint.constraint = WGL_ALPHA_BITS_ARB;
	break;
    case PFFB_DEPTH_SIZE:
    	_constraint.constraint = WGL_DEPTH_BITS_ARB;
	break;
    case PFFB_STENCIL_SIZE:
    	_constraint.constraint = WGL_STENCIL_BITS_ARB;
    	break;
    case PFFB_ACCUM_RED_SIZE:
    	_constraint.constraint = WGL_ACCUM_RED_BITS_ARB;
	break;
    case PFFB_ACCUM_GREEN_SIZE:
    	_constraint.constraint = WGL_ACCUM_GREEN_BITS_ARB;
	break;
    case PFFB_ACCUM_BLUE_SIZE:
    	_constraint.constraint = WGL_ACCUM_BLUE_BITS_ARB;
	break;
    case PFFB_ACCUM_ALPHA_SIZE:
    	_constraint.constraint = WGL_ACCUM_ALPHA_BITS_ARB;
	break;
    case PFFB_SAMPLES:
    	_constraint.constraint = WGL_SAMPLES_ARB;
	break;
    case PFFB_SAMPLE_BUFFER:
    	_constraint.constraint = WGL_SAMPLE_BUFFERS_ARB;
	break;
    default:
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Invalid pfuFBConfigConstraint");
    	break;
    }
    
    return _constraint;
#else
    /* GLX and PFFB constraint values map directly */
    return _constraint;
#endif
}

PFUDLLEXPORT pfuFBConfigConstraint 
pfuFBConstraintValue(int _constraint, int _value, float _weight)
{
    pfuFBConfigConstraint configConstraint;
    
    configConstraint.constraint = _constraint;
    
    configConstraint.minValue = _value;
    configConstraint.maxValue = _value;
    
    configConstraint.underWeight = _weight;
    configConstraint.overWeight = _weight;
    
    return configConstraint;
}

PFUDLLEXPORT pfuFBConfigConstraint 
pfuFBConstraintRange(int _constraint, int _min, int _max, float _underPenalty, 
    float _overPenalty)
{
    pfuFBConfigConstraint configConstraint;
    
    configConstraint.constraint = _constraint;
    
    configConstraint.minValue = _min;
    configConstraint.maxValue = _max;
    
    configConstraint.underWeight = _underPenalty;
    configConstraint.overWeight = _overPenalty;
    
    return configConstraint;
}
				      
PFUDLLEXPORT pfFBConfig
pfuSelectFBConfig(Display *display, int screen, pfuFBConfigConstraint *constraints, 
    int numConstraints, void *arena)
{
    pfuFBConfigConstraint constraint;
#ifdef WIN32
    pfuDummyQueryWindow *queryWindow;
    HDC hdc;
    
    GLint numVisualsAttr[] = { WGL_NUMBER_PIXEL_FORMATS_ARB };
    GLint *attributes, *values, layer;
    int visual, sharedVisual;
#else
    XVisualInfo *visualList, templateVis, *visual, *sharedVisual;
#endif
    float *scores, distance, minScore;
    int value, minValue, visualCount, visualLoop, constraintLoop;
    
    if (!display)
    	display = pfGetCurWSConnection();
	
    /* Basic idea is to find visual closest to desired visual, 
     * preferably with all constraints met.  If no such visual exists
     * grab closest one which doesn't quite meet constraints
     */
    
    /* Grab all the visuals */
#ifdef WIN32
    queryWindow = pfuCreateDummyWGLWindow();
    hdc = GetDC(queryWindow->window_);
    
    if ((*(queryWindow->wglGetPixelFormatAttribivARB))(hdc, 0, 0, 1, 
    	numVisualsAttr, &visualCount) == FALSE)
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Could not query number of visuals in pfuSelectFBConfig");
	pfuDestroyDummyWGLWindow(queryWindow);
	return 0;
    }
	
    /* Do we need to add the extra constraints here if not existing already? */
    attributes = (GLint*) pfMalloc(sizeof(GLint) * numConstraints, arena);
    values = (GLint*) pfMalloc(sizeof(GLint) * numConstraints, arena);
    
    layer = 0;
    
    for (constraintLoop = 0; constraintLoop < numConstraints; 
    	constraintLoop ++)
    {
    	constraint = constraints[constraintLoop];
	
    	/* Check for special layer token first */
	if (constraint.constraint == PFFB_LEVEL)
	    layer = constraint.minValue;
	
    	constraints[constraintLoop] = convertConstraint(constraint);
    	attributes[constraintLoop] = constraints[constraintLoop].constraint;
    }
#else
    if (screen < 0)
    	screen = DefaultScreen(display);

    templateVis.screen = screen;
    templateVis.class = TrueColor;

    visualList = XGetVisualInfo(display, VisualScreenMask | VisualClassMask, 
    	&templateVis, &visualCount);
#endif
    /* Setup score list */
    scores = (float*) pfMalloc(sizeof(float) * visualCount, arena);
    
    for (visualLoop = 0; visualLoop < visualCount; visualLoop ++)
    {
#ifdef WIN32
    	if ((*(queryWindow->wglGetPixelFormatAttribivARB))(hdc, visualLoop + 1, 
	    layer, numConstraints, attributes, values) == FALSE)
	    continue;
#else
    	visual = &(visualList[visualLoop]);
#endif
	minValue = 0;
	scores[visualLoop] = 0.0f;
	
    	for (constraintLoop = 0; constraintLoop < numConstraints;
	    constraintLoop ++)
	{
	    constraint = constraints[constraintLoop];
	    
	    /* Check for constraint in visual.*/
#ifdef WIN32
    	    value = values[constraintLoop];
#else
    	    /* Don't need to convert constraints for GLX.... */
	    constraint = constraints[constraintLoop];
	    glXGetConfig(display, visual, constraint.constraint,
	    	&value);
#endif    
	    /* Check for value below range */
	    distance = constraint.minValue - value;
	    
	    if (distance > 0)
	    {
	    	/* Keep special track of being under specified range */
	    	if (distance > minValue)
	    	    minValue = distance;
		
	    	scores[visualLoop] += ((float) distance * constraint.underWeight);
	    }
	    
	    /* Check for value above range */
	    distance = value - constraint.maxValue;
	    
	    if (distance > 0)
	    	scores[visualLoop] += ((float) distance * constraint.overWeight);
	}
	
	/* Negate score if any values were under specified range. */
	if (minValue > 0)
	    scores[visualLoop] *= -1.0f;
    }
    
#ifdef WIN32
    visual = 0;
#else
    visual = NULL;
#endif
    minScore = 1000000.0f;
    
    for (visualLoop = 0; visualLoop < visualCount; visualLoop ++)
    {
    	if (scores[visualLoop] > -0.0001f 
	    && scores[visualLoop] < minScore)
	{
#ifdef WIN32
    	    visual = visualLoop + 1;
#else
	    visual = &(visualList[visualLoop]);
#endif
	    minScore = scores[visualLoop];
	}
    }
    
#ifdef WIN32
    if (visual == 0)
#else
    if (visual == NULL)
#endif
    {
    	minScore = -1000000.0f;
	
	for (visualLoop = 0; visualLoop < visualCount; visualLoop ++)
	{
    	    if (scores[visualLoop] < -0.0001f 
		&& scores[visualLoop] > minScore)
	    {
#ifdef WIN32
    	    	visual = visualLoop + 1;
#else
	    	visual = &(visualList[visualLoop]);
#endif
		minScore = scores[visualLoop];
	    }
	}
    }

#ifdef WIN32
    if (visual == 0)
#else
    if (visual == NULL)
#endif
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "pfuSelectFBConfig() was unable to find a suitable visual.");
	
	return visual;
    }
#ifdef WIN32
    sharedVisual = visual;

    pfDelete(attributes);
    pfDelete(values);
#else
    templateVis.screen = screen;
    templateVis.visualid = visual->visualid;
    
    visual = XGetVisualInfo(display, VisualScreenMask | VisualIDMask, 
    	&templateVis, &value);
	
    /* Copy to shared arena */
    if (arena)
    {
    	sharedVisual = (pfFBConfig) pfMalloc(sizeof(XVisualInfo), arena);
	*sharedVisual = *visual;
	XFree(visual);
    }
    else
    	sharedVisual = visual;
	
    /* Cleanup memory no longer needed */
    if (visualList)
    	XFree(visualList);
#endif    
    pfDelete(scores);
    
    return sharedVisual;
}

