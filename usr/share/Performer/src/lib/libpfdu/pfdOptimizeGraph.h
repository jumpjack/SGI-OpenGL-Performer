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
 * pfdOptimizeGraph.h
 *
 * $Revision: 1.6 $
 * $Date: 2005/01/21 22:09:25 $
 *
 */

#ifndef PFD_OPTIMIZEGRAPH_H
#define PFD_OPTIMIZEGRAPH_H

// Includes ////////////////////////////

#include <Performer/pf.h>
#include <Performer/pr/pfLinMath.h>

// Class Declarations //////////////////

class _pfdVertexAttrType;
class _pfdVertexAttribute;

class _pfdUniqueVertex;
class _pfdUniqueVertexList;
class _pfdUniqueVertexGrid;
class _pfdVertexCache;

class _pfdIndexedPrimitive;
class _pfdIndexedPrimList;
class _pfdIndexedPrimGridIter;
class _pfdIndexedPrimGrid;

class _pfdUniqueVertexGeometry;  // -> UniqueVertexGeom
class _pfdUniqueVertexGeometryList;  // -> UniqueVertexGeomList
//class _pfdUniqueVertexGeometryOctree; // For better spatialization???

// Constants ///////////////////////////

#define PFD_DEFAULT_CACHE_SIZE 20
#define MAX_PRIM_LENGTH_STAT 100

// Classes /////////////////////////////

class _pfdVertexAttrType
{
public:

    enum AttributeType
    {
    	Vertex,
	Normal,
	Color,
	TexCoord,
	Generic
    };

    _pfdVertexAttrType(char *_name, AttributeType _type, unsigned int _instance, 
    	unsigned int _size): type(_type), instance(_instance), size(_size)
    {
    	strcpy(name, _name);
    }
    
    _pfdVertexAttrType* clone()
    {
    	return new _pfdVertexAttrType((char*) name, type, instance, size);
    }
    
    char* getName() const { return (char*) name; }
    
    AttributeType getType() const { return type; }
    unsigned int getToken() const
    {
    	switch (type)
	{
	case Vertex:
	    return PFGA_COORD_ARRAY;
	case Normal:
	    return PFGA_NORMAL_ARRAY;
	case Color:
	    return PFGA_COLOR_ARRAY;
	case TexCoord:
	    return PFGA_TEX_ARRAY;
	case Generic:
	    return PFGA_GENERIC_ARRAY;
	}
	
	return PFGA_GENERIC_ARRAY;
    }
    
    unsigned int getInstance() const { return instance; }
    unsigned int getSize() const { return size; }
    
    ushort equals(_pfdVertexAttrType *_attrType)
    {
    	if (_attrType == this)
	    return TRUE;
	else if (_attrType == NULL)
	    return FALSE;
	
	if (strcmp(name, _attrType->getName()) != 0)
	    return FALSE;
	
	return ((type == _attrType->getType()) 
	    && (instance == _attrType->getInstance())
	    && (size == _attrType->getSize()));
    }

private:

    char name[PF_MAXSTRING];
    AttributeType type;
    int instance;  	    // Texture unit or generic attribute index
    
    int index;
    
    //int dataType;	    // Not used -- should be float, int, char, etc.
    int size;	    	    // Size of each element (1, 2, 3, 4)
};

class _pfdVertexAttribute
{
public:

    _pfdVertexAttribute() : length(0) {}

    _pfdVertexAttribute(float _values[], unsigned int _length)
    {
    	unsigned int loop;
	
    	length = (_length <= 4) ? _length : 4;
	
	for (loop = 0; loop < length; loop ++)
	    value[loop] = _values[loop];
    }
    
    _pfdVertexAttribute(float _x)
    {
    	value[0] = _x;
	value[1] = 0.0f;
	value[2] = 0.0f;
	value[3] = 1.0f;
	
	length = 1;
    }
    
    _pfdVertexAttribute(float _x, float _y)
    {
    	value[0] = _x;
	value[1] = _y;
	value[2] = 0.0f;
	value[3] = 1.0f;
	
	length = 2;
    }
    
    _pfdVertexAttribute(const pfVec2 &_vec)
    {
    	value[0] = _vec[0];
	value[1] = _vec[1];
	value[2] = 0.0f;
	value[3] = 1.0f;
	
	length = 2;	
    }
    
    _pfdVertexAttribute(float _x, float _y, float _z)
    {
    	value[0] = _x;
	value[1] = _y;
	value[2] = _z;
	value[3] = 1.0f;
	
	length = 3;
    }
    
    _pfdVertexAttribute(const pfVec3 &_vec)
    {
    	value[0] = _vec[0];
	value[1] = _vec[1];
	value[2] = _vec[2];
	value[3] = 1.0f;
	
	length = 3;
    }
    
    _pfdVertexAttribute(float _x, float _y, float _z, float _w)
    {
    	value[0] = _x;
	value[1] = _y;
	value[2] = _z;
	value[3] = _w;
	
	length = 4;
    }
    
    _pfdVertexAttribute(const pfVec4 &_vec)
    {
    	value[0] = _vec[0];
	value[1] = _vec[1];
	value[2] = _vec[2];
	value[3] = _vec[3];
	
	length = 4;	
    }
    
    float getValue(unsigned int _index) const
    {
    	if (_index < length)
	    return value[_index];
	
	return 0.0f;
    }
    
    unsigned int getLength() const { return length; }
    
    pfVec2 vector2() const { return pfVec2(value[0], value[1]); }
    pfVec3 vector3() const { return pfVec3(value[0], value[1], value[2]); }
    pfVec4 vector4() const { return pfVec4(value[0], value[1], value[2], value[3]); }
    
    ushort operator==(const _pfdVertexAttribute &_attr) const
    {
    	unsigned int loop;
	
	if (length != _attr.getLength())
	    return FALSE;
	    
	for (loop = 0; loop < length; loop ++)
	{

	    if (value[loop] != _attr.getValue(loop))
	    	return FALSE;
	}
	
	return TRUE;
    }
    
    ushort operator!=(const _pfdVertexAttribute &_attr) const
    {
    	unsigned int loop;
	
	if (length != _attr.getLength())
	    return TRUE;
	    
	for (loop = 0; loop < length; loop ++)
	{
	    if (value[loop] != _attr.getValue(loop))
	    	return TRUE;
	}
	
	return FALSE;
    }

private:

    float value[4];
    unsigned int length;
};

class _pfdUniqueVertex
{
public:
		
    _pfdUniqueVertex();
    _pfdUniqueVertex(unsigned int _numAttributes);
    
    ~_pfdUniqueVertex();
    
    _pfdUniqueVertex* clone()
    {
    	_pfdUniqueVertex *vertex;
	unsigned int loop;
	
    	vertex = new _pfdUniqueVertex(attributes);
	
	for (loop = 0; loop < attributes; loop ++)
	    vertex->addAttribute(attribute[loop]);
	
	vertex->setVertexAttribute(vertexAttr);
	vertex->setNormalAttribute(normalAttr);
	vertex->setColorAttribute(colorAttr);
	
	for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	    vertex->setTexCoordAttribute(loop, texCoordAttr[loop]);
    	
    	return vertex;
    }

    _pfdVertexAttribute getVertex() const 
    	{ return getAttribute((unsigned int) vertexAttr); }
    void setVertex(const _pfdVertexAttribute &_vertex) 
    	{ setAttribute(_vertex, (unsigned int) vertexAttr); }
    
    _pfdVertexAttribute getNormal() const 
    	{ return getAttribute((unsigned int) normalAttr); }
    void setNormal(const _pfdVertexAttribute &_normal) 
    	{ setAttribute(_normal, (unsigned int) normalAttr); }
    
    _pfdVertexAttribute getColor() const 
    	{ return getAttribute((unsigned int) colorAttr); }
    void setColor(const _pfdVertexAttribute &_color) 
    	{ setAttribute(_color, (unsigned int) colorAttr); }
    
    _pfdVertexAttribute getTexCoord(unsigned int _index) const 
    {
    	if (_index < PF_MAX_TEXTURES)
    	    return getAttribute((unsigned int) (texCoordAttr[_index]));
	
	return _pfdVertexAttribute();
    }
    
    void texCoord(unsigned int _index, const _pfdVertexAttribute &_texCoord) 
    {
    	if (_index < PF_MAX_TEXTURES)
    	    setAttribute(_texCoord, (unsigned int) (texCoordAttr[_index]));
    }
    
    _pfdVertexAttribute getAttribute(unsigned int _index) const
    {
    	if (_index < attributes)
	    return attribute[_index];
	
	return _pfdVertexAttribute();
    }
    
    void addAttribute(const _pfdVertexAttribute &_attr);
    
    void setAttribute(const _pfdVertexAttribute &_attr, unsigned int _index)
    {
    	if (_index < attributes)
	    attribute[_index] = _attr;
    }
    
    unsigned int getNumAttributes() const { return attributes; }

    unsigned int getIndex() const { return index; }
    void setIndex(unsigned int _value) { index = _value; }
    
    int getVertexAttribute() const { return vertexAttr; }
    void setVertexAttribute(int _value) { vertexAttr = _value; }
    
    int getNormalAttribute() const { return normalAttr; }
    void setNormalAttribute(int _value) { normalAttr = _value; }
    
    int getColorAttribute() const { return colorAttr; }
    void setColorAttribute(int _value) { colorAttr = _value; }
    
    int getTexCoordAttribute(unsigned int _index) const
    {
    	if (_index < PF_MAX_TEXTURES)
    	    return texCoordAttr[_index];
	    
	return -1;
    }
    
    void setTexCoordAttribute(unsigned int _index, int _value)
    {
    	if (_index < PF_MAX_TEXTURES)
    	    texCoordAttr[_index] = _value;
    }
    
    void addPrimitive(_pfdIndexedPrimitive *_primitive);
    _pfdIndexedPrimitive* getPrimitive(unsigned int _index);
    unsigned int getNumPrimitives() const;

    ushort equals(_pfdUniqueVertex *_vertex) const;

private:
    
    _pfdVertexAttribute *attribute;
    unsigned int size, attributes;

    int vertexAttr;
    int normalAttr;
    int colorAttr;
    int texCoordAttr[PF_MAX_TEXTURES];
    unsigned int index;
    
    _pfdIndexedPrimList *primList;
};

class _pfdUniqueVertexList
{
public:

    _pfdUniqueVertexList();
    
    ~_pfdUniqueVertexList()
    {
    	delete []vertex;
    }

    void addVertex(_pfdUniqueVertex *_vertex);

    unsigned int getNumVertices() const { return vertices; }

    _pfdUniqueVertex* getVertex(unsigned int _index)
    {
	if (_index < vertices)
	    return vertex[_index];

	return NULL;	
    }

    _pfdUniqueVertex* findVertex(_pfdUniqueVertex *_vertex);

private:

    _pfdUniqueVertex **vertex;
    unsigned int size, vertices;
};


class _pfdUniqueVertexGrid
{
public:

    _pfdUniqueVertexGrid(unsigned int _width, unsigned int _height, 
	unsigned int _depth);

    ~_pfdUniqueVertexGrid();

    pfVec3 getOrigin() const { return origin; }
    void setOrigin(const pfVec3 &_origin) { origin = _origin; }

    pfVec3 getSize() const { return size; }
    void setSize(const pfVec3 &_size) { size = _size; }

    void addVertex(_pfdUniqueVertex *_vertex);
    _pfdUniqueVertex* findVertex(_pfdUniqueVertex *_vertex);

private:

    static int clamp(int _value, int _min, int _max)
    {
	if (_value < _min)
	    return _min;
	else if (_value > _max)
	    return _max;

	return _value;
    }

    _pfdUniqueVertexList ****grid;
    unsigned int width, height, depth;

    pfVec3 origin;
    pfVec3 size;
};

class _pfdVertexCache
{
public:

    enum EvictionStrategy
    {
    	LeastRecentlyUsed,
	FirstInFirstOut
    };

    _pfdVertexCache(unsigned int _length)
    {
    	length = _length;
	
    	if (_length > 0)
	    size = _length;
    	else 
	    size = PFD_DEFAULT_CACHE_SIZE;
	
	cache = new unsigned int[size];
	mark = new unsigned short[size];
	
	storedCache = new unsigned int[size];
	storedMark = new unsigned short[size];
	
	strategy = LeastRecentlyUsed;
	reset();
    }
    
    ~_pfdVertexCache()
    {
    	delete []cache;
	delete []mark;
	
	delete []storedCache;
	delete []storedMark;
    }
    
    ushort inCache(unsigned int _vertex) const
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	{
	    if (cache[loop] == _vertex)
	    	return mark[loop];
	}
	
	return FALSE;
    }
    
    int cachePosition(unsigned int _vertex) const
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	{
	    if (cache[loop] == _vertex && mark[loop] == TRUE)
	    {
	    	switch (strategy)
		{
		case LeastRecentlyUsed:
		    return loop;
		case FirstInFirstOut:
		    if (current < loop)
		    	return (int) ((current + length) - loop);
		    else
		    	return (int) (current - loop);
		}
	    }
	}
	
	return -1;
    }
    
    unsigned int getVertex(unsigned int _position) const
    {
    	int index;
	
    	index = computeIndex(_position);
	if (index >= 0)
	    return cache[index];
	
	return 0;
    }
    
    unsigned int getMark(unsigned int _position) const
    {
    	int index;
	
	index = computeIndex(_position);
	if (index >= 0)
	    return mark[index];
	
	return FALSE;
    }
    
    unsigned int getLength() const { return length; }
    unsigned int getSize() const { return size; }
    
    void setCache(unsigned int *_cache)
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	    cache[loop] = _cache[loop];
    }
    
    void setRollCache(unsigned int *_rollCache, unsigned int _start)
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	    cache[loop] = _rollCache[loop];
	
	current = _start;
    }
    
    void reset()
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	{
	    cache[loop] = 0;
	    mark[loop] = FALSE;
	}
	
	current = length - 1;
    }
    
    void updateCache(unsigned int _vertex, ushort _mark = TRUE)
    {
    	unsigned int loop;
	int position;
	
    	// Depending upon strategy, determine which vertex to remove
    	switch (strategy)
	{
	case LeastRecentlyUsed:
	    
	    position = cachePosition(_vertex);
	    
	    if (position >= 0)
	    {
	    	// Don't change marks for vertices already in cache
	    	_mark = mark[position];
	    }
	    else
	    	position = size - 1;
    	    
    	    // Slide all old vertices towards end
	    for (loop = position; loop > 0; loop --)
	    {
		cache[loop] = cache[loop - 1];
		mark[loop] = mark[loop - 1];
	    }

	    cache[0] = _vertex;
	    mark[0] = _mark;
	
	    break;
	
    	case FirstInFirstOut:
	
	    // If already in cache, don't update
    	    if (inCache(_vertex))
	    	return;
	    
	    // Otherwise, update cache to include new vertex
	    current ++;
	    if (current >= size)
	    	current = 0;
	    
	    cache[current] = _vertex;
	    mark[current] = TRUE;
	    break;
	}
    }
    
    // Name is a bit misleading - but pushes current cache state into 
    // a buffer to be restored later.  Useful for "test" adds - see the 
    // potential of adding a primitive
    void storeCache()
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	{
    	    storedCache[loop] = cache[loop];
	    storedMark[loop] = mark[loop];
	}
	
	storedCurrent = current;
    }
    
    void restoreCache()
    {
    	unsigned int loop;
	
    	for (loop = 0; loop < size; loop ++)
	{
    	    cache[loop] = storedCache[loop];
	    mark[loop] = storedMark[loop];
	}
	
	current = storedCurrent;
    }

private:

    int computeIndex(unsigned int _position) const
    {
    	switch (strategy)
	{
	case LeastRecentlyUsed:
	    if (_position < size)
	    	return (int) _position;
	    break;
	case FirstInFirstOut:
	    if (_position < size)
	    {
	    	if (current < _position)
		    return ((current + length) - _position);
	    	else
		    return (current - _position);
	    }
	    break;
	}
	
	return -1;
    }

    unsigned int *cache, *storedCache;
    ushort *mark, *storedMark;
    unsigned int length, size;
    unsigned int current, storedCurrent;
    
    // Strategy for replacing elements in cache
    EvictionStrategy strategy;
};

// Primitive classes ///////////////////

class _pfdIndexedPrimitive
{
public:

    enum PrimitiveType
    {
    	Point = PFGS_POINTS,
	Line = PFGS_LINES,
	LineStrip = PFGS_LINESTRIPS,
	Triangle = PFGS_TRIS,
	Quadrilateral = PFGS_QUADS,
	TriangleFan = PFGS_TRIFANS,
	TriangleStrip = PFGS_TRISTRIPS,
	Polygon = PFGS_POLYS,
	
	TotalPrimTypes = PFGS_NUM_PRIMS
    };

    _pfdIndexedPrimitive(PrimitiveType _type, _pfdUniqueVertexList *_pool, 
    	unsigned int *_indices, unsigned int _length);
    
    _pfdIndexedPrimitive(_pfdIndexedPrimList *_primList);
    
    ~_pfdIndexedPrimitive()
    {
    	delete []index;
    }
    
    PrimitiveType getType() const { return type; }
    
    _pfdUniqueVertexList* getVertexPool() const { return vertexPool; }
    void setVertexPool(_pfdUniqueVertexList *_pool) { vertexPool = _pool; }
    
    _pfdUniqueVertex* getVertex(unsigned int _index) const
    {
    	if (_index < length)
	    return vertexPool->getVertex(index[_index]);
	
	return NULL;
    }
    
    unsigned int getIndex(unsigned int _iIndex) const
    {
    	if (_iIndex < length)
	    return index[_iIndex];
	
	return 0;
    }
    
    void setIndex(unsigned int _value, unsigned int _iIndex)
    {
    	if (_iIndex < length)
	    index[_iIndex] = _value;
	
	computeBound();
    }
    
    int getLength() const { return length; }
    
    _pfdIndexedPrimList* getUnstrippedPrims() const;
    unsigned int getNumUnstrippedPrims() const;
    PrimitiveType getUnstrippedPrimType() const;
    
    ushort isStripped() const;
    
    void merge(_pfdIndexedPrimitive *_primitive);
    _pfdIndexedPrimList* breakup(unsigned int maxLength, float maxDistance);
    void updatePrimitiveType();
    
    pfVec3 getLocation() const { return ((bound.min + bound.max) * 0.5f); }
    
    ushort equals(_pfdIndexedPrimitive *_prim) const;
    float computeCacheReuse(_pfdVertexCache *cache);
    
    static ushort isStripped(PrimitiveType _type);
    static PrimitiveType convertPrimType(int _primType);
    
private:

    void computeBound()
    {
    	pfVec3 point;
    	unsigned int loop;
	
	// Setup index list and compute bounding box
	bound.makeEmpty();
	
	for (loop = 0; loop < length; loop ++)
	{
	    point = vertexPool->getVertex(index[loop])->getVertex().vector3();
	    bound.extendBy(point);
	}
    }

    PrimitiveType type;

    _pfdUniqueVertexList *vertexPool;
    unsigned int *index;
    unsigned int length;
    
    pfBox bound;
};

class _pfdIndexedPrimList
{
public:

    enum ReorderMode
    {
    	CacheReuse,
	ReduceDegenerates,
	NoReorder
    };

    _pfdIndexedPrimList();
    _pfdIndexedPrimList(unsigned int _size);
    
    ~_pfdIndexedPrimList()
    {
    	delete []primitive;
    }

    void addPrimitive(_pfdIndexedPrimitive *_prim);

    unsigned int getNumPrimitives() const { return primitives; }

    _pfdIndexedPrimitive* getPrimitive(unsigned int _index)
    {
	if (_index < primitives)
	    return primitive[_index];

	return NULL;	
    }

    _pfdIndexedPrimitive* findPrimitive(_pfdIndexedPrimitive *prim) const;
    
    void reorderPrimitives(ReorderMode _mode, unsigned int _cacheLength);
    
private:
    
    // Reordering functions for each mode
    //void reorderPrims_reducePlusCache(unsigned int _cacheLength) ????
    void reorderPrims_cacheReuse(unsigned int _cacheLength);
    void reorderPrims_reduceDegens();

    _pfdIndexedPrimitive **primitive;
    unsigned int size, primitives;
};

class _pfdIndexedPrimGridIter
{
public:

    _pfdIndexedPrimGridIter(const _pfdIndexedPrimGrid *_grid);
    
    void reset();
    ushort next();
    
    _pfdIndexedPrimitive* getPrimitive() const;

private:

    const _pfdIndexedPrimGrid *grid;
    int cWidth, cHeight, cDepth;
    int widthDir, heightDir, depthDir;
    int cPrim;
};

class _pfdIndexedPrimGrid
{
public:

    _pfdIndexedPrimGrid(unsigned int _width, unsigned int _height, 
	unsigned int _depth);

    ~_pfdIndexedPrimGrid();
    
    unsigned int getWidth() const { return width; }
    unsigned int getHeight() const { return height; }
    unsigned int getDepth() const { return depth; }

    pfVec3 getOrigin() const { return origin; }
    void setOrigin(const pfVec3 &_origin) { origin = _origin; }

    pfVec3 getSize() const { return size; }
    void setSize(const pfVec3 &_size) { size = _size; }

    void addPrimitive(_pfdIndexedPrimitive *_prim);
    
    unsigned int getNumPrimitives(unsigned int _widthIndex, 
    	unsigned int _heightIndex, unsigned int _depthIndex) const
    {
    	if (_widthIndex < width && _heightIndex < height 
	    && _depthIndex < depth)
	{
	    return grid[_widthIndex][_heightIndex][_depthIndex]->
	    	getNumPrimitives();
	}
	
	return 0;
    }
    
    unsigned int getTotalPrimitives() const { return totalPrimitives; }
    
    _pfdIndexedPrimitive* getPrimitive(unsigned int _widthIndex, 
    	unsigned int _heightIndex, unsigned int _depthIndex, 
	unsigned int _primIndex) const
    {
    	if (_widthIndex < width && _heightIndex < height
	    && _depthIndex < depth)
	{
	    return grid[_widthIndex][_heightIndex][_depthIndex]->
	    	getPrimitive(_primIndex);
	}
	
	return NULL;
    }
    
    _pfdIndexedPrimList *getPrimitiveList(unsigned int _widthIndex, 
    	unsigned int _heightIndex, unsigned int _depthIndex)
    {
    	if (_widthIndex < width && _heightIndex < height 
	    && _depthIndex < depth)
	    return grid[_widthIndex][_heightIndex][_depthIndex];
	
	return NULL;
    }
    
    _pfdIndexedPrimitive* findPrimitive(_pfdIndexedPrimitive *_prim) const;
    
    _pfdIndexedPrimGridIter* getIterator() const 
    	{ return new _pfdIndexedPrimGridIter(this); }

private:

    static int clamp(int _value, int _min, int _max)
    {
	if (_value < _min)
	    return _min;
	else if (_value > _max)
	    return _max;

	return _value;
    }

    _pfdIndexedPrimList ****grid;
    unsigned int width, height, depth;
    unsigned int totalPrimitives;

    pfVec3 origin;
    pfVec3 size;
};

// Geometry class which pulls prims and verts together

class _pfdUniqueVertexGeometry
{
public:
    
    _pfdUniqueVertexGeometry(pfGeoSet *_geoSet);
    _pfdUniqueVertexGeometry(_pfdIndexedPrimList *_primList, 
    	const _pfdUniqueVertexGeometry *_parent);
    _pfdUniqueVertexGeometry(_pfdUniqueVertexGeometryList *_list);
    
    ~_pfdUniqueVertexGeometry()
    {
    	clearGeometry();
    }
    
    // Checks to see if state and bindings of geoSet
    // are the same as the current geometry
    ushort compareGeometry(pfGeoSet *_geoSet);
    
    // Adds the geometry (if equivalent bindings / state)
    ushort addGeometry(pfGeoSet *_geoSet);
    
    _pfdUniqueVertexList* getVertexPool() const { return vertexPool; }
    _pfdUniqueVertexGrid* getVertexGrid() const { return vertexGrid; }
    
    _pfdIndexedPrimList* getPrimitivePool() const { return primPool; }
    _pfdIndexedPrimGrid* getPrimitiveGrid() const { return primGrid; }
    
    int getNormalBind() const { return nBind; }
    int getColorBind() const { return cBind; }
    int getTexCoordBind(unsigned int _index) const
    { 
    	if (_index < PF_MAX_TEXTURES)
    	    return tcBind[_index];
	
	return PFGS_OFF;
    }
    
    unsigned int getNumAttributeTypes() const { return numAttributeTypes; }
    _pfdVertexAttrType* getAttributeType(unsigned int _index) const
    {
    	if (_index < numAttributeTypes)
	    return attributeType[_index];
	
	return NULL;
    }
    
    pfGeoState* getGeoState() const { return geoState; }
    float getPointSize() const { return pointSize; }
    float getLineWidth() const { return lineWidth; }
    
    ushort getIndexMode() const { return makeIndexed; }
    void setIndexMode(ushort _value) { makeIndexed = _value; }
    
    // Unstrip and strip the geometry
    void unstrip();
    void strip();
    
    // Merges triangle stripped geometry using degenerate triangles
    void mergeStrips();
    void reorderPrimitives(_pfdIndexedPrimList::ReorderMode _reorderMode, 
    	unsigned int _cacheLength);
#if 0
    _pfdUniqueVertexGeometryList* separatePrimTypes();
#endif
    
    // Breaks up very large strips (by length and area covered)
    _pfdUniqueVertexGeometryList* spatialize(unsigned int _levels, 
    	unsigned int _maxStripLength) const;
    
    // Output equvialent geometry structures in desired format
    pfList* makeGeoArrays() const;
    pfList* makeGeoSets() const;
    
    // Outputs a spatialized scene graph from this geometry.
#if 0
    // IMPROVE: implement this to peform spatialization
    pfNode* makeGraph() const;
#endif

protected:

    unsigned int getNumAttrs_GeoArray(pfGeoArray *_geoArray);
    unsigned int getNumAttrs_GeoSet(pfGeoSet *_geoSet);

    _pfdVertexAttrType* getAttrType_GeoArray(pfGeoArray *_geoArray, 
    	unsigned int index) const;
    _pfdVertexAttrType* getAttrType_GeoSet(pfGeoSet *_geoSet, 
    	unsigned int index) const;

    void constructGeometry(pfGeoSet *_geoSet);
    void constructGeometry(pfList *_geoSetList);
    
    void addGeom_GeoArray(pfGeoArray *_geoArray);
    void addGeom_GeoSet(pfGeoSet *_geoSet);
    void addGeom_UVGeometry(_pfdUniqueVertexGeometry *_geometry);
    
private:

    unsigned int addVertex(_pfdUniqueVertex *_vertex);
    void addPrimitive(_pfdIndexedPrimitive *_prim);
    void clearGeometry();
    
    // Static convenience functions 
    static int getPrimLength(pfGeoSet *_geoSet, int _primIndex);
    static void getPrimName(int _primType, char *_primName);
    
    static int countTotalVertices(pfGeoSet *_geoSet);
    static int vertexAttrLength(pfGeoArray *_geoArray);
    
    static ushort isStripped(int _primType)
    {
    	return _pfdIndexedPrimitive::isStripped(
	    _pfdIndexedPrimitive::convertPrimType(_primType));
    }

    // Geometry
    _pfdUniqueVertexList *vertexPool;
    _pfdUniqueVertexGrid *vertexGrid;
    
    _pfdIndexedPrimList *primPool;
    _pfdIndexedPrimGrid *primGrid;
    
    // Bindings for outputting geoSets
    int nBind, cBind, tcBind[PF_MAX_TEXTURES];
    
    // Data attributes for outputting geoArrays
    _pfdVertexAttrType **attributeType;
    int numAttributeTypes;
    
    // State
    const _pfdUniqueVertexGeometry *parent;
    pfGeoState *geoState;
    float pointSize, lineWidth;
    
    // Building flags
    ushort makeIndexed;	    	// Whether or not to build indexed geoSets
};

class _pfdUniqueVertexGeometryList
{
public:

    _pfdUniqueVertexGeometryList();
    _pfdUniqueVertexGeometryList(unsigned int _size);
    
    ~_pfdUniqueVertexGeometryList()
    {
    	delete []geometry;
    }
    
    void addGeometry(pfGeoSet *_geoSet);

    void addGeometry(_pfdUniqueVertexGeometry *_geometry);

    unsigned int getNumGeometries() const { return geometries; }

    _pfdUniqueVertexGeometry* getGeometry(unsigned int _index)
    {
	if (_index < geometries)
	    return geometry[_index];

	return NULL;	
    }

    _pfdUniqueVertexGeometry* findGeometry(_pfdUniqueVertexGeometry *_geom) const;

private:

    _pfdUniqueVertexGeometry **geometry;
    unsigned int size, geometries;
};

#if 0
class _pfdUniqueVertexGeometryOctree
{
};
#endif

#endif

