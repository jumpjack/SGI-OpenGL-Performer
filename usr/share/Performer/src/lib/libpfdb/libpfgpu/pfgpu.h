

#ifndef __PFGPU_H__
#define __PFGPU_H__

#ifdef __cplusplus
#include <Performer/pr/pfGProgram.h>
#include <Performer/pr/pfFragmentProgram.h>
#include <Performer/pr/pfVertexProgram.h>
#include <Performer/pr/pfGProgramParms.h>

#include <Performer/pf/pfNode.h>
#endif

/* Constants /////////////////////////////////// */

#define MAXIMUM_IMAGES 16

/* Functions /////////////////////////////////// */

#ifdef __cplusplus
extern "C" {
#endif
PFPFB_DLLEXPORT void pfdLoadNeededDSOs_gpu(char *filename);

PFPFB_DLLEXPORT pfNode* pfdLoadFile_gpu(char *filename);
PFPFB_DLLEXPORT pfNode* pfdLoadFile_gpu_fromMemory(char *string, pfNode *node);
#ifdef __cplusplus
}
#endif

/* Classes ///////////////////////////////////// */

/* Parameter classes /////////////////////// */

#ifdef __cplusplus

class gpuParameter : public pfObject
{
public:

    enum CallbackParam
    {
    	ModelMatrix,
	ViewMatrix,
    	ViewPosition,
	Timer,
	NoCallback
    };
    
    enum CallbackModifier
    {
    	Inverse,
	Transpose,
	InverseTranspose,
	NoModifier
    };
    
    enum ValueType
    {
    	Float,
	Int,
	Sampler
    };
    
    enum SamplerType
    {
    	Sampler1D,
	Sampler2D,
	Sampler3D,
	SamplerCube,
	Sampler1DShadow,
	Sampler2DShadow
    };

    gpuParameter(char *_name) : value(NULL), size(0), callback(NoCallback), 
    	update(TRUE)
    {
    	if (_name)
	    strcpy(name, _name);
	else
	    name[0] = '\0';
    }
    
    gpuParameter(char *_name, CallbackParam _callback, float _value)
    	: value(NULL), size(0), callback(_callback), callbackValue(_value), 
	cbModifier(NoModifier), update(TRUE)
    {
    	if (_name)
	    strcpy(name, _name);
	else
	    name[0] = '\0';
    }
    
    virtual ~gpuParameter()
    {
    	deleteValue();
    }
    
    virtual void set(pfTraverser *_traverser, pfGeoState *_state) = 0;
    
    char* getName() const { return (char*) name; }
    
    CallbackParam getCallback() const { return callback; }
    
    float getCallbackValue() const { return callbackValue; }
    void setCallbackValue(float _value) { callbackValue = _value; }
    
    CallbackModifier getCallbackModifier() const { return cbModifier; }
    void setCallbackModifier(CallbackModifier _modifier) { cbModifier = _modifier; }
    
    ushort isMatrix() const
    {
    	return (callback == ModelMatrix || callback == ViewMatrix);
    }
    
    void setFloatValues(float *_values, int _count) 
    {
    	float *fValues;
    	unsigned int loop;
	
	if (type != Float || size != _count)
	{
	    deleteValue();

	    value = new float[_count];
	    type = Float;
	    size = _count;
	}
	
	fValues = (float*) value;
	
	for (loop = 0; loop < _count; loop ++)
	    fValues[loop] = _values[loop];
    }
    
    void setIntValues(int *_values, int _count)
    {
    	unsigned int loop;
	int *iValues;
	
	if (type != Int || size != _count)
	{
	    deleteValue();

	    value = new int[_count];
	    type = Int;
	    size = _count;
	}
	
	iValues = (int*) value;
	
	for (loop = 0; loop < _count; loop ++)
	    iValues[loop] = _values[loop];
    }
    
    void* getValues() const { return value; }
    
    ValueType getType() const { return type; }
    SamplerType getSamplerType() const { return samplerType; }
    
    GLenum getGLType() const 
    {
    	switch (type)
	{
	case Float:
	    return GL_FLOAT;
	case Int:
	    return GL_INT;
	}
	
	return (GLenum) 0;
    }
     
    int getSize() const { return size; }
    
protected:

    void evaluate(pfTraverser *_traverser);
    
    void deleteValue()
    {
    	if (value)
	{
	    switch (type)
	    {
	    case Float:
	    	delete []((float*) value);
		break;
	    case Int:
	    case Sampler:
	    	delete []((int*) value);
		break;
	    }
	    
	    value = NULL;
	}
    }
    
private:

    char name[PF_MAXSTRING];

    CallbackParam callback;
    float callbackValue;
    CallbackModifier cbModifier;
   
protected:

    void *value;
    ValueType type;
    SamplerType samplerType;
    int size;

private:
    
    ushort update;
    
    // IMPROVE - could add support for clamping, normalization,  
};

// ARB Program Parameter classes ///////

class gpuProgramParameter : public gpuParameter
{
public:

    enum ProgType
    {
    	Fragment,
	Vertex
    };
    
    enum ParamType
    {
    	Local,
	Environment
    };

    gpuProgramParameter(char *_name, ProgType _progType, ParamType _paramType, 
    	int _location) :  gpuParameter(_name), location(_location)
    {
    	// Determine token based upon prog and param type
	setToken(_progType, _paramType);
    }
    
    gpuProgramParameter(char *_name, ProgType _progType, ParamType _paramType, 
    	int _location, CallbackParam _callback, float _value) 
	: gpuParameter(_name, _callback, _value), location(_location)
    {
    	setToken(_progType, _paramType);
    }
    
    void set(pfTraverser *_traverser, pfGeoState *_state);
    
    int getToken() const { return token; }
    
    int getPFType() const
    {
    	// All prog params must be float 4 for now...
    	switch (getType())
	{
	case Float:
	    return PF_GPP_FLOAT_4;
	case Int:
	    //return PF_GPP_INT_4;
	    return -1;
	}
	
	return -1;
    }
    
    int getLocation() const { return location; }
    
private:

    void setToken(ProgType _progType, ParamType _paramType)
    {
    	switch (_progType)
	{
	case Fragment:
	
	    switch (_paramType)
	    {
	    case Local:
	    	token = PFGP_FRAGMENT_LOCAL;
		break;
	    case Environment:
	    	token = PFGP_FRAGMENT_ENV;
		break;
	    }
	    
	    break;
	    
	case Vertex:
	    
	    switch (_paramType)
	    {
	    case Local:
	    	token = PFGP_VERTEX_LOCAL;
		break;
	    case Environment:
	    	token = PFGP_VERTEX_ENV;
		break;
	    }
	    
	    break;
	}
    }

    int token;
    int location;
};

class gpuShaderUniform : public gpuParameter
{
public:

    gpuShaderUniform(char *_name) 
    	: gpuParameter(_name), location(-1) {}
    
    gpuShaderUniform(char *_name, CallbackParam _callback, float _value) 
	: gpuParameter(_name, _callback, _value), location(-1) {}
    
    void setSamplerValue(SamplerType _samplerType, int _textureUnit)
    {
	int *iValues;
	
	if (getType() != Sampler || size != 1)
	{
	    deleteValue();

	    value = new int[1];
	    
	    type = Sampler;
	    samplerType = _samplerType;
	    
	    size = 1;
	}
	
	iValues = (int*) value;
	iValues[0] = _textureUnit;
    }
    
    int getPFType() const 
    {
    	switch (getType())
	{
	case Float:
	
	    if (isMatrix())
	    	return PFUNI_MAT4;
	
	    switch (getSize())
	    {
	    case 1:
	    	return PFUNI_FLOAT1;
	    case 2:
	    	return PFUNI_FLOAT2;
	    case 3:
	    	return PFUNI_FLOAT3;
	    default:
	    	return PFUNI_FLOAT4;	    
	    }
	
	case Int:
	    
	    switch (getSize())
	    {
	    case 1:
	    	return PFUNI_INT1;
	    case 2:
	    	return PFUNI_INT2;
	    case 3:
	    	return PFUNI_INT3;
	    default:
	    	return PFUNI_INT4;	    
	    }
	    
	case Sampler:
	    
	    switch (getSamplerType())
	    {
	    case Sampler1D:
	    	return PFUNI_SAMP1D;
	    case Sampler2D:
	    	return PFUNI_SAMP2D;
	    case Sampler3D:
	    	return PFUNI_SAMP3D;
	    case SamplerCube:
	    	return PFUNI_SAMPCUBE;
	    case Sampler1DShadow:
	    	return PFUNI_SAMP1DSHADOW;
	    case Sampler2DShadow:
	    	return PFUNI_SAMP2DSHADOW;
	    }
	    
	    break;
	}
	
	return -1;
    }
    
    void set(pfTraverser *_traverser, pfGeoState *_state);
    
private:

    int location;
};

// GPU program stuff ///////////////////////

class gpuProgram : public pfObject
{
public:

    gpuProgram(char *_filename)
    {
    	if (filename)
	    strcpy(filename, _filename);
	else
	    filename[0] = '\0';
    }
    
    virtual void load() = 0;
    virtual void set(pfGeoState *_state) = 0;
    
    char* getFilename() const { return (char*) filename; }
    
private:

    char filename[PF_MAXSTRING];
};

// ARB Program classes /////////////////

class gpuVertexProgram : public gpuProgram
{
public:

    gpuVertexProgram(char *_filename) : gpuProgram(_filename), program(NULL) {}
    
    void set(pfGeoState *_state);
    
private:

    void load();

    pfVertexProgram *program;
};

class gpuFragmentProgram : public gpuProgram
{
public:

    gpuFragmentProgram(char *_filename) : gpuProgram(_filename), program(NULL) {}

    void set(pfGeoState *_state);
    
private:

    void load();

    pfFragmentProgram *program;
};

// GLSL shader classes /////////////////

class gpuVertexShader : public gpuProgram
{
public:

    gpuVertexShader(char *_filename) : gpuProgram(_filename), object(NULL) {}
    
    void set(pfGeoState *_geoState);
    
private:

    void load();

    pfShaderObject *object;
};

class gpuFragmentShader : public gpuProgram
{
public:

    gpuFragmentShader(char *_filename) : gpuProgram(_filename), object(NULL) {}
    
    void set(pfGeoState *_geoState);

private:

    void load();

    pfShaderObject *object;
};

// Material classes ////////////////////////

class gpuMaterial : public pfObject
{
public:

    enum MaterialFace
    {
    	Front, 
	Back,
	Both    
    };
    
    enum ColorMaterialMode
    {
    	Ambient,
	Diffuse,
	AmbientAndDiffuse,
	Specular,
	Off
    };

    gpuMaterial() : face(Front), cmMode(Off), diffuse(pfVec3(0.8f, 0.8f, 0.8f)), 
    	ambient(pfVec3(0.2f, 0.2f, 0.2f)), specular(pfVec3(0.0f, 0.0f, 0.0f)), 
	shininess(0.0f), material(NULL) {}
    
    void set(pfGeoState *_state);
    
    MaterialFace getFace() const { return face; }
    void setFace(MaterialFace _face) { face = _face; }
    
    ColorMaterialMode getColorMode() const { return cmMode; }
    void setColorMode (ColorMaterialMode _mode) { cmMode = _mode; }
    
    pfVec3 getDiffuse() const { return diffuse; }
    void setDiffuse(const pfVec3 &_color) { diffuse = _color; }
    
    pfVec3 getAmbient() const { return ambient; }
    void setAmbient(const pfVec3 &_color) { ambient = _color; }
    
    pfVec3 getSpecular() const { return specular; }
    void setSpecular(const pfVec3 &_color) { specular = _color; }
    
    float getShininess() const { return shininess; }
    void setShininess(float _value) { shininess = _value; }
    
private:

    MaterialFace face;
    ColorMaterialMode cmMode;

    pfVec3 diffuse;
    pfVec3 ambient;
    pfVec3 specular;
    float shininess;
    
    pfMaterial *material;
};

// Texture classes /////////////////////////

class gpuTexture : public pfObject
{
public:

    enum TextureType
    {
    	Texture2D,
	Texture3D,
    	CubeMap
    };

    enum CubeTextureFace
    {
    	PositiveX = 0,
    	NegativeX = 1,
	PositiveY = 2,
	NegativeY = 3,
	PositiveZ = 4,
	NegativeZ = 5,
	
	TotalFaces = 6
    };
    
    gpuTexture(TextureType _type) : type(_type), unit(0), 
    	width(-1), height(-1), depth(-1), texture(NULL) {}
    
    ~gpuTexture()
    {
    	pfDelete(texture);
    }
    
    TextureType getType() const { return type; }
    
    char* getName(unsigned int _index) const 
    {
    	if (_index < MAXIMUM_IMAGES)
    	    return (char*) (name[_index]);
	
	return NULL;
    }
    
    void setName(char *_name, unsigned int _index)
    {
    	if (_index < MAXIMUM_IMAGES)
	    strcpy(name[_index], _name);
    }
    
    void setName(char *_name, CubeTextureFace _face)
    {
    	strcpy(name[_face], _name);
    }
    
    unsigned int getUnit() const { return unit; }
    void setUnit(unsigned int _value) { unit = _value; }
    
    int getSlices() const { return slices; }
    void setSlices(int _slices) { slices = _slices; }
    
    unsigned int getWidth() const { return width; }
    void setWidth(unsigned int _width) { width = _width; }
    
    unsigned int getHeight() const { return height; }
    void setHeight(unsigned int _height) { height = _height; }
    
    unsigned int getDepth() const { return depth; }
    void setDepth(unsigned int _depth) { depth = _depth; }
    
    pfTexture* getTexture() const { return texture; }
    void setTexture(pfTexture *_texture) { texture = _texture; }
    
    void set(pfGeoState *_state);

private:

    void load();
    
    TextureType type;
    char name[MAXIMUM_IMAGES][PF_MAXSTRING];
    unsigned int unit;
    int slices, width, height, depth;
    
    pfTexture *texture;
};

// Node / Database data classes ////////////

class gpuNodeData : public pfObject
{
public:
    
    gpuNodeData(char *_nodeName) : root(NULL), node(NULL), 
    	program(new pfList(sizeof(gpuProgram*), 2)), 
	parameter(new pfList(sizeof(gpuParameter*), 10)), 
	material(NULL)
    {
    	unsigned int loop;
	
    	if (_nodeName)
	    strcpy(nodeName, _nodeName);
	else
	    nodeName[0] = '\0';
	
	for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	    texture[loop] = NULL;
    }
    
    ~gpuNodeData()
    {
    	unsigned int loop;
	
	for (loop = 0; loop < getNumPrograms(); loop ++)
	    pfDelete(getProgram(loop));
	
	pfDelete(program);
	
	for (loop = 0; loop < parameter->getNum(); loop ++)
	    pfDelete(getParameter(loop));
	
    	pfDelete(parameter);
	
	for (loop = 0; loop < PF_MAX_TEXTURES; loop ++)
	{
	    if (texture[loop])
	    	pfDelete(texture[loop]);
	}
	
	if (material)
	    pfDelete(material);
    }
    
    pfNode* getRoot() const { return root; }
    void setRoot(pfNode *_root) { root = _root; }
    
    pfNode* getNode()
    {
    	findNode();
	return node;
    }
    
    void setNode(pfNode *_node) { node = _node; nodeName[0] = '\0'; }
    
    void addProgram(gpuProgram *_program) { program->add(_program); }
    unsigned int getNumPrograms() const { return program->getNum(); }
    gpuProgram* getProgram(unsigned int _index) const 
    	{ return (gpuProgram*) (program->get(_index)); }
    
    void addParameter(gpuParameter *_parameter) { parameter->add(_parameter); }
    unsigned int getNumParameters() const { return parameter->getNum(); }
    gpuParameter* getParameter(unsigned int _index) const 
    	{ return (gpuParameter*) (parameter->get(_index)); }
	
    gpuTexture* getTexture(unsigned int _index) const 
    {
    	if (_index < PF_MAX_TEXTURES)
	    return texture[_index];
	
	return NULL;
    }
    
    void setTexture(gpuTexture *_texture)
    {
    	if (_texture->getUnit() < PF_MAX_TEXTURES)
    	    texture[_texture->getUnit()] = _texture;
    }
    
    gpuMaterial* getMaterial() const { return material; }
    void setMaterial(gpuMaterial *_material) { material = _material; }

    void setup();

    void traverseGraph();
    
    static int updateParameters(pfTraverser *_traverser, void *_data);

private:

    void setupCallbacks();

    void findNode();
    void traverseSubgraph(pfTraverser *_traverser, pfNode *_node, 
    	ushort updateParams);
    
    void updateParams(pfTraverser *_traverser);

    pfNode *root;
    pfNode *node;
    char nodeName[PF_MAXSTRING];
    
    pfList *program;  // pfList of gpuProgram objects
    pfList *parameter; // pfList of gpuParameter objects
    
    gpuTexture *texture[PF_MAX_TEXTURES];
    gpuMaterial *material;
};

class gpuDatabaseData : public pfObject
{
public:

    gpuDatabaseData() : root(NULL), rootData(NULL), 
    	nodeData(new pfList(sizeof(gpuNodeData*), 10))
    {
	databaseFile[0] = '\0';
    }
    
    ~gpuDatabaseData()
    {
    	unsigned int loop;
	
    	if (rootData)
	    delete rootData;
	
	for (loop = 0; loop < getNumNodeData(); loop ++)
	    pfDelete(getNodeData(loop));
	
	pfDelete(nodeData);
    }

    char* getDatabaseFile() const { return (char*) databaseFile; }
    void setDatabaseFile(char *_name) 
    {
    	if (_name && strlen(_name) > 0)
    	    strcpy(databaseFile, _name);
	else
	    databaseFile[0] = '\0';
    }
    
    pfNode* getRoot() const { return root; }
    gpuNodeData* getRootData() const { return rootData; }
    void setRootData(gpuNodeData *_rootData) { rootData = _rootData; }
    
    void addNodeData(gpuNodeData *_nodeData) { nodeData->add(_nodeData); }
    
    unsigned int getNumNodeData() const { return nodeData->getNum(); }
    gpuNodeData* getNodeData(unsigned int _index) const 
    	{ return (gpuNodeData*) (nodeData->get(_index)); }
    
    void setup(pfNode *root);
    
private:

    char databaseFile[PF_MAXSTRING];

    pfNode *root;
    gpuNodeData *rootData;
    
    pfList *nodeData; // pfList of gpuNodeData objects
};

class gpuLoaderData : public pfObject
{
public:

    gpuLoaderData(unsigned int _numDatabases)
    {
    	database = new pfList(sizeof(gpuDatabaseData*), _numDatabases);
    }
    
    ~gpuLoaderData()
    {
    	unsigned int loop;
	
	for (loop = 0; loop < getNumDatabases(); loop ++)
	    pfDelete(getDatabase(loop));
	
    	pfDelete(database);
    }
    
    gpuDatabaseData* getDatabase(int index) const 
    {
    	return (gpuDatabaseData*) (database->get(index));
    }
    
    unsigned int getNumDatabases() const { return database->getNum(); }
    
    void addDatabase(gpuDatabaseData *_database) { database->add(_database); }
    
    pfNode* setup(pfNode *node);

private:

    pfList *database;
};

#endif /* __cplusplus */

#endif /* pfgpu.h */

