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
 * 1400 North Road, Mountain View, CA  94043, 
 * or:  http://www.sgi.com
*/

#include <stdio.h>
#include <Performer/pf.h>
#include <Performer/pr.h>
#include <Performer/pfv/pfvXml.h>
#include <Performer/pfv/pfvViewer.h>
#include <Performer/pf/pfFrameStats.h>
#include <Performer/pf/pfChannel.h>
#include "pfvmSceneTree.h"

///////////////////////////////////////////////////////////////////////////////

pfType* pfvmSceneTree::classType = NULL;

///////////////////////////////////////////////////////////////////////////////

void pfvmSceneTree::init()
{
    if(classType==NULL)
    {
        pfvModule::init();
	classType= new pfType(pfvModule::getClassType(), "pfvmSceneTree" );
    }
}

///////////////////////////////////////////////////////////////////////////////

void pfvmSceneTree::construct()
{
    if(classType==NULL)
	init();
    setType(classType);
    onOff=0;
    key=PFVKEY_h;

    pfuInitUtil();

    panScale.set(0.0f, 0.0f, 1.0f); 
    bindCallback(PFV_CB_POSTCONFIG);
}

///////////////////////////////////////////////////////////////////////////////

int pfvmSceneTree::setXmlField(pfvXmlNode* xml)
{
    if(xml==NULL)
	return 0;
	
    if(!xml->nameCmp("OnOff"))
    {
	xml->getBool(&onOff);
	return 1;
    }	
    if(!xml->nameCmp("Key"))
    {
        xml->getInputMngrKey(&key);
	return 1;
    }
    
    if(!xml->nameCmp("panX"))
    {
        xml->getFloat(&panScale[0]);
	return 1;
    }
    if(!xml->nameCmp("panY"))
    {
        xml->getFloat(&panScale[1]);
	return 1;
    }
    if(!xml->nameCmp("scale"))
    {
        xml->getFloat(&panScale[2]);
	return 1;
    }
    else return pfvModule::setXmlField(xml);
}

///////////////////////////////////////////////////////////////////////////////

pfvmSceneTree::pfvmSceneTree(pfvXmlNode*xml)
{
    construct();
    if(xml)
	parseXml(xml);
}
	
///////////////////////////////////////////////////////////////////////////////

void pfvmSceneTree::postConfig()
{
    // be aware that this creates another pfChannel eating up
    // a little performance (0.015 mS) even if nothing is drawn
    pfuInitGUI(viewer->getCurView()->getMasterChan()->getPWin());

    char keybuf[10];
    sprintf(keybuf,"%c%c%c%c%c",key,
        PFVKEY_UPARROW,PFVKEY_DOWNARROW,
        PFVKEY_LEFTARROW,PFVKEY_RIGHTARROW);
    bindKeys(keybuf);
}
	
///////////////////////////////////////////////////////////////////////////////

int pfvmSceneTree::handleEvent(int evType, char key)
{
    if (key == 'h') {
        if (onOff)
        {
            unbindCallback(PFV_CB_POSTDRAW);
            unbindCallback(PFV_CB_FRAME);
        }
        else
        {
            bindCallback(PFV_CB_POSTDRAW);
            bindCallback(PFV_CB_FRAME);
        }
        onOff^=1;

        return 1;
    } 
      
    // ignore other events if ctrl modifier was not pressed
    pfuMouse *mouse = pfvInputMngr::getMouse();
    if ((mouse->modifiers & PFUDEV_MOD_CTRL) == 0)
        return 0;
 
    switch (key) {
        case PFVKEY_UPARROW:
            if (mouse->modifiers & PFUDEV_MOD_LEFT_SHIFT)
                panScale[2]  *= (10.0/7);
            else
                panScale[1] -= 0.3;
            break;
            
        case PFVKEY_DOWNARROW:
            if (mouse->modifiers & PFUDEV_MOD_LEFT_SHIFT)
                panScale[2] *= (7.0/10);
            else
                panScale[1] += 0.3;
            break;
            
        case PFVKEY_LEFTARROW:
            panScale[0] -= (0.05*panScale[2]);
//            panScale[0] -= (0.3*panScale[2]);
//	    pfNotify (PFNFY_ALWAYS, PFNFY_PRINT,
//	        "panScale[2] = %f, step=%f panX now %f",
//		    panScale[2], -(0.3*panScale[2]), panScale[0]);
            break;
            
        case PFVKEY_RIGHTARROW:
            panScale[0] += (0.05*panScale[2]);
//            panScale[0] += (0.3*panScale[2]);
//	    pfNotify (PFNFY_ALWAYS, PFNFY_PRINT,
//	        "panScale[2] = %f, step=%f panX now %f",
//		    panScale[2], +(0.3*panScale[2]), panScale[0]);
            break;
            
    }

    return 1;
}

///////////////////////////////////////////////////////////////////////////////

void pfvmSceneTree::frame()
{
    pfuMouse *mouse = pfvInputMngr::getMouse();
    pfuUpdateGUI(mouse);
} 

///////////////////////////////////////////////////////////////////////////////

void pfvmSceneTree::postDraw(pfvDispChan*chan)
{
    if(!onOff)
	return;

    pfChannel* pfchan = chan->getHandle();
    pfuDrawTree(pfchan, (pfNode*)pfchan->getScene(), panScale);
}

///////////////////////////////////////////////////////////////////////////////

extern "C" PFVM_DLLEXPORT 
pfvModule* pfvLoadModule_pfvmSceneTree(pfvXmlNode*xml)
{
    pfvmSceneTree*m= new pfvmSceneTree(xml);
    return (pfvModule*)m;
}

///////////////////////////////////////////////////////////////////////////////
