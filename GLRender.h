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

#define MAX_VERTCIES 1500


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

struct PackedColor
{
	GLubyte r,g,b,a;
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

	FxI32 VertexCount;
	FxI32 PrimitiveCount;
	GLenum Mode; //GL_TRIANGLES etc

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
void RenderAddTriangle( const GrVertex *a, const GrVertex *b, const GrVertex *c, bool unsnap );
void RenderAddLine( const GrVertex *a, const GrVertex *b, bool unsnap );
void RenderAddPoint( const GrVertex *a, bool unsnap );

void RenderDrawPrimitives( );

#endif
