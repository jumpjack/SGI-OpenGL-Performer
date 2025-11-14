

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

#ifdef WIN32

#define strcasecmp stricmp
#define strncasecmp strnicmp

#include <windows.h>
#include <limits.h>

#define PFPFB_DLLEXPORT __declspec(dllexport)
#else
#define PFPFB_DLLEXPORT

#endif /* WIN32 */

#include <Performer/pfdu.h>
#ifdef __linux__
#include <limits.h>
#endif

#include <Performer/pr/pfGeoSet.h>
#include <Performer/pr/pfGeoState.h>
#include <Performer/pr/pfTexture.h>
#include <Performer/pr/pfVertexProgram.h>
#include <Performer/pr/pfFragmentProgram.h>
#include <Performer/pr/pfGProgramParms.h>
#include <Performer/pr/pfShaderProgram.h>
#include <Performer/pr/pfShaderObject.h>
#include <Performer/pr/pfMaterial.h>

#include <Performer/pf/pfNode.h>
#include <Performer/pf/pfGroup.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pf/pfTraverser.h>
#include <Performer/pf/pfChannel.h>

#include <Performer/pfv/pfvXml.h>

#include "pfgpu.h"

/**************************************************************************/

char* removeSpaces(char *string)
{
    unsigned int start, loop;
    
    start = 0;
    
    while (isspace(string[start]))
    	start ++;
	
    if (start == 0)
    	return string;
    
    for (loop = start; loop < strlen(string); loop ++)
    	string[loop - start] = string[loop];
	
    string[loop - start] = '\0';
    
    return string;
}

/**************************************************************************/

void gpuParameter::evaluate(pfTraverser *_traverser)
{
    pfChannel *channel;
    pfMatrix matrix, modMatrix;
    pfVec3 viewXYZ, viewHPR;
    float *fValues, divisor, time;
    unsigned int rowLoop, colLoop;
        
    if (update)
    {
    	deleteValue();
    	
    	switch (callback)
	{
	case ModelMatrix:
	case ViewMatrix:
	    type = Float;
	    size = 16;
	    break;
	
	case ViewPosition:
	    type = Float;
	    size = 4;
	    break;
	
	case Timer:
	    type = Float;
	    size = 1;
	    break;
	}
	
	switch (type)
	{
	case Float:
	    value = pfMalloc(sizeof(float) * size);
	    break;
	case Int:
	    value = pfMalloc(sizeof(int) * size);
	    break;
	}
	
	update = FALSE;
    }
    
    if (_traverser == NULL)
    	return;
    
    switch (callback)
    {
    case ModelMatrix:
    case ViewMatrix:
    
    	switch (callback)
	{
	case ModelMatrix:
	    // IMPROVE (err, fix) - this doesn't work...
	    _traverser->getMat(matrix);	    
	    break;

	case ViewMatrix:
	    channel = _traverser->getChan();
	    channel->getViewMat(matrix);
	    break;
	}

	switch (cbModifier)
	{
	case Inverse:
	    modMatrix.invertAff(matrix);
	    break;
	case Transpose:
	    modMatrix.transpose(matrix);
	    break;
	case InverseTranspose:
	    modMatrix.invertAff(matrix);
	    matrix = modMatrix;
	    modMatrix.transpose(matrix);
	    break;
	case NoModifier:
	    modMatrix = matrix;
	    break;
	}
	
	fValues = (float*) value;
	
	for (rowLoop = 0; rowLoop < 4; rowLoop ++)
	{
	    for (colLoop = 0; colLoop < 4; colLoop ++)
	    {
	    	fValues[rowLoop + (colLoop * 4)] = 
		    modMatrix.mat[rowLoop][colLoop];
	    }
	}
	
	break;

    case ViewPosition:
    	
	channel = _traverser->getChan();
	
	if (channel)
	{
	    channel->getView(viewXYZ, viewHPR);
	    
	    fValues = (float*) (this->value);
	    
	    fValues[0] = viewXYZ.vec[0];
	    fValues[1] = viewXYZ.vec[1];
	    fValues[2] = viewXYZ.vec[2];
	    fValues[3] = 1.0f;
	}

	break;

    case Timer:

	if (callbackValue > 0.00001f) 
	{
#if 0
	    divisor = pfGetFrameTimeStamp() / callbackValue;
#else
	    divisor = pfGetTime() / callbackValue;
#endif		    
	    time = callbackValue * (divisor - floorf(divisor));
	}
	else
	{
#if 0
	    time = pfGetFrameTimeStamp();
#else
	    time = pfGetTime();
#endif
    	}		
	
	fValues = (float*) value;
	fValues[0] = time;

	break;

    case NoCallback:
	break;
    }
}

// gpuProgramParameter /////////////////////////

void gpuProgramParameter::set(pfTraverser *_traverser, pfGeoState *_state)
{
    pfGProgramParms *parameters;
    float *fValues;
    unsigned int loop;
    int empty, numVectors, vectorSize, *iValues;
    void *valuePtr;
    
    empty = -1;
    
    for (loop = 0; loop < PF_N_GPPARMS; loop ++)    
    {
    	parameters = (pfGProgramParms*) _state->getMultiAttr(
	    PFSTATE_GPROGPARMS, loop);
	    
	if (parameters == NULL && empty == -1)
	    empty = loop;
	else if (parameters && (parameters->getType() == token))
	    break;
	else
	    parameters = NULL;
    }
    
    if (parameters == NULL)
    {
    	parameters = new pfGProgramParms(token);
	_state->setMultiAttr(PFSTATE_GPROGPARMS, empty, parameters);
    }
    
    if (getCallback() != NoCallback)
    	evaluate(_traverser);
    
    numVectors = ((getSize() - 1) / 4) + 1;
    
    switch (getType())
    {
    case Float:
    	fValues = (float*) getValues();
	break;
    case Int:
    	iValues = (int*) getValues();
    	break;
    }
    
    for (loop = 0; loop < numVectors; loop ++)
    {
    	// Determine size of this vector - capped at 4
    	vectorSize = getSize() - (loop * 4);
	vectorSize = (vectorSize > 4) ? 4 : vectorSize;
	
	switch (getType())
	{
	case Float:
	    valuePtr = &(fValues[loop * 4]);
	    break;
	case Int:
	    valuePtr = &(iValues[loop * 4]);
	    break;
	}
	
    	parameters->setParameters(location + loop, getPFType(), vectorSize, 
    	    &(fValues[loop * 4]));
    }
}

// gpuShaderUniform ////////////////////////////

void gpuShaderUniform::set(pfTraverser *_traverser, pfGeoState *_state)
{
    pfShaderProgram *program;
    int index;
    
    program = (pfShaderProgram*) _state->getAttr(PFSTATE_SHADPROG);
    
    if (program == NULL)
    {
    	program = new pfShaderProgram();
	
	_state->setAttr(PFSTATE_SHADPROG, program);
	_state->setMode(PFSTATE_ENSHADPROG, PF_ON);
    }
    
    if (getCallback() != NoCallback)
    	evaluate(_traverser);
	
    index = program->findUniform(getName());
    
    if (index == -1)
    {
    	index = program->addUniform(getName(), getPFType(), 
	    (getSize() + 3) / 4, getValues());
    }
    else
    	program->setUniform(index, getValues());
}

// gpuVertexProgram ////////////////////////////

void gpuVertexProgram::set(pfGeoState *_state)
{
    if (program == NULL)
    	load();
    
    if (program)
    {
    	_state->setMode(PFSTATE_ENVTXPROG, PF_ON);
    	_state->setAttr(PFSTATE_VTXPROG, program);
    }
    else
    {
    	_state->setMode(PFSTATE_ENVTXPROG, PF_OFF);
	_state->setAttr(PFSTATE_VTXPROG, NULL);
    }
}

void gpuVertexProgram::load()
{
    program = new pfVertexProgram();
    
    if (program->loadProgram(getFilename()) == FALSE)
    	program = NULL;
}

// gpuFragmentProgram //////////////////////////

void gpuFragmentProgram::set(pfGeoState *_state)
{
    if (program == NULL)
    	load();
    
    if (program)
    {
    	_state->setMode(PFSTATE_ENFRAGPROG, PF_ON);
    	_state->setAttr(PFSTATE_FRAGPROG, program);
    }
    else
    {
    	_state->setMode(PFSTATE_ENFRAGPROG, PF_OFF);
	_state->setAttr(PFSTATE_FRAGPROG, NULL);
    }
}

void gpuFragmentProgram::load()
{
    program = new pfFragmentProgram();
    
    if (program->loadProgram(getFilename()) == FALSE)
    	program = NULL;
}

// gpuVertexShader /////////////////////////////

void gpuVertexShader::set(pfGeoState *_state)
{
    pfShaderProgram *shader;
    
    if (object == NULL)
    	load();
    
    if (object)
    {
	shader = (pfShaderProgram*) _state->getAttr(PFSTATE_SHADPROG);

	if (shader == NULL)
	{
    	    shader = new pfShaderProgram();
    	    
	    _state->setMode(PFSTATE_ENSHADPROG, PF_ON);
	    _state->setAttr(PFSTATE_SHADPROG, shader);
	}

	shader->addShader(object);
    }
}

void gpuVertexShader::load()
{
    object = new pfShaderObject();
    object->setName(getFilename());
    object->setShaderType(PFSHD_VERTEX_SHADER);
    object->load();
}

// gpuFragmentShader ///////////////////////////

void gpuFragmentShader::set(pfGeoState *_state)
{
    pfShaderProgram *shader;
    
    if (object == NULL)
    	load();
    
    if (object)
    {
	shader = (pfShaderProgram*) _state->getAttr(PFSTATE_SHADPROG);

	if (shader == NULL)
	{
    	    shader = new pfShaderProgram();

	    _state->setMode(PFSTATE_ENSHADPROG, PF_ON);
	    _state->setAttr(PFSTATE_SHADPROG, shader);
	}

	shader->addShader(object);
    }
}

void gpuFragmentShader::load()
{
    object = new pfShaderObject();
    object->setName(getFilename());
    object->setShaderType(PFSHD_FRAGMENT_SHADER);
    object->load();
}

// gpuMaterial /////////////////////////////////

void gpuMaterial::set(pfGeoState *_state)
{
    int side, colorMode;
        
    // Create new object
    if (material == NULL)
    {
    	material = new pfMaterial();
	
	// Determine side token, and update geoState
	switch (face)
	{
	case Front:
    	    side = PFMTL_FRONT;
	    break;
	case Back:
    	    side = PFMTL_BACK;
	    break;
	case Both:
    	    side = PFMTL_BOTH;
	    break;
	}

	switch (cmMode)
	{
	case Ambient:
    	    colorMode = PFMTL_CMODE_AMBIENT;
	    break;
	case Diffuse: 
    	    colorMode = PFMTL_CMODE_DIFFUSE;
	    break;
	case AmbientAndDiffuse:
    	    colorMode = PFMTL_CMODE_AMBIENT_AND_DIFFUSE;
	    break;
	case Specular:
    	    colorMode = PFMTL_CMODE_SPECULAR;
	    break;
	case Off:
    	    colorMode = PFMTL_CMODE_OFF;
	    break;
	}

	// Finish setting values for material
	material->setSide(side);
	material->setColorMode(side, colorMode);

	material->setColor(PFMTL_AMBIENT, ambient[0], ambient[1], ambient[2]);
	material->setColor(PFMTL_DIFFUSE, diffuse[0], diffuse[1], diffuse[2]);
	material->setColor(PFMTL_SPECULAR, specular[0], specular[1], specular[2]);
	material->setShininess(shininess);
    }
    
    switch (face)
    {
    case Front:
	_state->setAttr(PFSTATE_FRONTMTL, material);
	_state->setAttr(PFSTATE_BACKMTL, NULL);
	break;
    case Back:
	_state->setAttr(PFSTATE_FRONTMTL, NULL);
	_state->setAttr(PFSTATE_BACKMTL, material);
	break;
    case Both:
	_state->setAttr(PFSTATE_FRONTMTL, material);
	_state->setAttr(PFSTATE_BACKMTL, material);
	break;
    }
}

// gpuTexture //////////////////////////////////

void gpuTexture::set(pfGeoState *_state)
{
    if (texture == NULL)
    	load();

    if (texture)
    {
    	// IMPROVE - should add support for other filter modes...
	switch (type)
	{
	case Texture2D:
	    texture->setFilter(PFTEX_MINFILTER, PFTEX_MIPMAP_TRILINEAR);
	    texture->setFilter(PFTEX_MAGFILTER, PFTEX_MIPMAP_TRILINEAR);
	    break;
	case Texture3D:
	    texture->setFilter(PFTEX_MINFILTER, PFTEX_TRILINEAR);
	    texture->setFilter(PFTEX_MAGFILTER, PFTEX_TRILINEAR);
	    break;
	case CubeMap:
    	    texture->setFilter(PFTEX_MINFILTER, PFTEX_BILINEAR);
    	    texture->setFilter(PFTEX_MAGFILTER, PFTEX_BILINEAR);
	    break;
	}
	
	texture->setRepeat(PFTEX_WRAP, PFTEX_REPEAT);

    	_state->setMultiMode(PFSTATE_ENTEXTURE, unit, PF_ON);
    	_state->setMultiAttr(PFSTATE_TEXTURE, unit, texture);
    }
}

void gpuTexture::load()
{
    pfTexture *tempTexture;
    
    FILE *imageFile;
    char filepath[PF_MAXSTRING];
    uint *tempBuffer, *buffer;
    int start, end, components;
    int loop, texLoop;
    int tempWidth, tempHeight, tempComponents;
    
    // Create texture for use
    texture = new pfTexture();
    buffer = NULL;
    
    switch (type)
    {
    case Texture2D:
	texture->loadFile(getName(0));
	break;

    case Texture3D:

	// Load each slice into a texture, then combine into a larger
	// 3D buffer and set on the final texture.
	if (slices == -1)
	{
	    // Read the file into a texture.
	    if (width <= 0 || height <= 0 || depth <= 0)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Could not load texture volume %s:", getName(0));
		pfNotify(PFNFY_WARN, PFNFY_MORE,
		    "  Invalid size:  %d x %d x %d", width, height, depth);
		    
		pfDelete(texture);
		texture = NULL;
		return;
	    }
	    
	    if (pfFindFile(getName(0), filepath, R_OK) == FALSE)
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Could not load texture volume %s:", getName(0));
		pfNotify(PFNFY_WARN, PFNFY_MORE,
		    "  Could not find specified file");
	    
	    	pfDelete(texture);
		texture = NULL;
	    	return;
	    }
	    
	    imageFile = fopen(filepath, "rb");

	    buffer = (uint*) pfMalloc(sizeof(uint) * width * height * depth,
		pfGetSharedArena());

	    if (imageFile)
	    {
		fread(buffer, sizeof(uint), width * height * depth, 
		    imageFile);
		
		fclose(imageFile);
		
		texture->setFormat(PFTEX_INTERNAL_FORMAT, PFTEX_RGBA_8);
		texture->setImage(buffer, 4, width, height, depth);
	    }
	    else
	    {
		pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Could not load texture volume %s:", getName(0));
		pfNotify(PFNFY_WARN, PFNFY_MORE,
		    "  Could not open file");
		
		pfDelete(texture);
		texture = NULL;
		return;
	    }
	}
	else if (slices > 0)
	{
	    start = 0;

	    for (loop = 0; loop < slices; loop ++)
	    {
		tempTexture = new pfTexture();
		tempTexture->loadFile(getName(loop));

		if (loop == 0)
		{
		    // Just check the size out first
		    tempTexture->getImage(NULL, &components, 
			&width, &height, &depth);

		    //buffer = new uint[width * height * slices * components];
		    buffer = (uint*) pfMalloc(sizeof(uint) * width * height 
		    	* slices * components, pfGetSharedArena());
		}

		// Check that the size is right first...
		tempTexture->getImage(NULL, &tempComponents, 
		    &tempWidth, &tempHeight, &depth);

		if ((components != tempComponents)
		    || (width != tempWidth) || (height != tempHeight)
		    || (depth != 1)) 
		{
		    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    	"Could not load texture slices:");
		    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
			"  Not all slices had equal sizes.");
			
		    pfDelete(texture);
		    texture = NULL;
		    
		    if (buffer)
		    	pfDelete(buffer);
		    
		    return;
		}
		else
		{
		    tempTexture->getImage(&tempBuffer, NULL, NULL, 
			NULL, NULL);

		    // Copy from temp buffer to buffer.
		    end = start + (width * height * components);

		    for (texLoop = start; texLoop < end; texLoop ++)
			buffer[texLoop] = tempBuffer[texLoop - start];

		    start = end;
		}

		pfDelete(tempTexture);
	    }

	    // If we finished all slices successfully...
	    if (loop >= slices) 
	    {
		texture->setImage(buffer, components, width, height, 
		    slices);
	    }
	}

	break;

    case gpuTexture::CubeMap:

	// Load up all the textures
	texture->setFormat(PFTEX_CUBE_MAP, PF_ON);

	for (loop = 0; loop < 6; loop ++)
	    texture->loadMultiFile(getName(loop), loop);

   	break;
    }


}

// gpuNodeData /////////////////////////////////

void gpuNodeData::setup()
{
    findNode();
    
    if (node)
    {
    	traverseSubgraph(NULL, node, FALSE);
	setupCallbacks();
    }
}

void gpuNodeData::setupCallbacks()
{
    gpuNodeData **data;
    unsigned int loop;

    // Check if any parameters requires us to setup a callback
    for (loop = 0; loop < getNumParameters(); loop ++)
    {
	if (getParameter(loop)->getCallback() != gpuParameter::NoCallback)
	{
	    node->setTravFuncs(PFTRAV_CULL, NULL, updateParameters);

	    data = (gpuNodeData**) pfCalloc(1, sizeof(gpuNodeData**), 
		pfGetSharedArena());
	    *data = this;
	    node->setTravData(PFTRAV_CULL, data);

	    return;
	}
    }
}
    
int gpuNodeData::updateParameters(pfTraverser *_traverser, void *_data)
{
    gpuNodeData *gpuData = *((gpuNodeData**) _data);
    gpuData->updateParams(_traverser);
    return TRUE;
}
    
void gpuNodeData::updateParams(pfTraverser *_traverser)
{
    traverseSubgraph(_traverser, node, TRUE);
}

void gpuNodeData::findNode()
{
    if (node)
	return;
    else if (nodeName[0] == '\0')
	return;
    else
    {
	if (root == NULL)
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		"Could not find node %s because no root node was given.", 
		nodeName);
	    node = NULL;
	    return;
	}
	else
	{
	    node = root->find(nodeName, pfNode::getClassType());

	    if (node == NULL)
	    {
		pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Could not find node %s in scene graph.", nodeName);
	    }

	    return;
	}
    }
}

void gpuNodeData::traverseSubgraph(pfTraverser *_traverser, pfNode *_node, 
    ushort _updateParams)
{
    gpuParameter *parameter;
    
    pfNode *child;
    pfGroup *group;
    pfGeode *geode;
    pfGeoSet *geoSet;
    pfGeoState *geoState;
    int numChildren, numGeoSets, loop, innerLoop;

    if (_node->isOfType(pfGroup::getClassType()))
    {
	group = (pfGroup*) _node;

	numChildren = group->getNumChildren();

	for (loop = 0; loop < numChildren; loop ++)
	{
	    child = group->getChild(loop);
	    
	    if (child)
	    	traverseSubgraph(_traverser, child, _updateParams);
	}
    }
    else if (_node->isOfType(pfGeode::getClassType()))
    {
	geode = (pfGeode*) _node;

	numGeoSets = geode->getNumGSets();

	for (loop = 0; loop < numGeoSets; loop ++)
	{
	    geoSet = geode->getGSet(loop);
	    geoState = geoSet->getGState();
	    
	    if (geoState)
	    {
	    	if (_updateParams)
		{
		    for (innerLoop = 0; innerLoop < getNumParameters(); 
		    	innerLoop ++)
		    {
		    	parameter = getParameter(innerLoop);
			
			if (parameter->getCallback() 
			    != gpuParameter::NoCallback)
		    	    parameter->set(_traverser, geoState);
		    }
		}
		else
		{
		    // Setup gpu programs, material, and textures
	    	    for (innerLoop = 0; innerLoop < getNumPrograms(); 
		    	innerLoop ++)
			getProgram(innerLoop)->set(geoState);
			
		    if (material)
		    	material->set(geoState);

		    for (innerLoop = 0; innerLoop < PF_MAX_TEXTURES; 
		    	innerLoop ++)
		    {
		    	if (texture[innerLoop])
			    texture[innerLoop]->set(geoState);
		    }
		    
		    for (innerLoop = 0; innerLoop < getNumParameters(); 
		    	innerLoop ++)
		    	getParameter(innerLoop)->set(_traverser, geoState);
		}
	    }
	}
    }
}

// gpuDatabaseData /////////////////////////////

void gpuDatabaseData::setup(pfNode *_root)
{
    gpuNodeData *node;
    unsigned int loop;
    
    // Load database first
    root = _root;
    
    if (root == NULL)
    	root = pfdLoadFile(databaseFile);
    
    if (root == NULL)
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "gpu loader: could not load file %s.", databaseFile);
	return;
    }
    
    // Setup root data first - will be overwritten by other data if needed    
    if (rootData)
    {    
    	rootData->setRoot(root);
	rootData->setNode(root);
	
    	rootData->setup();
    }
    
    // Now override for specific node data
    for (loop = 0; loop < nodeData->getNum(); loop ++)
    {
    	node = getNodeData(loop);
	
	node->setRoot(root);
	node->setup();
    }
}

// gpuLoaderData ///////////////////////////////

pfNode* gpuLoaderData::setup(pfNode *node)
{
    gpuDatabaseData *database;
    pfGroup *root;
    pfNode *nodeClone;
    unsigned int loop;
    
    if (node)
    {
    	if ((getNumDatabases() == 1) && 
	    (node->isOfType(pfGroup::getClassType())))
	{
	    root = (pfGroup *) node;
	    
	    database = getDatabase(0);
	    database->setup(node);
	}
	else
	{
	    root = new pfGroup();
	        
    	    for (loop = 0; loop < getNumDatabases(); loop ++)
	    {
    		database = getDatabase(loop);

		nodeClone = node->clone(0);
		database->setup(nodeClone);

		root->addChild(nodeClone);
	    }
	}
    }
    else
    {
	// Create root node, attach nodes from all other files
	root = new pfGroup();
	
	for (loop = 0; loop < getNumDatabases(); loop ++)
	{
    	    database = getDatabase(loop);
	    
            database->setup(NULL);
	    node = database->getRoot();
	    
	    if (node)
		root->addChild(node);
	}
    }
    
    return root;
}

// Function Declarations ///////////////////////

gpuLoaderData* parseFile(char *filename);
gpuLoaderData* parseString(char *string);

gpuDatabaseData* parseDatabase(pfvXmlNode *root);
gpuNodeData* parseNodeData(pfvXmlNode *root);

gpuParameter* parseProgramParameter(pfvXmlNode *root);
gpuParameter* parseShaderUniform(pfvXmlNode *root);

gpuProgram* parseVertexProgram(pfvXmlNode *root);
gpuProgram* parseFragmentProgram(pfvXmlNode *root);
gpuProgram* parseVertexShader(pfvXmlNode *root);
gpuProgram* parseFragmentShader(pfvXmlNode *root);

gpuMaterial* parseMaterial(pfvXmlNode *root);

gpuTexture *parseTexture2D(pfvXmlNode *root);
gpuTexture *parseTexture3D(pfvXmlNode *root);
gpuTexture *parseTextureCubeMap(pfvXmlNode *root);

// Function Definitions ////////////////////////

gpuLoaderData* parseFile(char *filename)
{
    gpuLoaderData *data;
    
    pfvXmlNode *root, *node;
    
    char filepath[PF_MAXSTRING];
    int numChildren, loop;
    
    if (pfFindFile(filename, filepath, R_OK) == FALSE)
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Could not find file %s", filename);
    
    	return NULL;
    }
    
    root = pfvXmlNode::parseFile(filepath);
    
    if (root == NULL)
    {
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Failed to load file %s (%s)", filename, filepath);
	return NULL;
    }
    
    if (root->nameCmp("gpuData") != 0)
    {
    	pfNotify(PFNFY_FATAL, PFNFY_RESOURCE, 
    	    "Top Level node of .gpu file must be gpuData node.");
    }
    
    numChildren = root->getNumChildren();
    
    data = new gpuLoaderData(numChildren);
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
    	if (node->nameCmp("Database") == 0)
	    data->addDatabase(parseDatabase(node));
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }

    //pfDelete(root);
    //pfDelete(node); 

    return data;
}

gpuLoaderData* parseString(char *string)
{
    gpuLoaderData *data;
    
    pfvXmlNode *root, *node;
    
    char stringChunk[50];
    int numChildren, loop;
    
    root = pfvXmlNode::parseString(string);
    
    if (root == NULL)
    {
    	strncpy(stringChunk, string, 45);
	stringChunk[45] = '\0';
	
    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    "Failed to parse string 0x%x (%s...)", string, stringChunk);
	return NULL;
    }
    
    if (root->nameCmp("gpuData") != 0)
    {
    	pfNotify(PFNFY_FATAL, PFNFY_RESOURCE, 
    	    "Top Level node of .gpu file must be gpuData node.");
    }
    
    numChildren = root->getNumChildren();
    
    data = new gpuLoaderData(numChildren);
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
    	if (node->nameCmp("Database") == 0)
	    data->addDatabase(parseDatabase(node));
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }
    
    //pfDelete(root);
    //pfDelete(node);

    return data;
}

gpuDatabaseData* parseDatabase(pfvXmlNode *root)
{
    gpuDatabaseData *data;
    gpuNodeData *nodeData;
    
    pfvXmlNode *node;
    
    int numChildren, loop;
    
    data = new gpuDatabaseData();
    data->setDatabaseFile(root->getAttr("file"));
    
    numChildren = root->getNumChildren();
    
    for (loop = 0; loop < numChildren; loop ++)
    {    
	node = root->getChild(loop);

	if (node->nameCmp("Node") == 0)
	{
	    nodeData = parseNodeData(node);
	    data->addNodeData(nodeData);
	}
	else if (node->nameCmp("Root") == 0)
	{
	    nodeData = parseNodeData(node);
	    data->setRootData(nodeData);
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }
    
    return data;
}

gpuNodeData* parseNodeData(pfvXmlNode *root)
{
    gpuNodeData *data;
    gpuTexture *texture;
    
    pfvXmlNode *node;
    
    char *textureType;
    int numChildren, loop;
    
    if (root->nameCmp("root") == 0)
    	data = new gpuNodeData(NULL);
    else
    	data = new gpuNodeData(root->getAttr("name"));
    
    numChildren = root->getNumChildren();
    
    for (loop = 0; loop < numChildren; loop ++)
    {    
	node = root->getChild(loop);

	if (node->nameCmp("VertexProgram") == 0)
	    data->addProgram(parseVertexProgram(node));
	else if (node->nameCmp("FragmentProgram") == 0)
	    data->addProgram(parseFragmentProgram(node));
	else if (node->nameCmp("VertexShader") == 0)
	    data->addProgram(parseVertexShader(node));
	else if (node->nameCmp("FragmentShader") == 0)
	    data->addProgram(parseFragmentShader(node));
	    
	else if (node->nameCmp("ProgramParameter") == 0)
	    data->addParameter(parseProgramParameter(node));
	else if (node->nameCmp("ShaderUniform") == 0)
	    data->addParameter(parseShaderUniform(node));
	    
	else if (node->nameCmp("Material") == 0)
	    data->setMaterial(parseMaterial(node));
	    
	else if (node->nameCmp("Texture") == 0)
	{
	    textureType = node->getAttr("type");
	    
	    if (textureType)
	    {
	    	if (strcasecmp(textureType, "2D") == 0)
		    texture = parseTexture2D(node);
		else if (strcasecmp(textureType, "3D") == 0)
		    texture = parseTexture3D(node);
		else if (strcasecmp(textureType, "CubeMap") == 0)
		    texture = parseTextureCubeMap(node);
	    }
	    else
	    	texture = parseTexture2D(node);
	    
	    data->setTexture(texture);
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }
    
    return data;
}

gpuProgram* parseVertexProgram(pfvXmlNode *root)
{
    return new gpuVertexProgram(removeSpaces(root->getValue()));
}

gpuProgram* parseFragmentProgram(pfvXmlNode *root)
{
    return new gpuFragmentProgram(removeSpaces(root->getValue()));
}

gpuProgram* parseVertexShader(pfvXmlNode *root)
{
    return new gpuVertexShader(removeSpaces(root->getValue()));
}

gpuProgram* parseFragmentShader(pfvXmlNode *root)
{
    return new gpuFragmentShader(removeSpaces(root->getValue()));
}

gpuParameter* parseProgramParameter(pfvXmlNode *root)
{
    gpuProgramParameter *parameter;
    gpuProgramParameter::ProgType progType;
    gpuProgramParameter::ParamType paramType;
    gpuProgramParameter::CallbackParam callbackParam;
    gpuProgramParameter::CallbackModifier callbackModifier;
    gpuProgramParameter::ValueType valueType;
    
    char *name, *attrString;
    void *values;
    float callbackValue;
    int size, index;
    
    pfvXmlNode *node;
    int numChildren, loop;
    
    // Initialize parameter data
    progType = gpuProgramParameter::Vertex;
    paramType = gpuProgramParameter::Environment;
    callbackParam = gpuProgramParameter::NoCallback;
    callbackModifier = gpuProgramParameter::NoModifier;
    valueType = gpuProgramParameter::Float;
    values = NULL;
    
    callbackValue = 1.0f;
    index = 0;
    
    numChildren = root->getNumChildren();
    
    name = root->getAttr("name");
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
    	if (node->nameCmp("ProgramType") == 0)
	{
	    if (strncasecmp(removeSpaces(node->getString()), "Vertex", 6) == 0)
	    	progType = gpuProgramParameter::Vertex;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"Fragment", 8) == 0)
	    	progType = gpuProgramParameter::Fragment;
	}
	else if (node->nameCmp("ParameterType") == 0)
	{
	    if (strncasecmp(removeSpaces(node->getString()), "Local", 5) == 0)
	    	paramType = gpuProgramParameter::Local;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"Environment", 11) == 0)
	    	paramType = gpuProgramParameter::Environment;
	}
	else if (node->nameCmp("Index") == 0)
	    node->getInt(&index);
	else if (node->nameCmp("Value") == 0)
	{
	    if (values)
	    {
		pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Values specified previously");
		 pfNotify(PFNFY_WARN, PFNFY_MORE, 
		    "  Overriding previous specifications");
		
		switch (valueType)
		{
		case gpuProgramParameter::Int:
		    delete []((int*) values);
		    break;
		case gpuProgramParameter::Float:
		    delete []((float*) values);
		    break;
		default:
		    break;
		}
	    }
	
	    // Check for specific value size
	    attrString = node->getAttr("size");
	    
	    if (attrString)
	    {
	    	size = atoi(attrString);
		
		if (size <= 0)
		{
		    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    	"Illegal value size:  %s", attrString);
		}
	    }
	    else
	    	size = 1;
	    
	    // Check for specific value type
	    attrString = node->getAttr("type");
	    
	    if (attrString)
	    {
	    	if (strcasecmp(attrString, "float") == 0)
		    valueType = gpuProgramParameter::Float;
		else if (strcasecmp(attrString, "int") == 0)
		    valueType = gpuProgramParameter::Int;
		else
		{
		    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    	"Illegal value type:  %s", attrString);
		    
		    valueType = gpuProgramParameter::Float;
		}
	    }
	    else
	    	valueType = gpuProgramParameter::Float;
		
	    switch (valueType)
	    {
	    case gpuProgramParameter::Float:
		values = new float[size];
		node->getFloatArray(size, (float*) values);
		break;
	    case gpuProgramParameter::Int:
		values = new int[size];
		node->getIntArray(size, (int*) values);
		break;
	    }
	}
	else if (node->nameCmp("Callback") == 0)
	{
	    // Check for modifier
	    attrString = node->getAttr("modifier");
	    
	    if (attrString)
	    {
	    	if (strcasecmp(attrString, "Inverse") == 0)
	    	    callbackModifier = gpuProgramParameter::Inverse;
		else if (strcasecmp(attrString, "Transpose") == 0)
	    	    callbackModifier = gpuProgramParameter::Transpose;
		else if (strcasecmp(attrString, "InverseTranspose") == 0)
	    	    callbackModifier = gpuProgramParameter::InverseTranspose;
	    }
	    
	    // Check for value
	    attrString = node->getAttr("value");
	    
	    if (attrString)
	    	callbackValue = atof(attrString);
	    else
	    	callbackValue = 0.0f;
	    
	    // Get parameter
	    if (strncasecmp(removeSpaces(node->getString()), 
	    	"ModelMatrix", 11) == 0)
	    	callbackParam = gpuProgramParameter::ModelMatrix;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"ViewMatrix", 10) == 0)
	    	callbackParam = gpuProgramParameter::ViewMatrix;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"ViewPosition", 12) == 0)
	    	callbackParam = gpuProgramParameter::ViewPosition;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"Timer", 5) == 0)
	    	callbackParam = gpuProgramParameter::Timer;
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }

    if (callbackParam == gpuProgramParameter::NoCallback)
    {
    	parameter = new gpuProgramParameter(name, progType, paramType, 
	    index);
	
	switch (valueType)
	{
        case gpuProgramParameter::Float:
	    parameter->setFloatValues((float*) values, size);
	    break;
	case gpuProgramParameter::Int:
	    parameter->setIntValues((int*) values, size);
	    break;
	}    	
    }
    else
    {
    	parameter = new gpuProgramParameter(name, progType, paramType, 
	    index, callbackParam, callbackValue);
	parameter->setCallbackModifier(callbackModifier);
    }
    
    return parameter;
}

gpuParameter* parseShaderUniform(pfvXmlNode *root)
{
    gpuShaderUniform *uniform;
    gpuShaderUniform::CallbackParam callbackParam;
    gpuShaderUniform::CallbackModifier callbackModifier;
    gpuShaderUniform::ValueType valueType;
    gpuShaderUniform::SamplerType samplerType;
    
    char *name, *attrString;
    void *values;
    float callbackValue;
    int size, index;
    
    pfvXmlNode *node;
    int numChildren, loop;
    
    // Initialize parameter data
    callbackParam = gpuShaderUniform::NoCallback;
    callbackModifier = gpuShaderUniform::NoModifier;
    valueType = gpuShaderUniform::Float;
    
    callbackValue = 1.0f;
    size = 0;
    index = -1;
    values = NULL;
    
    numChildren = root->getNumChildren();
    
    name = root->getAttr("name");
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
	if (node->nameCmp("Value") == 0)
	{
	    if (values)
	    {
		pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Values specified previously");
		 pfNotify(PFNFY_WARN, PFNFY_MORE, 
		    "  Overriding previous specifications");
		    
		switch (valueType)
		{
		case gpuProgramParameter::Int:
		case gpuProgramParameter::Sampler:
		    delete []((int*) values);
		    break;
		case gpuProgramParameter::Float:
		    delete []((float*) values);
		    break;
		default:
		    break;
		}
	    }
	
	    // Check for specific value size
	    attrString = node->getAttr("size");
	    
	    if (attrString)
	    {
	    	size = atoi(attrString);
		
		if (size <= 0)
		{
		    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    	"Illegal value size:  %s", attrString);
		}
	    }
	    else
	    	size = 1;
	    
	    // Check for specific value type
	    attrString = node->getAttr("type");
	    
	    if (attrString)
	    {
	    	if (strcasecmp(attrString, "Float") == 0)
	    	    valueType = gpuShaderUniform::Float;
		else if (strcasecmp(attrString, "Int") == 0)
	    	    valueType = gpuShaderUniform::Int;
		else if (strncasecmp(attrString, "Sampler", 7) == 0)
		{
	    	    valueType = gpuShaderUniform::Sampler;
		    size = 1;

		    if (strcasecmp(attrString, "Sampler1D") == 0)
			samplerType = gpuShaderUniform::Sampler1D;
		    else if (strcasecmp(attrString, "Sampler2D") == 0)
			samplerType = gpuShaderUniform::Sampler2D;
		    else if (strcasecmp(attrString, "Sampler3D") == 0)
			samplerType = gpuShaderUniform::Sampler3D;
		    else if (strcasecmp(attrString, "SamplerCube") == 0)
			samplerType = gpuShaderUniform::SamplerCube;
		    else if (strcasecmp(attrString, "Sampler1DShadow") == 0)
			samplerType = gpuShaderUniform::Sampler1DShadow;
		    else if (strcasecmp(attrString, "Sampler2DShadow") == 0)
			samplerType = gpuShaderUniform::Sampler2DShadow;
		    else
		    {
		    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    	    "Illegal value type:  %s", attrString);
			
			samplerType = gpuShaderUniform::Sampler2D;
		    }
		}
		else
		{
		    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    	"Illegal value type:  %s", attrString);
		    
		    valueType = gpuProgramParameter::Float;
		}
	    }
	    else
	    	valueType = gpuProgramParameter::Float;
		
	    switch (valueType)
	    {
	    case gpuProgramParameter::Float:
		values = new float[size];
		node->getFloatArray(size, (float*) values);
		break;
	    case gpuProgramParameter::Int:
	    case gpuProgramParameter::Sampler:
		values = new int[size];
		node->getIntArray(size, (int*) values);
		break;
	    }
	}
	else if (node->nameCmp("Callback") == 0)
	{
	    // Check for modifier
	    attrString = node->getAttr("modifier");
	    
	    if (attrString)
	    {
	    	if (strcasecmp(attrString, "Inverse") == 0)
	    	    callbackModifier = gpuProgramParameter::Inverse;
		else if (strcasecmp(attrString, "Transpose") == 0)
	    	    callbackModifier = gpuProgramParameter::Transpose;
		else if (strcasecmp(attrString, "InverseTranspose") == 0)
	    	    callbackModifier = gpuProgramParameter::InverseTranspose;
	    }
	    
	    // Check for value
	    attrString = node->getAttr("value");
	    
	    if (attrString)
	    	callbackValue = atof(attrString);
	    else
	    	callbackValue = 0.0f;
	    
	    // Get parameter
	    if (strncasecmp(removeSpaces(node->getString()), 
	    	"ModelMatrix", 11) == 0)
	    	callbackParam = gpuProgramParameter::ModelMatrix;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"ViewMatrix", 10) == 0)
	    	callbackParam = gpuProgramParameter::ViewMatrix;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"ViewPosition", 12) == 0)
	    	callbackParam = gpuProgramParameter::ViewPosition;
	    else if (strncasecmp(removeSpaces(node->getString()), 
	    	"Timer", 5) == 0)
	    	callbackParam = gpuProgramParameter::Timer;
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }

    if (callbackParam == gpuShaderUniform::NoCallback)
    {
    	uniform = new gpuShaderUniform(name);
	
	switch (valueType)
	{
        case gpuShaderUniform::Float:
	    uniform->setFloatValues((float*) values, size);
	    break;
	case gpuShaderUniform::Int:
	    uniform->setIntValues((int*) values, size);
	    break;
	case gpuShaderUniform::Sampler:
	    uniform->setSamplerValue(samplerType, ((int*) values)[0]);
	    break;
	}
    }
    else
    {
    	uniform = new gpuShaderUniform(name, callbackParam, callbackValue);
	uniform->setCallbackModifier(callbackModifier);
    }

    return uniform;
}

gpuMaterial* parseMaterial(pfvXmlNode *root)
{
    gpuMaterial *material;
    float values[3];
    
    pfvXmlNode *node;
    
    int numChildren, loop;
    
    material = new gpuMaterial();
    numChildren = root->getNumChildren();
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
	if (node->nameCmp("face") == 0)
	{
	    if (strcasecmp(node->getValue(), "front") == 0)
	    	material->setFace(gpuMaterial::Front);
	    else if (strcasecmp(node->getValue(), "back") == 0)
	    	material->setFace(gpuMaterial::Back);
	    else if (strcasecmp(node->getValue(), "both") == 0)
	    	material->setFace(gpuMaterial::Both);
	}
	else if (node->nameCmp("colorMode") == 0)
	{
	    if (strcasecmp(node->getValue(), "ambient") == 0)
	    	material->setColorMode(gpuMaterial::Ambient);
	    else if (strcasecmp(node->getValue(), "diffuse") == 0)
	    	material->setColorMode(gpuMaterial::Diffuse);
	    else if (strcasecmp(node->getValue(), "ambientanddiffuse") == 0)
	    	material->setColorMode(gpuMaterial::AmbientAndDiffuse);
	    else if (strcasecmp(node->getValue(), "specular") == 0)
	    	material->setColorMode(gpuMaterial::Specular);
	    else if (strcasecmp(node->getValue(), "off") == 0)
	    	material->setColorMode(gpuMaterial::Off);
	}
	else if (node->nameCmp("Ambient") == 0)
	{
	    node->getFloatArray(3, values);
	    material->setAmbient(pfVec3(values[0], values[1], values[2]));
	}
	else if (node->nameCmp("Diffuse") == 0)
	{
	    node->getFloatArray(3, values);
	    material->setDiffuse(pfVec3(values[0], values[1], values[2]));
	}
	else if (node->nameCmp("Specular") == 0)
	{
	    node->getFloatArray(3, values);
	    material->setSpecular(pfVec3(values[0], values[1], values[2]));
	}
	else if (node->nameCmp("shininess") == 0)
	{
	    node->getFloat(values);
	    material->setShininess(values[0]);
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }
    
    return material;
}

gpuTexture* parseTexture2D(pfvXmlNode *root)
{
    gpuTexture *texture;
    int unit;
    
    pfvXmlNode *node;
    
    int numChildren, loop;
    
    // Initialize texture data
    texture = new gpuTexture(gpuTexture::Texture2D);
    texture->setSlices(1);
    
    numChildren = root->getNumChildren();
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
	if (node->nameCmp("TextureUnit") == 0)
	{
	    node->getInt(&unit);
	    texture->setUnit(unit);
	}
	else if (node->nameCmp("File") == 0)
	    texture->setName(removeSpaces(node->getString()), 0);
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }

    return texture;
}

gpuTexture *parseTexture3D(pfvXmlNode *root)
{
    gpuTexture *texture;
    int unit;
    
    pfvXmlNode *node;
    
    int numChildren, loop, fileCount;
    
    // Initialize texture data
    texture = new gpuTexture(gpuTexture::Texture3D);
    fileCount = 0;
    
    numChildren = root->getNumChildren();
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
	if (node->nameCmp("TextureUnit") == 0)
	{
	    node->getInt(&unit);
	    texture->setUnit(unit);
	}
	else if (node->nameCmp("Slice") == 0)
	{
	    if (fileCount >= 0)
	    {
	    	texture->setName(removeSpaces(node->getString()), fileCount);
	    	fileCount ++;
	    }
	    else
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Cannot specify slices and volume for same texture.");
	    }
	}
	else if (node->nameCmp("Volume") == 0)
	{
	    if (fileCount == 0)
	    {
		texture->setName(removeSpaces(node->getString()), 0);
		fileCount = -1;

		texture->setWidth(atoi(node->getAttr("width")));
		texture->setHeight(atoi(node->getAttr("height")));
		texture->setDepth(atoi(node->getAttr("depth")));
	    }
	    else
	    {
	    	pfNotify(PFNFY_WARN, PFNFY_PRINT, 
		    "Cannot specify slices and volume for same texture.");
	    }
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }
    
    texture->setSlices(fileCount);

    return texture;
}

gpuTexture *parseTextureCubeMap(pfvXmlNode *root)
{
    gpuTexture *texture;
    int unit;
    
    pfvXmlNode *node;
    
    int numChildren, loop;
    
    // Initialize parameter data
    texture = new gpuTexture(gpuTexture::CubeMap);
    
    numChildren = root->getNumChildren();
    
    for (loop = 0; loop < numChildren; loop ++)
    {
    	node = root->getChild(loop);
	
	if (node->nameCmp("TextureUnit") == 0)
	{
	    node->getInt(&unit);
	    texture->setUnit(unit);
	}
	else if (node->nameCmp("NegativeXFile") == 0)
	{	
	    texture->setName(removeSpaces(node->getString()), 
	    	gpuTexture::NegativeX);
	}
	else if (node->nameCmp("PositiveXFile") == 0)
	{
	    texture->setName(removeSpaces(node->getString()), 
	    	gpuTexture::PositiveX);
	}
	else if (node->nameCmp("NegativeYFile") == 0)
	{
	    texture->setName(removeSpaces(node->getString()), 
	    	gpuTexture::NegativeY);
	}
	else if (node->nameCmp("PositiveYFile") == 0)
	{
	    texture->setName(removeSpaces(node->getString()),
	    	gpuTexture::PositiveY);
	}
	else if (node->nameCmp("NegativeZFile") == 0)
	{
	    texture->setName(removeSpaces(node->getString()), 
	    	gpuTexture::NegativeZ);
	}
	else if (node->nameCmp("PositiveZFile") == 0)
	{
	    texture->setName(removeSpaces(node->getString()), 
	    	gpuTexture::PositiveZ);
	}
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported node type:  %s / %s\n", root->getName(), 
		node->getName());
	}
    }

    return texture;
}

extern "C" PFPFB_DLLEXPORT 
void pfdLoadNeededDSOs_gpu(char *filename)
{
    gpuLoaderData *data;
    unsigned int loop;
    
    // Load file and initialize needed converters
    data = parseFile(filename);
    
    if (data)
    {
    	for (loop = 0; loop < data->getNumDatabases(); loop ++)
    	    pfdInitConverter(data->getDatabase(loop)->getDatabaseFile());
    }
}


extern "C" PFPFB_DLLEXPORT 
pfNode* pfdLoadFile_gpu(char *filename)
{
    gpuLoaderData *data;
    pfNode *root;
    
    // Load file and determine file to load along with frag and vtx progs.
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, 
    	"pfdLoadFile_gpu: Loading \"%s\"", filename);
    data = parseFile(filename);
    
    if (data == NULL)
    	return NULL;
    
    root = data->setup(NULL);

    return root;
}

extern "C" PFPFB_DLLEXPORT
pfNode* pfdLoadFile_gpu_fromMemory(char *string, pfNode *node)
{
    gpuLoaderData *data;
    pfNode *root;
    
    data = parseString(string);
    
    if (data == NULL)
    	return NULL;
    
    root = data->setup(node);
    
    return root;
}

