//
// Copyright 2001, Silicon Graphics, Inc.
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

#include <Performer/pf/pfPipeWindow.h>
#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfEarthSky.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pf/pfPipe.h>
#include <Performer/pf/pfNode.h>

#include "pfViewerManager.h"
#include "pfDrawAction.h"
#include "pfSimpleDrawAction.h"

// pfViewer
#include "pfViewer.h"

#ifdef __sgi
#include <X11/extensions/SGIStereo.h>
#endif
#include <Performer/pfdu.h>
#include <Performer/pfutil.h>

#define NEARCLIP (0.1f)
#define FARCLIP (10000.0f)

// Class pfViewer 

pfType* pfViewer::classType = 0;

void pfViewer::setInterOcularDistance(float distance)
{
  int i, n = _pipeWindow->getNumChans();
  float tmp = _interOcularDistance;

  // before going any further, let's make sure that we are dealing with
  // a stereo viewer

  _interOcularDistance = distance;

  if(_stereoMode == PFVIEWER_MONO) {
    pfNotify(PFNFY_WARN, PFNFY_USAGE,
             "Interocular distance set but no effect taken"
             " due to lack of stereo viewer.");
    return;
  }

  // now set interocular distance via ::setChannelOffsets() for
  // each channel that this pipe manages
  for(i=0; i<n; i++)
    setChannelOffsets(_pipeWindow->getChan(i),i%2,_convergenceRatio,tmp);
}

void pfViewer::setConvergenceRatio(float ratio)
{
  int i, n = _pipeWindow->getNumChans();
  float tmp = _convergenceRatio;

  // before going any further, let's make sure that we are dealing with
  // a stereo viewer

  _convergenceRatio = ratio;

  if(_stereoMode == PFVIEWER_MONO) {
    pfNotify(PFNFY_WARN, PFNFY_USAGE,
             "Convergence ratio set but no effect taken"
             " due to lack of stereo viewer.");
    return;
  }

  // now set interocular distance via ::setChannelOffsets() for
  // each channel that this pipe manages
  for(i=0; i<n; i++)
    setChannelOffsets(_pipeWindow->getChan(i),i%2,tmp,_interOcularDistance);
}

void pfViewer::setChannelOffsets(pfChannel *channel,int leftOrRight,
                                 float oldConv,float oldIOD)
{
  float near, far;
  pfVec3 xyzOffsets, hprOffsets;

  channel->getNearFar(&near,&far);

  channel->getViewOffsets(xyzOffsets, hprOffsets);

  float oldEyeAngle =
    PF_RAD2DEG( atanf(oldIOD * 0.5 / (oldConv * (far - near) + near))); 

  float eyeAngle = 
    PF_RAD2DEG( atanf(_interOcularDistance * 0.5f / 
                      (_convergenceRatio * (far - near) + near)));

  // compute new offsets
  if(leftOrRight == 0) { // left eye channel
    hprOffsets[0] += - (eyeAngle - oldEyeAngle);
    xyzOffsets[0] += - (_interOcularDistance - oldIOD) / 2.0f;
  } else { // right eye channel
    hprOffsets[0] += eyeAngle - oldEyeAngle;
    xyzOffsets[0] += (_interOcularDistance - oldIOD) / 2.0f;
  }

  channel->setViewOffsets(xyzOffsets, hprOffsets);
}


pfViewer::pfViewer(pfPipe* p, int numChannels, int stereoMode,int *fbAttrs)
      : _xWin(0), _gXWin(0), _loadNewModel(0), _pipeWindow(0), _resetViewFlag(0), _scene(0), _modelRoot(0), _headlight(0), _eSky(0), _width(PFVIEWER_DEFAULT_WIDTH), _height(PFVIEWER_DEFAULT_HEIGHT), _origX(0), _origY(0), _drawActionSharing(1), _channelCallbackData(0), _stereoMode(stereoMode), _showing(0), _interOcularDistance(PFVIEWER_DEFAULT_INTEROCULAR_DISTANCE), _convergenceRatio(PFVIEWER_DEFAULT_CONVERGENCE), _fbAttrs(0), _gotStereo(0), _numChannels(numChannels), _dpy(0)
{
  type = pfViewer::getClassType();

  PFASSERTALWAYS(numChannels >= 1);
  pfViewerManager::addViewer(this);

  if(fbAttrs)
    setFBAttrs(fbAttrs);

  _view.hpr[0] = _view.hpr[1] = _view.hpr[2] = 0.0;

  _view.xyz[0] = 0.0f;
  _view.xyz[1] = -1.0f;
  _view.xyz[2] = 1.0f;

  _viewOrig = _view;

  if(!p)
    p = pfGetPipe(0); // in case a pipe was not specified use pipe[0]

  _pipeWindow = new pfPipeWindow(p);
  PFASSERTALWAYS(_pipeWindow);
  _pipeWindow->setWinType(PFPWIN_TYPE_X);

  _pipeWindow->setUserData(this);

  int winMode = pfViewerManager::getWinMode();
  if(winMode!=-1 && winMode & PFWIN_NOBORDER) {
    _pipeWindow->setOriginSize(0,0,_width,_height);
    _pipeWindow->setMode(winMode, 1);
  } 
    // else _pipeWindow->setSize(_width, _height);

  // XXX -- provide method for setting this
  _pipeWindow->setName("OpenGL Performer pfViewer");
  _pipeWindow->setConfigFunc(openPipeWin);

  // XXX -- we may want to do this after having setup the channel data stuff

  // set the request for the configuration of the window.
  _pipeWindow->config();

  _scene = new pfScene(); // initialize the scene graph

  // add infinite light source to scene
  // XXX -- add a method of the style "setHeadLight"
  // and "isHeadlight" and "getHeadlight" a la Inventor.
  pfVec3      where(-1.0f, -1.0f, 2.0f);

  _headlight = new pfLightSource();
  where.normalize();
  _headlight->setPos(where[0], where[1], where[2], 0.0f);
  _headlight->setColor(PFLT_DIFFUSE, 1.0f, 1.0f, 1.0f); // white light.
  _scene->addChild(_headlight);

  // Create an earth/sky model that draws sky/ground/horizon
  _eSky = new pfEarthSky;
  _eSky->setMode(PFES_BUFFER_CLEAR, PFES_SKY_GRND);
  _eSky->setAttr(PFES_GRND_HT, -100.0f);

  int numChannelCallbacks = stereoMode == PFVIEWER_MONO ? numChannels :
		            2 * numChannels;

  _numChannels = numChannelCallbacks;

  // initialize list of draw actions and channel callback data
  // structures.
  // be sure to clean this up in the destructor.
  int i;

  _channelCallbackData = new (pfGetSharedArena()) pfList(sizeof(channelCallbackDataType *),
				    numChannelCallbacks);
  _channelCallbackData->setNum(numChannelCallbacks);
  for(i=0; i<numChannelCallbacks; i++) {
    channelCallbackDataType *x = new channelCallbackDataType();
    x->viewer = this;
    x->drawAction = 0;
    x->leftOrRight = stereoMode == PFVIEWER_MONO ? 0 : i%2; 
    _channelCallbackData->set(i,x);
  }

  pfChannel *channel = 0;
  int k=0;

  for(i=0; i<numChannels; i++) {
    pfChannel *channel0 = 0;

    pfDrawAction *da = new pfSimpleDrawAction();
    da->ref();

    for(int j=0; j < (stereoMode == PFVIEWER_MONO ? 1 : 2); j++) {
      channel = new pfChannel(p);

      // if(!channel) ....

      channelCallbackDataType *cbData = new channelCallbackDataType();
      cbData->viewer = this;
      // draw action is the same for both left and right channels.
      cbData->drawAction = da;
      cbData->leftOrRight = j; // 0 == left, 1 == right
      channel->setChanData(cbData,sizeof(channelCallbackDataType));
      channel->passChanData();
      _channelCallbackData->set(k++, cbData);

      // need to set this before computing channel offsets for stereo
      channel->setNearFar(NEARCLIP, FARCLIP);

      if(stereoMode != PFVIEWER_MONO) {        
        if(j==0) {
          channel0 = channel;
          int mask = channel0->getShare();
          mask |= PFCHAN_VIEWPORT;

          setChannelOffsets(channel,0); // left
        } else {
          channel0->attach(channel);

          setChannelOffsets(channel,1); // right
        }
      } // else not stereo viewer
      
      _pipeWindow->addChan(channel);
    
      // allow user to specify this.
      channel->setTravMode(PFTRAV_CULL, PFCULL_ALL);

      // the user should not specify the trav func
      // for the draw callback or the channel data.

      channel->setTravFunc(PFTRAV_DRAW, drawCB);

      //
      // XXX -- we could use some of the sharing attributes
      // for channels
      //
      // horizontal FOV is matched to window aspect ratio
      channel->setFOV(0.0f, 45.0f);
      // initialize viewpoint, set scene and eSky.
      channel->setView(_view.xyz,_view.hpr);
      channel->setScene(_scene);
      channel->setESky(_eSky);
    }
  }
}


pfViewer::~pfViewer()
{
  //if(_fbAttrs)
  //pfFree(_fbAttrs);
}

void pfViewer::setFBAttrs(int *attrs)
{
  int i=0;

  if(!attrs)
    return; // issue warning

  while(attrs[i++] != None) {}

  int size = sizeof(int) * i;
  int *newAttrs = (int *)pfMalloc(size,pfGetSharedArena());

  if(!newAttrs) {
    //pfnotify we can't go any further ...
    return;
  }

  if(_fbAttrs)
    pfFree(_fbAttrs);
  
  memcpy(newAttrs,attrs,size);
  _fbAttrs = newAttrs;
}

int *pfViewer::getFBAttrs() { return _fbAttrs; }

void pfViewer::openPipeWin(pfPipeWindow *pw)
{
  pfViewer *v = (pfViewer *)pw->getUserData();

  PFASSERTALWAYS(v);

  int stereo, allocatedNewAttrs = 0;
  int *attrs = v->getFBAttrs();


  if(v->getStereoMode()) {
    // ensure that if the user has specified what kind of FB configuration
    // he/she wants that in addition we also have a flag for stereo.
    if(attrs) {
      // then we need to make sure to add the requirement of
      // stereo to the FB attrs.
      int i = 0;
      while(attrs[i++] != None) {
        if(attrs[i-1] == PFFB_STEREO) // no need to go any further ...
          goto OPEN_WINDOW;
      }

      attrs = (int *)malloc(sizeof(int) * (i+1));
      if(!attrs) {
        // pfNotify( ... ) ;
        goto OPEN_WINDOW; // ah! return from this ... 
      }

      allocatedNewAttrs = 1;

      // else:
      attrs[i-1] = PFFB_STEREO;
      attrs[i] = None;
    } else { // user did not specify FB attrs
      // so, construct the FB attrs for the user from scratch
      int fbAttrs[] = {
        PFFB_RGBA, 
        PFFB_DOUBLEBUFFER, 
        PFFB_STEREO, 
        PFFB_DEPTH_SIZE, 1,
        //PFFB_DEPTH_SIZE, 23, 
        //PFFB_RED_SIZE, 1,
        //PFFB_STENCIL_SIZE, 1, 
        None
      };
      attrs = fbAttrs;
    }

    v->setFBAttrs(attrs);
  }

  if(attrs)
    pw->setFBConfigAttrs(attrs); // setup stereo, if req'd

 OPEN_WINDOW:
  pw->open();

  if(allocatedNewAttrs)
    free(attrs);

  // let's see if we got a stereo visual, if req'd
  if(v->getStereoMode() != PFVIEWER_MONO) {
    pw->query(PFQWIN_STEREO, &stereo);
  
    // give up if the system doesn't support stereo
    if(stereo == PFQFTR_FALSE)
      pfNotify(PFNFY_NOTICE, PFNFY_RESOURCE,
               "Couldn't get a stereo window; using mono mode");
    else
      v->setStereo(1); // we got a stereo visual
  }
}

void pfViewer::init()
{
  if(classType == NULL) {
    pfObject::init();
    classType = new pfType(pfObject::getClassType(), "pfViewer");
  }
}

void pfViewer::setHeadLight(pfLightSource* headlight)
{
  if(headlight)
    if(_headlight)
      _scene->replaceChild(_headlight,headlight);
    else
       _scene->insertChild(0,headlight);
  else
    _scene->removeChild(_headlight);
  
  _headlight = headlight;
}

void pfViewer::setESky(pfEarthSky* eSky)
{
  // XXX -- REMOVE THIS FOR LOOP AND USE SHARING
  // STUFF INSTEAD.
  for(int i=0, n=getNumChannels(); i<n; i++) {
     pfChannel *chan = (pfChannel *)getChannel(i);
     pfEarthSky *oldESky = chan->getESky();
     chan->setESky(eSky);
     if(oldESky) {
      // oldESky->unref();
    }
  }
  _eSky = eSky;
}

void pfViewer::viewAll()
{
  // set appropriate viewing position and near/far clipplanes
  // XXX -- near/far clipping planes not set, yet ...
  // don't forget about channel offsets when doing this ...
  float sceneSize;
  pfBox           bbox;

  // Set initial view to be "in front" of model
  // determine extent of scene's geometry
  pfuTravCalcBBox(_modelRoot ? _modelRoot : _scene, &bbox);

  // view point at center of bbox
  _view.xyz.add(bbox.min, bbox.max);
  _view.xyz.scale(0.5f, _view.xyz);
    
  // find max dimension
  sceneSize =                    bbox.max[PF_X] - bbox.min[PF_X];
  sceneSize = PF_MAX2(sceneSize, bbox.max[PF_Y] - bbox.min[PF_Y]);
  sceneSize = PF_MAX2(sceneSize, bbox.max[PF_Z] - bbox.min[PF_Z]);
  sceneSize = PF_MIN2(sceneSize, 0.5f * FARCLIP);

  _view.hpr[0] = _view.hpr[1] = _view.hpr[2] = 0.0;
    
  // offset so all is visible
  _view.xyz[PF_Y] -= 1.5*sceneSize;

  // reset view origin
  _viewOrig = _view;
}

void pfViewer::initInput(int inputType)
{
  pfPipeWindow *pw = getPipeWindow();
  int numChans = pw->getNumChans();

  if(numChans > 1) {
    //
    // XXX we should really only be doing this if we have multipipe input ...
    //
    pfChannel **chanArray = 
      (pfChannel **)pfMalloc(sizeof(pfChannel *)*numChans);
    if(!chanArray)
      return; // XXX spew out some error message
    
    for(int i=0; i<numChans; i++)
      chanArray[i] = pw->getChan(i);

    if(inputType == PFUINPUT_NOFORK_X) {
      // XXX display warning message about this. We can't proceed with
      // multichannel input if inputType == PFUINPUT_NOFORK_X.
      inputType = PFUINPUT_X;
    }
    pfuInitMultiChanInput(chanArray, numChans, inputType);

    pfFree(chanArray);
  } else
    pfuInitInput(pw, inputType);
}


void pfViewer::loadModel(char* filename, int optimize)
{
  int               found=0;

  pfNotify(PFNFY_NOTICE, PFNFY_PRINT,
           "pfViewer::loadModel() - loading file '%s', optimization is %s", 
           filename,optimize?"on":"off");

  char loadFilePath[PF_MAXSTRING];

  if (pfFindFile(filename, loadFilePath, R_OK)) {
    pfNode      *node;
    char        *c;

    // load named file
    if ((node = pfdLoadFile(loadFilePath)) != NULL) {
      // install new model into scene
      setSceneGraph(node,optimize);
      found = 1;
      
      // update file path
      setLoadFilename(filename);
      c = strrchr(loadFilePath, '/');
      if (c)
        *c = '\0';
      pfFilePath(loadFilePath);
    }
  }

  if(!found) {
    setLoadNewModelFlag(0);
    return;
  }
  // else:

  // make sure loadFileName is properly set
  setLoadFilename(filename);

  viewAll();

  setLoadNewModelFlag(0);
}

void pfViewer::setSceneGraph(pfNode* newRoot, int optimize)
{
  if(!newRoot) {
    pfNotify(PFNFY_WARN,PFNFY_USAGE,
             "pfViewer::setSceneGraph(pfNode *newRoot,int optimize=0): "
             "newRoot cannot be NULL!");
    return;
  }

  if(_modelRoot) {
    _scene->replaceChild(_modelRoot,newRoot);
    pfDelete(_modelRoot);
  } else
    _scene->addChild(newRoot);
  
  _modelRoot = newRoot;
  
  if(optimize) {
    // remove unsed objects from pfdBuilder share cache
    pfdCleanBldrShare();

    // optimize sharing of geostate structures within scene
    pfdMakeShared(_modelRoot);
    
    // factor common geostate elements to scene geostate
    pfdMakeSharedScene(_scene);
    
    // optimize pfLayer nodes via "DISPLACE POLYGON"
    pfdCombineLayers(_modelRoot);
    
    // optimize pfBillboard nodes
    pfdCombineBillboards(_modelRoot, 32);
  }
  
  // XXX recalc scene bounds.
}

pfNode* pfViewer::getSceneGraph() const
{
  return _scene;
}

// XXX make this virtual ...
void pfViewer::updateView()
{
}

pfChannel* pfViewer::getChannel(int i)
{
  return _pipeWindow->getChan(i);
}

int pfViewer::getNumChannels() const
{
  // don't return _pipeWindow->getNumChans() but rather
  // the # of channels that are managed by this viewer.
  return _numChannels;
}

void pfViewer::resetToHomePosition()
{
  _view = _viewOrig;
}

void pfViewer::saveHomePosition()
{
  _viewOrig = _view;
}

pfScene* pfViewer::getScene(int whichChannel) const
{
  // getSceneGraph() returns _scene. This is simply a convenience function.
  return _pipeWindow->getChan(whichChannel)->getScene();
}

int pfViewer::getWidth() const
{
  return _width;
}

int pfViewer::getHeight() const
{
  return _height;
}

void pfViewer::setWidth(int width)
{
  _width = width;
  _pipeWindow->setSize(_width,_height);
}

void pfViewer::setHeight(int height)
{
  _height = height;
  _pipeWindow->setSize(_width,_height);
}

void pfViewer::setWinSizes(int width, int height)
{
  _width = width;
  _height = height;
  
  _pipeWindow->setSize(_width,_height);
}

void pfViewer::setOriginSize(int origX, int origY, int width, int height)
{
  _width = width;
  _height = height;
  _origX = origX;
  _origY = origY;
  if(_pipeWindow)
    _pipeWindow->setOriginSize(origX,origY,width,height);
}

int pfViewer::getXOrigin() const
{
  return _origX;
}

int pfViewer::getYOrigin() const
{
  return _origY;
}

void pfViewer::setView(pfCoord& view)
{
  _view = view;
}

void pfViewer::setLoadNewModelFlag(int flag)
{
  _loadNewModel = flag;
}

const char* pfViewer::getLoadFilename()
{
  return _loadFileName;
}

void pfViewer::setLoadFilename(const char* filename)
{
  strcpy(_loadFileName,filename);
}

pfDrawAction* pfViewer::getDrawAction(int i)
{
  if(i < 0 || i >= _channelCallbackData->getNum()) {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,"invalid draw action index = %d, out of"
             " valid range [0 - %d]\n",i,_channelCallbackData->getNum());
    return 0;
  }
  
  return (pfDrawAction *)((channelCallbackDataType *)_channelCallbackData->get(i))->drawAction;
}

void pfViewer::setDrawAction(int i, pfDrawAction* drawAction)
{
  int nChannelCBs = _channelCallbackData->getNum();

  if(i < 0 || drawAction == NULL ||
     (getStereoMode() == PFVIEWER_MONO && i >= nChannelCBs) ||
     (getStereoMode() != PFVIEWER_MONO && i >= nChannelCBs/2)) {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,"invalid draw action index = %d, out of"
             " valid range [0 - %d]\n",i,_channelCallbackData->getNum());
    return;
  }
  
  int numChannelsPerAction = getStereoMode() == PFVIEWER_MONO ? 1 : 2;
  int baseIndex = numChannelsPerAction * i;
  
  drawAction->ref();

  // or should I just use pfList::replace() ?
  for(int j=0; j<numChannelsPerAction; j++) {
    channelCallbackDataType *c = 
      (channelCallbackDataType *)_channelCallbackData->get(baseIndex+j);
  
    if((j+1) == numChannelsPerAction) {
      // XXX -- possible leak?
      if(pfGetRef(c->drawAction)) 
        c->drawAction->unref();
    }
    c->drawAction = drawAction;

// XXX -- create a method called:
// pfDrawAction::passChanData()
// which does exactly this.
// but first, do a pfDrawAction::addChannel(channel);
// and a pfDrawAction::removeChannel() which uses c->drawAction
// before it gets unref above.
// should the channelCallbackType also store the channel ptr?
    pfChannel *channel = getChannel(baseIndex + j);
    channel->setChanData(c,sizeof(channelCallbackDataType));
    channel->passChanData();
  }
}

void pfViewer::drawCB(pfChannel *channel, void *data)
{
  channelCallbackDataType *c = (channelCallbackDataType *)data;

  // we might call this CB function before the channel CB
  // data has been set. return if that's the case.
  if(!data || !c->viewer) 
    return;
  
  pfViewer *v = c->viewer;
  pfDrawAction *da = c->drawAction;

  if(v->gotStereo()) {
    switch(v->getStereoMode()) {
    case PFVIEWER_MONO: // nothing to do
      break;
    case PFVIEWER_QUAD_BUFFERED_STEREO:
      if(c->leftOrRight == 0)
        glDrawBuffer(GL_BACK_LEFT);
      else
        glDrawBuffer(GL_BACK_RIGHT);
      break;
    case PFVIEWER_TOP_BOTTOM_STEREO:
#ifdef __sgi
      {
        pfWSConnection dsp = pfGetCurWSConnection();
        Window win = v->getPipeWindow()->getWSDrawable();
        glXWaitGL();
        if(c->leftOrRight == 0)
          XSGISetStereoBuffer(dsp, win, STEREO_BUFFER_LEFT);
        else      
          XSGISetStereoBuffer(dsp, win, STEREO_BUFFER_RIGHT);
        glXWaitX();
      }
#else
      // spew warning, top/bottom stereo only supported on IRIX
#endif
      break;
    default:
      break; // spew error message ...
    }
  }
  
  da->preDraw(channel,v);
  pfDraw();
  da->postDraw(channel,v);

  // XXX we should only do this if/when it's the last channel
  // to be drawn in this group.
  // if stereo was requested but no visual found ...
  if(v->getStereoMode() != PFVIEWER_MONO && !v->gotStereo())
    // add extra swap to draw both buffers
    if(v->getStereoMode() == PFVIEWER_QUAD_BUFFERED_STEREO
       && c->leftOrRight == 0)
      channel->getPWin()->swapBuffers();
}

void pfViewer::setXWin(Window win)
{
  _xWin = win;
}

void pfViewer::setGXWin(Window win)
{
  _gXWin = win;
}

void pfViewer::show()
{
}

void pfViewer::setShowing(int yesOrNo)
{
  _showing = yesOrNo;
}

int pfViewer::isShowing() const
{
  return _showing;
}

pfType* pfViewer::getClassType()
{
  return classType;
}

pfLightSource* pfViewer::getHeadLight() const
{
  return _headlight;
}

pfEarthSky* pfViewer::getESky() const
{
  return _eSky;
}

pfPipeWindow* pfViewer::getPipeWindow() const
{
  return _pipeWindow;
}

Window pfViewer::getXWin() const
{
  return _xWin;
}

Window pfViewer::getGXWin() const
{
  return _gXWin;
}

pfCoord& pfViewer::getView()
{
  // XXX -- should we even provide this method?
  return _view;
}

int pfViewer::getLoadNewModelFlag() const
{
  return _loadNewModel;
}

int pfViewer::getStereoMode() const
{
  return _stereoMode;
}
