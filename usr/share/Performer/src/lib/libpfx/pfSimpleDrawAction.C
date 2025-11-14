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

#include "pfViewerManager.h"
#include "pfDrawAction.h"
#include "pfSimpleDrawAction.h"

// pfSimpleDrawAction
#include "pfSimpleDrawAction.h"

#include <Performer/pf/pfChannel.h>
#include <Performer/pf.h>
#include <Performer/pfutil.h>


// Class pfSimpleDrawAction 

pfType* pfSimpleDrawAction::classType = 0;

pfSimpleDrawAction::pfSimpleDrawAction()
      : _drawStyle(PFUSTYLE_FILLED), _drawStats(0)
{
  type = pfSimpleDrawAction::getClassType();
}

pfSimpleDrawAction::~pfSimpleDrawAction()
{
}

void pfSimpleDrawAction::init()
{
  if(classType == NULL) {
    pfDrawAction::init();
    classType = new pfType(pfDrawAction::getClassType(),"pfSimpleDrawAction");
  }
}

pfType* pfSimpleDrawAction::getClassType()
{
  return classType;
}

void pfSimpleDrawAction::preDraw(pfChannel *channel,pfViewer *)
{
  channel->clear();
  pfVec4 v(1.0f, 1.0f, 1.0f, 1.0f);
  pfuPreDrawStyle(getDrawStyle(),v);
}

void pfSimpleDrawAction::postDraw(pfChannel *channel, pfViewer *)
{
  pfuPostDrawStyle(getDrawStyle());
  
  if(getDrawStatsStatus())
    channel->drawStats();
}

int pfSimpleDrawAction::print(uint /*_travMode*/, uint _verbose, 
			      char *_prefix, FILE *_file)
{
  if(_verbose == PFPRINT_VB_OFF)
    return PFTRAV_CONT;

  if (_prefix == NULL)
    _prefix = "";

  if (_file == NULL)
    _file = stderr;

  fprintf(_file,"%spfSimpleDrawAction: 0x%x\n",_prefix,this);

  if(!(_verbose == PFPRINT_VB_INFO || _verbose == PFPRINT_VB_DEBUG))
    return PFTRAV_CONT;

  // we could just index into an array but that supposes that the
  // array will always remain in sync with the header file that
  // declares these csts. Not a terrible supposion but ...
  char *drawStyleString = "UNKNOWN";

  switch(getDrawStyle()) {
  case PFUSTYLE_POINTS: drawStyleString = "PFUSTYLE_POINTS"; break;
  case PFUSTYLE_LINES: drawStyleString = "PFUSTYLE_LINES"; break;
  case PFUSTYLE_DASHED: drawStyleString = "PFUSTYLE_DASHED"; break;
  case PFUSTYLE_HALOED: drawStyleString = "PFUSTYLE_HALOED"; break;
  case PFUSTYLE_HIDDEN: drawStyleString = "PFUSTYLE_HIDDEN"; break;
  case PFUSTYLE_FILLED: drawStyleString = "PFUSTYLE_FILLED"; break;
  case PFUSTYLE_SCRIBED: drawStyleString = "PFUSTYLE_SCRIBED"; break;
  default:
    break; // already taken care of
  }
    
  fprintf(_file,"drawStyle = %s\n",drawStyleString);
  fprintf(_file,"drawStats = %s\n",getDrawStatsStatus()?"True":"False");

  return PFTRAV_CONT;
}

int pfSimpleDrawAction::compare(const pfMemory *_mem) const
{
  int ret;
  if(ret = pfObject::parentCompare(_mem))
    return ret;
  
  pfSimpleDrawAction *da = (pfSimpleDrawAction *)_mem;

#define PFCOMPARE_VIA_CONST_METHOD(_a,_b,_c) \
  { \
    int _ret0 = _c(); /* if mthd is not const cast as follows: ((_a)(this)) */ \
  /* we could do the cast here as well and avoid the one for _mem */ \
    int _ret1 = (_b)->_c(); \
    if(_ret0 < _ret1) return -1; \
    else if(_ret0 > _ret1) return 1; \
  }

  // compare data elements
  PFCOMPARE_VIA_CONST_METHOD(pfSimpleDrawAction,da,getDrawStyle);
  PFCOMPARE_VIA_CONST_METHOD(pfSimpleDrawAction,da,getDrawStatsStatus);

  return 0;
}

void pfSimpleDrawAction::setDrawStyle(int drawStyle)
{
  _drawStyle = drawStyle;
}

int pfSimpleDrawAction::getDrawStyle() const
{
  return _drawStyle;
}

void pfSimpleDrawAction::setDrawStatsStatus(int onOrOff)
{
  _drawStats = onOrOff;
}

int pfSimpleDrawAction::getDrawStatsStatus() const
{
  return _drawStats;
}
