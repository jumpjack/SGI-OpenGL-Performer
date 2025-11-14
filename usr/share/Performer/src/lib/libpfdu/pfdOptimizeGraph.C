/*
 * Copyright 2004, Silicon Graphics, Inc.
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
 * 1500 Crittenden Road, Mountain View, CA  94043,
 * or:  http://www.sgi.com
 */

/*
 * pfdOptimizeGraph.C
 *
 * $Revision: 1.21 $
 * $Date: 2005/08/18 22:48:16 $
 *
 * This file includes three functions useful for improving 
 * the overall structure of performer scene graphs, from the 
 * primitive level stripping and order of primitives to some
 * breakup and spatialization routines.
 */


// Includes ////////////////////////////

#include <stdlib.h>

#include <Performer/pf.h>
#include <Performer/pfdu.h>
#include <Performer/pfdu-DLL.h>
#include <Performer/pr/pfGeoSet.h>
#include <Performer/pr/pfGeoArray.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pf/pfGroup.h>
#include <Performer/pf/pfSwitch.h>
#include <Performer/pf/pfLOD.h>
#include <Performer/pf/pfSequence.h>
#include <Performer/pf/pfMorph.h>
#include <Performer/pf/pfDCS.h>
#include <Performer/pf/pfSCS.h>

#include "pfdOptimizeGraph.h"

// Constants and Macros ////////////////

// IMPROVE: probably should handle these win32 functions 
// a bit more cleanly
#ifdef _WIN32
#define cbrt(x) ((x < 0) ? (-1.0 * pow((double)-x, 1.0/3.0)) : pow ((double)x, 1.0/3.0))
#define random rand
#endif

#ifndef MAX_USHORT
#define MAX_USHORT 0xffff
#endif

// Function declarations ///////////////

// Graph merging functions
ushort _pfdIsStaticGraph(pfNode *node, uint flags);
pfNode* _pfdMergeGeoSets(pfNode *node, uint flags);
void _pfdCollectGeoSets(pfNode *node, pfList *geoSetList, uint flags);

// Graph stripping functions
pfNode* _pfdCleanClone(pfNode *node);
pfList* _pfdStripGeoSet(pfGeoSet *geoSet, unsigned int cacheLength, unsigned int flags);

// Graph spatialization functions
pfNode* _pfdBreakupGraph(pfNode *node, unsigned int octreeLevels, 
    unsigned int maxStripLength, unsigned int flags);
pfNode* _pfdSpatializeSubgraph(pfNode *node, unsigned int flags);

// Quick utility functions /////////////////

void timeToString(double time, char timeString[])
{
    unsigned int hours, minutes;
    double seconds;

    hours = (int) (floor(time / 3600.0));
    time -= (double) (hours * 3600);
    
    minutes = (int) (floor(time / 60.0));
    time -= (double) (minutes * 60);
    
    seconds = time;

    if (hours > 0)
    	sprintf(timeString, "%dh %02dm %.3fs", hours, minutes, seconds);
    else if (minutes > 0)
    	sprintf(timeString, "%dm %.3fs", minutes, seconds);
    else
    	sprintf(timeString, "%.3fs", seconds);
}

// _pfdUniqueVertex ////////////////////////

_pfdUniqueVertex::_pfdUniqueVertex() : primList(NULL)
{
    unsigned int loop;

    size = 5;
    attributes = 0;
    attribute = new _pfdVertexAttribute[size];

    vertexAttr = -1;
    normalAttr = -1;
    colorAttr = -1;
    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	texCoordAttr[loop] = -1;

    index = 0;
}

_pfdUniqueVertex::_pfdUniqueVertex(unsigned int _numAttributes) : primList(NULL)
{
    unsigned int loop;

    size = _numAttributes;
    attributes = 0;
    attribute = new _pfdVertexAttribute[size];

    vertexAttr = -1;
    normalAttr = -1;
    colorAttr = -1;
    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	texCoordAttr[loop] = -1;

    index = 0;
}

_pfdUniqueVertex::~_pfdUniqueVertex()
{
    delete []attribute;
    delete primList;
}

void _pfdUniqueVertex::addAttribute(const _pfdVertexAttribute &_attr)
{
    _pfdVertexAttribute *newAttribute;
    unsigned int loop;

    if (attributes >= size)
    {
	size *= 2;
	newAttribute = new _pfdVertexAttribute[size];

	for (loop = 0; loop < attributes; loop ++)
	    newAttribute[loop] = attribute[loop];

	delete []attribute;

	attribute = newAttribute;
    }

    attribute[attributes] = _attr;
    attributes ++;
}

void _pfdUniqueVertex::addPrimitive(_pfdIndexedPrimitive *_primitive)
{
    if (primList == NULL)
    	primList = new _pfdIndexedPrimList(5);
    
    primList->addPrimitive(_primitive);
}

_pfdIndexedPrimitive* _pfdUniqueVertex::getPrimitive(unsigned int _index)
{
    if (primList != NULL)
    	return primList->getPrimitive(_index);
    
    return NULL;
}

unsigned int _pfdUniqueVertex::getNumPrimitives() const
{
    if (primList != NULL)
    	return primList->getNumPrimitives();
    
    return 0;
}

ushort _pfdUniqueVertex::equals(_pfdUniqueVertex *_vertex) const
{
    unsigned int loop;

    if (attributes != _vertex->getNumAttributes())
	return FALSE;

    for (loop = 0; loop < attributes; loop ++)
    {
	if (attribute[loop] != _vertex->getAttribute(loop))
	    return FALSE;
    }

    return TRUE;
}

// _pfdUniqueVertexList ////////////////////

_pfdUniqueVertexList::_pfdUniqueVertexList()
{
    size = 10;
    vertices = 0;

    vertex = new _pfdUniqueVertex*[size];
}

void _pfdUniqueVertexList::addVertex(_pfdUniqueVertex *_vertex)
{
    _pfdUniqueVertex **newVertex;
    unsigned int loop;

    if (vertices >= size)
    {
	size *= 2;
	newVertex = new _pfdUniqueVertex*[size];

	for (loop = 0; loop < vertices; loop ++)
	    newVertex[loop] = vertex[loop];

	delete []vertex;

	vertex = newVertex;
    }

    vertex[vertices] = _vertex;
    vertices ++;
}

_pfdUniqueVertex* _pfdUniqueVertexList::findVertex(_pfdUniqueVertex *_vertex)
{
    unsigned int loop;

    for (loop = 0; loop < vertices; loop ++)
    {
	if (_vertex == vertex[loop] || _vertex->equals(vertex[loop]))
	    return vertex[loop];
    }

    return NULL;
}

// _pfdUniqueVertexGrid ////////////////////

_pfdUniqueVertexGrid::_pfdUniqueVertexGrid(unsigned int _width, unsigned int _height, 
    unsigned int _depth) : width(_width), height(_height), depth(_depth),
    origin(pfVec3(0.0f, 0.0f, 0.0f)), size(pfVec3(1.0f, 1.0f, 1.0f))
{
    unsigned int widthLoop, heightLoop, depthLoop;

    grid = new _pfdUniqueVertexList***[_width];

    for (widthLoop = 0; widthLoop < _width; widthLoop ++)
    {
	grid[widthLoop] = new _pfdUniqueVertexList**[height];

	for (heightLoop = 0; heightLoop < _height; heightLoop ++)
	{
	    grid[widthLoop][heightLoop] = new _pfdUniqueVertexList*[depth];

	    for (depthLoop = 0; depthLoop < _depth; depthLoop ++)
	    {
		grid[widthLoop][heightLoop][depthLoop] = 
		    new _pfdUniqueVertexList();
	    }
	}
    }
}

_pfdUniqueVertexGrid::~_pfdUniqueVertexGrid()
{
    unsigned int widthLoop, heightLoop, depthLoop;

    for (widthLoop = 0; widthLoop < width; widthLoop ++)
    {
	for (heightLoop = 0; heightLoop < height; heightLoop ++)
	{
	    for (depthLoop = 0; depthLoop < depth; depthLoop ++)
	    	delete (grid[widthLoop][heightLoop][depthLoop]);

	    delete [](grid[widthLoop][heightLoop]);
	}

	delete [](grid[widthLoop]);
    }

    delete []grid;
}

void _pfdUniqueVertexGrid::addVertex(_pfdUniqueVertex *_vertex)
{
    float x, y, z;
    int wIndex, hIndex, dIndex;

    if (_vertex == NULL)
	return;

    // Determine grid point of vertex.
    x = (_vertex->getVertex().getValue(0) - origin[0]) / size[0];
    y = (_vertex->getVertex().getValue(1) - origin[1]) / size[1];
    z = (_vertex->getVertex().getValue(2) - origin[2]) / size[2];

    wIndex = clamp((int) ((float) width * x), 0, width - 1);
    hIndex = clamp((int) ((float) height * y), 0, height -1);
    dIndex = clamp((int) ((float) depth * z), 0, depth - 1);

    // Add point to list in this grid location
    grid[wIndex][hIndex][dIndex]->addVertex(_vertex);
}

_pfdUniqueVertex* _pfdUniqueVertexGrid::findVertex(_pfdUniqueVertex *_vertex)
{
    float x, y, z;
    int wIndex, hIndex, dIndex;

    if (_vertex == NULL)
	return NULL;

    // Determine grid point of vertex.
    x = (_vertex->getVertex().getValue(0) - origin[0]) / size[0];
    y = (_vertex->getVertex().getValue(1) - origin[1]) / size[1];
    z = (_vertex->getVertex().getValue(2) - origin[2]) / size[2];

    wIndex = clamp((int) ((float) width * x), 0, width - 1);
    hIndex = clamp((int) ((float) height * y), 0, height -1);
    dIndex = clamp((int) ((float) depth * z), 0, depth - 1);

    // Add point to list in this grid location
    return (grid[wIndex][hIndex][dIndex]->findVertex(_vertex));
}

// _pfdIndexedPrimitive ////////////////////

_pfdIndexedPrimitive::_pfdIndexedPrimitive(PrimitiveType _type, _pfdUniqueVertexList *_pool, 
    unsigned int *_indices, unsigned int _length) : vertexPool(_pool)
{
    unsigned int loop, start, end, count;

    // Remove degenerate triangles at beginning and end of strip
    switch (_type)
    {
    case Point:
    case Line:
    case LineStrip:
    
    	start = 0;
	end = _length;
	break;
    
    case Quadrilateral:
    case Triangle:
    case TriangleFan:
    case Polygon:
    	
	start = 0;
	end = _length;

	// Check for degenerate triangles at start of strip
    	while (start < _length - 2)
	{
	    if (_indices[start] == _indices[start + 1]
		|| _indices[start] == _indices[start + 2]
		|| _indices[start + 1] == _indices[start + 2])
		start ++;
	    else
		break;
	}

    	// Remove degenerate triangles at end
	while (end - start > 2)
	{
	    if ((_indices[end - 1] == _indices[end - 2])
		|| (_indices[end - 1] == _indices[end - 3])
		|| (_indices[end - 2] == _indices[end - 3]))
		end --;
	    else
		break;
	}

	// If entire triangle or strip is degenerate, remove
	if (end - start <= 2)
	{
	    length = 0;
	    index = NULL;
	    type = Point;
	    return;
	}

	break;
	
    case TriangleStrip:
    	
	start = 0;
	end = _length;

		// Check for degenerate triangles at start of strip
    	while (start < _length - 2)
	{
	    if (_indices[start] == _indices[start + 1]
		|| _indices[start] == _indices[start + 2]
		|| _indices[start + 1] == _indices[start + 2])
		start ++;
	    else
		break;
	}

	// For tri strips, only eliminate when two degens present.
	// at beginning
	if (start % 2 == 1)
	    start --;

    	// Remove degenerate triangles at end
	while (end - start > 2)
	{
	    if ((_indices[end - 1] == _indices[end - 2])
		|| (_indices[end - 1] == _indices[end - 3])
		|| (_indices[end - 2] == _indices[end - 3]))
		end --;
	    else
		break;
	}

	// If entire triangle or strip is degenerate, remove
	if (end - start <= 2)
	{
	    length = 0;
	    index = NULL;
	    type = Point;
	    return;
	}
    	
    	break;
    }
    
    // Setup index list and compute bounding box
    index = new unsigned int[end - start];
    length = end - start;

    count = 0;

    for (loop = start; loop < end; loop ++)
    {
    	// Add each index and add this primitive to each vertex
	index[count] = _indices[loop];
	_pool->getVertex(index[count])->addPrimitive(this);

	count ++;
    }
    
    type = _type;

    // Compute bounding box
    computeBound();
}

_pfdIndexedPrimitive::_pfdIndexedPrimitive(_pfdIndexedPrimList *_primList)
{
    _pfdIndexedPrimitive *primitive;
    unsigned int primCount, primLength, loop, indexLoop, count;
    ushort flip;
    
    // IMPROVE: only handling tri strip + tri strip merges.
    // Should handle base type + base type merges
    if (_primList->getNumPrimitives() == 0)
    {
    	length = 0;
    	return;
    }
    
    // Initialize some data for the primitive, check for consistency of 
    // primitive types and vertex pool, and compute total length after merging
    type = TriangleStrip;
    vertexPool = NULL;
    length = 0;
    
    primCount = _primList->getNumPrimitives();
    
    for (loop = 0; loop < primCount; loop ++)
    {
    	primitive = _primList->getPrimitive(loop);
	primLength = primitive->getLength();

	if (primitive->getType() != TriangleStrip)
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, "Only supporting "
	    	"tri strip + tri strip merges currently -- skipping.");
	    continue;
	}

	// Also ensure that each is using same vertex pool
	if (vertexPool == NULL)
	vertexPool = primitive->getVertexPool();

	if (vertexPool != primitive->getVertexPool())
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		"Vertex pools are not the same -- cannot merge.");
	    return;
	}

	length += primLength;

	// Account for additional join points based upon location of 
	// strip in list and odd or even length of strip
	if (loop != 0)
	{
	    length += 2;

	    if ((length % 2 == 1) && (primLength % 2 == 0))
	    	length ++;
	}
    }
    
    index = new unsigned int[length];
    
    count = 0;
    
    // Loop through all prims, and merge into single strip
    for (loop = 0; loop < primCount; loop ++)
    {
    	primitive = _primList->getPrimitive(loop);
    	primLength = primitive->getLength();
	
	if (primitive->getType() != TriangleStrip)
	    continue;

	flip = FALSE;

	// If not first, strip add connecting degenerate triangles
	if (loop != 0)
	{
	    // Last 1 or (2 if last prim has odd length) points are 
	    // repeats of last index of previous prim
	    index[count] = index[count - 1];
	    count ++;

	    // If current length was odd (before adding first extra)
	    // may need to add extra degenerate (to keep orientation fixed)
	    if (count % 2 == 0)
	    {
		// If next is also odd length, can flip it instead...
		if (primLength % 2 == 1)
	    	    flip = TRUE;
		else
		{
		    index[count] = index[count - 1];
		    count ++;
		}
	    }

	    // Copy repeat of first index
	    if (flip)
	    	index[count] = primitive->getIndex(primLength - 1);
	    else
	    	index[count] = primitive->getIndex(0);

	    count ++;
	}

	// Now copy primitive index array
	for (indexLoop = 0; indexLoop < primLength; indexLoop ++)
	{
	    if (flip)
	    	index[count] = primitive->getIndex(primLength - indexLoop - 1);
	    else
	    	index[count] = primitive->getIndex(indexLoop);

	    count ++;
	}
    }
    
    if (count != length)
    {
    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
	    "count (%d) != length (%d)", count, length);
    }

    // Compute bounding box
    computeBound();
 }

_pfdIndexedPrimList* _pfdIndexedPrimitive::getUnstrippedPrims() const
{
    _pfdIndexedPrimList *primList;
    unsigned int primCount, indices[3], loop;
    
    // Handle single primitive types
    switch (type)
    {
    case Point:
    case Line:
    case Triangle:
    	primList = new _pfdIndexedPrimList(1);
    	primList->addPrimitive(new _pfdIndexedPrimitive(type, vertexPool, 
	    	index, length));
    	return primList;
    }
    
    primCount = getNumUnstrippedPrims();
    primList = new _pfdIndexedPrimList(primCount);
    
    for (loop = 0; loop < primCount; loop ++)
    {
    	switch (type)
	{
	case LineStrip:

	    indices[0] = index[loop];
	    indices[1] = index[loop + 1];

    	    primList->addPrimitive(new _pfdIndexedPrimitive(Line, vertexPool, 
	    	indices, 2));

	    break;

	case TriangleFan:
	case Quadrilateral:
	case Polygon:

	    indices[0] = index[0];
	    indices[1] = index[loop + 1];
	    indices[2] = index[loop + 2];

	    primList->addPrimitive(new _pfdIndexedPrimitive(Triangle, vertexPool, 
	    	indices, 3));

	    break;

	case TriangleStrip:

	    if (loop % 2 == 0)
	    {
	    	indices[0] = index[loop];
	    	indices[1] = index[loop + 1];
		indices[2] = index[loop + 2];
	    }
	    else
	    {
		indices[0] = index[loop + 1];
		indices[1] = index[loop];
		indices[2] = index[loop + 2];
	    }

	    primList->addPrimitive(new _pfdIndexedPrimitive(Triangle, vertexPool, 
	    	indices, 3));

	    break;
	}
    }
    
    return primList;
}


unsigned int _pfdIndexedPrimitive::getNumUnstrippedPrims() const
{
    switch (type)
    {
    case Point:
    case Line:
    case Triangle:
    	return 1;
    
    case Quadrilateral:
    	return 2;
	
    case TriangleFan:
    case Polygon:
    	return length - 2;
	
    case LineStrip:
    	return length - 1;
    
    case TriangleStrip:
    	return length - 2;
    }
    
    return 0;
}

_pfdIndexedPrimitive::PrimitiveType _pfdIndexedPrimitive::getUnstrippedPrimType() const
{
    switch (type)
    {
    case Point:
    	return Point;
	
    case Line:
    case LineStrip:
    	return Line;
    
    case Triangle:
    case Quadrilateral:
    case Polygon:
    case TriangleFan:
    case TriangleStrip:
    	return Triangle;
    }
    
    return Point;
}

ushort _pfdIndexedPrimitive::isStripped() const
{
    switch (type)
    {
    case Point:
    case Line:
    case Triangle:
    case Quadrilateral:
	return FALSE;

    case LineStrip:
    case TriangleStrip:
    case TriangleFan:
    case Polygon:
	return TRUE;
    }
    
    return FALSE;
}

void _pfdIndexedPrimitive::merge(_pfdIndexedPrimitive *_primitive)
{
    unsigned int *mergeIndex, mergeLength, joinPoints, loop;
    ushort flip;
    
    // IMPROVE: only handling tri strip + tri strip merges.
    // Should handle base type + base type merges
    if (type != TriangleStrip && _primitive->getType() != TriangleStrip)
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Only supporting tri strip + tri strip merges currently.");
    	return;
    }
    
    // Also ensure that each is using same vertex pool
    if (vertexPool != _primitive->getVertexPool())
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Vertex pools are not the same -- cannot merge.");
    	return;
    }
    
    // Compute length after merging
    // Join points is 2 if even, 3 if odd
    // If both are odd length, can use trick to only add 2 join points
    flip = FALSE;
    
    if (length % 2 == 0)
    	joinPoints = 2;
    else if (_primitive->getLength() % 2 == 1)
    {
    	joinPoints = 2;
	flip = TRUE;
    }
    else
    	joinPoints = 3;
	
    mergeLength = length + joinPoints + _primitive->getLength();
    
    // Create new index array
    mergeIndex = new unsigned int[mergeLength];
    
    // First copy old index array
    for (loop = 0; loop < length; loop ++)
    	mergeIndex[loop] = index[loop];
    
    // First 1 or (2 if odd length) points are repeats of last index
    for (loop = length; loop < length + joinPoints - 1; loop ++)
    	mergeIndex[loop] = index[length - 1];
    
    // Next point is repeat of first index of next strip 
    mergeIndex[loop] = _primitive->getIndex(0);
    
    // Finally, copy rest of next primitive into rest of index array.
    for (loop = 0; loop < _primitive->getLength(); loop ++)
    {
	if (flip)
	{
    	    mergeIndex[length + joinPoints + loop] = 
		_primitive->getIndex(_primitive->getLength() - loop - 1);
	}
	else
	{
	    mergeIndex[length + joinPoints + loop] = 
		_primitive->getIndex(loop);
	}
    }
    
    // Now copy new data into internal structures, and blow away old versions.
    delete []index;
    
    index = mergeIndex;
    length = mergeLength;
    
    // Recompute bounding box
    computeBound();
}

_pfdIndexedPrimList* _pfdIndexedPrimitive::breakup(unsigned int _maxLength, 
    float _maxDistance)
{
    _pfdIndexedPrimList* primList;
    PrimitiveType outputType;
    
    pfVec3 startPos, currentPos;
    unsigned int start, loop, end;
    unsigned int *primIndices;
    
    primList = new _pfdIndexedPrimList();
    
    switch (type)
    {
    case Point:
    case Line:
    case Triangle:
    case Quadrilateral:
    	
	// For unstripped prims, just add clone to list
    	primList->addPrimitive(new _pfdIndexedPrimitive(type, vertexPool, 
	    index, length));
	break;
	
    case LineStrip:
    
    	if (_maxLength > 0 && _maxLength < 2)
	    _maxLength = 2;
    	
    	start = 0;
	
	outputType = (_maxLength == 2) ? Line : LineStrip;

	while (start < length - 1)
	{
	    startPos = vertexPool->getVertex(index[start])->getVertex().vector3();

	    for (loop = start + 2; loop < length; loop ++)
	    {
	    	if ((_maxLength > 0) && (loop - start + 1 > _maxLength))
		    break;

		currentPos = vertexPool->getVertex(index[loop])
		    ->getVertex().vector3();
		if ((startPos - currentPos).length() > _maxDistance)
		    break;
	    }

	    if (loop >= length)
	    	loop = length;

	    // Add primitive starting at start and ending before loop.
	    primList->addPrimitive(new _pfdIndexedPrimitive(outputType, 
		vertexPool, &(index[start]), loop - start));

	    start = loop - 1;
	}
    
    	break;
	
    case TriangleFan:
    case Polygon:
    
    	if (_maxLength > 0 && _maxLength < 3)
	    _maxLength = 3;
	
	primIndices = new unsigned int[length];

	start = 1;
	startPos = vertexPool->getVertex(index[start])->getVertex().vector3();

	outputType = (_maxLength == 3) ? Triangle : type;

	while (start < length - 1)
	{
	    // Skip two - this ensures that we add at least one triangle
	    for (loop = start + 2; loop < length; loop ++)
	    {
	    	if ((_maxLength > 0) && (loop - start + 2 > _maxLength))
		    break;

		currentPos = vertexPool->getVertex(index[loop - 1])
		    ->getVertex().vector3();
		if ((startPos - currentPos).length() > _maxDistance)
		    break;
	    }

	    end = loop;

	    primIndices[0] = index[0];
	    for (loop = start; loop < end; loop ++)
	    	primIndices[loop - start + 1] = index[loop];

	    primList->addPrimitive(new _pfdIndexedPrimitive(outputType, vertexPool, 
	    	primIndices, end - start + 1));

	    start = end - 1;
	}

	delete []primIndices;

	break;
	
    case TriangleStrip:
    
    	if (_maxLength > 0 && _maxLength < 3)
	    _maxLength = 3;

	primIndices = new unsigned int[length];

    	start = 0;
	outputType = (_maxLength == 3) ? Triangle : type;

	while (start < length - 2)
	{
	    startPos = vertexPool->getVertex(index[start])
	    	->getVertex().vector3();

	    // Start at + 3 to ensure adding at least one triangle
	    for (loop = start + 3; loop < length; loop ++)
	    {
	    	if ((_maxLength > 0) && (loop - start + 1 > _maxLength))
		    break;

		// Check both of the next two positions for staying close
		currentPos = vertexPool->getVertex(index[loop])
		    ->getVertex().vector3();
		if ((startPos - currentPos).length() > _maxDistance)
		    break;
	    }

	    end = loop;

	    if (start % 2 == 0)
	    {
	    	for (loop = start; loop < end; loop ++)
	    	    primIndices[loop - start] = index[loop];
	    }
	    else
	    {
	    	if ((end - start) % 2 == 0)
		    end --;

	    	for (loop = start; loop < end; loop ++)
		    primIndices[end - loop - 1] = index[loop];
	    }

	    // Add primitive starting at start and ending before loop.
	    primList->addPrimitive(new _pfdIndexedPrimitive(type, vertexPool, 
	    	    primIndices, end - start));

	    start = end - 2;
	}

	delete []primIndices;
    
    	break;
    }
    
    return primList;
}

void _pfdIndexedPrimitive::updatePrimitiveType()
{
    unsigned int temp;
    
    // Check that strip is really a strip - if not, update type 
    // to nonstripped version
    switch (type)
    {
    case Point:
    case Line:
    case Triangle:
    case Quadrilateral:
    	// No conversion possible. 
	break;
    
    case LineStrip:
    	type = (length == 2) ? Line : LineStrip;
    	break;
	
    case TriangleStrip:
	
    	if (length == 3)
	    type = Triangle;
	else if (length == 4)
	{
	    // To convert tristrip to quad, need to reverse index 2 and 3
	    // (this corrects orientation flip)
	    temp = index[2];
	    index[2] = index[1];
	    index[1] = index[0];
	    index[0] = temp;
	    type = Quadrilateral;
	}
		
	break;
    
    case TriangleFan:
    case Polygon:
	
    	if (length == 3)
	    type = Triangle;
	else if (length == 4)
	    type = Quadrilateral;
	break;
    }
}

ushort _pfdIndexedPrimitive::equals(_pfdIndexedPrimitive *_prim) const
{
    unsigned int loop;

    // Check that type is equal
    if (type != _prim->getType())
	return FALSE;

    // Check that all vertices are equal
    if (this->length != _prim->getLength())
	return FALSE;

    for (loop = 0; loop < length; loop ++)
    {
	if (this->getIndex(loop) != _prim->getIndex(loop))
	    return FALSE;
    }
    
    return TRUE;
}

float _pfdIndexedPrimitive::computeCacheReuse(_pfdVertexCache *_cache)
{
    unsigned int loop, distance;
    int position;
    float score;
    
    score = 0.0f;
    
    // If cacheLength is unknown, look at whole cache, 
    // with score decreasing per length
    if (_cache->getLength() == 0)
    {
    	for (loop = 0; loop < length; loop ++)
	{
	    position = _cache->cachePosition(index[loop]);

	    if (position >= 0)
	    {
	        // distance includes two degenerates
	    	distance = (unsigned int) position + loop + 1;
	    	score += (1.0f / (float) distance);
	    }

	    _cache->updateCache(index[loop], FALSE);
    	}
    }
    else
    {
    	for (loop = 0; loop < length; loop ++)
	{
	    if (_cache->inCache(index[loop]))
	    	score += 1.0f;

	    // Add to cache, but if new to cache mark false
	    // This prevents accumulating points from self caching
	    _cache->updateCache(index[loop], FALSE);
	}
    }
    
    return score;
}

ushort _pfdIndexedPrimitive::isStripped(PrimitiveType _type)
{
    switch (_type)
    {
    case Point:
    case Line:
    case Triangle:
    case Quadrilateral:
	return FALSE;

    case LineStrip:
    case TriangleStrip:
    case TriangleFan:
    case Polygon:
	return TRUE;
    }
    
    return FALSE;
}

_pfdIndexedPrimitive::PrimitiveType _pfdIndexedPrimitive::convertPrimType(int _primType)
{
    switch (_primType)
    {
    case PFGS_POINTS:
    	return Point;
    case PFGS_LINES:
    	return Line;
    case PFGS_LINESTRIPS:
    case PFGS_FLAT_LINESTRIPS:
	return LineStrip;
    case PFGS_TRIS:
    	return Triangle;
    case PFGS_QUADS:
    	return Quadrilateral;
    case PFGS_TRISTRIPS:
    case PFGS_FLAT_TRISTRIPS:
	return TriangleStrip;
    case PFGS_TRIFANS:
    case PFGS_FLAT_TRIFANS:
	return TriangleFan;
    case PFGS_POLYS:
    	return Polygon;
    default:
	return Point;
    }
}

// _pfdIndexedPrimList ////////////////

_pfdIndexedPrimList::_pfdIndexedPrimList()
{
    size = 10;
    primitives = 0;

    primitive = new _pfdIndexedPrimitive*[size];
}

_pfdIndexedPrimList::_pfdIndexedPrimList(unsigned int _size)
{
    size = _size;
    primitives = 0;
    
    primitive = new _pfdIndexedPrimitive*[size];
}

void _pfdIndexedPrimList::addPrimitive(_pfdIndexedPrimitive *_prim)
{
    _pfdIndexedPrimitive **newPrimitive;
    unsigned int loop;
    
    if (_prim == NULL || _prim->getLength() == 0)
    	return;

    if (primitives >= size)
    {
	size *= 2;
	newPrimitive = new _pfdIndexedPrimitive*[size];

	for (loop = 0; loop < primitives; loop ++)
	    newPrimitive[loop] = primitive[loop];

	delete []primitive;

	primitive = newPrimitive;
    }

    primitive[primitives] = _prim;
    primitives ++;
}

_pfdIndexedPrimitive* _pfdIndexedPrimList::findPrimitive(
	_pfdIndexedPrimitive *_prim) const
{
    unsigned int loop;

    for (loop = 0; loop < primitives; loop ++)
    {
	if (_prim == primitive[loop] || _prim->equals(primitive[loop]))
	    return primitive[loop];
    }

    return NULL;
}

void _pfdIndexedPrimList::reorderPrimitives(
    _pfdIndexedPrimList::ReorderMode mode, unsigned int cacheLength)
{
    // IMPROVE: add mode to sort odd / even, then do cache reuse
    switch (mode)
    {
    case CacheReuse:
    	reorderPrims_cacheReuse(cacheLength);
    	break;
    case ReduceDegenerates:
    	reorderPrims_reduceDegens();
	break;
    }
}

void _pfdIndexedPrimList::reorderPrims_cacheReuse(unsigned int _cacheLength)
{
    _pfdIndexedPrimGrid *newGrid, *oldGrid;
    _pfdIndexedPrimitive **list, *previous, *current, *bestPrim;
    _pfdUniqueVertexList *vertexPool;
    _pfdUniqueVertex *vertex;
    _pfdVertexCache *cache;
    
    pfBox bound;
    
    char timeString[PF_MAXSTRING];
    double startTime;
    float origScore, totalScore, maxScore, score;
    unsigned int index, count, lastUnused, vertexLoop, primLoop, loop;
    int resolution;
    
    if (primitives == 0)
    	return;
	
    startTime = pfGetTime();
    
    // Grab the vertex pool.
    vertexPool = primitive[0]->getVertexPool();
    
    cache = new _pfdVertexCache(_cacheLength);
    
    // Iterate through list, trying to compute better order of 
    // merging strips to improve cache reuse and locality
    // Create grids for finding primitives in new and old lists
    bound.makeEmpty();
    
    for (loop = 0; loop < primitives; loop ++)
    	bound.extendBy(primitive[loop]->getLocation());
    
    // Set a resolution based upon number of primitives in list
    resolution = (int) cbrt((double) primitives) / 2;
    if (resolution < 5)
    	resolution = 5;
    
    newGrid = new _pfdIndexedPrimGrid(resolution, resolution, resolution);
    newGrid->setOrigin(bound.min),
    newGrid->setSize(bound.max - bound.min);
    
    // Create old grid and fill with primitives from list
    // Also compute original cache score.
    oldGrid = new _pfdIndexedPrimGrid(resolution, resolution, resolution);
    oldGrid->setOrigin(bound.min),
    oldGrid->setSize(bound.max - bound.min);
    
    previous = primitive[0];
    origScore = 0.0f;
    
    cache->reset();
    
    for (loop = 1; loop < primitives; loop ++)
    {
    	current = primitive[loop];
		
    	// Update cache to add previous primitive indices
    	for (vertexLoop = 0; vertexLoop < previous->getLength(); vertexLoop ++)
	    cache->updateCache(previous->getIndex(vertexLoop));

	// Increase score
	cache->storeCache();
	origScore += current->computeCacheReuse(cache);
	cache->restoreCache();

	// Add to grid
	previous = current;
    	oldGrid->addPrimitive(current);
    }
    
    list = new _pfdIndexedPrimitive*[size];
    
    // Reset cache values    
    cache->reset();
    
    // Choose a random strip to add to list first.
    // IMPROVE: choosing first prim and prims when none had positive 
    // score should be done differently.
    index = random() % primitives;
    
    // Add to list and grid (used for finding prims later)
    list[0] = primitive[index];
    newGrid->addPrimitive(list[0]);
    
    previous = list[0];
    count = 1;
    totalScore = 0.0f;
	
    lastUnused = 0;
    
    while (count < primitives)
    {
    	// Find best primitive to put next
	maxScore = 0.0f;
	bestPrim = NULL;

	// Update cache to add previous primitive indices
    	for (vertexLoop = 0; vertexLoop < previous->getLength(); vertexLoop ++)
	    cache->updateCache(previous->getIndex(vertexLoop));

	// Check all primitives with at least one vertex in cache 
	// for greatest positive score.
	for (vertexLoop = 0; vertexLoop < cache->getSize(); vertexLoop ++)
	{
	    // IMPROVE - should only check a primitive once each iteration...
	    if (cache->getMark(vertexLoop))
	    	vertex = vertexPool->getVertex(cache->getVertex(vertexLoop));
	    else
	    	continue;

	    for (primLoop = 0; primLoop < vertex->getNumPrimitives(); primLoop ++)
	    {
		current = vertex->getPrimitive(primLoop);

		// Only score those in old list and not in new list...
		// Check if this is already in the list...
		if (newGrid->findPrimitive(current) != NULL)
	    	    continue;

		// Check if this is also in the current strip
		if (oldGrid->findPrimitive(current) == NULL)
	    	    continue;

		cache->storeCache();
		score = current->computeCacheReuse(cache);
		cache->restoreCache();

		// Improve: if scores are equal, what should be tiebreaker?
		if (score > maxScore)
		{
	    	    bestPrim = current;
	    	    maxScore = score;
		}
	    }
	}

	// Use primitive found with highest positive score next, if any
	// If no primitives found with positive score, 
	// select an unused one at random.
	if (bestPrim == NULL)
	{
	    // Grab all unused primitives.
	    for (loop = lastUnused; loop < primitives; loop ++)
	    {
		if (newGrid->findPrimitive(primitive[loop]) == NULL)
		{
		    // IMPROVE -- should compare prim with other available prims, 
		    // grab one which will have bad reuse after others...
		    // for now, just grabbing first not in list already.
		    bestPrim = primitive[loop];
		    lastUnused = loop;
		    break;
		}
	    }

	    if (bestPrim == NULL)
	    {
		pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Only reordered %d / %d primitives - others were duplicates?", 
		    count, primitives);
		break;
	    }
	}
	else
	    totalScore += maxScore;

	// Add found primitive to list
	list[count] = bestPrim;
	newGrid->addPrimitive(bestPrim);

	previous = bestPrim;

	count ++;
    }
    
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"Reorder Prims: Cache Reuse -------------------");
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"  - Input Geometry: ==========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"    - Cache Reuse:     %g", origScore);
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"  - Output Geometry: =========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"    - Cache Reuse:     %g", totalScore);
	
    timeToString(pfGetTime() - startTime, timeString);
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"  - Time:              %s", timeString);
    
    // Cleanup memory allocations
    delete newGrid;
    delete oldGrid;
    delete cache;
    
    // Check scores if new score > old score, use new lists.
    if (totalScore > origScore)
    {
    	// Replace old list with new updated list.
    	delete primitive;
	
	// Need to update array and count (may have removed duplicates)
    	primitive = list;
	primitives = count;
    }
    else
    {
    	// Ack, it was all for nought.
	pfNotify(PFNFY_INFO, PFNFY_PRINT, 
	    "Previous ordering was better.  Not reordering.");
    	delete list;
    }
}

void _pfdIndexedPrimList::reorderPrims_reduceDegens()
{
    _pfdIndexedPrimitive **list;
    unsigned int loop, count;
    
    // Put all evens into list first, and then add all odds.
    list = new _pfdIndexedPrimitive*[size];
    
    // Add even length strips first.
    count = 0;
    
    for (loop = 0; loop < primitives; loop ++)
    {
    	if (primitive[loop]->getLength() % 2 == 0)
	{
	    list[count] = primitive[loop];
    	    count ++;
	}
    }
    
    // Now add odd length strips
    for (loop = 0; loop < primitives; loop ++)
    {
    	if (primitive[loop]->getLength() % 2 == 1)
	{
	    list[count] = primitive[loop];
    	   count ++;
	}
    }
    
    if (count != primitives)
    {
    	// IMPROVE - should tweak this notify...
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "reorderPrims_reduceDegens() -- "
	    "count ( %d ) != primitives_ ( %d )\n", count, primitives);
    }
    
    delete primitive;
    primitive = list;
}

// _pfdIndexedPrimGridIter /////////////////

_pfdIndexedPrimGridIter::_pfdIndexedPrimGridIter(const _pfdIndexedPrimGrid *_grid)
{
    grid = _grid;
    this->reset();
}

void _pfdIndexedPrimGridIter::reset()
{
    cPrim = -1;
    
    cWidth = 0;
    widthDir = 1;
    
    cHeight = 0;
    heightDir = 1;
    
    cDepth = 0;
    depthDir = 1;
}

ushort _pfdIndexedPrimGridIter::next()
{
    // IMPROVE: order of iterating through primitives doesn't provide 
    // great ordering right now
    if (grid->getTotalPrimitives() > 0)
    {
    	// Move to next primitive.
    	cPrim ++;
	
	// Check if we need to move to new voxel
	// To avoid too much nesting, break if no other increments needed
	if (cPrim < grid->getNumPrimitives(cWidth, cHeight, cDepth))
	    return TRUE;

    	// If we're here, must be no more primitives in current voxel
	cPrim = 0;

	// Now move to next location with at least one primitive
	do
	{
    	    cDepth += depthDir;

	    if (cDepth < 0 || cDepth >= grid->getDepth())
	    {
	    	// Keep in grid, and switch direction
		cDepth = (cDepth < 0) ? 0 : grid->getDepth() - 1;
		depthDir *= -1;

		cHeight += heightDir;

		if (cHeight < 0 || cHeight >= grid->getHeight())
		{
		    // Keep in grid and switch direction
		    cHeight = (cHeight < 0) ? 0 : grid->getHeight() - 1;
		    heightDir *= -1;

		    cWidth += widthDir;

		if (cWidth >= grid->getWidth())
		{
		    // If we're done with all width elements, done with grid.
		    return FALSE;
		}
	    }
	}

    // This check makes sure that we have primitives in the current 
    // voxel.  If not, keep going until through grid or found a prim.
	} while (grid->getNumPrimitives(cWidth, cHeight, cDepth) == 0);

	return TRUE;
    }
    
    return FALSE;
}
    
_pfdIndexedPrimitive* _pfdIndexedPrimGridIter::getPrimitive() const
{
    return grid->getPrimitive(cWidth, cHeight, cDepth, (unsigned int) cPrim);
}

// _pfdIndexedPrimGrid ////////////////

_pfdIndexedPrimGrid::_pfdIndexedPrimGrid(unsigned int _width, 
    unsigned int _height, unsigned int _depth) : width(_width), 
    height(_height), depth(_depth), origin(pfVec3(0.0f, 0.0f, 0.0f)), 
    size(pfVec3(1.0f, 1.0f, 1.0f))
{
    unsigned int widthLoop, heightLoop, depthLoop;

    grid = new _pfdIndexedPrimList***[_width];

    for (widthLoop = 0; widthLoop < _width; widthLoop ++)
    {
	grid[widthLoop] = new _pfdIndexedPrimList**[_height];

	for (heightLoop = 0; heightLoop < _height; heightLoop ++)
	{
	    grid[widthLoop][heightLoop] = new _pfdIndexedPrimList*[_depth];

	    for (depthLoop = 0; depthLoop < _depth; depthLoop ++)
	    {
	    	grid[widthLoop][heightLoop][depthLoop] = 
		    new _pfdIndexedPrimList();
	    }
	}
    }
    
    totalPrimitives = 0;
}

_pfdIndexedPrimGrid::~_pfdIndexedPrimGrid()
{
    unsigned int widthLoop, heightLoop, depthLoop;

    for (widthLoop = 0; widthLoop < width; widthLoop ++)
    {
	for (heightLoop = 0; heightLoop < height; heightLoop ++)
	{
	    for (depthLoop = 0; depthLoop < depth; depthLoop ++)
	    	delete (grid[widthLoop][heightLoop][depthLoop]);

	    delete [](grid[widthLoop][heightLoop]);
	}

	delete [](grid[widthLoop]);
    }

    delete []grid;
}

void _pfdIndexedPrimGrid::addPrimitive(_pfdIndexedPrimitive *_prim)
{
    pfVec3 location;
    float x, y, z;
    int wIndex, hIndex, dIndex;

    if (_prim == NULL || _prim->getLength() == 0)
	return;

    // Determine grid point of vertex.
    location = _prim->getLocation();
    x = (location[0] - origin[0]) / size[0];
    y = (location[1] - origin[1]) / size[1];
    z = (location[2] - origin[2]) / size[2];

    wIndex = clamp((int) ((float) width * x), 0, width - 1);
    hIndex = clamp((int) ((float) height * y), 0, height -1);
    dIndex = clamp((int) ((float) depth * z), 0, depth - 1);

    // Add point to list in this grid location
    grid[wIndex][hIndex][dIndex]->addPrimitive(_prim);
    totalPrimitives ++;
}

_pfdIndexedPrimitive* _pfdIndexedPrimGrid::findPrimitive(
    _pfdIndexedPrimitive *_prim) const
{
    pfVec3 location;
    float x, y, z;
    int wIndex, hIndex, dIndex;

    if (_prim == NULL)
	return NULL;

    // Determine grid point of vertex.
    location = _prim->getLocation();
    x = (location[0] - origin[0]) / size[0];
    y = (location[1] - origin[1]) / size[1];
    z = (location[2] - origin[2]) / size[2];

    wIndex = clamp((int) ((float) width * x), 0, width - 1);
    hIndex = clamp((int) ((float) height * y), 0, height -1);
    dIndex = clamp((int) ((float) depth * z), 0, depth - 1);

    // Add point to list in this grid location
    return (grid[wIndex][hIndex][dIndex]->findPrimitive(_prim));
}

// _pfdUniqueVertexGeometry ////////////////

_pfdUniqueVertexGeometry::_pfdUniqueVertexGeometry(pfGeoSet *_geoSet)
    : makeIndexed(TRUE), parent(NULL)
{
    unsigned int loop;

    // Initialize geometry information
    vertexPool = NULL;
    vertexGrid = NULL;

    primPool = NULL;
    primGrid = NULL;

    // Initialize bindings
    nBind = PFGS_OFF;
    cBind = PFGS_OFF;

    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	tcBind[loop] = PFGS_OFF;
    
    // Initialize attributes
    attributeType = NULL;
    numAttributeTypes = 0;

    geoState = NULL;
    pointSize = 1.0f;
    lineWidth = 1.0f;

    constructGeometry(_geoSet);
}

_pfdUniqueVertexGeometry::_pfdUniqueVertexGeometry(_pfdIndexedPrimList *_primList, 
    const _pfdUniqueVertexGeometry *_parent) : parent(_parent)
{
    _pfdVertexAttrType *attrType;
    pfBox bound;
    unsigned int primCount, loop;

    // Copy bindings and attribute information from parent
    nBind = _parent->getNormalBind();
    cBind = _parent->getColorBind();

    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	tcBind[loop] = _parent->getTexCoordBind(loop);
    
    // Copy attributes
    numAttributeTypes = _parent->getNumAttributeTypes();
    attributeType = new _pfdVertexAttrType*[numAttributeTypes];
    
    for (loop = 0; loop < numAttributeTypes; loop ++)
    {
    	attrType = _parent->getAttributeType(loop);
	
    	attributeType[loop] = new _pfdVertexAttrType(attrType->getName(),
	    attrType->getType(), attrType->getInstance(), attrType->getSize());
    }
    
    // Initialize flags and information to parent's values
    makeIndexed = _parent->getIndexMode();
    
    geoState = _parent->getGeoState();
    pointSize = _parent->getPointSize();
    lineWidth = _parent->getLineWidth();
    
    // Initialize geometry information
    primCount = _primList->getNumPrimitives();
    
    // Save time and space by not regenerating vertex pool and grid.
    vertexPool = _parent->getVertexPool();
    vertexGrid = _parent->getVertexGrid();

    // Determine bounding box for indexed primitive
    bound.makeEmpty();
    
    for (loop = 0; loop < primCount; loop ++)
    	bound.extendBy(_primList->getPrimitive(loop)->getLocation());

    // Generate primitive grid and add all primitives
    primGrid = new _pfdIndexedPrimGrid(10, 10, 10);
    primGrid->setOrigin(bound.min);
    primGrid->setSize(bound.max - bound.min);
    
    for (loop = 0; loop < primCount; loop ++)
    	addPrimitive(_primList->getPrimitive(loop));
    
    primPool = NULL;
}

_pfdUniqueVertexGeometry::_pfdUniqueVertexGeometry(
    _pfdUniqueVertexGeometryList *_list)
{
    _pfdUniqueVertexGeometry *geometry;

    pfBox bound, box;
    unsigned int loop, totalVerts, resolution;

    // Initialize geometry information
    if (_list->getNumGeometries() == 0)
    	return;
    
    totalVerts = 0;
    bound = pfBox();
    
    for (loop = 0; loop < _list->getNumGeometries(); loop ++)
    {
    	geometry = _list->getGeometry(loop);
	
    	totalVerts += geometry->getVertexPool()->getNumVertices();
	
	box.min = geometry->getVertexGrid()->getOrigin();
	box.max = bound.min + (geometry->getVertexGrid()->getSize());
	
	bound.extendBy(&box);
    }
    
    resolution = (int) (cbrt((float) totalVerts));
    
    vertexPool = new _pfdUniqueVertexList();
    
    vertexGrid = new _pfdUniqueVertexGrid(resolution, resolution, resolution);
    vertexGrid->setOrigin(bound.min);
    vertexGrid->setSize(bound.max - bound.min);

    primPool = NULL;
    
    primGrid = new _pfdIndexedPrimGrid(10, 10, 10);
    primGrid->setOrigin(bound.min);
    primGrid->setSize(bound.max - bound.min);

    // Initialize bindings and attributes based upon first geometry in list    
    geometry = _list->getGeometry(0);
    
    nBind = geometry->getNormalBind();
    cBind = geometry->getColorBind();

    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	tcBind[loop] = geometry->getTexCoordBind(loop);
    
    numAttributeTypes = geometry->getNumAttributeTypes();
    attributeType = new _pfdVertexAttrType*[numAttributeTypes];
    
    for (loop = 0; loop < numAttributeTypes; loop ++)
    	attributeType[loop] = geometry->getAttributeType(loop)->clone();
    
    // Add all geometries from list into this geometry
    for (loop = 0; loop < _list->getNumGeometries(); loop ++)
    	addGeom_UVGeometry(_list->getGeometry(loop));
	
    // Set state information.
    geoState = geometry->getGeoState();
    pointSize = geometry->getPointSize();
    lineWidth = geometry->getLineWidth();
}

ushort _pfdUniqueVertexGeometry::compareGeometry(pfGeoSet *_geoSet)
{
    _pfdVertexAttrType *attrType;
    unsigned int attrLoop, numAttrs;
    ushort comparison;
    
    if (_geoSet == NULL)
	return FALSE;
    
    // Check that geoState is the same
    if ((geoState == NULL && _geoSet->getGState() != NULL) ||
    	(geoState != NULL && _geoSet->getGState() == NULL))
    	return FALSE;
    
    if ((geoState != NULL) && (geoState->compare(_geoSet->getGState()) != 0))
    	return FALSE;
    
    if (pointSize != _geoSet->getPntSize() 
    	|| lineWidth != _geoSet->getLineWidth())
    	return FALSE;
    
    // Check for equal numbers of arrays.
    if (_geoSet->isOfType(pfGeoArray::getClassType()))
	numAttrs = getNumAttrs_GeoArray((pfGeoArray*) _geoSet);
    else
    	numAttrs = getNumAttrs_GeoSet(_geoSet);
    
    if (numAttrs != numAttributeTypes)
    	return FALSE;
    
    for (attrLoop = 0; attrLoop < numAttributeTypes; attrLoop ++)
    {
    	if (_geoSet->isOfType(pfGeoArray::getClassType()))
	{
	    attrType = getAttrType_GeoArray((pfGeoArray*) _geoSet, 
	    	attrLoop);
	}
	else
	    attrType = getAttrType_GeoSet(_geoSet, attrLoop);

	comparison = attributeType[attrLoop]->equals(attrType);

	delete attrType;

	if (comparison == FALSE)
	    return FALSE;
    }
    
    return TRUE;
}

ushort _pfdUniqueVertexGeometry::addGeometry(pfGeoSet *_geoSet)
{
    _pfdIndexedPrimGrid *newPrimGrid;
    _pfdIndexedPrimGridIter *iterator;
    
    pfBox bound, box;
    unsigned int numVerts, loop;
    int resolution;
    
    // Add this geometry, but only if bindings match up
    if (compareGeometry(_geoSet) == FALSE)
    	return FALSE;
    
    bound.min = vertexGrid->getOrigin();
    bound.max = bound.min + (vertexGrid->getSize());
    
    _geoSet->getBound(&box);
    bound.extendBy(&box);
    
    _geoSet->query(PFQGSET_NUM_VERTS, &numVerts);
    numVerts += vertexPool->getNumVertices();
    
    resolution = (int) cbrt((double) numVerts);
    
    // Rebuild vertex grid with new size and resolution 
    delete vertexGrid;
    vertexGrid = new _pfdUniqueVertexGrid(resolution, resolution, resolution);
    vertexGrid->setOrigin(bound.min);
    vertexGrid->setSize(bound.max);
        
    for (loop = 0; loop < vertexPool->getNumVertices(); loop ++)
    	vertexGrid->addVertex(vertexPool->getVertex(loop));
    
    // Rebuild primitive grid with new size and resolution
    newPrimGrid = new _pfdIndexedPrimGrid(10, 10, 10);
    newPrimGrid->setOrigin(bound.min);
    newPrimGrid->setSize(bound.max);
    
    iterator = primGrid->getIterator();
    
    while (iterator->next())
    	newPrimGrid->addPrimitive(iterator->getPrimitive());
    
    delete iterator;
    delete primGrid;
    primGrid = newPrimGrid;
    
    // Now call relevant geometry adder
    if (_geoSet->isOfType(pfGeoArray::getClassType()))
    	addGeom_GeoArray((pfGeoArray*) _geoSet);
    else
    	addGeom_GeoSet(_geoSet);
    
    return TRUE;
}

void _pfdUniqueVertexGeometry::unstrip()
{
    _pfdIndexedPrimGrid *unstrippedGrid;
    _pfdIndexedPrimGridIter *iterator;
    _pfdIndexedPrimList *primList;
    _pfdIndexedPrimitive *primitive;
    _pfdIndexedPrimitive::PrimitiveType basePrimType;
    
    unsigned int numPoints, numLines, numTris;
    unsigned int loop;
    
    // Create a new grid, and for each indexed primitive in old grid, 
    // add triangles (or lines, or points) in new grid for it.
    if (primGrid == NULL)
    	return;
    
    // Count number of points, lines, and tris in geometry
    iterator = primGrid->getIterator();
    
    numPoints = 0;
    numLines = 0;
    numTris = 0;
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	basePrimType = primitive->getUnstrippedPrimType();

	switch (basePrimType)
	{
	case _pfdIndexedPrimitive::Point:
	    numPoints += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Line:
	    numLines += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Triangle:
	    numTris += primitive->getNumUnstrippedPrims();
	    break;
	}
    }
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, "Building unstripped geometry...");
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"  - Input Geometry: ==========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitives:      %d", 
    	primGrid->getTotalPrimitives());
	
    if (numPoints > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Points:          %d", 
    	    numPoints);
    }
    
    if (numLines > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Lines:           %d", 
    	    numLines);
    }
    
    if (numTris > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Triangles:       %d", 
    	    numTris);
    }
    
    unstrippedGrid = new _pfdIndexedPrimGrid(primGrid->getWidth(), 
    	primGrid->getHeight(), primGrid->getDepth());
    unstrippedGrid->setOrigin(primGrid->getOrigin());
    unstrippedGrid->setSize(primGrid->getSize());
    
    iterator->reset();
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	
	primList = primitive->getUnstrippedPrims();

	for (loop = 0; loop < primList->getNumPrimitives(); loop ++)
	    unstrippedGrid->addPrimitive(primList->getPrimitive(loop));

	delete primList;
	delete primitive;
    }
    
    // Recount number of primitives and triangles
    delete iterator;
    iterator = unstrippedGrid->getIterator();
    
    numPoints = 0;
    numLines = 0;
    numTris = 0;
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	basePrimType = primitive->getUnstrippedPrimType();

	switch (basePrimType)
	{
	case _pfdIndexedPrimitive::Point:
	    numPoints += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Line:
	    numLines += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Triangle:
	    numTris += primitive->getNumUnstrippedPrims();
	    break;
	}
    }
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, "Building unstripped geometry...");
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"  - Output Geometry: =========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitives:      %d", 
    	unstrippedGrid->getTotalPrimitives());
	
    if (numPoints > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Points:          %d", 
    	    numPoints);
    }
    
    if (numLines > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Lines:           %d", 
    	    numLines);
    }
    
    if (numTris > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Triangles:       %d", 
    	    numTris);
    }
    
    // Now get rid of old primitive grid and replace with new one
    delete iterator;
    delete primGrid;
    primGrid = unstrippedGrid;
}

// This function takes primitives in geometry and strips them.
// IMPROVE: Currently uses builder's limited stripping
// Should improve the builder's internal stripping
void _pfdUniqueVertexGeometry::strip()
{
    _pfdIndexedPrimGridIter *iterator;
    _pfdIndexedPrimList *primList;
    _pfdIndexedPrimitive *primitive, *unstrippedPrim;
    _pfdIndexedPrimitive::PrimitiveType basePrimType;
    _pfdUniqueVertex *vertex;
    
    pfdGeoBuilder *builder;
    pfdGeom *geom;

    const pfList *geoSetList;
    pfList *setList;
    pfGeoSet *strippedSet;
    
    char primName[PF_MAXSTRING], timeString[PF_MAXSTRING];
    double startTime;
    unsigned int numPrims, numPoints, numLines, numTris, numVerts;
    unsigned int primLoop, vertexLoop, textureLoop, loop, count;
    int primType;
    
    startTime = pfGetTime();

    // Grab some basic data about geometry and iterator
    numPrims = primGrid->getTotalPrimitives();
    iterator = primGrid->getIterator();
    
    // Count number of points, lines, and tris in geometry
    numPoints = 0;
    numLines = 0;
    numTris = 0;
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	basePrimType = primitive->getUnstrippedPrimType();

	switch (basePrimType)
	{
	case _pfdIndexedPrimitive::Point:
	    numPoints += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Line:
	    numLines += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Triangle:
	    numTris += primitive->getNumUnstrippedPrims();
	    break;
	}
    }
    
    // Create new builder
    builder = pfdNewGeoBldr();
    pfdGeoBldrMode(builder, PFDGBLDR_AUTO_ORIENT, PFDGBLDR_ORIENT_PRESERVE);
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"Building stripped geometry -------------------");
    
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"  - Input Geometry: ==========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitives:      %d", 
    	numPrims);
	
    if (numPoints > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Points:          %d", 
    	    numPoints);
    }
    
    if (numLines > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Lines:           %d", 
    	    numLines);
    }
    
    if (numTris > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Triangles:       %d", 
    	    numTris);
    }

    // Generate a geom object per each primitive.
    // Now generate triangle strips based upon primitives in geo set.
    iterator->reset();
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	
	// Grab list of unstripped prims
	primList = primitive->getUnstrippedPrims();

	// Generate new geom object
	numVerts = 0;
	for (primLoop = 0; primLoop < primList->getNumPrimitives(); primLoop ++)
	    numVerts += primList->getPrimitive(primLoop)->getLength();

	geom = pfdNewGeom(numVerts);
	geom->primtype = primList->getPrimitive(0)->getType();
	geom->numVerts = numVerts;

	geom->nbind = nBind;
	geom->cbind = cBind;

	for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; textureLoop ++)
    	    geom->tbind[textureLoop] = tcBind[textureLoop];

	// Add each unstripped prim to geom
	count = 0;
	for (primLoop = 0; primLoop < primList->getNumPrimitives(); primLoop ++)
	{
	    unstrippedPrim = primList->getPrimitive(primLoop);

	    for (vertexLoop = 0; vertexLoop < unstrippedPrim->getLength(); 
	    	    vertexLoop ++)
	    {
		vertex = unstrippedPrim->getVertex(vertexLoop);

		geom->coords[count].copy(vertex->getVertex().vector3());

		if (geom->nbind != PFGS_OFF)
		    geom->norms[count].copy(vertex->getNormal().vector3());

		if (geom->cbind != PFGS_OFF)
		    geom->colors[count].copy(vertex->getColor().vector4());

		for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; 
		    textureLoop ++)
		{
		    if (geom->tbind[textureLoop] != PFGS_OFF)
		    {
		    	geom->texCoords[textureLoop][count].copy(
		    	    vertex->getTexCoord(textureLoop).vector2());
		    }
		}

		count ++;
	    }
	}

	// Add geometry to the builder
	pfdAddGeom(builder, geom, primList->getNumPrimitives());

	// Clear out old geometry and primitive information
	for (primLoop = 0; primLoop < primList->getNumPrimitives(); primLoop ++)
	delete (primList->getPrimitive(primLoop));

	delete primList;
	pfdDelGeom(geom);
    }
    
    delete iterator;

    geoSetList = pfdBuildGSets(builder);
    setList = new pfList(sizeof(pfGeoSet*), geoSetList->getNum());

    if (geoSetList->getNum() > 0)
    {
	for (loop = 0; loop < geoSetList->getNum(); loop ++)
	{
    	    strippedSet = (pfGeoSet*) geoSetList->get(loop);	    	    
	    setList->add(strippedSet);
	}
    }
    else
    {	
    	pfNotify(PFNFY_FATAL, PFNFY_PRINT, 
	    "pfdGeoBuilder failed, program exiting.\n");
    	return;
    }

    pfdDelGeoBldr(builder);
    //pfDelete(geoSetList);
    
    // Reconstruct internal geometry with geo sets.
    this->constructGeometry(setList);
    
    // Clean up extra memory grabbed
    for (loop = 0; loop < setList->getNum(); loop ++)
    {
    	strippedSet = (pfGeoSet*) setList->get(loop);
    	pfDelete(strippedSet);
    }
    
    pfDelete(setList);
    
    // Compute and print out statistics of output geometry
    iterator = primGrid->getIterator();
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"  - Output Geometry: =========================");
    
    for (primType = 0; primType < (int) (_pfdIndexedPrimitive::TotalPrimTypes); 
    	primType ++)
    {
    	// For each prim type, count how many of the primitive and each 
		// unstripped primitive type there are
    	iterator->reset();
	
	numPoints = 0;
	numLines = 0;
	numTris = 0;
	numPrims = 0;

    	while (iterator->next())
	{
    	    primitive = iterator->getPrimitive();

	    if ((int) (primitive->getType()) == primType)
	    {
	    	basePrimType = primitive->getUnstrippedPrimType();

		switch (basePrimType)
		{
		case _pfdIndexedPrimitive::Point:
		    numPoints += primitive->getNumUnstrippedPrims();
		    break;
		case _pfdIndexedPrimitive::Line:
		    numLines += primitive->getNumUnstrippedPrims();
		    break;
		case _pfdIndexedPrimitive::Triangle:
		    numTris += primitive->getNumUnstrippedPrims();
		    break;
		}

		numPrims ++;
	    }
	}

	if (numPrims > 0)
	{
    	    getPrimName(primType, primName);
	    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitive Type:  %s", 
    		primName);
	    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitives:      %d", 
    		numPrims);

	    if (numPoints > 0)
	    {
    		pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Points:          %d", 
    		    numPoints);
	    }

	    if (numLines > 0)
	    {
    		pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Lines:           %d", 
    		    numLines);
	    }

	    if (numTris > 0)
	    {
    		pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Triangles:       %d", 
    		    numTris);
	    }
	}
    }
    
    timeToString(pfGetTime() - startTime, timeString);
    
    pfNotify(PFNFY_INFO, PFNFY_MORE, 
    	"  - Time:              %s", timeString);
    
    delete iterator;
}

void _pfdUniqueVertexGeometry::mergeStrips()
{
    _pfdIndexedPrimGrid *mergeGrid;
    _pfdIndexedPrimGridIter *iterator;
    _pfdIndexedPrimList *stripList;
    _pfdIndexedPrimitive *primitive, *triStrip;
    _pfdIndexedPrimitive::PrimitiveType primType;
    
    char timeString[PF_MAXSTRING];
    double startTime;
    float percent;
    unsigned int primCounts[MAX_PRIM_LENGTH_STAT], totalPrims;
    unsigned int numPoints, numLines, numTris, loop;
    
    startTime = pfGetTime();
    
    // IMPROVE: Should generate one indexed primitive per unstripped prim type
    // Currently, just merging triangle strips to decrease total prims.
    
    // Count number of points, lines, and tris in geometry
    iterator = primGrid->getIterator();
    
    numPoints = 0;
    numLines = 0;
    numTris = 0;    
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	primType = primitive->getUnstrippedPrimType();

	switch (primType)
	{
	case _pfdIndexedPrimitive::Point:
	    numPoints += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Line:
	    numLines += primitive->getNumUnstrippedPrims();
	    break;
	case _pfdIndexedPrimitive::Triangle:
	    numTris += primitive->getNumUnstrippedPrims();
	    break;
	}
    }
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"Merging triangle strips ----------------------");
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"  - Input Geometry: ==========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitives:        %d", 
    	primGrid->getTotalPrimitives());
	
    if (numPoints > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Points:            %d", 
    	    numPoints);
    }
    
    if (numLines > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Lines:             %d", 
    	    numLines);
    }
    
    if (numTris > 0)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Triangles:         %d", 
    	    numTris);
    }
    
    for (loop = 0; loop < MAX_PRIM_LENGTH_STAT; loop ++)
    	primCounts[loop] = 0;
    
    // Generate new grid for merged prims
    mergeGrid = new _pfdIndexedPrimGrid(primGrid->getWidth(), 
    	primGrid->getHeight(), primGrid->getDepth());
    mergeGrid->setOrigin(primGrid->getOrigin());
    mergeGrid->setSize(primGrid->getSize());
    
    // Merge triangle strips into one giant strip
    // Check if prim pool already created, if not
    // Generate it.
    if (primPool == NULL)
    {
    	iterator->reset();
    	
	while (iterator->next())
	    primPool->addPrimitive(iterator->getPrimitive());
    }
    
    // Add triangle strips to strip list.
    stripList = new _pfdIndexedPrimList();
    
    for (loop = 0; loop < primPool->getNumPrimitives(); loop ++)
    {
    	primitive = primPool->getPrimitive(loop);
    	
	primType = primitive->getType();

	if (primType == _pfdIndexedPrimitive::TriangleStrip)
	{
	    stripList->addPrimitive(primitive);

	    if (primitive->getLength() < MAX_PRIM_LENGTH_STAT)
		primCounts[primitive->getLength()] ++;
	    else
		primCounts[MAX_PRIM_LENGTH_STAT - 1] ++;
	}
	else
	    mergeGrid->addPrimitive(primitive);
    }
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, "    - Primitive Length Distribution");
    
    totalPrims = stripList->getNumPrimitives();
    
    for (loop = 0; loop < MAX_PRIM_LENGTH_STAT; loop ++)
    {
    	if (primCounts[loop] > 0)
	{
    	    percent = (float) (100 * primCounts[loop]) 
	    	/ (float) totalPrims;

	    if (loop == MAX_PRIM_LENGTH_STAT - 1)
	    {
    		pfNotify(PFNFY_INFO, PFNFY_MORE, 
		    "      - Length %3d+:     %5d / %5d   (%4.1f %%)\n", 
	    	    loop, primCounts[loop], totalPrims, percent);
	    }
	    else
	    {
		pfNotify(PFNFY_INFO, PFNFY_MORE, 
		    "      - Length %4d:     %5d / %5d   (%4.1f %%)\n", 
		    loop, primCounts[loop], totalPrims, percent);
	    }
	}
    }
    
    // Clean up geometry iterator
    delete iterator;
    
    // Create a new stripped primitive
    if (stripList->getNumPrimitives() > 0)
    {
    	// Generate merged strip
	triStrip = new _pfdIndexedPrimitive(stripList);

	// Clean up old primitives
	for (loop = 0; loop < stripList->getNumPrimitives(); loop ++)
	{
	    primitive = stripList->getPrimitive(loop);
	    delete primitive;
	}

	mergeGrid->addPrimitive(triStrip);

	// Recount geometry information for display
	iterator = mergeGrid->getIterator();
	numPoints = 0;
	numLines = 0;
	numTris = 0;    

	while (iterator->next())
	{
	    primitive = iterator->getPrimitive();
	    primType = primitive->getUnstrippedPrimType();

	    switch (primType)
	    {
	    case _pfdIndexedPrimitive::Point:
		numPoints += primitive->getNumUnstrippedPrims();
		break;
	    case _pfdIndexedPrimitive::Line:
		numLines += primitive->getNumUnstrippedPrims();
		break;
	    case _pfdIndexedPrimitive::Triangle:
		numTris += primitive->getNumUnstrippedPrims();
		break;
	    }
	}

	delete iterator;

	pfNotify(PFNFY_INFO, PFNFY_PRINT, 
	    "  - Output Geometry: =========================");
	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Primitives:        %d", 
	mergeGrid->getTotalPrimitives());

	if (numPoints > 0)
	{
	    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Points:            %d", 
		numPoints);
	}

	if (numLines > 0)
	{
	    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Lines:             %d", 
		numLines);
	}

	if (numTris > 0)
	{
	    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Triangles:         %d", 
		numTris);
	}
    }
    else
    {
    	pfNotify(PFNFY_INFO, PFNFY_PRINT, 
	    "  ! Unable to merge any strips");
    }
    
    timeToString(pfGetTime() - startTime, timeString);
    pfNotify(PFNFY_INFO, PFNFY_MORE, "  - Time:              %s", timeString);
    
    delete primGrid;
    primGrid = mergeGrid;
}

void _pfdUniqueVertexGeometry::reorderPrimitives(
    _pfdIndexedPrimList::ReorderMode _reorderMode, unsigned int _cacheLength)
{
    _pfdIndexedPrimGridIter *iterator;
    
    if (primPool)
    	delete primPool;
    
    // Regenerate primitive pool
    primPool = new _pfdIndexedPrimList();
    iterator = primGrid->getIterator();
    
    while (iterator->next())
	primPool->addPrimitive(iterator->getPrimitive());
    
    primPool->reorderPrimitives(_reorderMode, _cacheLength);
    
    delete iterator;
}

_pfdUniqueVertexGeometryList* _pfdUniqueVertexGeometry::spatialize(
    unsigned int _levels, unsigned int _maxStripLength) const
{
    _pfdUniqueVertexGeometryList *list;
    _pfdIndexedPrimGrid *spatializeGrid;
    _pfdIndexedPrimGridIter *iterator;
    _pfdIndexedPrimList *primList;
    _pfdIndexedPrimitive *primitive;
    
    float maxArea;
    unsigned int resolution, loop, widthLoop, heightLoop, depthLoop;
    unsigned int primsAdded;
    
    // First split large stripped primitives into smaller primitives
    // Place these primitives into a grid of resolution based upon desired
    // number of octree levels
    resolution = 1;
    
    for (loop = 1; loop < _levels; loop ++)
    	resolution *= 2;
    
    spatializeGrid = new _pfdIndexedPrimGrid(resolution, resolution, 
    	resolution);
    spatializeGrid->setOrigin(primGrid->getOrigin());
    spatializeGrid->setSize(primGrid->getSize());
    
    iterator = primGrid->getIterator();
    
    while (iterator->next())
    {
    	primitive = iterator->getPrimitive();
	
	maxArea = (primGrid->getSize() * (1.0f / (float) resolution)).length();
	primList = primitive->breakup(_maxStripLength, maxArea);

	for (loop = 0; loop < primList->getNumPrimitives(); loop ++)
	    spatializeGrid->addPrimitive(primList->getPrimitive(loop));

	delete primList;
    }
    
    delete iterator;
    
    // Now generate new list of UVGs, one for each cell of spatializeGrid    
    list = new _pfdUniqueVertexGeometryList();
    primsAdded = 0;
    
    for (widthLoop = 0; widthLoop < spatializeGrid->getWidth(); widthLoop ++)
    {
    	for (heightLoop = 0; heightLoop < spatializeGrid->getHeight(); heightLoop ++)
	{
	    for (depthLoop = 0; depthLoop < spatializeGrid->getDepth(); depthLoop ++)
	    {
	    	primList = spatializeGrid->getPrimitiveList(widthLoop, 
		    heightLoop, depthLoop);

		if (primList->getNumPrimitives() > 0)
		{
		    primsAdded += primList->getNumPrimitives();
	    	    list->addGeometry(
		    	new _pfdUniqueVertexGeometry(primList, this));
		}
	    }
	}
    }
    
    delete spatializeGrid;
    
    return list;
}

pfList* _pfdUniqueVertexGeometry::makeGeoArrays() const
{
    _pfdIndexedPrimGridIter *gridIterator;
    _pfdIndexedPrimitive *primitive;
    _pfdUniqueVertex *vertex;

    pfList *geoSetList;
    pfGeoArray *geoArrays[_pfdIndexedPrimitive::TotalPrimTypes];
    pfVertexAttr *vertAttr;
    
    char *attrName;
    float *floatAttrs;
    unsigned int attrSize, attrToken, attrInstance;
    unsigned int currentVertex, currentPrim, length, uniqueVerts, totalVerts;
    unsigned int totalPrims, vertexLoop, attrLoop, loop;
    unsigned int index, *indices, *indexDecoder, *markedIndices;
    int *primLengths, primType;
    ushort *indexMask;

    // Count triangles and vertices
    gridIterator = primGrid->getIterator();
    
    for (primType = 0; primType < (int) (_pfdIndexedPrimitive::TotalPrimTypes); 
    	primType ++)
    	geoArrays[primType] = NULL;

    // Generate a geo set per prim type.
    geoSetList = new pfList(sizeof(pfGeoArray*), 
      	(int) (_pfdIndexedPrimitive::TotalPrimTypes));
    
    while (gridIterator->next())
    {
	primitive = gridIterator->getPrimitive();
	primType = (int) (primitive->getType());

	if (geoArrays[primType] == NULL)
	    geoArrays[primType] = new pfGeoArray();
    }
    
    if (makeIndexed)
    {
    	indexDecoder = new unsigned int[vertexPool->getNumVertices()];
    	markedIndices = new unsigned int[vertexPool->getNumVertices()];
    	indexMask = new ushort[vertexPool->getNumVertices()];
    }
    
    // For each different prim type in grid, create a geoArray
    for (primType = 0; primType < (int) (_pfdIndexedPrimitive::TotalPrimTypes); 
    	primType ++)
    {
    	// Jump to next geo set if this one has no primitives
    	if (geoArrays[primType] == NULL)
	    continue;

	// Count total vertices and primitives for primitives of current type
	if (makeIndexed)
	{
	    for (vertexLoop = 0; vertexLoop < vertexPool->getNumVertices(); 
		vertexLoop ++)
		indexMask[vertexLoop] = FALSE;
	}

	gridIterator->reset();

	totalVerts = 0;
	uniqueVerts = 0;
	totalPrims = 0;

	// Count primitives of this type
	while (gridIterator->next())
	{
    	    primitive = gridIterator->getPrimitive();
	    length = primitive->getLength();

	    // Only grab primitives with the same type
	    if ((int) primitive->getType() != primType)
	    	continue;

	    totalVerts += length;
	    totalPrims ++;

	    if (makeIndexed)
	    {
	    	// Iterate through and mark vertices used in array for primType
		for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
		{
	    	    // Check if this index is in new list...
		    index = primitive->getIndex(vertexLoop);

		    if (indexMask[index] == FALSE)
		    {
			// If index not seen already, add to list and note in
			// the mask and make a decoding entry
			indexDecoder[index] = uniqueVerts;
			markedIndices[uniqueVerts] = index;
			indexMask[index] = TRUE;

			uniqueVerts ++;
		    }
		}
	    }
	}

	// Generate data arrays based upon attributes and types	
	for (attrLoop = 0; attrLoop < numAttributeTypes; attrLoop ++)
	{
	    // IMPROVE: handle more than just float attributes
	    attrName = attributeType[attrLoop]->getName();
	    attrSize = attributeType[attrLoop]->getSize();
	    attrToken = attributeType[attrLoop]->getToken();
	    attrInstance = attributeType[attrLoop]->getInstance();

	    if (makeIndexed)
	    {
	    	floatAttrs = (float*) pfMalloc(sizeof(float) *
	    	    uniqueVerts * attrSize);

		// Copy all data from pool to float array.
		for (vertexLoop = 0; vertexLoop < uniqueVerts; vertexLoop ++)
		{
		    vertex = vertexPool->getVertex(markedIndices[vertexLoop]);

	    	    for (loop = 0; loop < attrSize; loop ++)
		    {
	    		floatAttrs[(vertexLoop * attrSize) + loop] = 
		    	    vertex->getAttribute(attrLoop).getValue(loop);
	    	    }
		}
	    }
	    else
	    {
		floatAttrs = (float*) pfMalloc(sizeof(float) * 
		    totalVerts * attrSize);

		// Copy all data from pool to float array.
		gridIterator->reset();
		index = 0;

		while (gridIterator->next())
		{
		    primitive = gridIterator->getPrimitive();
		    
		    if ((int) primitive->getType() != primType)
	    	    	continue;
		    
		    length = primitive->getLength();

		    for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
		    {
		    	vertex = primitive->getVertex(vertexLoop);

	    		for (loop = 0; loop < attrSize; loop ++)
			{
	    		    floatAttrs[index] = 
			    	vertex->getAttribute(attrLoop).getValue(loop);
			    index ++;
	    		}
		    }
		}
	    }

	    // Add attribute array to geoArray
	    // IMPROVE: handle more than just float attributes
	    if (attrInstance != 0)
	    {
	    	vertAttr = geoArrays[primType]->setMultiAttr(attrToken, 
		    attrInstance, attrSize, GL_FLOAT, 0, floatAttrs);
	    }
	    else
	    {
	    	vertAttr = geoArrays[primType]->setAttr(attrToken, attrSize, 
	    	    GL_FLOAT, 0, floatAttrs);
	    }
	    
	    vertAttr->setName(attrName);
	}

	// Generate geo array primLengths and indices for this primitive type
	currentPrim = 0;
	currentVertex = 0;

	if (isStripped(primType))
    	    primLengths = (int*) pfMalloc(sizeof(int) * totalPrims);

	// Iterate through prims and construct index and primLengths lists
	gridIterator->reset();

	if (makeIndexed)
	    indices = (unsigned int*) pfMalloc(sizeof(unsigned int) * totalVerts);

	while (gridIterator->next())
	{
	    primitive = gridIterator->getPrimitive();

	    // Check that primitive is of the current type
	    if ((int) primitive->getType() != primType)
		continue;

	    length = primitive->getLength();

	    if (isStripped(primType))
		primLengths[currentPrim] = length;

    	    if (makeIndexed)
	    {
		for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
		{
		    indices[currentVertex] = indexDecoder[primitive->
			getIndex(vertexLoop)];
		    currentVertex ++;
		}
	    }

	    currentPrim ++;
	}

	geoArrays[primType]->setPrimType(primType);
	geoArrays[primType]->setNumPrims(totalPrims);

	if (makeIndexed)
	    geoArrays[primType]->setIndexArray(indices);

	if (isStripped(primType))
    	    geoArrays[primType]->setPrimLengths(primLengths);
	else
	    geoArrays[primType]->setPrimLengths(NULL);

	geoArrays[primType]->setGState(geoState);
	geoArrays[primType]->setPntSize(pointSize);
	geoArrays[primType]->setLineWidth(lineWidth);

	geoSetList->add(geoArrays[primType]);

	char primName[PF_MAXSTRING];
	getPrimName(primType, primName);
    }
    
    delete gridIterator;
    
    if (makeIndexed)
    {
    	delete []indexDecoder;
    	delete []markedIndices;
    	delete []indexMask;
    }
    
    return geoSetList;
}

pfList* _pfdUniqueVertexGeometry::makeGeoSets() const
{
    _pfdIndexedPrimGridIter *gridIterator;
    _pfdIndexedPrimitive *primitive;
    _pfdUniqueVertex *vertex;

    pfList *geoSetList;
    pfGeoSet *geoSets[_pfdIndexedPrimitive::TotalPrimTypes];

    pfVec3 *vertices, *normals;
    pfVec2 *texCoords[PF_MAX_TEXTURES];
    pfVec4 *colors;

    unsigned int currentVertex, currentPrim, length;
    unsigned int totalVerts, uniqueVerts, totalPrims, vertexLoop, textureLoop;
    unsigned int index, *indexDecoder, *markedIndices;
    ushort *indices;
    int *primLengths, primType;
    ushort *indexMask, outputIndexed;

    // Count triangles and vertices
    gridIterator = primGrid->getIterator();
    
    for (primType = 0; primType < (int) (_pfdIndexedPrimitive::TotalPrimTypes); 
    	primType ++)
    	geoSets[primType] = NULL;

    // Generate a geo set per prim type.
    geoSetList = new pfList(sizeof(pfGeoSet*), 
      	(int) (_pfdIndexedPrimitive::TotalPrimTypes));
    
    while (gridIterator->next())
    {
	primitive = gridIterator->getPrimitive();
	primType = (int) (primitive->getType());

	if (geoSets[primType] == NULL)
	    geoSets[primType] = new pfGeoSet();
    }
    
    // Generate some index lists for indexed geoSets.
    outputIndexed = makeIndexed;
    if (makeIndexed)
    {
    	indexDecoder = new unsigned int[vertexPool->getNumVertices()];
    	markedIndices = new unsigned int[vertexPool->getNumVertices()];
    	indexMask = new ushort[vertexPool->getNumVertices()];
    }
    
    // Generate a single geoset for each primitive type
    for (primType = 0; primType < (int) (_pfdIndexedPrimitive::TotalPrimTypes); 
    	primType ++)
    {
    	// Jump to next geo set if this one has no primitives
    	if (geoSets[primType] == NULL)
	    continue;
	
	// Count total vertices and primitives for primitives of current type
	// First initialize index mask
	if (makeIndexed)
	{
	    for (vertexLoop = 0; vertexLoop < vertexPool->getNumVertices(); 
	    	vertexLoop ++)
		indexMask[vertexLoop] = FALSE;
	}

	gridIterator->reset();

	totalVerts = 0;
	uniqueVerts = 0;
	totalPrims = 0;

	while (gridIterator->next())
	{
    	    primitive = gridIterator->getPrimitive();
	    length = primitive->getLength();

	    // Only grab primitives with the same type
	    if ((int) primitive->getType() != primType)
	    	continue;

	    totalVerts += length;
	    totalPrims ++;

	    // Count unique vertices and add to lists for indexed output
	    if (makeIndexed)
	    {
	    	for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
		{
		    // Check if this index is in new list...
		    index = primitive->getIndex(vertexLoop);

		    if (indexMask[index] == FALSE)
		    {
			// If index not seen already, add to list and note in
			// the mask and make a decoding entry
			indexDecoder[index] = uniqueVerts;
			markedIndices[uniqueVerts] = index;
			indexMask[index] = TRUE;

			uniqueVerts ++;
		    }
		}
	    }
	}

	// IMPROVE: Where is MAX_USHORT??
	if (outputIndexed && uniqueVerts >= (unsigned int) MAX_USHORT)
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Geometry is too large to store as indexed geoset");
	    pfNotify(PFNFY_WARN, PFNFY_MORE, 
		"Unique vertices ( %d ) >= MAX_USHORT ( %d )\n", 
		uniqueVerts, MAX_USHORT);

	    outputIndexed = FALSE;

	    delete []indexDecoder;
	    delete []markedIndices;
	    delete []indexMask;
	}

	if (outputIndexed)
	{
	    // Generate data arrays based upon number of verts
	    vertices = (pfVec3*) pfMalloc(sizeof(pfVec3) * uniqueVerts, 
	    	pfGetSharedArena());

	    if (nBind != PFGS_OFF)
	    {
		normals = (pfVec3*) pfMalloc(sizeof(pfVec3) * uniqueVerts, 
		    pfGetSharedArena());
	    }

	    if (cBind != PFGS_OFF)
	    {
		colors = (pfVec4*) pfMalloc(sizeof(pfVec4) * uniqueVerts, 
		    pfGetSharedArena());
	    }

	    for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; textureLoop ++)
	    {
		if (tcBind[textureLoop] != PFGS_OFF)
		{
		    texCoords[textureLoop] = (pfVec2*) pfMalloc(sizeof(pfVec2) 
	    		* uniqueVerts, pfGetSharedArena());
		}
	    }

	    // Generate lists of vertex attrs to be indexed into
	    for (vertexLoop = 0; vertexLoop < uniqueVerts; vertexLoop ++)
	    {
		vertex = vertexPool->getVertex(markedIndices[vertexLoop]);

	    	vertices[vertexLoop] = vertex->getVertex().vector3();

		if (nBind != PFGS_OFF)
		    normals[vertexLoop] = vertex->getNormal().vector3();

		if (cBind != PFGS_OFF)
		    colors[vertexLoop] = vertex->getColor().vector4();

		for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; 
		    textureLoop ++)
		{
		    if (tcBind[textureLoop] != PFGS_OFF)
		    {
		    	texCoords[textureLoop][vertexLoop] = 
			    vertex->getTexCoord(textureLoop).vector2();
		    }
		}
	    }
	}
	else
	{
	    // Generate data arrays based upon number of verts
	    vertices = (pfVec3*) pfMalloc(sizeof(pfVec3) * totalVerts, 
		pfGetSharedArena());

	    if (nBind != PFGS_OFF)
	    {
		normals = (pfVec3*) pfMalloc(sizeof(pfVec3) * totalVerts, 
		    pfGetSharedArena());
	    }

	    if (cBind != PFGS_OFF)
	    {
		colors = (pfVec4*) pfMalloc(sizeof(pfVec4) * totalVerts, 
		    pfGetSharedArena());
	    }

	    for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; textureLoop ++)
	    {
		if (tcBind[textureLoop] != PFGS_OFF)
		{
		    texCoords[textureLoop] = (pfVec2*) pfMalloc(sizeof(pfVec2) 
	    		* totalVerts, pfGetSharedArena());
		}
	    }

	    // Generate unindexed geoset attrs for this primitive type.
	    currentVertex = 0;

	    gridIterator->reset();

	    while (gridIterator->next())
	    {
    	    	primitive = gridIterator->getPrimitive();

		// Only grab primitives with the same type
		if ((int) primitive->getType() != primType)
	    	    continue;

		length = primitive->getLength();

		for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
		{
		    vertex = primitive->getVertex(vertexLoop);

		    vertices[currentVertex] = vertex->getVertex().vector3();

		    if (nBind != PFGS_OFF)
			normals[currentVertex] = vertex->getNormal().vector3();

		    if (cBind != PFGS_OFF)
			colors[currentVertex] =  vertex->getColor().vector4();

    	    	    for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; 
		    	textureLoop ++)
    	    	    {
			if (tcBind[textureLoop] != PFGS_OFF)
			{
			    texCoords[textureLoop][currentVertex] = 
			    	vertex->getTexCoord(textureLoop).vector2();
			}
		    }

		    currentVertex ++;
		}
	    }
	}

	// Generate prim lengths and indices, if neccessary
	currentPrim = 0;
	currentVertex = 0;

	gridIterator->reset();

	if (isStripped(primType))
	{
    	    primLengths = (int*) pfMalloc(sizeof(int) * totalPrims, 
		pfGetSharedArena());
	}

	if (outputIndexed)
	{
	    indices = (ushort*) pfMalloc(sizeof(ushort) * totalVerts, 
		pfGetSharedArena());
	}
	else
	    indices = NULL;

	while (gridIterator->next())
	{
    	    primitive = gridIterator->getPrimitive();

	    // Only grab primitives with the same type
	    if ((int) primitive->getType() != primType)
		    continue;

	    length = primitive->getLength();

	    if (isStripped(primType))
		primLengths[currentPrim] = length;

	    if (outputIndexed)
	    {
		for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
		{
	    	    indices[currentVertex] = 
		    	indexDecoder[primitive->getIndex(vertexLoop)]; 
		    currentVertex ++;
		}
	    }

	    currentPrim ++;
	}

	geoSets[primType]->setPrimType(primType);
	geoSets[primType]->setNumPrims(totalPrims);

	if (isStripped(primType))
	geoSets[primType]->setPrimLengths(primLengths);

	// Set all attribute arrays
	geoSets[primType]->setAttr(PFGS_COORD3, PFGS_PER_VERTEX, vertices, 
	indices);

	if (nBind != PFGS_OFF)
	{
	    geoSets[primType]->setAttr(PFGS_NORMAL3, PFGS_PER_VERTEX, normals, 
		indices);
	}

	if (cBind != PFGS_OFF)
    	{
	    geoSets[primType]->setAttr(PFGS_COLOR4, PFGS_PER_VERTEX, colors, 
		indices);
	}

	for (textureLoop = 0; textureLoop < PF_MAX_TEXTURES; textureLoop ++)
	{
	    if (tcBind[textureLoop] != PFGS_OFF)
	    {
	    	geoSets[primType]->setMultiAttr(PFGS_TEXCOORD2, textureLoop, 
		    PFGS_PER_VERTEX, texCoords[textureLoop], indices);
	    }
	}

	geoSets[primType]->setGState(geoState);
	geoSets[primType]->setPntSize(pointSize);
	geoSets[primType]->setLineWidth(lineWidth);

	geoSetList->add(geoSets[primType]);
    }
    
    if (outputIndexed)
    {
    	delete []indexDecoder;
    	delete []markedIndices;
    	delete []indexMask;
    }
    
    delete gridIterator;

    return geoSetList;
}

unsigned int _pfdUniqueVertexGeometry::getNumAttrs_GeoArray(pfGeoArray *_geoArray)
{
    return (unsigned int) (_geoArray->getNumAttrs());
}

unsigned int _pfdUniqueVertexGeometry::getNumAttrs_GeoSet(pfGeoSet *_geoSet)
{
    unsigned int numAttrs, loop;
    int bind;
    
    numAttrs = 1;
       
    bind = _geoSet->getAttrBind(PFGS_NORMAL3);
    if (bind != PFGS_OFF)
	numAttrs ++;
    
    bind = _geoSet->getAttrBind(PFGS_COLOR4);
    if (bind != PFGS_OFF)
	numAttrs ++;

    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
    {
    	bind = _geoSet->getMultiAttrBind(PFGS_TEXCOORD2, loop);
	if (bind != PFGS_OFF)
	    numAttrs ++;
    }
    
    return numAttrs;
}

_pfdVertexAttrType* _pfdUniqueVertexGeometry::getAttrType_GeoArray(
    pfGeoArray *_geoArray, unsigned int _index) const
{
    _pfdVertexAttrType *attributeType;
    _pfdVertexAttrType::AttributeType attrType;
    
    pfVertexAttr *attribute;
    GLenum clientState;
    char *attrName;
    int instance, attrSize;
    
    // Check that we have valid index.
    if (_index >= _geoArray->getNumAttrs())
    	return NULL;
    
    // Create a _pfdVertexAttrType based upon internal attributes 
    // of geoArray.
    attribute = _geoArray->getNthAttr(_index);
	
    attrName = attribute->getName();
    //attrDataType = attribute->getDataType();
    clientState = attribute->getClientState();
    attrSize = attribute->getSize();
    instance = attribute->getInstance();

    // Build attribute types object to identify data later
    switch (clientState)
    {
    case GL_VERTEX_ARRAY:
	attrType = _pfdVertexAttrType::Vertex;
	break;
    case GL_NORMAL_ARRAY:
	attrType = _pfdVertexAttrType::Normal;
	break;
    case GL_COLOR_ARRAY:
	attrType = _pfdVertexAttrType::Color;
	break;
    case GL_TEXTURE_COORD_ARRAY:
	attrType = _pfdVertexAttrType::TexCoord;
	break;
    default:
    	attrType = _pfdVertexAttrType::Generic;
	break;
    }

    attributeType = new _pfdVertexAttrType(attrName, attrType, instance, 
    	attrSize);
    
    return attributeType;
}

_pfdVertexAttrType* _pfdUniqueVertexGeometry::getAttrType_GeoSet(
    pfGeoSet *_geoSet, unsigned int _index) const
{
    // Generate attribute type needed.
    char attrName[PF_MAXSTRING];
    unsigned int loop, numAttrs;
    int bind;
    
    if (_index == 0)
    {
    	return (new _pfdVertexAttrType("vertex", _pfdVertexAttrType::Vertex, 
	    0, 3));
    }
    
    numAttrs = 1;
        
    bind = _geoSet->getAttrBind(PFGS_NORMAL3);
    if (bind != PFGS_OFF)
    {
    	if (_index == numAttrs)
	{
	    return (new _pfdVertexAttrType("normal", 
	    	_pfdVertexAttrType::Normal, 0, 3));
	}

	numAttrs ++;
    }
    
    bind = _geoSet->getAttrBind(PFGS_COLOR4);
    if (bind != PFGS_OFF)
    {
    	if (_index == numAttrs)
	{
	    return (new _pfdVertexAttrType("color", 
	    	_pfdVertexAttrType::Color, 0, 4));
	}

	numAttrs ++;
    }

    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
    {
        bind = _geoSet->getMultiAttrBind(PFGS_TEXCOORD2, loop);
	if (bind != PFGS_OFF)
	{
	    if (_index == numAttrs)
	    {
		sprintf(attrName, "texCoord%d", loop);
		return new _pfdVertexAttrType(attrName, 
		    _pfdVertexAttrType::TexCoord, loop, 2);
	    }

	    numAttrs ++;
	}
    }
    
    return NULL;
}

void _pfdUniqueVertexGeometry::constructGeometry(pfGeoSet *_geoSet)
{
    pfBox bound;
    int numVerts, gridSize;

    // Obliterate old geometry, if any
    clearGeometry();

    // Create vertex pool and grid
    vertexPool = new _pfdUniqueVertexList();

    // Generate grid based upon bounding box of geometry
    _geoSet->getBound(&bound);
    
    _geoSet->query(PFQGSET_NUM_VERTS, &numVerts);
    gridSize = (int) cbrt((double) numVerts);
    
    vertexGrid = new _pfdUniqueVertexGrid(gridSize, gridSize, gridSize);
    vertexGrid->setOrigin(bound.min);
    vertexGrid->setSize(bound.max - bound.min);

    // IMPROVE: grid resolution should be based upon....?
    primGrid = new _pfdIndexedPrimGrid(10, 10, 10);
    primGrid->setOrigin(bound.min);
    primGrid->setSize(bound.max - bound.min);

    // Add geometry based upon type
    if (_geoSet->isOfType(pfGeoArray::getClassType()))
	addGeom_GeoArray((pfGeoArray*) _geoSet);
    else
	addGeom_GeoSet(_geoSet);

    // Set state information.
    geoState = _geoSet->getGState();
    pointSize = _geoSet->getPntSize();
    lineWidth = _geoSet->getLineWidth();
}

void _pfdUniqueVertexGeometry::constructGeometry(pfList *_geoSetList)
{
    pfGeoSet *geoSet;
    pfBox box, bound;
    
    unsigned int totalVerts, numVerts, gridSize, loop;

    // Obliterate old geometry, if any
    clearGeometry();

    // Create vertex pool and grid
    vertexPool = new _pfdUniqueVertexList();

    // Generate grid based upon bounding box of geometry
    // Also, compute grid resolution based upon number of vertices
    bound = pfBox();
    bound.makeEmpty();

    totalVerts = 0;
    
    for (loop = 0; loop < _geoSetList->getNum(); loop ++)
    {
	geoSet = (pfGeoSet*) _geoSetList->get(loop);
	geoSet->getBound(&box);

	bound.extendBy(&box);

	// Sum up total verts along the way
    	geoSet->query(PFQGSET_NUM_VERTS, &numVerts);
	totalVerts += numVerts;
    }
    
    gridSize = (int) cbrt((double) totalVerts);
    
    vertexGrid = new _pfdUniqueVertexGrid(gridSize, gridSize, gridSize);
    vertexGrid->setOrigin(bound.min);
    vertexGrid->setSize(bound.max - bound.min);

    primGrid = new _pfdIndexedPrimGrid(10, 10, 10);
    primGrid->setOrigin(bound.min);
    primGrid->setSize(bound.max - bound.min);
    
    // Add all geometry based upon type
    for (loop = 0; loop < _geoSetList->getNum(); loop ++)
    {
	geoSet = (pfGeoSet*) _geoSetList->get(loop);

    	if (geoSet->isOfType(pfGeoArray::getClassType()))
	    addGeom_GeoArray((pfGeoArray*) geoSet);
	else if (geoSet->isOfType(pfGeoSet::getClassType()))
	    addGeom_GeoSet(geoSet);
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_USAGE, 
		"Object in geoSetList not a geoSet type.");
	}
    }

    // Set geo state. (Keep same?)
    //geoState_ = ???;
}

void _pfdUniqueVertexGeometry::addGeom_GeoArray(pfGeoArray *_geoArray)
{
    _pfdIndexedPrimitive *primitive;
    _pfdUniqueVertex *vertex;
    _pfdVertexAttribute **attributes;
    _pfdVertexAttrType::AttributeType attrType;
    
    pfVertexAttr *attribute;
    GLenum attrDataType, clientState;
    
    char *attrName;
    float *floatAttrs;
    unsigned int *indices, *primIndices, *poolIndices;
    unsigned int iStart, maxLength, numVerts;
    int numAttrs, attrSize, attrStride, attrLength; 
    int vertexAttr, normalAttr, colorAttr, texCoordAttr[PF_MAX_TEXTURES];
    int instance, numPrims, primType, primLength, index;
    int loop, attrLoop, primLoop, vertexLoop;
    
    // Find vertex attribute.
    numAttrs = _geoArray->getNumAttrs();
    
    // Copy all attributes into a unique vertex list.
    attributes = new _pfdVertexAttribute*[numAttrs];
    attrLength = vertexAttrLength(_geoArray);
    
    vertexAttr = -1;
    normalAttr = -1;
    colorAttr = -1;

    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
    	texCoordAttr[loop] = -1;
	
    attributeType = new _pfdVertexAttrType*[numAttrs];
    numAttributeTypes = numAttrs;
    
    for (attrLoop = 0; attrLoop < numAttrs; attrLoop ++)
    {
    	attribute = _geoArray->getNthAttr(attrLoop);
	
	// Build attribute types object to identify data later
	attrName = attribute->getName();
	clientState = attribute->getClientState();
	instance = attribute->getInstance();

	attrDataType = attribute->getDataType();
	attrSize = attribute->getSize();
	attrStride = attribute->getStride();

	switch (clientState)
	{
	case GL_VERTEX_ARRAY:
	    vertexAttr = attrLoop;
	    attrType = _pfdVertexAttrType::Vertex;
	    break;
	case GL_NORMAL_ARRAY:
	    normalAttr = attrLoop;
	    attrType = _pfdVertexAttrType::Normal;
	    break;
	case GL_COLOR_ARRAY:
	    colorAttr = attrLoop;
	    attrType = _pfdVertexAttrType::Color;
	    break;
	case GL_TEXTURE_COORD_ARRAY:
	    texCoordAttr[instance] = attrLoop;
	    attrType = _pfdVertexAttrType::TexCoord;
	    break;
	default:
	    attrType = _pfdVertexAttrType::Generic;
	    break;
	}

	attributeType[attrLoop] = new _pfdVertexAttrType(attrName, attrType, 
	    instance, attrSize);

	switch (attrDataType)
	{
	case GL_FLOAT:

	    floatAttrs = (float*) attribute->getPtr();

	    // Now convert to vertex attributes.
	    attributes[attrLoop] = new _pfdVertexAttribute[attrLength];
	    index = 0;

	    for (vertexLoop = 0; vertexLoop < attrLength; vertexLoop ++)
	    {
		switch (attrSize)
		{
		case 1:
    	    	    attributes[attrLoop][vertexLoop] = 
			_pfdVertexAttribute(floatAttrs[index]);
		    index += 1 + attrStride;
		    break;
		case 2:
	    	    attributes[attrLoop][vertexLoop] =
			_pfdVertexAttribute(floatAttrs[index], 
			floatAttrs[index + 1]);
		    index += 2 + attrStride;
	    	    break;
		case 3:
	    	    attributes[attrLoop][vertexLoop] = 
			_pfdVertexAttribute(floatAttrs[index],
			floatAttrs[index + 1], floatAttrs[index + 2]);
	    	    index += 3 + attrStride;
	    	    break;
		case 4:
	    	    attributes[attrLoop][vertexLoop] = 
			_pfdVertexAttribute(floatAttrs[index], 
			floatAttrs[index + 1], floatAttrs[index + 2], 
			floatAttrs[index + 3]);
	    	    index += 4 + attrStride;
	    	    break;
		}
	    }

	    break;

	default:
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Only float GeoArray attributes are supported. Skipping attribute");
	    attributes[attrLoop] = NULL;
	    break;
	}
    }
    
    if (vertexAttr == -1)
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "No vertex attribute was found in GeoArray");
    }
    
    // Update bindings if attributes present
    if (normalAttr >= 0)
    	nBind = PFGS_PER_VERTEX;
    if (colorAttr >= 0)
    	cBind = PFGS_PER_VERTEX;
    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
    {
    	if (texCoordAttr[loop] >= 0)
    	    tcBind[loop] = PFGS_PER_VERTEX;
    }
    
    // Generate lists of vertices
    numPrims = _geoArray->getNumPrims();
    primType = _geoArray->getPrimType();
    
    numVerts = 0;
    
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    	numVerts += getPrimLength(_geoArray, primLoop);
    
    poolIndices = new unsigned int[numVerts];
    
    attrLength = vertexAttrLength(_geoArray);
    
    for (vertexLoop = 0; vertexLoop < attrLength; vertexLoop ++)
    {
    	vertex = new _pfdUniqueVertex(numAttributeTypes);
	
	for (attrLoop = 0; attrLoop < numAttributeTypes; attrLoop ++)
	    vertex->addAttribute(attributes[attrLoop][vertexLoop]);

	// Specify which coordinates are which 
	vertex->setVertexAttribute(vertexAttr);
	vertex->setNormalAttribute(normalAttr);
	vertex->setColorAttribute(colorAttr);

	for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	    vertex->setTexCoordAttribute(loop, texCoordAttr[loop]);

	// Add vertex to grid and list
	poolIndices[vertexLoop] = addVertex(vertex);
    }
    
    // Grab indices now (for prim indices later)
    indices = (unsigned int*) _geoArray->getIndexArray();
    
    // Determine max length
    maxLength = 0;
    
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    {
    	primLength = getPrimLength(_geoArray, primLoop);
	
	if (primLength > maxLength)
	    maxLength = primLength;
    }
    
    // Add all primitives into grid
    primIndices = new unsigned int[maxLength];
    iStart = 0;
    
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    {
	primLength = getPrimLength(_geoArray, primLoop);

	// Grab indices into vertex pool for each vertex of primitive
	for (loop = 0; loop < primLength; loop ++)
	{
	    if (indices)
	    	index = indices[iStart + loop];
	    else
	    	index = iStart + loop;

	    primIndices[loop] = poolIndices[index];
	}

	primitive = new _pfdIndexedPrimitive(
	    _pfdIndexedPrimitive::convertPrimType(primType), vertexPool, 
	    primIndices, primLength);

	// Add to grid
	addPrimitive(primitive);

	iStart += primLength;
    }
    
    delete []primIndices;
    delete []poolIndices;
}

void _pfdUniqueVertexGeometry::addGeom_GeoSet(pfGeoSet *_geoSet)
{
    _pfdIndexedPrimitive *primitive;
    _pfdUniqueVertex *vertex, *gridVertex;
    
    pfBox bound;
    
    int primType, numPrims;
    
    pfVec3 *vertices, *normals;
    pfVec2 *texCoords[PF_MAX_TEXTURES];
    pfVec4 *colors;
    ushort *vIndices, *nIndices, *tcIndices[PF_MAX_TEXTURES], *cIndices;
    unsigned int vIndex, nIndex, tcIndex[PF_MAX_TEXTURES], cIndex;
    int gsnBind, gstcBind[PF_MAX_TEXTURES], gscBind;
    
    char attrName[PF_MAXSTRING];
    unsigned int primLoop, vertexLoop, loop, length, maxLength, numVerts;
    unsigned int start, iStart, *indices, *poolIndices;
    
    primType = _geoSet->getPrimType();
    numPrims = _geoSet->getNumPrims();
    
    // Grab  all attribute lists, and generate related attribute types    
    _geoSet->getAttrLists(PFGS_COORD3, (void**) &vertices, &vIndices);
    numAttributeTypes = 1;
    
    _geoSet->getAttrLists(PFGS_NORMAL3, (void**) &normals, &nIndices);
    gsnBind = _geoSet->getAttrBind(PFGS_NORMAL3);
    
    if (gsnBind != PFGS_OFF)
    {
    	nBind = PFGS_PER_VERTEX;
	numAttributeTypes ++;
    }
    
    _geoSet->getAttrLists(PFGS_COLOR4, (void**) &colors, &cIndices);
    gscBind = _geoSet->getAttrBind(PFGS_COLOR4);
    
    if (gscBind != PFGS_OFF)
    {
    	cBind = PFGS_PER_VERTEX;
	numAttributeTypes ++;
    }
    
    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
    {
    	_geoSet->getMultiAttrLists(PFGS_TEXCOORD2, loop, (void**) &(texCoords[loop]), 
	    	&(tcIndices[loop]));
    	gstcBind[loop] = _geoSet->getMultiAttrBind(PFGS_TEXCOORD2, loop);
	
    	if (gstcBind[loop] != PFGS_OFF)
	{
	    tcBind[loop] = PFGS_PER_VERTEX;
	    numAttributeTypes ++;
	}
    }

    // Generate attribute types if needed.
    if (attributeType == NULL)
    {
    	attributeType = new _pfdVertexAttrType*[numAttributeTypes];

    	attributeType[0] = new _pfdVertexAttrType("vertex", 
	    _pfdVertexAttrType::Vertex, 0, 3);
	numAttributeTypes = 1;

	if (gsnBind != PFGS_OFF)
	{
	    attributeType[numAttributeTypes] = new _pfdVertexAttrType(
	    	"normal", _pfdVertexAttrType::Normal, 0, 3);
	    numAttributeTypes ++;
	}

	if (gscBind != PFGS_OFF)
	{
	    attributeType[numAttributeTypes] = new _pfdVertexAttrType(
	    	"color", _pfdVertexAttrType::Color, 0, 4);
	    numAttributeTypes ++;
	}

	for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	{
	    if (gstcBind[loop] != PFGS_OFF)
	    {
	    	sprintf(attrName, "texCoord%d", loop);
		attributeType[numAttributeTypes] = new _pfdVertexAttrType(
	    	    attrName, _pfdVertexAttrType::TexCoord, loop, 2);
		numAttributeTypes ++;
	    }
	}
    }
    
    vIndex = 0;
    nIndex = 0;
    cIndex = 0;
    
    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
    	tcIndex[loop] = 0;
	
    numVerts = 0;
    
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    {
    	if (primType == PFGS_FLAT_LINESTRIPS)
	    numVerts += (getPrimLength(_geoSet, primLoop) - 1) * 2;
	else if (primType == PFGS_FLAT_TRISTRIPS 
	    || primType == PFGS_FLAT_TRIFANS)
	    numVerts += (getPrimLength(_geoSet, primLoop) - 2) * 3;
	else
    	    numVerts += getPrimLength(_geoSet, primLoop);
    }
    
    poolIndices = new unsigned int[numVerts];
    
    // Generate each unique vertex, marking typical component attributes
    // This is used to regenerate geosets
    start = 0;
    numVerts = 0;
    
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    {
    	length = getPrimLength(_geoSet, primLoop);
	
	if (primType == PFGS_FLAT_LINESTRIPS)
	    length = (length - 1) * 2;
	else if (primType == PFGS_FLAT_TRIFANS 
	    || primType == PFGS_FLAT_TRISTRIPS)
	    length = (length - 2) * 3;
	
    	for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
	{
	    if (primType == PFGS_FLAT_LINESTRIPS 
	    	|| primType == PFGS_FLAT_TRIFANS
		|| primType == PFGS_FLAT_TRISTRIPS)
	    {
		if (primType == PFGS_FLAT_LINESTRIPS)
		{
	    	    switch (vertexLoop % 2)
		    {
		    case 0:
		    	
			vIndex = vertexLoop / 2;
			
			if (primLoop > 0 || vertexLoop > 0)
			{
			    if (gsnBind == PFGS_PER_VERTEX)
				nIndex ++;

			    if (gscBind == PFGS_PER_VERTEX)
				cIndex ++;
			}
			
			break;
			
		    case 1:
		    	vIndex = (vertexLoop / 2) + 1;
		    	break;
		    }
		}
		else if (primType == PFGS_FLAT_TRIFANS)
		{
		    switch (vertexLoop % 3)
		    {
		    case 0:
			vIndex = start;

    	    	    	if (primLoop > 0 || vertexLoop > 0)
			{
	    		    if (gsnBind == PFGS_PER_VERTEX)
				nIndex ++;

			    if (gscBind == PFGS_PER_VERTEX)
				cIndex ++;
			}
			
			break;
			
		    case 1:
			vIndex = start + (vertexLoop / 3) + 1;
			break;

		    case 2:
			vIndex = start + (vertexLoop / 3) + 2;
			break;
		    }		    
		}
		else if (primType == PFGS_FLAT_TRISTRIPS)
		{
		    switch ((vertexLoop / 3) % 2)
		    {
		    case 0:
		    	
			// Handle even triangles - no flip	    
	    		switch (vertexLoop % 3)
			{
			case 0:
			    vIndex = start + (vertexLoop / 3);

    	    	    	    if (primLoop > 0 || vertexLoop > 0)
			    {
	    			if (gsnBind == PFGS_PER_VERTEX)
				    nIndex ++;

				if (gscBind == PFGS_PER_VERTEX)
				    cIndex ++;
			    }

			    break;

			case 1:
			    vIndex = start + (vertexLoop / 3) + 1;
			    break;

			case 2:
			    vIndex = start + (vertexLoop / 3) + 2;
			    break;
			}

			break;
			
		    case 1:
		    	
			// Handle odd triangles - flip 1st, 2nd tris
			switch (vertexLoop % 3)
			{
			case 0:
			    vIndex = start + (vertexLoop / 3) + 1;

    	    	    	    if (primLoop > 0 || vertexLoop > 0)
			    {
	    			if (gsnBind == PFGS_PER_VERTEX)
				    nIndex ++;

				if (gscBind == PFGS_PER_VERTEX)
				    cIndex ++;
			    }

			    break;

			case 1:
			    vIndex = start + (vertexLoop / 3);
			    break;

			case 2:
			    vIndex = start + (vertexLoop / 3) + 2;
			    break;
			}
		    
		    	break;
		    }
		}
	    }
	    
	    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	    {
	    	if (gstcBind[loop] == PFGS_PER_VERTEX)
	    	    tcIndex[loop] = vIndex;
	    }
	
    	    vertex = new _pfdUniqueVertex(numAttributeTypes);
	    
	    if (vIndices)
	    	vertex->addAttribute(_pfdVertexAttribute(vertices[vIndices[vIndex]]));
	    else
	    	vertex->addAttribute(_pfdVertexAttribute(vertices[vIndex]));

	    vertex->setVertexAttribute(vertex->getNumAttributes() - 1);

	    if (nBind != PFGS_OFF)
	    {
		if (nIndices)
		    vertex->addAttribute(_pfdVertexAttribute(normals[nIndices[nIndex]]));
		else
		    vertex->addAttribute(_pfdVertexAttribute(normals[nIndex]));

		vertex->setNormalAttribute(vertex->getNumAttributes() - 1);
	    }

	    if (cBind != PFGS_OFF)
	    {
		if (cIndices)
		    vertex->addAttribute(_pfdVertexAttribute(colors[cIndices[cIndex]]));
		else
		    vertex->addAttribute(_pfdVertexAttribute(colors[cIndex]));

		vertex->setColorAttribute(vertex->getNumAttributes() - 1);
	    }

	    for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	    {
		if (tcBind[loop] != PFGS_OFF)
		{
		    if (tcIndices[loop])
		    {
			vertex->addAttribute(_pfdVertexAttribute(
			    texCoords[loop][tcIndices[loop][tcIndex[loop]]]));
		    }
		    else
		    {
			vertex->addAttribute(_pfdVertexAttribute(
			    texCoords[loop][tcIndex[loop]]));
		    }

		    vertex->setTexCoordAttribute(loop, 
		    vertex->getNumAttributes() - 1);
		}
	    }

	    gridVertex = vertexGrid->findVertex(vertex);

	    if (gridVertex == NULL)
	    {
		vertexGrid->addVertex(vertex);

		// Set new index for vertex
		poolIndices[numVerts] = vertexPool->getNumVertices();
		vertex->setIndex(vertexPool->getNumVertices());

		vertexPool->addVertex(vertex);
	    }
	    else
	    {
	    	// Throw index into list
	    	poolIndices[numVerts] = gridVertex->getIndex();
		
		delete vertex;
	    }
	    
	    numVerts ++;

	    // Update indices based upon binds and prim type
	    if (primType != PFGS_FLAT_LINESTRIPS
	    	&& primType != PFGS_FLAT_TRISTRIPS 
	    	&& primType != PFGS_FLAT_TRIFANS)
	    {
	    	vIndex ++;
		
	    	if (gsnBind == PFGS_PER_VERTEX)
	    	    nIndex ++;

	    	if (gscBind == PFGS_PER_VERTEX)
	    	    cIndex ++;
	    }
	}
	
	if (primType == PFGS_FLAT_LINESTRIPS)
	    start += (length / 2) + 1;
	else if (primType == PFGS_FLAT_TRIFANS 
	    || primType == PFGS_FLAT_TRISTRIPS)
	    start += (length / 3) + 2;

	if (gsnBind == PFGS_PER_PRIM)
	    nIndex ++;

	if (gscBind == PFGS_PER_PRIM)
	    cIndex ++;
    }
    
    // Determine max length
    maxLength = 0;
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    {
    	length = getPrimLength(_geoSet, primLoop);
	
	if (primType == PFGS_FLAT_LINESTRIPS)
	    length = 2;
	else if (primType == PFGS_FLAT_TRIFANS
	    || primType == PFGS_FLAT_TRISTRIPS)
	    length = 3;
	
	if (length > maxLength)
	    maxLength = length;
    }
    
    // Fill grid with primitives
    indices = new unsigned int[maxLength];
    iStart = 0;
    
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
    {
    	length = getPrimLength(_geoSet, primLoop);
    	
    	if (primType == PFGS_FLAT_LINESTRIPS)
	{
	    length = (length - 1);
	    
	    for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
	    {
	    	indices[0] = poolIndices[iStart + (vertexLoop * 2)];
		indices[1] = poolIndices[iStart + (vertexLoop * 2) + 1];
		
		primitive = new _pfdIndexedPrimitive(
		    _pfdIndexedPrimitive::Line, vertexPool, indices, 2);

	    	addPrimitive(primitive);
	    }
	    
	    iStart += (length * 2);
	}
	else if (primType == PFGS_FLAT_TRIFANS
	    || primType == PFGS_FLAT_TRISTRIPS)
	{
    	    length = (length - 2);
	    
	    for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
	    {
	    	indices[0] = poolIndices[iStart + (vertexLoop * 3)];
		indices[1] = poolIndices[iStart + (vertexLoop * 3) + 1];
		indices[2] = poolIndices[iStart + (vertexLoop * 3) + 2];
		
	    	primitive = new _pfdIndexedPrimitive(
		    _pfdIndexedPrimitive::Triangle, vertexPool, indices, 3);

	    	addPrimitive(primitive);
	    }
	    
	    iStart += (length * 3);
	}
	else
	{
	    for (vertexLoop = 0; vertexLoop < length; vertexLoop ++)
	    	indices[vertexLoop] = poolIndices[iStart + vertexLoop];

	    primitive = new _pfdIndexedPrimitive(
		_pfdIndexedPrimitive::convertPrimType(primType), vertexPool, 
		indices, length);

	    addPrimitive(primitive);

	    iStart += length;
	}
    }
    
    delete []indices;
    delete []poolIndices;
}

void _pfdUniqueVertexGeometry::addGeom_UVGeometry(
    _pfdUniqueVertexGeometry *_geometry)
{
    _pfdIndexedPrimGridIter *gPrimIterator;
    _pfdIndexedPrimitive *primitive, *gPrimitive;
    _pfdUniqueVertexList *gVertexPool;
    _pfdUniqueVertex *gVertex;
    
    unsigned int *vertexMap, *index, loop, maxLength;

    // Add all vertices from geometry into vertex list 
    gVertexPool = _geometry->getVertexPool();
    
    vertexMap = new unsigned int[gVertexPool->getNumVertices()];
    
    for (loop = 0; loop < gVertexPool->getNumVertices(); loop ++)
    {
    	gVertex = gVertexPool->getVertex(loop)->clone();
	vertexMap[loop] = addVertex(gVertex);
    }
    
    gPrimIterator = _geometry->getPrimitiveGrid()->getIterator();
    
    // Compute max length
    maxLength = 0;
    
    while (gPrimIterator->next())
    {
    	gPrimitive = gPrimIterator->getPrimitive();
	
	if (gPrimitive->getLength() > maxLength)
	    maxLength = gPrimitive->getLength();
    }
    
    index = new unsigned int[maxLength];
    
    // Create new primitives with correct indices into new vertex pool
    // based upon old primitives
    gPrimIterator->reset();
    
    while (gPrimIterator->next())
    {
    	gPrimitive = gPrimIterator->getPrimitive();
	
	for (loop = 0; loop < gPrimitive->getLength(); loop ++)
	    index[loop] = vertexMap[gPrimitive->getIndex(loop)];
	    
	primitive = new _pfdIndexedPrimitive(gPrimitive->getType(), 
	    vertexPool, index, gPrimitive->getLength());
	
	addPrimitive(primitive);
    }

    delete []vertexMap;    
    delete []index;
    
    delete gPrimIterator;
}

unsigned int _pfdUniqueVertexGeometry::addVertex(_pfdUniqueVertex *_vertex)
{
    _pfdUniqueVertex *gridVertex;
    unsigned int index;
    
    // Check for vertex already in pool...
    gridVertex = vertexGrid->findVertex(_vertex);

    if (gridVertex == NULL)
    {
	vertexGrid->addVertex(_vertex);

	// Set new index for vertex
	index = vertexPool->getNumVertices();
	_vertex->setIndex(index);

	vertexPool->addVertex(_vertex);
    }
    else
    {
	// Throw index into list
	index = gridVertex->getIndex();
	delete _vertex;
    }
    
    return index;
}

void _pfdUniqueVertexGeometry::addPrimitive(_pfdIndexedPrimitive *_prim)
{
    // Just add to primitive grid for now
    primGrid->addPrimitive(_prim);
}

void _pfdUniqueVertexGeometry::clearGeometry()
{
    _pfdIndexedPrimGridIter *iterator;
    unsigned int loop;

    // Delete primitives, vertices, and data containers.
    if (parent == NULL)
    {
    	// If this is top of hierarchy, delete vertices and primitives
        if (vertexPool != NULL) 
	{
	    for (loop = 0; loop < vertexPool->getNumVertices(); loop ++)
		delete (vertexPool->getVertex(loop));
	}

	// Delete container objects also
	// These are copied into children, so only delete them here
	if (vertexPool)
	{
	    delete vertexPool;
	    vertexPool = NULL;
	}

	if (vertexGrid)
	{
	    delete vertexGrid;
	    vertexGrid = NULL;
	}
    }
    
    // Can delete these in all, since regenerated per geometry.
    if (primPool)
    {
    	delete primPool;
	primPool = NULL;
    }

    if (primGrid)
    {
    	iterator = primGrid->getIterator();

	while (iterator->next())
	    delete (iterator->getPrimitive());

	delete iterator;

	delete primGrid;
	primGrid = NULL;
    }

    // Clear out attribute information
    if (attributeType)
    {
	for (loop = 0; loop < numAttributeTypes; loop ++)
	    delete attributeType[loop];

	delete []attributeType;
	attributeType = NULL;
    }
}

// _pfdUniqueVertexGeometry static convenience functions
int _pfdUniqueVertexGeometry::getPrimLength(pfGeoSet *_geoSet, int _primIndex)
{
    int primType = _geoSet->getPrimType();

    switch (primType)
    {
    case PFGS_POINTS:
    	return 1;
    case PFGS_LINES:
    	return 2;
    case PFGS_TRIS:
    	return 3;
    case PFGS_QUADS:
    	return 4;
    case PFGS_LINESTRIPS:
    case PFGS_FLAT_LINESTRIPS:
    case PFGS_TRISTRIPS:
    case PFGS_FLAT_TRISTRIPS:
    case PFGS_TRIFANS:
    case PFGS_FLAT_TRIFANS:
    case PFGS_POLYS:
    	return _geoSet->getPrimLength(_primIndex);
    }

    return 0;
}

void _pfdUniqueVertexGeometry::getPrimName(int _primType, char *_primName)
{ 
    switch (_primType)
    {
    case PFGS_POINTS:
    	strcpy(_primName, "points");
    	break;
    case PFGS_LINES:
    	strcpy(_primName, "lines");
    	break;
    case PFGS_LINESTRIPS:
    	strcpy(_primName, "line strips");
	break;
    case PFGS_FLAT_LINESTRIPS:
    	strcpy(_primName, "flat line strips");
    	break;
    case PFGS_TRIS:
    	strcpy(_primName, "triangles");
    	break;
    case PFGS_TRISTRIPS:
    	strcpy(_primName, "triangle strips");
	break;
    case PFGS_FLAT_TRISTRIPS:
    	strcpy(_primName, "flat triangle strips");
	break;
    case PFGS_QUADS:
    	strcpy(_primName, "quads");
    	break;	
    case PFGS_TRIFANS:
    	strcpy(_primName, "triangle fans");
	break;
    case PFGS_FLAT_TRIFANS:
    	strcpy(_primName, "flat triangle fans");
    	break;
    case PFGS_POLYS:
    	strcpy(_primName, "polygons");
    	break;
    default:
    	strcpy(_primName, "ERROR -- invalid prim type!\n");
	break;
    }
}

int _pfdUniqueVertexGeometry::countTotalVertices(pfGeoSet *_geoSet)
{
    int totalVertices, numPrims, primLoop;

    numPrims = _geoSet->getNumPrims();

    totalVertices = 0;
    for (primLoop = 0; primLoop < numPrims; primLoop ++)
	totalVertices += getPrimLength(_geoSet, primLoop);

    return totalVertices;
}

int _pfdUniqueVertexGeometry::vertexAttrLength(pfGeoArray *_geoArray)
{
    unsigned int *indices, maxIndex;
    int totalVertices, vertexLoop;

    indices = (unsigned int*) _geoArray->getIndexArray();

    if (indices)
    {
    	totalVertices = countTotalVertices(_geoArray);

	maxIndex = 0;
	for (vertexLoop = 0; vertexLoop < totalVertices; vertexLoop ++)
	{
	    maxIndex = (indices[vertexLoop] > maxIndex) 
		? indices[vertexLoop] : maxIndex;
	}

	return maxIndex + 1;
    }
    else
    	return countTotalVertices(_geoArray);
}

// _pfdUniqueVertexGeometryList ////////////////

_pfdUniqueVertexGeometryList::_pfdUniqueVertexGeometryList()
{
    size = 10;
    geometries = 0;

    geometry = new _pfdUniqueVertexGeometry*[size];
}

_pfdUniqueVertexGeometryList::_pfdUniqueVertexGeometryList(unsigned int _size)
{
    size = _size;
    geometries = 0;
    
    geometry = new _pfdUniqueVertexGeometry*[size];
}

void _pfdUniqueVertexGeometryList::addGeometry(pfGeoSet *_geoSet)
{
    unsigned int loop;
    
    // Determine if this geoSet can be added to an existing UVG, 
    // or needs a new UVG.
    for (loop = 0; loop < geometries; loop ++)
    {
    	if (geometry[loop]->compareGeometry(_geoSet))
	{
	    geometry[loop]->addGeometry(_geoSet);
	    return;
	}
    }
    
    this->addGeometry(new _pfdUniqueVertexGeometry(_geoSet));
}

void _pfdUniqueVertexGeometryList::addGeometry(_pfdUniqueVertexGeometry *_geom)
{
    _pfdUniqueVertexGeometry **newGeometry;
    unsigned int loop;

    if (geometries >= size)
    {
	size *= 2;
	newGeometry = new _pfdUniqueVertexGeometry*[size];

	for (loop = 0; loop < geometries; loop ++)
	    newGeometry[loop] = geometry[loop];

	delete []geometry;

	geometry = newGeometry;
    }

    geometry[geometries] = _geom;
    geometries ++;
}

_pfdUniqueVertexGeometry* _pfdUniqueVertexGeometryList::findGeometry(
    _pfdUniqueVertexGeometry *_geom) const
{
    int loop;

    for (loop = 0; loop < geometries; loop ++)
    {
	if (_geom == geometry[loop])
	    return geometry[loop];
    }

    return NULL;
}

// Functions ///////////////////////////

// MergeGraph and related functions ////////////

// Overall steps for this operation:
// 1) Merge all geoSets from static subgraphs together

extern PFDUDLLEXPORT pfNode* 
pfdMergeGraph(pfNode *node, unsigned int flags)
{
    pfNode *root, *child;
    pfGroup *group, *newGroup;
    
    int numChildren, loop;
    
    if (!(flags & PFD_MERGE_GEOSETS))
    	return node;
    
    // Check if this is a static sub graph, and if so, merge
    if (_pfdIsStaticGraph(node, flags))
    {
    	root = _pfdMergeGeoSets(node, flags);
	return root;
    }
    else
    {
    	// If not, try merge on children
	if (node->isOfType(pfGroup::getClassType()))
	{
	    group = (pfGroup*) node;

	    newGroup = (pfGroup*) _pfdCleanClone(group);

	    numChildren = group->getNumChildren();

	    for (loop = 0; loop < numChildren; loop ++)
    	    {
		child = pfdMergeGraph(group->getChild(loop), flags);
		newGroup->addChild(child);
	    }

	    return newGroup;
	}
	else
	{
	    // This shouldn't happen, but just in case... (maybe light sources?)
	    pfNotify(PFNFY_WARN, PFNFY_USAGE, 
        	"Non-static graph not rooted by group node.");
	    return node;
	}
    }
}

// Determine, based upon flags, if this node is root of a static graph
ushort _pfdIsStaticGraph(pfNode *node, unsigned int flags)
{
    pfSwitch *switchNode;
    pfGroup *group;
    pfNode *child;
    
    int numChildren, loop, value;
    
    // IMPROVE: note flags which allow treating dynamic node roots
    // as static subgraphs
    if (node->isOfType(pfSwitch::getClassType()))
    {
    	// If not treated as static, return false
	// Else, use the selected subgraph
    	if (!(flags & PFD_STATIC_SWITCHES))
	    return FALSE;
	else
	{
	    switchNode = (pfSwitch*) node;
	    
	    value = (int) switchNode->getVal();
	    
	    if (value == PFSWITCH_OFF)
	    	return TRUE;
	    else if (value == PFSWITCH_ON)
	    {
	    	numChildren = switchNode->getNumChildren();
		
		for (loop = 0; loop < numChildren; loop ++)
		{
		    child = switchNode->getChild(loop);

		    if (_pfdIsStaticGraph(child, flags) == FALSE)
	    		return FALSE;
		}

		// All subgraphs were static - this is static also
		return TRUE;
	    }
	    else 
	    {
	    	child = switchNode->getChild(value);
		return (_pfdIsStaticGraph(child, flags));
	    }
	}
    }
    else if (node->isOfType(pfLOD::getClassType()))
    {
    	if (!(flags & PFD_STATIC_LODS))
    	    return FALSE;
	else
	{
	    group = (pfGroup*) node;
	    
	    // For static LODs, use highest LOD level
	    child = group->getChild(0);
	    
	    if (child && _pfdIsStaticGraph(child, flags) == FALSE)
	    	return FALSE;
	    
	    return TRUE;
	}
    }
    else if (node->isOfType(pfSequence::getClassType()))
    {
    	if (!(flags & PFD_STATIC_SEQUENCES))
	    return FALSE;
	else
	{
	    group = (pfGroup*) node;
	    
	    // For static LODs, use highest LOD level
	    child = group->getChild(0);
	    
	    if (child && _pfdIsStaticGraph(child, flags) == FALSE)
	    	return FALSE;
		
	    return TRUE;
	}
    }
    else if (node->isOfType(pfMorph::getClassType()))
    	return FALSE;
    else if (node->isOfType(pfDCS::getClassType()))
    	return FALSE;
    else if (node->isOfType(pfSCS::getClassType()))
    	return FALSE;
    else if (node->isOfType(pfGroup::getClassType()))
    {
	group = (pfGroup*) node;

	numChildren = group->getNumChildren();

	for (loop = 0; loop < numChildren; loop ++)
	{
	    child = group->getChild(loop);

	    if (_pfdIsStaticGraph(child, flags) == FALSE)
	    	return FALSE;
	}

	// All subgraphs were static - this is static also
	return TRUE;
    }
    else
    {
    	// Node must be geometry or ???
    	return TRUE;
    }
}

// Overall steps for this operation:
// 1) Collect all geoSets in subgraph into list
// 2) Merge into fewest possible uvGeom structures as possible
// 3) Output a new node with geometry as children.

pfNode* _pfdMergeGeoSets(pfNode *node, unsigned int flags)
{
    _pfdUniqueVertexGeometryList **uvGeomLists, **newGeomLists, *uvGeomList;
    _pfdUniqueVertexGeometry *geometry;

    pfList *geoSetList;
    pfGroup *root;
    pfGeode *geode;
    pfGeoSet *geoSet;

    char timeString[PF_MAXSTRING];    
    double startTime;
    unsigned int numGeomLists, maxGeomLists;
    unsigned int geoSetCount, loop, innerLoop;
    ushort outputGeoArrays, addedGeometry;
    
    startTime = pfGetTime();
    
    // Assume this is a static subgraph (mergeGraph, above, checks), 
    // so we can obliterate any graph structure
    geoSetList = new pfList(sizeof(pfGeoSet*), 10);
    _pfdCollectGeoSets(node, geoSetList, flags);
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"Merging GeoSets ------------------------------");
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"  - Input Subgraph: ==========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - GeoSets:         %d", 
    	geoSetList->getNum());
    
    // Now merge into as few uvGeoms as possible
    uvGeomList = new _pfdUniqueVertexGeometryList();

    maxGeomLists = 10;
    uvGeomLists = new _pfdUniqueVertexGeometryList*[maxGeomLists];
    
    numGeomLists = 0;

    outputGeoArrays = FALSE;
    
    for (loop = 0; loop < geoSetList->getNum(); loop ++)
    {
    	if (loop % 10 == 0)
	{
	    pfNotify(PFNFY_INTERNAL_DEBUG, PFNFY_PRINT, 
	    	"      = Merging geoset %d / %d", 
		loop + 1, geoSetList->getNum());
	}
    
    	geoSet = (pfGeoSet*) geoSetList->get(loop);
	addedGeometry = FALSE;
	
	if (geoSet->isOfType(pfGeoArray::getClassType()))
	    outputGeoArrays = TRUE;

	// IMPROVE: Not handling in graph transformations -- flatten first?
    	for (innerLoop = 0; innerLoop < numGeomLists; innerLoop ++)
	{
	    if (uvGeomLists[innerLoop]->getGeometry(0)->compareGeometry(geoSet))
	    {
	    	uvGeomLists[innerLoop]->addGeometry(
		    new _pfdUniqueVertexGeometry(geoSet));
		addedGeometry = TRUE;
		break;
	    }
	}
	
	if (addedGeometry == FALSE)
	{
	    if (numGeomLists >= maxGeomLists)
	    {
	    	maxGeomLists *= 2;
	    	newGeomLists = new _pfdUniqueVertexGeometryList*[maxGeomLists];
		
		for (innerLoop = 0; innerLoop < numGeomLists; innerLoop ++)
		    newGeomLists[innerLoop] = uvGeomLists[innerLoop];
		
		delete []uvGeomLists;
		
		uvGeomLists = newGeomLists;
	    }
	    
	    uvGeomLists[numGeomLists] = new _pfdUniqueVertexGeometryList();
	    uvGeomLists[numGeomLists]->addGeometry(
	    	new _pfdUniqueVertexGeometry(geoSet));
	    numGeomLists ++;
	}
    }
    
    pfDelete(geoSetList);
    
    // Generate uvGeomList from list of lists.
    for (loop = 0; loop < numGeomLists; loop ++)
    {
    	pfNotify(PFNFY_INTERNAL_DEBUG, PFNFY_PRINT, 
	    "      = Building geometry %d / %d", loop + 1, numGeomLists);
    	uvGeomList->addGeometry(new _pfdUniqueVertexGeometry(
	    uvGeomLists[loop]));
	    
	for (innerLoop = 0; innerLoop < uvGeomLists[loop]->getNumGeometries(); 
	    innerLoop ++)
	{
	    delete (uvGeomLists[loop]->getGeometry(innerLoop));
	}
    }
    
    // Finally, generate a new subgraph with all geometry
    // IMPROVE - may need to copy traversal masks, functions...
    root = new pfGroup();
    geoSetCount = 0;
    
    // Override determined value if flag present
    if (flags & PFD_OUTPUT_GEOSETS)
    	outputGeoArrays = FALSE;
    else if (flags & PFD_OUTPUT_GEOARRAYS)
    	outputGeoArrays = TRUE;

    for (loop = 0; loop < uvGeomList->getNumGeometries(); loop ++)
    {
    	if (outputGeoArrays)
	{
    	    pfNotify(PFNFY_INTERNAL_DEBUG, PFNFY_PRINT, 
	    	"      = Generating pfGeoArrays for geometry %d / %d", 
		loop + 1, uvGeomList->getNumGeometries());
	}
	else
	{
    	    pfNotify(PFNFY_INTERNAL_DEBUG, PFNFY_PRINT, 
	    	"      = Generating pfGeoSets for geometry %d / %d", 
		loop + 1, uvGeomList->getNumGeometries());
	}
	
    	geometry = uvGeomList->getGeometry(loop);
	
	if (flags & PFD_OUTPUT_INDEXED)
	    geometry->setIndexMode(TRUE);
	else
	    geometry->setIndexMode(FALSE);

	if (outputGeoArrays)
	    geoSetList = geometry->makeGeoArrays();
	else
	    geoSetList = geometry->makeGeoSets();

	geoSetCount += geoSetList->getNum();

	// Now add each geoSet to a geode 
	geode = new pfGeode();

	for (innerLoop = 0; innerLoop < geoSetList->getNum(); innerLoop ++)
	    geode->addGSet((pfGeoSet*) geoSetList->get(innerLoop));

	root->addChild(geode);

	// Don't forget to clean up memory
	delete geometry;
	pfDelete(geoSetList);
    }
    
    // Print out stats
    timeToString(pfGetTime() - startTime, timeString);
    
    pfNotify(PFNFY_INFO, PFNFY_PRINT, 
    	"  - Output Subgraph: =========================");
    pfNotify(PFNFY_INFO, PFNFY_MORE, "    - Geometries:      %d", 
    	uvGeomList->getNumGeometries());
    
    if (outputGeoArrays)
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - GeoArrays:       %d",
	    geoSetCount);
    }
    else
    {
    	pfNotify(PFNFY_INFO, PFNFY_MORE, "    - GeoSets:         %d",
	    geoSetCount);
    }
    
    pfNotify(PFNFY_INFO, PFNFY_MORE, "  - Time:              %s",
    	timeString);
    
    // Clean up memory.
    delete uvGeomList;
    
    for (loop = 0; loop < numGeomLists; loop ++)
    	delete uvGeomLists[loop];
    
    delete []uvGeomLists;
    
    return root;
}

void _pfdCollectGeoSets(pfNode *node, pfList *geoSetList, unsigned int flags)
{
    pfNode *child;
    pfGroup *group;
    pfSwitch *switchNode;
    pfGeode *geode;
    pfGeoSet *geoSet;

    int loop, numChildren, numGeoSets, value;
    
    if (node->isOfType(pfSwitch::getClassType()) 
    	&& (flags & PFD_STATIC_SWITCHES))
    {
    	switchNode = (pfSwitch*) node;
	
	value = (int) switchNode->getVal();
	
	if (value == PFSWITCH_OFF)
	    return;
	else if (value == PFSWITCH_ON)
	{
	    numChildren = switchNode->getNumChildren();

	    for (loop = 0; loop < numChildren; loop ++)
	    {
		child = switchNode->getChild(loop);
		_pfdCollectGeoSets(child, geoSetList, flags);
	    }
	}
	else
	{
	    child = switchNode->getChild(value);
	    _pfdCollectGeoSets(child, geoSetList, flags);	
	}
    }
    else if (node->isOfType(pfLOD::getClassType()) 
    	&& (flags & PFD_STATIC_LODS))
    {
    	group = (pfGroup*) node;
	
	child = group->getChild(0);
	
	if (child)
	    _pfdCollectGeoSets(child, geoSetList, flags);    
    }
    else if (node->isOfType(pfSequence::getClassType()) 
    	&& (flags & PFD_STATIC_SEQUENCES))
    {
    	group = (pfGroup*) node;
	
	child = group->getChild(0);
	
	if (child)
	    _pfdCollectGeoSets(child, geoSetList, flags);    
    }
    else if (node->isOfType(pfGroup::getClassType()))
    {
	group = (pfGroup*) node;

	numChildren = group->getNumChildren();

	for (loop = 0; loop < numChildren; loop ++)
	{
	    child = group->getChild(loop);
	    _pfdCollectGeoSets(child, geoSetList, flags);
	}
    }
    else if (node->isOfType(pfGeode::getClassType()))
    {
	geode = (pfGeode*) node;

	numGeoSets = geode->getNumGSets();

	// Add geo arrays to list
	for (loop = 0; loop < numGeoSets; loop ++)
	{
	    geoSet = geode->getGSet(loop);
	    geoSetList->add(geoSet);
	}
    }
}

// stripGraph and related functions /////////

extern PFDUDLLEXPORT pfNode* 
pfdStripGraph(pfNode *node, unsigned int cacheLength, 
    unsigned int flags)
{
    pfList *geoSetList;
    pfNode *child, *newChild;
    pfGroup *group, *newGroup;
    pfGeode *geode, *newGeode;
    pfGeoSet *geoSet;

    int loop, geoSetLoop, numChildren, numGeoSets;

    if (node->isOfType(pfGroup::getClassType()))
    {
	group = (pfGroup*) node;

	// Clone group, but remove all children.
	newGroup = (pfGroup*) _pfdCleanClone(group);

	numChildren = group->getNumChildren();

	for (loop = 0; loop < numChildren; loop ++)
	{
	    child = group->getChild(loop);
	    newChild = pfdStripGraph(child, cacheLength, flags);

	    newGroup->addChild(newChild);
	}

	return newGroup;
    }
    else if (node->isOfType(pfGeode::getClassType()))
    {
    	geode = (pfGeode*) node;
	
	newGeode = (pfGeode*) _pfdCleanClone(geode);

	numGeoSets = geode->getNumGSets();

	for (loop = 0; loop < numGeoSets; loop ++)
	{
	    geoSet = geode->getGSet(loop);
	    geoSetList = _pfdStripGeoSet(geoSet, cacheLength, flags);

	    for (geoSetLoop = 0; geoSetLoop < geoSetList->getNum(); 
	    	geoSetLoop ++)
	    	newGeode->addGSet((pfGeoSet*) geoSetList->get(geoSetLoop));

	    pfDelete(geoSetList);
	}

	return newGeode;
    }
    
    // No changes - just return node
    return node;
}

pfNode* _pfdCleanClone(pfNode *node)
{
    pfNode *child;
    pfGroup *group, *newGroup;
    pfGeode *geode, *newGeode;
    pfNodeTravFuncType preTravFunc, postTravFunc;
    unsigned int numChildren, loop;
    
    // Create new node of same type but without children
    if (node->isOfType(pfGroup::getClassType()))
    {
    	group = (pfGroup*) node;
	
	newGroup = (pfGroup*) (group->clone(0));
	numChildren = newGroup->getNumChildren();

	for (loop = 0; loop < numChildren; loop ++)
	{
	    child = newGroup->getChild(0);
	    newGroup->removeChild(child);
	}

	return newGroup;
    }
    else if (node->isOfType(pfGeode::getClassType()))
    {
    	geode = (pfGeode*) node;
	
	// Create new geode with same parameters as original geode
    	newGeode = new pfGeode();
	newGeode->setName(geode->getName());

	// IMPROVE - not handling ISECT traversal data
	//newGeode->setTravMask(PFTRAV_ISECT, geode->getTravMask(PFTRAV_ISECT), 
	//    PF_SELF, PF_SET);
	//geode->getTravFunc(PFTRAV_ISECT, preTravFunc, postTravFunc);
	//newGeode->setTravFunc(PFTRAV_ISECT, preTravFunc, postTravFunc);

	// Preserve traversal masks and functions
	newGeode->setTravMask(PFTRAV_APP, geode->getTravMask(PFTRAV_APP), 
	PFTRAV_SELF, PF_SET);
	geode->getTravFuncs(PFTRAV_APP, &preTravFunc, &postTravFunc);
	newGeode->setTravFuncs(PFTRAV_APP, preTravFunc, postTravFunc);

	newGeode->setTravMask(PFTRAV_CULL, geode->getTravMask(PFTRAV_CULL), 
	PFTRAV_SELF, PF_SET);
	geode->getTravFuncs(PFTRAV_CULL, &preTravFunc, &postTravFunc);
	newGeode->setTravFuncs(PFTRAV_CULL, preTravFunc, postTravFunc);

	newGeode->setTravMask(PFTRAV_DRAW, geode->getTravMask(PFTRAV_DRAW), 
	PFTRAV_SELF, PF_SET);
	geode->getTravFuncs(PFTRAV_DRAW, &preTravFunc, &postTravFunc);
	newGeode->setTravFuncs(PFTRAV_DRAW, preTravFunc, postTravFunc);
	
    	return newGeode;
    }
    
    return node->clone(0);
}

pfList* _pfdStripGeoSet(pfGeoSet *geoSet, unsigned int cacheLength, 
    unsigned int flags)
{
    _pfdUniqueVertexGeometry *geometry;
    _pfdIndexedPrimList::ReorderMode reorderMode;
    
    pfList *geoSetList;
    int primType;
    
    // Determine the operations to be performed based upon incoming flags
    // and the primitive type of the geometry.
    primType = geoSet->getPrimType();
    geometry = new _pfdUniqueVertexGeometry(geoSet);
    
    switch (primType)
    {
    case PFGS_POINTS:
    case PFGS_LINES:
    case PFGS_TRIS:
    case PFGS_QUADS:
    	if (flags & PFD_STRIP_UNSTRIPPED_PRIMITIVES)
    	    geometry->strip();
	break;

    case PFGS_LINESTRIPS:
    case PFGS_FLAT_LINESTRIPS:
    case PFGS_TRISTRIPS:
    case PFGS_FLAT_TRISTRIPS:
    case PFGS_POLYS:
    case PFGS_TRIFANS:
    case PFGS_FLAT_TRIFANS:
	if (flags & PFD_UNSTRIP_STRIPPED_PRIMITIVES)
	    geometry->unstrip();
    	if (flags & PFD_STRIP_STRIPPED_PRIMITIVES)
    	    geometry->strip();
	break;
    }
    
    // Setup reorder mode based upon flags, and reorder prims.
    if (flags & PFD_REORDER_CACHE_REUSE)
	reorderMode = _pfdIndexedPrimList::CacheReuse;
    else if (flags & PFD_REORDER_REDUCE_DEGENERATES)
	reorderMode = _pfdIndexedPrimList::ReduceDegenerates;
    else
	reorderMode = _pfdIndexedPrimList::NoReorder;
    
    geometry->reorderPrimitives(reorderMode, cacheLength);
    
    // Output to desired format
    if (flags & PFD_MERGE_TRISTRIPS)
	geometry->mergeStrips();

    if (flags & PFD_OUTPUT_INDEXED)
	geometry->setIndexMode(TRUE);
    else
	geometry->setIndexMode(FALSE);

    // Output to desired format and add to geode
    if (flags & PFD_OUTPUT_GEOARRAYS)
    	geoSetList = geometry->makeGeoArrays();
    else if (flags & PFD_OUTPUT_GEOSETS)
    	geoSetList = geometry->makeGeoSets();
    else if (geoSet->isOfType(pfGeoArray::getClassType()))
	geoSetList = geometry->makeGeoArrays();
    else
	geoSetList = geometry->makeGeoSets();
	
    // Clean up any memory...
    delete geometry;
    
    return geoSetList;
}

// Spatialization functions ////////////////////

// Overall steps for this operation
// 1) Breakup large geosets into several smaller geosets
// 2) Spatialize resulting scene graph

extern PFDUDLLEXPORT pfNode* 
pfdSpatializeGraph(pfNode *node, unsigned int octreeLevels, 
    unsigned int maxStripLength, unsigned int flags)
{
    // IMPROVE - handle zero better
    // Could use some heuristics for guessing good number of levels
    if (octreeLevels < 1)
    	octreeLevels = 1;
    
    // Compute geode size for breakup and spatialization
    // First breakup geodes if requested
    if (flags & PFD_BREAKUP_GEOSETS)
    	node = _pfdBreakupGraph(node, octreeLevels, maxStripLength, flags);
	
    if (flags & PFD_SPATIALIZE_GRAPH)
    	node = _pfdSpatializeSubgraph(node, flags);
    
    return node;
}

pfNode* _pfdBreakupGraph(pfNode *node, unsigned int octreeLevels,
    unsigned int maxStripLength, unsigned int flags)
{
    _pfdUniqueVertexGeometryList *geomList, *breakupList;
    _pfdUniqueVertexGeometry *geometry, *buGeometry;
    
    pfList *geoSetList;
    pfNode *child, *newChild;
    pfGroup *group, *newGroup;
    pfGeode *geode, *newGeode;
    pfGeoSet *geoSet;

    char timeString[PF_MAXSTRING];
    double startTime;
    unsigned int geodeCount, geoSetCount;
    int numChildren, numGeoSets, loop, geomLoop, geoSetLoop;
    ushort outputGeoArrays;

    if (node->isOfType(pfGroup::getClassType()))
    {
	group = (pfGroup*) node;

	newGroup = (pfGroup*) _pfdCleanClone(group);

	numChildren = group->getNumChildren();

	for (loop = 0; loop < numChildren; loop ++)
	{
	    child = group->getChild(loop);
	    newChild = _pfdBreakupGraph(child, octreeLevels, maxStripLength, 
	    	flags);

	    newGroup->addChild(newChild);
	}

	return newGroup;
    }
    else if (node->isOfType(pfGeode::getClassType()))
    {
    	startTime = pfGetTime();
	
	geode = (pfGeode*) node;
	numGeoSets = geode->getNumGSets();

	// Create new group node with children from breakup
	newGroup = new pfGroup();
	geomList = new _pfdUniqueVertexGeometryList();

	// Generate new list of separate geometries
	outputGeoArrays = FALSE;

	for (loop = 0; loop < numGeoSets; loop ++)
	{
	    geoSet = geode->getGSet(loop);

	    if (geoSet->isOfType(pfGeoArray::getClassType()))
	    	outputGeoArrays = TRUE;

	    geomList->addGeometry(geoSet);
	}

	pfNotify(PFNFY_INFO, PFNFY_PRINT, 
	    "Breaking up Geode ----------------------------");
	pfNotify(PFNFY_INFO, PFNFY_MORE, 
	    "  - Input Geode: =============================");
	pfNotify(PFNFY_INFO, PFNFY_MORE, 
	    "    - GeoSets:         %d", numGeoSets);

	if (flags & PFD_OUTPUT_GEOSETS)
    	    outputGeoArrays = FALSE;
	else if (flags & PFD_OUTPUT_GEOARRAYS)
	    outputGeoArrays = TRUE;

	geodeCount = 0;
	geoSetCount = 0;

	// For each UVG in list, generate geoSets and add to a geode.
	for (loop = 0; loop < geomList->getNumGeometries(); loop ++)
	{
	    geometry = geomList->getGeometry(loop);
	    breakupList = geometry->spatialize(octreeLevels, maxStripLength);

	    for (geomLoop = 0; geomLoop < breakupList->getNumGeometries(); geomLoop ++)
	    {
	    	// For each geometry in sub list, generate a new geode with 
		// geosets from that region.
	    	buGeometry = breakupList->getGeometry(geomLoop);

		if (flags & PFD_OUTPUT_INDEXED)
		    buGeometry->setIndexMode(TRUE);
		else
		    buGeometry->setIndexMode(FALSE);

		// Output to desired format and add to geode
		if (outputGeoArrays)
    	    	    geoSetList = buGeometry->makeGeoArrays();
		else 
    	    	    geoSetList = buGeometry->makeGeoSets();

		newGeode = (pfGeode*) _pfdCleanClone(geode);

		for (geoSetLoop = 0; geoSetLoop < geoSetList->getNum(); 
		    geoSetLoop ++)
		{
	    	    geoSet = (pfGeoSet*) geoSetList->get(geoSetLoop);
		    newGeode->addGSet(geoSet);

		    pfDelete(geoSet);
		    geoSetCount ++;
		}

		newGroup->addChild(newGeode);

		// Get rid of the geometry from the list.
		pfDelete(geoSetList);
		delete buGeometry;
		geodeCount ++;
	    }

	    // Delete the geometry and the list of broken geometries it created.
	    delete breakupList;
	    delete geometry;
	}	

	delete geomList;

	pfNotify(PFNFY_INFO, PFNFY_MORE, 
	    "  - Output Subgraph: =========================");
	pfNotify(PFNFY_INFO, PFNFY_MORE, 
	    "    - Geodes:          %d", geodeCount);
	pfNotify(PFNFY_INFO, PFNFY_MORE, 
	    "    - GeoSets:         %d", geoSetCount);
	    
	timeToString(pfGetTime() - startTime, timeString);
	pfNotify(PFNFY_INFO, PFNFY_MORE, 
	    "  - Time:              %s", timeString);

	// Replace this geode with the newly created group node.
	return newGroup;
    }
    
    return node;
}

pfNode* _pfdSpatializeSubgraph(pfNode *node, unsigned int flags)
{
    pfNode *newChild;
    pfGroup *group, *newGroup;
    pfSphere bound;
    
    unsigned int numChildren, loop;
    
    if (node->isOfType(pfGroup::getClassType())) 
    {
    	if (_pfdIsStaticGraph(node, flags))
	{
    	    // Determine max geode size
	    node->getBound(&bound);

	    // IMPROVE: using pfdSpatialize - use UVG octrees instead?
	    return pfdSpatialize((pfGroup*) node, 2.0f * bound.radius, 1);
	}
	else
	{
	    group = (pfGroup*) node;

	    newGroup = (pfGroup*) _pfdCleanClone(group);

	    numChildren = group->getNumChildren();

	    for (loop = 0; loop < numChildren; loop ++)
	    {
	    	newChild = _pfdSpatializeSubgraph(group->getChild(loop), 
		    flags);
	    	newGroup->addChild(newChild);
	    }

	    return newGroup;
	}
    }
    
    return node;
}
