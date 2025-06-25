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

#define MAXTRIANGLES			500


//**************************************************************
// Structs
//**************************************************************

struct GlVertex
{
	GLfloat x, y, z;
	GLfloat s, t, q, oow;
	GLfloat r, g, b, a;
	GLfloat r2, g2, b2, a2;
	GLfloat f;
};

struct Triangle
{
	GlVertex a, b, c;
};

struct ColorStruct
{
	GLfloat r, g, b, a;
};

#if OG_INTVERTEXCOLOR == 0
#elif OG_INTVERTEXCOLOR == GL_BYTE
typedef GLbyte GLicolor;
#elif OG_INTVERTEXCOLOR == GL_SHORT
typedef GLshort GLicolor;
#else
#error invalid define: OG_INTVERTEXCOLOR
#endif

struct TColorStruct
{
#if OG_INTVERTEXCOLOR
	GLicolor ar, ag, ab, aa;
	GLicolor br, bg, bb, ba;
	GLicolor cr, cg, cb, ca;
#else
	GLfloat ar, ag, ab, aa;
	GLfloat br, bg, bb, ba;
	GLfloat cr, cg, cb, ca;
#endif
};

struct TVertexStruct
{
	GLfloat ax, ay, az, aw;
	GLfloat bx, by, bz, bw;
	GLfloat cx, cy, cz, cw;
};

struct TTextureStruct
{
	GLfloat as, at, aq, aoow;
	GLfloat bs, bt, bq, boow;
	GLfloat cs, ct, cq, coow;
};

struct TFogStruct
{
	GLfloat af;
	GLfloat bf;
	GLfloat cf;
};

struct RenderStruct
{
	TColorStruct	*TColor;
	TColorStruct	*TColor2;
	TTextureStruct	*TTexture[OG_NUM_TMU];
	TVertexStruct	*TVertex;
	TFogStruct		*TFog;
	FxI32 NumberOfTriangles;


	//debug
	float MinX, MinY, MinZ, MinW;
	float MaxX, MaxY, MaxZ, MaxW;
	float MinS, MinT, MaxS, MaxT;
	float MinR, MinG, MinB, MinA;
	float MaxR, MaxG, MaxB, MaxA;
	float MaxF, MinF;
	long FrameTriangles, MaxTriangles, MaxSequencedTriangles;
};

#if OG_INTVERTEXCOLOR
typedef GLicolor (*ALPHAFACTORFUNCPROC)( GLicolor LocalAlpha, GLicolor OtherAlpha );
#else
typedef float (*ALPHAFACTORFUNCPROC)( float LocalAlpha, float OtherAlpha );
#endif
typedef void  (FASTCALL *COLORFACTORFUNCPROC)( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
typedef void  (*COLORFUNCTIONPROC)( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );

extern ALPHAFACTORFUNCPROC  AlphaFactorFunc;
extern COLORFACTORFUNCPROC  ColorFactor3Func;
extern COLORFUNCTIONPROC    ColorFunctionFunc;

extern void ColorAlphaCombine3(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z[3]);
extern void ColorAlphaCombine2(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z[2]);
extern void ColorAlphaCombine1(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z);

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
void RenderDrawTriangles( void );

#endif
