/*
 * pfdAddNodeToMesh.C
 *
 * Functions for adding pfNodes to pfMesh.
 *
 *
 * Copyright 1995, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * UNPUBLISHED -- Rights reserved under the copyright laws of the United
 * States.   Use of a copyright notice is precautionary only and does not
 * imply publication or disclosure.
 *
 * U.S. GOVERNMENT RESTRICTED RIGHTS LEGEND:
 * Use, duplication or disclosure by the Government is subject to restrictions
 * as set forth in FAR 52.227.19(c)(2) or subparagraph (c)(1)(ii) of the Rights
 * in Technical Data and Computer Software clause at DFARS 252.227-7013 and/or
 * in similar or successor clauses in the FAR, or the DOD or NASA FAR
 * Supplement.  Contractor/manufacturer is Silicon Graphics, Inc.,
 * 2011 N. Shoreline Blvd. Mountain View, CA 94039-7311.
 *
 * THE CONTENT OF THIS WORK CONTAINS CONFIDENTIAL AND PROPRIETARY
 * INFORMATION OF SILICON GRAPHICS, INC. ANY DUPLICATION, MODIFICATION,
 * DISTRIBUTION, OR DISCLOSURE IN ANY FORM, IN WHOLE, OR IN PART, IS STRICTLY
 * PROHIBITED WITHOUT THE PRIOR EXPRESS WRITTEN PERMISSION OF SILICON
 * GRAPHICS, INC.
 */

#include <Performer/pfdu.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <Performer/pf/pfGeode.h>
#include <Performer/pf/pfMesh.h>
#include <Performer/pf/pfLOD.h>
#include <Performer/pf/pfSwitch.h>
#include <Performer/pf/pfSequence.h>

static int currentPart;

/************************************************************************/
static void addGsetsToMesh(pfMesh *mesh, pfNode *node, pfMatrix *xform )
{
    int i;
    pfGeode *geode;

    // check for geode
    if ( node->isExactType(pfGeode::getClassType()) )
    {
        geode = (pfGeode *) node;
        int num_sets = geode->getNumGSets();

        for(i = 0; i < num_sets; i++)
        {
            mesh->addGeoSet(geode->getGSet(i), currentPart, xform);
        }
    }
    else
    {   
	// descend if group
	if( node->isOfType(pfGroup::getClassType()) )
	{
            int num_children = ((pfGroup *)node)->getNumChildren();


	    // handling of switches LODS and Sequences
	    if (node->isExactType (pfSwitch::getClassType()))
	    {
		int val;

		val = ((pfSwitch *)node)->getVal();

		if(val == PFSWITCH_ON) 
		{
		    // draw all chidren
		    for (i = 0 ; i < num_children ; i ++)
			addGsetsToMesh(mesh, ((pfGroup *)node)->getChild(i),
				       xform);
		}
		else if(val != PFSWITCH_OFF)
		    // draw specified child
		    addGsetsToMesh(mesh, 
				   ((pfGroup *)node)->getChild((int)val),
				   xform);
	    }
	    else if (node->isExactType (pfLOD::getClassType()))
	    {
		if(num_children > 0) 
		{
		    // descend child num_children-1 - coarsest LOD
		    // descend child 0 - finest LOD
		    //XXX which one is better? - control by user parameter?
		    addGsetsToMesh(mesh, ((pfGroup *)node)->getChild(num_children-1),
				   xform);
		}
	    }
	    else if (node->isExactType (pfSequence::getClassType()))
	    {
		//XXX what about sequences? - descend the first child
		if(num_children > 0) 
		{
		    // descend child num_children-1 - coarsest LOD
		    // descend child 0 - finest LOD
		    //XXX which one is better? - control by user parameter?
		    addGsetsToMesh(mesh, ((pfGroup *)node)->getChild(0),
				   xform);
		}
		return;
	    }
	    else if (node->isExactType (pfDCS::getClassType()) ||
		     node->isExactType (pfSCS::getClassType()) ||
		     node->isExactType (pfDoubleDCS::getClassType()) ||
		     node->isExactType (pfDoubleSCS::getClassType()))
	    {
		pfMatrix mat;

		if (node->isExactType (pfDoubleDCS::getClassType()) ||
		    node->isExactType (pfDoubleSCS::getClassType()))
		{
		    pfMatrix4d mat4d;
		    
		    ((pfDoubleSCS *)node)->getMat(mat4d);
		    PFCOPY_MAT(mat, mat4d);
		}
		else
		    ((pfSCS *)node)->getMat(mat);

		if(xform) 
		    mat.postMult(*xform);
		
                for(i = 0; i < num_children; i++)
                    addGsetsToMesh(mesh, ((pfSCS *)node)->getChild(i),
				   &mat);
	    }
	    else
	    {
		// otherwise descend all children
                for(i = 0; i < num_children; i++)
                    addGsetsToMesh(mesh, ((pfGroup *)node)->getChild(i),
				   xform);
	    }
	}
    }
}

/***************************************************************************/
/* 
   call this from pfGeode:setMesh() and also pfRef the mesh
 */
extern "C"
PFDUDLLEXPORT void pfdAddNodeToMesh(pfNode *root, pfMesh *mesh, int part)
{
    pfSphere bsphere, *bs;

    if (root == NULL)
        return;
    
    currentPart = part;

    bs = mesh->getGridBsphere();
    root->getBound(&bsphere);
    
    if(bs->radius > 0)
    {
	bsphere.extendBy(bs);
    }
	
    mesh->setGridBsphere(&bsphere);
    mesh->setFlags(PFM_FLAG_USE_VERTEX_GRID, 1);

    //if(testOriantation)
    //    mesh->setFlags(PFM_TEST_ORIENTATION, 1);

    addGsetsToMesh(mesh, root, NULL);

    mesh->splitVertices();        // deal with manifolds
}

