//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                     Render Header
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#ifndef __GLRENDER_H__
#define __GLRENDER_H__

//**************************************************************
// Defines
//**************************************************************

#define RENDER_MAX_VERTCIES 1500

//buffer/copy GrVertex for draw call, otherwise use input data directly for draw call.
//only used for shader mode.
#define RENDER_SHADER_BUFFER 1


//**************************************************************
// Structs
//**************************************************************

//vertex streams
struct Position
{
	float x,y,z,w;
};

struct Color
{
	GLfloat r,g,b,a;
};

union PackedColor
{
	struct
	{
		GLubyte r,g,b,a;
	};
	GLuint abgr;
};

struct TexStrq
{
	GLfloat s,t,r,q;
};


struct RenderStruct
{
	//vertices
	Position* Positions;
	Color* Color1;
	Color* Color2;
	PackedColor* PColor1;
	PackedColor* PColor2;
	TexStrq* TexCoords[OG_NUM_TMU];
	float* Fogs;
	const FxU32* indices; //external, glide2x only

	//shader drawcall
#ifdef GLIDE3
	FxU8* glide3xVertices;
	const FxU8* glide3xDrawVertices;
	FxU32 glide3xVertexSize;
	FxU32 glide3xstride;
#endif
	GrVertex* glideVertices;
	const GrVertex* glideDrawVertices;

	FxI32 VertexCount;
	FxI32 PrimitiveCount;
	GLenum Mode; //GL_TRIANGLES etc

#ifdef GLIDE3
	struct
	{
		FxU32 Stride;
		VertexLayout XY;
		VertexLayout Z;
		VertexLayout W;
		VertexLayout Q;
		VertexLayout RGB;
		VertexLayout A;
		VertexLayout PARGB; //packed color
		union
		{
			VertexLayout STn[OG_NUM_TMU];
			struct
			{
				VertexLayout ST0,ST1,ST2,ST3;
			};
		};
		union
		{
			VertexLayout Qn[OG_NUM_TMU];
			struct
			{
				VertexLayout Q0,Q1,Q2,Q3;
			};
		};
		VertexLayout FOG_EXT;
    	FxBool VColorPacked; //for Glide3 packed color
		FxBool HasColor; //one of RGB/A/PARGB is valid.
		FxBool ValidXY;
		FxBool ValidW;
		FxBool ValidQ;
	}VLInfo;

	//for continue triangle strips and triangle fans
	struct
	{
		GLenum Mode;
		int Count;
		unsigned char DBuff[1024];
	}Last;
#endif

	//debug
	float MinX, MinY, MinZ, MinW;
	float MaxX, MaxY, MaxZ, MaxW;
	float MinS, MinT, MaxS, MaxT;
	float MinR, MinG, MinB, MinA;
	float MaxR, MaxG, MaxB, MaxA;
	float MaxF, MinF;
	long FrameTriangles, MaxTriangles, MaxSequencedTriangles;
};

// Main Render variables
extern RenderStruct		    OGLRender;

//**************************************************************
// Function Prototypes
//**************************************************************

// Main Render functions
void RenderInitialize( void );
void RenderFree( void );

void RenderDrawPrimitives( );

extern void (*RenderAddPrimitives)(GLenum mode, const GrVertex* v, int count, bool unsnap);
extern void (*RenderDrawIndexedPrimitives)(GLenum mode, const GrVertex* v, int count, const FxU32* indices, bool unsnap);

#ifdef GLIDE3
extern void (*RenderDrawArray)(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride);
#endif

#endif
