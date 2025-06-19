//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                     Render File
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#include "OpenGlide.h"
#include "GLRender.h"
#include "GLExtensions.h"
#include "PGTexture.h"
#include "platform/error.h"

//**************************************************************
// Defines
//**************************************************************

#define DEBUG_MIN_MAX( var, maxvar, minvar )    \
    if ( var > maxvar ) maxvar = var;           \
    if ( var < minvar ) minvar = var;


static inline FxU8 FogWithTableOnQ(FxFloat q)
{
#if GR_FOG_TABLE_SIZE == 64 && 0 //experimental, a little bit noticeable banding
    FxU w = (FxU16)(1/q) | 0x1;
    FxU32 log2 = BSR(w);
    FxU32 i4 = log2*4;
	i4 += (w>>(log2-2))&0x3; //shfiting overflow is OK.
	FxU32 base = 1<<(log2-2);
	FxU32 lefts = (base-1)&w;
	return Glide.FogTable[i4] + (Glide.FogTable[i4+1]-Glide.FogTable[i4])*lefts/base;
#else
    return OpenGL.FogTable[(FxU16)(1/q)]; //orignal openglide implementation using 64K table 
 #endif
}

//**************************************************************
// extern variables and functions prototypes
//**************************************************************

//**************************************************************
// Local variables
//**************************************************************

// The functions for the color combine
ALPHAFACTORFUNCPROC AlphaFactorFunc;
COLORFACTORFUNCPROC ColorFactor3Func;
COLORFUNCTIONPROC   ColorFunctionFunc;

// Snapping constant
static const float vertex_snap_compare = 4096.0f;
static const float vertex_snap = float( 3L << 18 );

// Standard structs for the render
RenderStruct OGLRender;

//**************************************************************
// Functions definitions
//**************************************************************

// Initializes the render and allocates memory
void RenderInitialize( void )
{
    OGLRender.NumberOfTriangles = 0;

    OGLRender.TColor    = new TColorStruct[ MAXTRIANGLES + 1 ];
    OGLRender.TColor2   = new TColorStruct[ MAXTRIANGLES + 1 ];
    OGLRender.TVertex   = new TVertexStruct[ MAXTRIANGLES + 1 ];
    OGLRender.TFog      = new TFogStruct[ MAXTRIANGLES + 1 ];
    const char error_msg[] = "GLRenderer: failed to allocate rendering data.";
    if(OGLRender.TColor == NULL || OGLRender.TColor2 == NULL || OGLRender.TVertex == NULL || OGLRender.TFog == NULL)
    {
        LOGE(INIT, "%s", error_msg);
        ReportError(error_msg);
        exit(1);
    }

    for(int i = 0; i < OPENGLIDE_NUM_TMU; ++i) //OpenGL.MultiTextureTMUs not inited yet. now it waste a little bit of memory.
    {
        OGLRender.TTexture[i]  = new TTextureStruct[ MAXTRIANGLES + 1 ];
        if(OGLRender.TTexture[i] == NULL)
        {
            LOGE(INIT, "%s", error_msg);
            ReportError(error_msg);
            exit(1);
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        OGLRender.FrameTriangles = 0;
        OGLRender.MaxTriangles = 0;
        OGLRender.MaxSequencedTriangles = 0;
        OGLRender.MinX = OGLRender.MinY = OGLRender.MinZ = OGLRender.MinW = 99999999.0f;
        OGLRender.MaxX = OGLRender.MaxY = OGLRender.MaxZ = OGLRender.MaxW = -99999999.0f;
        OGLRender.MinS = OGLRender.MinT = OGLRender.MinF = 99999999.0f;
        OGLRender.MaxS = OGLRender.MaxT = OGLRender.MaxF = -99999999.0f;

        OGLRender.MinR = OGLRender.MinG = OGLRender.MinB = OGLRender.MinA = 99999999.0f;
        OGLRender.MaxR = OGLRender.MaxG = OGLRender.MaxB = OGLRender.MaxA = -99999999.0f;
    }
}

// Shutdowns the render and frees memory
void RenderFree( void )
{
    delete[] OGLRender.TColor;
    delete[] OGLRender.TColor2;
    for(int i = 0; i < OPENGLIDE_NUM_TMU; ++i)
        delete[] OGLRender.TTexture[i];
    delete[] OGLRender.TVertex;
    delete[] OGLRender.TFog;
}

void RenderUpdateArrays( void )
{
    //glEnable(GL_VERTEX_ARRAY_EXT); //statically enabled
    p_glVertexPointerEXT(3, GL_FLOAT, 4*sizeof(GLfloat), OGLRender.NumberOfTriangles * 3, OGLRender.TVertex);

    //glEnable(GL_COLOR_ARRAY_EXT); //statically enabled
    p_glColorPointerEXT(4, GL_FLOAT, 0, OGLRender.NumberOfTriangles * 3, OGLRender.TColor);

    if (GLExt._GL_EXT_secondary_color)
    {
        //glEnable(GL_SECONDARY_COLOR_ARRAY_EXT); //statically enabled
        p_glSecondaryColorPointerEXT(3, GL_FLOAT, 4*sizeof(GLfloat), OGLRender.TColor2);
    }

    if(OpenGL.ActiveTMUs)
    {
        glEnable(GL_TEXTURE_COORD_ARRAY_EXT);
        if (GLExt._GL_ARB_multitexture)
        {
            for(int i = 1; i < OpenGL.ActiveTMUs; ++i)
            {
                p_glClientActiveTexture(GL_TEXTURE0_ARB+i);
                p_glTexCoordPointerEXT(4, GL_FLOAT, 0, OGLRender.NumberOfTriangles * 3, OGLRender.TTexture[i]);
            }
            p_glClientActiveTexture(GL_TEXTURE0_ARB);
        }
        p_glTexCoordPointerEXT(4, GL_FLOAT, 0, OGLRender.NumberOfTriangles * 3, OGLRender.TTexture[0]);
    }
    else
        glDisable(GL_TEXTURE_COORD_ARRAY_EXT);

    if (GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        //glEnable does not work. //https://registry.khronos.org/OpenGL/extensions/EXT/EXT_fog_coord.txt
        //GL_EXT_fog_coord && glEnableClientState needs OpenGL 1.1
        glEnableClientState(GL_FOG_COORDINATE_ARRAY_EXT);//glEnable(GL_FOG_COORDINATE_ARRAY_EXT);
        p_glFogCoordPointerEXT(GL_FLOAT, sizeof(GLfloat), OGLRender.TFog);
    }
    else
        glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);//glDisable(GL_FOG_COORDINATE_ARRAY_EXT);        

    LOGD(OPENGL_DEBUG, "Render::UpdateArrays" );
}

// Draw the current saved triangles
void RenderDrawTriangles( void )
{
    ENSURE_GLCONTEXT();


    if ( !OGLRender.NumberOfTriangles )
    {
        OGLState::apply_all();
        return;
    }

    {
        for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
            Textures[i]->MakeReady();
    }
    
    if( !OpenGL.Blend && Glide.State.ChromaKeyMode )
    {
        glAlphaFunc( GL_GEQUAL, 0.5 );
        if(!OpenGL_IsAlphaTest_Enable())
            glEnable( GL_ALPHA_TEST );
        
        glBegin( GL_TRIANGLES );
        for ( int i = 0; i < OGLRender.NumberOfTriangles; i++ )
        {
            glColor3fv( &OGLRender.TColor[ i ].ar );
            p_glSecondaryColor3fvEXT( &OGLRender.TColor2[ i ].ar );
            p_glFogCoordfEXT( OGLRender.TFog[ i ].af );
            if(OpenGL.ActiveTMUs)
            {
                glTexCoord4fv( &OGLRender.TTexture[0][ i ].as );
                if(p_glMultiTexCoord4fvARB)
                {
                    for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                        p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TTexture[j][ i ].as );
                }
            }
            glVertex3fv( &OGLRender.TVertex[ i ].ax );
            
            glColor3fv( &OGLRender.TColor[ i ].br );
            p_glSecondaryColor3fvEXT( &OGLRender.TColor2[ i ].br );
            p_glFogCoordfEXT( OGLRender.TFog[ i ].bf );
            if(OpenGL.ActiveTMUs)
            {
                glTexCoord4fv( &OGLRender.TTexture[0][ i ].bs );
                if(p_glMultiTexCoord4fvARB)
                {
                    for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                        p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TTexture[j][ i ].bs );
                }
            }
            glVertex3fv( &OGLRender.TVertex[ i ].bx );
            
            glColor3fv( &OGLRender.TColor[ i ].cr );
            p_glSecondaryColor3fvEXT( &OGLRender.TColor2[ i ].cr );
            p_glFogCoordfEXT( OGLRender.TFog[ i ].cf );
            if(OpenGL.ActiveTMUs)
            {
                glTexCoord4fv( &OGLRender.TTexture[0][ i ].cs );
                if(p_glMultiTexCoord4fvARB)
                {
                    for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                        p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TTexture[j][ i ].cs );
                }
            }
            glVertex3fv( &OGLRender.TVertex[ i ].cx );
        }
        glEnd( );
        
        //resstore client states
        if(!OpenGL_IsAlphaTest_Enable())
            glDisable( GL_ALPHA_TEST );
        glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
    }
    else
    {
        if ( GLExt._GL_EXT_vertex_array )
        {
            RenderUpdateArrays();
            p_glDrawArraysEXT(GL_TRIANGLES, 0, OGLRender.NumberOfTriangles * 3);
        }
        else
        {
            glBegin( GL_TRIANGLES );
            for ( int i = 0; i < OGLRender.NumberOfTriangles; i++ )
            {
                glColor4fv( &OGLRender.TColor[ i ].ar );
                if(GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColor3fvEXT( &OGLRender.TColor2[ i ].ar );
                if(GLExt._GL_EXT_fog_coord && OpenGL.Fog)
                    p_glFogCoordfEXT( OGLRender.TFog[ i ].af );
                if(OpenGL.ActiveTMUs)
                {
                    glTexCoord4fv( &OGLRender.TTexture[0][ i ].as );
                    if(p_glMultiTexCoord4fvARB)
                    {
                        for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                            p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TTexture[j][ i ].as );
                    }
                }                    
                glVertex3fv( &OGLRender.TVertex[ i ].ax );
                
                glColor4fv( &OGLRender.TColor[ i ].br );
                if(GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColor3fvEXT( &OGLRender.TColor2[ i ].br );
                if(GLExt._GL_EXT_fog_coord && OpenGL.Fog)
                    p_glFogCoordfEXT( OGLRender.TFog[ i ].bf );
                if(OpenGL.ActiveTMUs)
                {
                    glTexCoord4fv( &OGLRender.TTexture[0][ i ].bs );
                    if(p_glMultiTexCoord4fvARB)
                    {
                        for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                            p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TTexture[j][ i ].bs );
                    }
                }
                glVertex3fv( &OGLRender.TVertex[ i ].bx );
                
                glColor4fv( &OGLRender.TColor[ i ].cr );
                if(GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColor3fvEXT( &OGLRender.TColor2[ i ].cr );
                if(GLExt._GL_EXT_fog_coord && OpenGL.Fog)
                    p_glFogCoordfEXT( OGLRender.TFog[ i ].cf );
                if(OpenGL.ActiveTMUs)
                {
                    glTexCoord4fv( &OGLRender.TTexture[0][ i ].cs );
                    if(p_glMultiTexCoord4fvARB)
                    {
                        for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                            p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TTexture[j][ i ].cs );
                    }
                }
                glVertex3fv( &OGLRender.TVertex[ i ].cx );
            }
            glEnd( );
        }
    }
  
    if ( !GLExt._GL_EXT_secondary_color )
    {
        glBlendFunc( GL_ONE, GL_ONE );
        glEnable( GL_BLEND );
        glDisable( GL_TEXTURE_2D );

        if ( OpenGL.DepthBufferType == 1)
        {
            glPolygonOffset( 1.0f, 0.5f );
        }
        else
        {
            glPolygonOffset( -1.0f, -0.5f );
        }

        glEnable( GL_POLYGON_OFFSET_FILL );

        if (GLExt._GL_EXT_vertex_array )
        {
            p_glColorPointerEXT(4, GL_FLOAT, 0, OGLRender.NumberOfTriangles * 3, OGLRender.TColor2);
            p_glDrawArraysEXT( GL_TRIANGLES, 0, OGLRender.NumberOfTriangles * 3 );
        }
        else
        {
            glBegin( GL_TRIANGLES );
            for ( int i = 0; i < OGLRender.NumberOfTriangles; i++ )
            {
                glColor4fv( &OGLRender.TColor2[ i ].ar );
                glVertex3fv( &OGLRender.TVertex[ i ].ax );

                glColor4fv( &OGLRender.TColor2[ i ].br );
                glVertex3fv( &OGLRender.TVertex[ i ].bx );

                glColor4fv( &OGLRender.TColor2[ i ].cr );
                glVertex3fv( &OGLRender.TVertex[ i ].cx );
            }
            glEnd( );
        }

        //restore client states
        if ( !p_glBlendFuncSeparateEXT )
        {
            glBlendFunc( OpenGL.SrcBlend, OpenGL.DstBlend );
        }
        else
        {
            p_glBlendFuncSeparateEXT( OpenGL.SrcBlend, OpenGL.DstBlend, 
                                    OpenGL.SrcAlphaBlend, OpenGL.DstAlphaBlend );
        }
        if ( !OpenGL.Blend )
            glDisable( GL_BLEND );
        if(OpenGL.ActiveTMUs)
            glEnable( GL_TEXTURE_2D );
        if ( Glide.State.DepthBiasLevel )
        {
            glPolygonOffset( 1.0f, OpenGL.DepthBiasLevel );
        }
        else
        {
            glDisable( GL_POLYGON_OFFSET_FILL );
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        if ( OGLRender.NumberOfTriangles > OGLRender.MaxSequencedTriangles )
        {
            OGLRender.MaxSequencedTriangles = OGLRender.NumberOfTriangles;
        }
    }
    LOGD(GLIDE_DEBUG, "Render::DrawTriangles" );

    OGLState::apply_all();
    OGLRender.NumberOfTriangles = 0;
}

void RenderAddTriangle( const GrVertex *a, const GrVertex *b, const GrVertex *c, bool unsnap )
{
    TColorStruct     Local, Other;
    TColorStruct     *pC, *pC2;
    TVertexStruct    *pV;
    TTextureStruct   *pTS[OPENGLIDE_NUM_TMU];
    TFogStruct       *pF;
    float            atmuoow;
    float            btmuoow;
    float            ctmuoow;
    float            hAspect, wAspect, maxoow;

    pC = &OGLRender.TColor[ OGLRender.NumberOfTriangles ];
    pC2 = &OGLRender.TColor2[ OGLRender.NumberOfTriangles ];
    pV = &OGLRender.TVertex[ OGLRender.NumberOfTriangles ];
    for(int j = 0; j < OpenGL.ActiveTMUs; ++j)
        pTS[j] = &OGLRender.TTexture[j][ OGLRender.NumberOfTriangles ];

    ZeroMemory( pC2, sizeof( TColorStruct ) );

    if ( ( Glide.State.STWHint & GR_STWHINT_W_DIFF_TMU0 ) == 0 )
    {
        atmuoow = a->oow;
        btmuoow = b->oow;
        ctmuoow = c->oow;
    }
    else
    {
        atmuoow = a->tmuvtx[ 0 ].oow;
        btmuoow = b->tmuvtx[ 0 ].oow;
        ctmuoow = c->tmuvtx[ 0 ].oow;
    }

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = a->a * D1OVER255;
            Local.ba = b->a * D1OVER255;
            Local.ca = c->a * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = Local.ba = Local.ca = OpenGL.ConstantColor[ 3 ];
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = a->z * D1OVER255;
            Local.ba = b->z * D1OVER255;
            Local.ca = c->z * D1OVER255;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = a->a * D1OVER255;
            Other.ba = b->a * D1OVER255;
            Other.ca = c->a * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = Other.ba = Other.ca = OpenGL.ConstantColor[ 3 ];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
            {
                Other.aa = Other.ba = Other.ca = 1.0f;
            }
            else
            {
                Other.aa = Other.ba = Other.ca = 0.0f;
            }
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = a->r * D1OVER255;
            Local.ag = a->g * D1OVER255;
            Local.ab = a->b * D1OVER255;
            Local.br = b->r * D1OVER255;
            Local.bg = b->g * D1OVER255;
            Local.bb = b->b * D1OVER255;
            Local.cr = c->r * D1OVER255;
            Local.cg = c->g * D1OVER255;
            Local.cb = c->b * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = Local.br = Local.cr = OpenGL.ConstantColor[ 0 ];
            Local.ag = Local.bg = Local.cg = OpenGL.ConstantColor[ 1 ];
            Local.ab = Local.bb = Local.cb = OpenGL.ConstantColor[ 2 ];
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = a->r * D1OVER255;
            Other.ag = a->g * D1OVER255;
            Other.ab = a->b * D1OVER255;
            Other.br = b->r * D1OVER255;
            Other.bg = b->g * D1OVER255;
            Other.bb = b->b * D1OVER255;
            Other.cr = c->r * D1OVER255;
            Other.cg = c->g * D1OVER255;
            Other.cb = c->b * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = Other.br = Other.cr = OpenGL.ConstantColor[ 0 ];
            Other.ag = Other.bg = Other.cg = OpenGL.ConstantColor[ 1 ];
            Other.ab = Other.bb = Other.cb = OpenGL.ConstantColor[ 2 ];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
            {
                Other.ar = Other.ag = Other.ab = 1.0f;
                Other.br = Other.bg = Other.bb = 1.0f;
                Other.cr = Other.cg = Other.cb = 1.0f;
            }
            else
            {
                Other.ar = Other.ag = Other.ab = 0.0f;
                Other.br = Other.bg = Other.bb = 0.0f;
                Other.cr = Other.cg = Other.cb = 0.0f;
            }
            break;
        }
    }

    ColorFunctionFunc( pC, pC2, &Local, &Other );

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = pC->ba = pC->ca = 0.0f;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        pC->ba = Local.ba;
        pC->ca = Local.ca;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = ( 1.0f - AlphaFactorFunc( Local.aa, Other.aa ) ) * Local.aa;
        pC->ba = ( 1.0f - AlphaFactorFunc( Local.ba, Other.ba ) ) * Local.ba;
        pC->ca = ( 1.0f - AlphaFactorFunc( Local.ca, Other.ca ) ) * Local.ca;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba;
        pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * Other.ca;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa + Local.aa;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba + Local.ba;
        pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * Other.ca + Local.ca;
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
//      pC2->ca =  Local.ca;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa );
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba );
        pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * ( Other.ca - Local.ca );
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) + Local.aa;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba ) + Local.ba;
        pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * ( Other.ca - Local.ca ) + Local.ca;
//      pC2->aa =  Local.ba;
//      pC2->ba =  Local.ba;
//      pC2->ca =  Local.ca;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = 1.0f - pC->ar - pC2->ar;
        pC->ag = 1.0f - pC->ag - pC2->ag;
        pC->ab = 1.0f - pC->ab - pC2->ab;
        pC->br = 1.0f - pC->br - pC2->br;
        pC->bg = 1.0f - pC->bg - pC2->bg;
        pC->bb = 1.0f - pC->bb - pC2->bb;
        pC->cr = 1.0f - pC->cr - pC2->cr;
        pC->cg = 1.0f - pC->cg - pC2->cg;
        pC->cb = 1.0f - pC->cb - pC2->cb;
        pC2->ar = pC2->ag = pC2->ab = 0.0f;
        pC2->br = pC2->bg = pC2->bb = 0.0f;
        pC2->cr = pC2->cg = pC2->cb = 0.0f;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = 1.0f - pC->aa - pC2->aa;
        pC->ba = 1.0f - pC->ba - pC2->ba;
        pC->ca = 1.0f - pC->ca - pC2->ca;
        pC2->aa = pC2->ba = pC2->ca = 0.0f;
    }
    
    // Z-Buffering
    /*
    if ( ( Glide.State.DepthBufferMode == GR_DEPTHBUFFER_DISABLE ) || 
         ( Glide.State.DepthFunction == GR_CMP_ALWAYS ) )
    */
    /*
    NOTE: the intention of this condition is probably to avoid unnecessary calculattion of z,
    although setting z=0 (infinite far) doesn't affect the result of this draw call,
    this also making later blocked-by-z draws appear, if no ojbects drawn before.
    special effects may set depthfunc to always but still write depth, on weird cases.
    so, if z-buffering is enabled, then the 100 % correct way is to caluculate depth.
    for now, just leave GL_ALWAYS here, to be removed
    */
    if (OpenGL.DepthBufferType == 0 || OpenGL.DepthFunction == GL_ALWAYS)
    {
        pV->az = 0.0f;
        pV->bz = 0.0f;
        pV->cz = 0.0f;
    }
    else
    if ( OpenGL.DepthBufferType == 1 )
    {
        pV->az = a->ooz * D1OVER65535;
        pV->bz = b->ooz * D1OVER65535;
        pV->cz = c->ooz * D1OVER65535;
    }
    else
    {
        static bool precisionFix = !!CFG_GetInt("render.PrecisionFix");
       /*
        * For silly values of oow, depth buffering doesn't
        * seem to work, so map them to a sensible z.  When
        * games use these silly values, they probably don't
        * use z buffering anyway.
        */

        //oow can > 1 of client's (software transformations) near plane < 1.. 
        //what's the near plane used by games? guessed from this code, it is 1.
        // if ( a->oow > 1.0f )
        // {
        //     pV->az = pV->bz = pV->cz = 1.0f;
        // }
        //else 
        if ( precisionFix )
        {   // Fix precision to 16 integer bits.
            // this round the depth to nearest integer. no effect on my PC (16 bit depth). I checked the OpenGL 1.0/1.1 spec,
            // whether OpenGL will round the float-points to integer is no specfied (not mentioned, only mentioned for color)
            // so this could be useful, probably for old hardware.
            FxU32 w;
            w      = (FxU32)((a->oow * 65535.0f) + 0.5f);
            pV->az = (float)w * D1OVER65535;
            w      = (FxU32)((b->oow * 65535.0f) + 0.5f);
            pV->bz = (float)w * D1OVER65535;
            w      = (FxU32)((c->oow * 65535.0f) + 0.5f);
            pV->cz = (float)w * D1OVER65535;
        }
        else
        {
            pV->az = a->oow;
            pV->bz = b->oow;
            pV->cz = c->oow;
        }
    }

    if ( ( unsnap ) &&
         ( a->x > vertex_snap_compare ) )
    {
        pV->ax = a->x - vertex_snap;
        pV->ay = a->y - vertex_snap;
        pV->bx = b->x - vertex_snap;
        pV->by = b->y - vertex_snap;
        pV->cx = c->x - vertex_snap;
        pV->cy = c->y - vertex_snap;
    }
    else
    {
        pV->ax = a->x;
        pV->ay = a->y;
        pV->bx = b->x;
        pV->by = b->y;
        pV->cx = c->x;
        pV->cy = c->y;
    }

    if ( OpenGL.ActiveTMUs )
    {
        maxoow = 1.0f / max( atmuoow, max( btmuoow, ctmuoow ) );

        for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        {
            Textures[i]->GetAspect( &hAspect, &wAspect );

            pTS[i]->as = a->tmuvtx[ i ].sow * wAspect * maxoow;
            pTS[i]->at = a->tmuvtx[ i ].tow * hAspect * maxoow;
            pTS[i]->bs = b->tmuvtx[ i ].sow * wAspect * maxoow;
            pTS[i]->bt = b->tmuvtx[ i ].tow * hAspect * maxoow;
            pTS[i]->cs = c->tmuvtx[ i ].sow * wAspect * maxoow;
            pTS[i]->ct = c->tmuvtx[ i ].tow * hAspect * maxoow;

            pTS[i]->aq = pTS[i]->bq = pTS[i] ->cq= 0.0f;
            pTS[i]->aoow = atmuoow * maxoow;
            pTS[i]->boow = btmuoow * maxoow;
            pTS[i]->coow = ctmuoow * maxoow;
        }
    }

    if( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        pF = &OGLRender.TFog[ OGLRender.NumberOfTriangles ];
        if ( Glide.State.FogMode == GR_FOG_WITH_TABLE )
//        if ( Glide.State.FogMode & GR_FOG_WITH_TABLE )
        {
            pF->af = (float)FogWithTableOnQ(a->oow) * D1OVER255;
            pF->bf = (float)FogWithTableOnQ(b->oow) * D1OVER255;
            pF->cf = (float)FogWithTableOnQ(c->oow) * D1OVER255;
        }
        else
        {
            pF->af = a->a * D1OVER255;
            pF->bf = b->a * D1OVER255;
            pF->cf = c->a * D1OVER255;
        }
//        if ( Glide.State.FogMode & GR_FOG_ADD2 )
//        {
//            pF->af = 1.0f - pF->af;
//            pF->bf = 1.0f - pF->bf;
//            pF->cf = 1.0f - pF->cf;
//        }
        
        if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        {
            DEBUG_MIN_MAX( pF->af, OGLRender.MaxF, OGLRender.MinF );
            DEBUG_MIN_MAX( pF->bf, OGLRender.MaxF, OGLRender.MinF );
            DEBUG_MIN_MAX( pF->bf, OGLRender.MaxF, OGLRender.MinF );
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        DEBUG_MIN_MAX( pC->ar, OGLRender.MaxR, OGLRender.MinR );
        DEBUG_MIN_MAX( pC->br, OGLRender.MaxR, OGLRender.MinR );
        DEBUG_MIN_MAX( pC->cr, OGLRender.MaxR, OGLRender.MinR );
        
        DEBUG_MIN_MAX( pC->ag, OGLRender.MaxG, OGLRender.MinG );
        DEBUG_MIN_MAX( pC->bg, OGLRender.MaxG, OGLRender.MinG );
        DEBUG_MIN_MAX( pC->cg, OGLRender.MaxG, OGLRender.MinG );

        DEBUG_MIN_MAX( pC->ab, OGLRender.MaxB, OGLRender.MinB );
        DEBUG_MIN_MAX( pC->bb, OGLRender.MaxB, OGLRender.MinB );
        DEBUG_MIN_MAX( pC->cb, OGLRender.MaxB, OGLRender.MinB );

        DEBUG_MIN_MAX( pC->aa, OGLRender.MaxA, OGLRender.MinA );
        DEBUG_MIN_MAX( pC->ba, OGLRender.MaxA, OGLRender.MinA );
        DEBUG_MIN_MAX( pC->ca, OGLRender.MaxA, OGLRender.MinA );

        DEBUG_MIN_MAX( pV->az, OGLRender.MaxZ, OGLRender.MinZ );
        DEBUG_MIN_MAX( pV->bz, OGLRender.MaxZ, OGLRender.MinZ );
        DEBUG_MIN_MAX( pV->cz, OGLRender.MaxZ, OGLRender.MinZ );

        DEBUG_MIN_MAX( pV->ax, OGLRender.MaxX, OGLRender.MinX );
        DEBUG_MIN_MAX( pV->bx, OGLRender.MaxX, OGLRender.MinX );
        DEBUG_MIN_MAX( pV->cx, OGLRender.MaxX, OGLRender.MinX );

        DEBUG_MIN_MAX( pV->ay, OGLRender.MaxY, OGLRender.MinY );
        DEBUG_MIN_MAX( pV->by, OGLRender.MaxY, OGLRender.MinY );
        DEBUG_MIN_MAX( pV->cy, OGLRender.MaxY, OGLRender.MinY );

        DEBUG_MIN_MAX( pTS[0]->as, OGLRender.MaxS, OGLRender.MinS );
        DEBUG_MIN_MAX( pTS[0]->bs, OGLRender.MaxS, OGLRender.MinS );
        DEBUG_MIN_MAX( pTS[0]->cs, OGLRender.MaxS, OGLRender.MinS );

        DEBUG_MIN_MAX( pTS[0]->at, OGLRender.MaxT, OGLRender.MinT );
        DEBUG_MIN_MAX( pTS[0]->bt, OGLRender.MaxT, OGLRender.MinT );
        DEBUG_MIN_MAX( pTS[0]->ct, OGLRender.MaxT, OGLRender.MinT );
    }
    
    OGLRender.NumberOfTriangles++;

    if ( OGLRender.NumberOfTriangles >= ( MAXTRIANGLES - 1 ) )
    {
        RenderDrawTriangles();
    }

    LOGD(OPENGL_DEBUG, "Render::AddTriangle" );
}

void RenderAddLine( const GrVertex *a, const GrVertex *b, bool unsnap )
{
    TColorStruct     Local, Other, CFactor;
    TColorStruct     *pC, *pC2;
    TVertexStruct    *pV;
    TTextureStruct   *pTS;
    TFogStruct       *pF;
    float            atmuoow;
    float            btmuoow;
    float            hAspect, wAspect;

    pC  = &OGLRender.TColor[ MAXTRIANGLES ];
    pC2 = &OGLRender.TColor2[ MAXTRIANGLES ];
    pV  = &OGLRender.TVertex[ MAXTRIANGLES ];
    pF  = &OGLRender.TFog[ MAXTRIANGLES ];
    pTS = &OGLRender.TTexture[0][ OGLRender.NumberOfTriangles ];

    // Color Stuff, need to optimize it
    ZeroMemory( pC2, sizeof( TColorStruct ) );

    if ( ( Glide.State.STWHint & GR_STWHINT_W_DIFF_TMU0 ) == 0 )
    {
        atmuoow = a->oow;
        btmuoow = b->oow;
    }
    else
    {
        atmuoow = a->tmuvtx[ 0 ].oow;
        btmuoow = b->tmuvtx[ 0 ].oow;
    }

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = a->a * D1OVER255;
            Local.ba = b->a * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = Local.ba = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = a->z;
            Local.ba = b->z;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = a->a * D1OVER255;
            Other.ba = b->a * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = Other.ba = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.aa = Other.ba = 1.0f;
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = a->r * D1OVER255;
            Local.ag = a->g * D1OVER255;
            Local.ab = a->b * D1OVER255;
            Local.br = b->r * D1OVER255;
            Local.bg = b->g * D1OVER255;
            Local.bb = b->b * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = Local.br = OpenGL.ConstantColor[0];
            Local.ag = Local.bg = OpenGL.ConstantColor[1];
            Local.ab = Local.bb = OpenGL.ConstantColor[2];
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = a->r * D1OVER255;
            Other.ag = a->g * D1OVER255;
            Other.ab = a->b * D1OVER255;
            Other.br = b->r * D1OVER255;
            Other.bg = b->g * D1OVER255;
            Other.bb = b->b * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = Other.br = OpenGL.ConstantColor[0];
            Other.ag = Other.bg = OpenGL.ConstantColor[1];
            Other.ab = Other.bb = OpenGL.ConstantColor[2];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.ar = Other.ag = Other.ab = 1.0f;
            Other.br = Other.bg = Other.bb = 1.0f;
            break;
        }
    }

    switch ( Glide.State.ColorCombineFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->ar = pC->ag = pC->ab = 0.0f; 
        pC->br = pC->bg = pC->bb = 0.0f; 
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
        pC->ar = Local.ar;
        pC->ag = Local.ag;
        pC->ab = Local.ab;
        pC->br = Local.br;
        pC->bg = Local.bg;
        pC->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->ar = pC->ag = pC->ab = Local.aa;
        pC->br = pC->bg = pC->bb = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC->br = CFactor.br * Other.br;
        pC->bg = CFactor.bg * Other.bg;
        pC->bb = CFactor.bb * Other.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC->br = CFactor.br * Other.br;
        pC->bg = CFactor.bg * Other.bg;
        pC->bb = CFactor.bb * Other.bb;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        pC2->br = Local.br;
        pC2->bg = Local.bg;
        pC2->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC->br = CFactor.br * Other.br;
        pC->bg = CFactor.bg * Other.bg;
        pC->bb = CFactor.bb * Other.bb;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        pC2->br = pC2->bg = pC2->bb = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * (Other.ar - Local.ar);
        pC->ag = CFactor.ag * (Other.ag - Local.ag);
        pC->ab = CFactor.ab * (Other.ab - Local.ab);
        pC->br = CFactor.br * (Other.br - Local.br);
        pC->bg = CFactor.bg * (Other.bg - Local.bg);
        pC->bb = CFactor.bb * (Other.bb - Local.bb);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = Local.ar;
            pC->ag = Local.ag;
            pC->ab = Local.ab;
            pC->br = Local.br;
            pC->bg = Local.bg;
            pC->bb = Local.bb;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC->br = CFactor.br * (Other.br - Local.br);
            pC->bg = CFactor.bg * (Other.bg - Local.bg);
            pC->bb = CFactor.bb * (Other.bb - Local.bb);
            pC2->ar = Local.ar;
            pC2->ag = Local.ag;
            pC2->ab = Local.ab;
            pC2->br = Local.br;
            pC2->bg = Local.bg;
            pC2->bb = Local.bb;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = pC->ag = pC->ab = Local.aa;
            pC->br = pC->bg = pC->bb = Local.ba;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC->br = CFactor.br * (Other.br - Local.br);
            pC->bg = CFactor.bg * (Other.bg - Local.bg);
            pC->bb = CFactor.bb * (Other.bb - Local.bb);
            pC2->ar = pC2->ag = pC2->ab = Local.aa;
            pC2->br = pC2->bg = pC2->bb = Local.ba;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = ( 1.0f - CFactor.ar ) * Local.ar;
        pC->ag = ( 1.0f - CFactor.ag ) * Local.ag;
        pC->ab = ( 1.0f - CFactor.ab ) * Local.ab;
        pC->br = ( 1.0f - CFactor.br ) * Local.br;
        pC->bg = ( 1.0f - CFactor.bg ) * Local.bg;
        pC->bb = ( 1.0f - CFactor.bb ) * Local.bb;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        pC2->br = Local.br;
        pC2->bg = Local.bg;
        pC2->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * -Local.ar;
        pC->ag = CFactor.ag * -Local.ag;
        pC->ab = CFactor.ab * -Local.ab;
        pC->br = CFactor.br * -Local.br;
        pC->bg = CFactor.bg * -Local.bg;
        pC->bb = CFactor.bb * -Local.bb;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        pC2->br = pC2->bg = pC2->bb = Local.ba;
        break;
    }

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = pC->ba = 0.0f;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        pC->ba = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = ((1.0f - AlphaFactorFunc( Local.aa, Other.aa )) * Local.aa);
        pC->ba = ((1.0f - AlphaFactorFunc( Local.ba, Other.ba )) * Local.ba);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa);
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa + Local.aa);
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba + Local.ba);
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ));
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba ));
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) + Local.aa);
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba ) + Local.ba);
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = 1.0f - pC->ar - pC2->ar;
        pC->ag = 1.0f - pC->ag - pC2->ag;
        pC->ab = 1.0f - pC->ab - pC2->ab;
        pC->br = 1.0f - pC->br - pC2->br;
        pC->bg = 1.0f - pC->bg - pC2->bg;
        pC->bb = 1.0f - pC->bb - pC2->bb;
        pC2->ar = pC2->ag = pC2->ab = 0.0f;
        pC2->br = pC2->bg = pC2->bb = 0.0f;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = 1.0f - pC->aa - pC2->aa;
        pC->ba = 1.0f - pC->ba - pC2->ba;
        pC2->aa = pC2->ba = 0.0f;
    }
    
    // Z-Buffering
    if (OpenGL.DepthBufferType == 0 || OpenGL.DepthFunction == GL_ALWAYS)
    {
        pV->az = 0.0f;
        pV->bz = 0.0f;
    }
    else 
    if ( OpenGL.DepthBufferType == 1 )
    {
        pV->az = a->ooz * D1OVER65535;
        pV->bz = b->ooz * D1OVER65535;
    }
    else
    {
        static bool precisionFix = !!CFG_GetInt("render.PrecisionFix");
       /*
        * For silly values of oow, depth buffering doesn't
        * seem to work, so map them to a sensible z.  When
        * games use these silly values, they probably don't
        * use z buffering anyway.
        */
        // if ( a->oow > 1.0f )
        // {
        //     pV->az = pV->bz = 1.0f;
        // }
        // else 
        if ( precisionFix )
        {   // Fix precision to 16 integer bits.
            FxU32 w;
            w      = (FxU32)((a->oow * 65535.0f) + 0.5f);
            pV->az = (float)w * D1OVER65535;
            w      = (FxU32)((b->oow * 65535.0f) + 0.5f);
            pV->bz = (float)w * D1OVER65535;
        }
        else
        {
            pV->az = a->oow;
            pV->bz = b->oow;
        }
    }

    if ( ( unsnap ) &&
         ( a->x > vertex_snap_compare ) )
    {
        pV->ax = a->x - vertex_snap;
        pV->ay = a->y - vertex_snap;
        pV->bx = b->x - vertex_snap;
        pV->by = b->y - vertex_snap;
    }
    else
    {
        pV->ax = a->x;
        pV->ay = a->y;
        pV->bx = b->x;
        pV->by = b->y;
    }

    if ( OpenGL.ActiveTMUs )
    {
        Textures[0]->GetAspect( &hAspect, &wAspect );

        pTS->as = a->tmuvtx[0].sow * wAspect; // / a->oow;
        pTS->at = a->tmuvtx[0].tow * hAspect; // / a->oow;
        pTS->bs = b->tmuvtx[0].sow * wAspect; // / b->oow;
        pTS->bt = b->tmuvtx[0].tow * hAspect; // / b->oow;

        pTS->aq = pTS->bq = 0.0f;
        pTS->aoow = atmuoow;
        pTS->boow = btmuoow;
    }

    if ( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        pF->af = (float)OpenGL.FogTable[ (FxU16)(1.0f / a->oow) ] * D1OVER255;
        pF->bf = (float)OpenGL.FogTable[ (FxU16)(1.0f / b->oow) ] * D1OVER255;

        if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        {
            DEBUG_MIN_MAX( pF->af, OGLRender.MaxF, OGLRender.MinF );
            DEBUG_MIN_MAX( pF->bf, OGLRender.MaxF, OGLRender.MinF );
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        DEBUG_MIN_MAX( pC->ar, OGLRender.MaxR, OGLRender.MinR );
        DEBUG_MIN_MAX( pC->br, OGLRender.MaxR, OGLRender.MinR );
        
        DEBUG_MIN_MAX( pC->ag, OGLRender.MaxG, OGLRender.MinG );
        DEBUG_MIN_MAX( pC->bg, OGLRender.MaxG, OGLRender.MinG );

        DEBUG_MIN_MAX( pC->ab, OGLRender.MaxB, OGLRender.MinB );
        DEBUG_MIN_MAX( pC->bb, OGLRender.MaxB, OGLRender.MinB );

        DEBUG_MIN_MAX( pC->aa, OGLRender.MaxA, OGLRender.MinA );
        DEBUG_MIN_MAX( pC->ba, OGLRender.MaxA, OGLRender.MinA );

        DEBUG_MIN_MAX( pV->az, OGLRender.MaxZ, OGLRender.MinZ );
        DEBUG_MIN_MAX( pV->bz, OGLRender.MaxZ, OGLRender.MinZ );

        DEBUG_MIN_MAX( pV->ax, OGLRender.MaxX, OGLRender.MinX );
        DEBUG_MIN_MAX( pV->bx, OGLRender.MaxX, OGLRender.MinX );

        DEBUG_MIN_MAX( pV->ay, OGLRender.MaxY, OGLRender.MinY );
        DEBUG_MIN_MAX( pV->by, OGLRender.MaxY, OGLRender.MinY );

        DEBUG_MIN_MAX( pTS->as, OGLRender.MaxS, OGLRender.MinS );
        DEBUG_MIN_MAX( pTS->bs, OGLRender.MaxS, OGLRender.MinS );

        DEBUG_MIN_MAX( pTS->at, OGLRender.MaxT, OGLRender.MinT );
        DEBUG_MIN_MAX( pTS->bt, OGLRender.MaxT, OGLRender.MinT );
    }

    ENSURE_GLCONTEXT();

    if(OpenGL.ActiveTMUs)
        Textures[0]->MakeReady();
    
    glBegin( GL_LINES );
        glColor4fv( &pC->ar );
        p_glSecondaryColor3fvEXT( &pC2->ar );
        glTexCoord4fv( &pTS->as );
        p_glFogCoordfEXT( pF->af );
        glVertex3fv( &pV->ax );

        glColor4fv( &pC->br );
        p_glSecondaryColor3fvEXT( &pC2->br );
        glTexCoord4fv( &pTS->bs );
        p_glFogCoordfEXT( pF->bf );
        glVertex3fv( &pV->bx );
    glEnd();

    LOGD(OPENGL_DEBUG, "Render::AddLine" );
}

void RenderAddPoint( const GrVertex *a, bool unsnap )
{
    TColorStruct     Local, Other, CFactor;
    TColorStruct     *pC, *pC2;
    TVertexStruct    *pV;
    TTextureStruct   *pTS;
    TFogStruct       *pF;
    float            hAspect, wAspect;

    pC  = &OGLRender.TColor[ MAXTRIANGLES ];
    pC2 = &OGLRender.TColor2[ MAXTRIANGLES ];
    pV  = &OGLRender.TVertex[ MAXTRIANGLES ];
    pF  = &OGLRender.TFog[ MAXTRIANGLES ];
    pTS = &OGLRender.TTexture[0][ OGLRender.NumberOfTriangles ];

    // Color Stuff, need to optimize it
    ZeroMemory( pC2, sizeof( TColorStruct ) );

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = a->a * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = a->z;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = a->a * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.aa = 1.0f;
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = a->r * D1OVER255;
            Local.ag = a->g * D1OVER255;
            Local.ab = a->b * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = OpenGL.ConstantColor[0];
            Local.ag = OpenGL.ConstantColor[1];
            Local.ab = OpenGL.ConstantColor[2];
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = a->r * D1OVER255;
            Other.ag = a->g * D1OVER255;
            Other.ab = a->b * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = OpenGL.ConstantColor[0];
            Other.ag = OpenGL.ConstantColor[1];
            Other.ab = OpenGL.ConstantColor[2];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.ar = Other.ag = Other.ab = 1.0f;
            break;
        }
    }

    switch ( Glide.State.ColorCombineFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->ar = pC->ag = pC->ab = 0.0f; 
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
        pC->ar = Local.ar;
        pC->ag = Local.ag;
        pC->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->ar = pC->ag = pC->ab = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * (Other.ar - Local.ar);
        pC->ag = CFactor.ag * (Other.ag - Local.ag);
        pC->ab = CFactor.ab * (Other.ab - Local.ab);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = Local.ar;
            pC->ag = Local.ag;
            pC->ab = Local.ab;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC2->ar = Local.ar;
            pC2->ag = Local.ag;
            pC2->ab = Local.ab;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = pC->ag = pC->ab = Local.aa;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC2->ar = pC2->ag = pC2->ab = Local.aa;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = ( 1.0f - CFactor.ar ) * Local.ar;
        pC->ag = ( 1.0f - CFactor.ag ) * Local.ag;
        pC->ab = ( 1.0f - CFactor.ab ) * Local.ab;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * -Local.ar;
        pC->ag = CFactor.ag * -Local.ag;
        pC->ab = CFactor.ab * -Local.ab;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        break;
    }

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = 0.0f;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = ((1.0f - AlphaFactorFunc( Local.aa, Other.aa )) * Local.aa);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa + Local.aa;
//      pC2->aa =  Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ));
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) + Local.aa;
//      pC2->aa =  Local.aa;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = 1.0f - pC->ar - pC2->ar;
        pC->ag = 1.0f - pC->ag - pC2->ag;
        pC->ab = 1.0f - pC->ab - pC2->ab;
        pC2->ar = pC2->ag = pC2->ab = 0.0f;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = 1.0f - pC->aa - pC2->aa;
        pC2->aa = 0.0f;
    }
    
    // Z-Buffering
    if (OpenGL.DepthBufferType == 0 || OpenGL.DepthFunction == GL_ALWAYS)
    {
        pV->az = 0.0f;
    }
    else 
    if ( OpenGL.DepthBufferType == 1 )
    {
        pV->az = a->ooz * D1OVER65535;
    }
    else
    {
        static bool precisionFix = !!CFG_GetInt("render.PrecisionFix");
        // if ( a->oow > 1.0f )
        // {
        //     pV->az = 1.0f;
        // }
        // else 
        if ( precisionFix )
        {   // Fix precision to 16 integer bits.
            FxU32 w;
            w      = (FxU32)((a->oow * 65535.0f) + 0.5f);
            pV->az = (float)w * D1OVER65535;
        }
        else
        {
            pV->az = a->oow;
        }
    }

    if ( ( unsnap ) &&
         ( a->x > vertex_snap_compare ) )
    {
        pV->ax = a->x - vertex_snap;
        pV->ay = a->y - vertex_snap;
    }
    else
    {
        pV->ax = a->x;
        pV->ay = a->y;
    }

    if ( OpenGL.ActiveTMUs )
    {
        Textures[0]->GetAspect( &hAspect, &wAspect );

        pTS->as = a->tmuvtx[0].sow * wAspect;
        pTS->at = a->tmuvtx[0].tow * hAspect;

        pTS->aq = 0.0f;
        pTS->aoow = a->oow;
    }

    if( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        pF->af = (float)OpenGL.FogTable[ (FxU16)(1.0f / a->oow) ] * D1OVER255;

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        DEBUG_MIN_MAX( pF->af, OGLRender.MaxF, OGLRender.MinF );
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        DEBUG_MIN_MAX( pC->ar, OGLRender.MaxR, OGLRender.MinR );
        
        DEBUG_MIN_MAX( pC->ag, OGLRender.MaxG, OGLRender.MinG );

        DEBUG_MIN_MAX( pC->ab, OGLRender.MaxB, OGLRender.MinB );

        DEBUG_MIN_MAX( pC->aa, OGLRender.MaxA, OGLRender.MinA );

        DEBUG_MIN_MAX( pV->az, OGLRender.MaxZ, OGLRender.MinZ );

        DEBUG_MIN_MAX( pV->ax, OGLRender.MaxX, OGLRender.MinX );

        DEBUG_MIN_MAX( pV->ay, OGLRender.MaxY, OGLRender.MinY );

        DEBUG_MIN_MAX( pTS->as, OGLRender.MaxS, OGLRender.MinS );

        DEBUG_MIN_MAX( pTS->at, OGLRender.MaxT, OGLRender.MinT );
    }

    ENSURE_GLCONTEXT();
    
    if(OpenGL.ActiveTMUs)
        Textures[0]->MakeReady();

    glBegin( GL_POINTS );
        glColor4fv( &pC->ar );
        p_glSecondaryColor3fvEXT( &pC2->ar );
        glTexCoord4fv( &pTS->as );
        p_glFogCoordfEXT( pF->af );
        glVertex3fv( &pV->ax );
    glEnd();

    LOGD(OPENGL_DEBUG, "Render::AddPoint" );
}

// Color Factor functions

void FASTCALL ColorFactor3Zero( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 0.0f;
    Result->br = Result->bg = Result->bb = 0.0f;
    Result->cr = Result->cg = Result->cb = 0.0f;
}

void FASTCALL ColorFactor3Local( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = ColorComponent->ar;
    Result->ag = ColorComponent->ag;
    Result->ab = ColorComponent->ab;
    Result->br = ColorComponent->br;
    Result->bg = ColorComponent->bg;
    Result->bb = ColorComponent->bb;
    Result->cr = ColorComponent->cr;
    Result->cg = ColorComponent->cg;
    Result->cb = ColorComponent->cb;
}

void FASTCALL ColorFactor3OtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = OtherAlpha->aa;
    Result->br = Result->bg = Result->bb = OtherAlpha->ba;
    Result->cr = Result->cg = Result->cb = OtherAlpha->ca;
}

void FASTCALL ColorFactor3LocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = ColorComponent->aa;
    Result->br = Result->bg = Result->bb = ColorComponent->ba;
    Result->cr = Result->cg = Result->cb = ColorComponent->ca;
}

void FASTCALL ColorFactor3OneMinusLocal( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = 1.0f - ColorComponent->ar;
    Result->ag = 1.0f - ColorComponent->ag;
    Result->ab = 1.0f - ColorComponent->ab;
    Result->br = 1.0f - ColorComponent->br;
    Result->bg = 1.0f - ColorComponent->bg;
    Result->bb = 1.0f - ColorComponent->bb;
    Result->cr = 1.0f - ColorComponent->cr;
    Result->cg = 1.0f - ColorComponent->cg;
    Result->cb = 1.0f - ColorComponent->cb;
}

void FASTCALL ColorFactor3OneMinusOtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 1.0f - OtherAlpha->aa;
    Result->br = Result->bg = Result->bb = 1.0f - OtherAlpha->ba;
    Result->cr = Result->cg = Result->cb = 1.0f - OtherAlpha->ca;
}

void FASTCALL ColorFactor3OneMinusLocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 1.0f - ColorComponent->aa;
    Result->br = Result->bg = Result->bb = 1.0f - ColorComponent->ba;
    Result->cr = Result->cg = Result->cb = 1.0f - ColorComponent->ca;
}

void FASTCALL ColorFactor3One( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 1.0f;
    Result->br = Result->bg = Result->bb = 1.0f;
    Result->cr = Result->cg = Result->cb = 1.0f;
}

// Alpha Factor functions

float AlphaFactorZero( float LocalAlpha, float OtherAlpha )
{
    return 0.0f;
}

float AlphaFactorLocal( float LocalAlpha, float OtherAlpha )
{
    return LocalAlpha;
}

float AlphaFactorOther( float LocalAlpha, float OtherAlpha )
{
    return OtherAlpha;
}

float AlphaFactorOneMinusLocal( float LocalAlpha, float OtherAlpha )
{
    return 1.0f - LocalAlpha;
}

float AlphaFactorOneMinusOther( float LocalAlpha, float OtherAlpha )
{
    return 1.0f - OtherAlpha;
}

float AlphaFactorOne( float LocalAlpha, float OtherAlpha )
{
    return 1.0f;
}

// Color functions

void ColorFunctionZero( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = pC->ag = pC->ab = 0.0f; 
    pC->br = pC->bg = pC->bb = 0.0f; 
    pC->cr = pC->cg = pC->cb = 0.0f; 
}

void ColorFunctionLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = Local->ar;
    pC->ag = Local->ag;
    pC->ab = Local->ab;
    pC->br = Local->br;
    pC->bg = Local->bg;
    pC->bb = Local->bb;
    pC->cr = Local->cr;
    pC->cg = Local->cg;
    pC->cb = Local->cb;
}

void ColorFunctionLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = pC->ag = pC->ab = Local->aa;
    pC->br = pC->bg = pC->bb = Local->ba;
    pC->cr = pC->cg = pC->cb = Local->ca;
}

void ColorFunctionScaleOther( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * Other->ar;
    pC->ag = CFactor.ag * Other->ag;
    pC->ab = CFactor.ab * Other->ab;
    pC->br = CFactor.br * Other->br;
    pC->bg = CFactor.bg * Other->bg;
    pC->bb = CFactor.bb * Other->bb;
    pC->cr = CFactor.cr * Other->cr;
    pC->cg = CFactor.cg * Other->cg;
    pC->cb = CFactor.cb * Other->cb;
}

void ColorFunctionScaleOtherAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * Other->ar;
    pC->ag = CFactor.ag * Other->ag;
    pC->ab = CFactor.ab * Other->ab;
    pC->br = CFactor.br * Other->br;
    pC->bg = CFactor.bg * Other->bg;
    pC->bb = CFactor.bb * Other->bb;
    pC->cr = CFactor.cr * Other->cr;
    pC->cg = CFactor.cg * Other->cg;
    pC->cb = CFactor.cb * Other->cb;
    pC2->ar = Local->ar;
    pC2->ag = Local->ag;
    pC2->ab = Local->ab;
    pC2->br = Local->br;
    pC2->bg = Local->bg;
    pC2->bb = Local->bb;
    pC2->cr = Local->cr;
    pC2->cg = Local->cg;
    pC2->cb = Local->cb;
}

void ColorFunctionScaleOtherAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * Other->ar;
    pC->ag = CFactor.ag * Other->ag;
    pC->ab = CFactor.ab * Other->ab;
    pC->br = CFactor.br * Other->br;
    pC->bg = CFactor.bg * Other->bg;
    pC->bb = CFactor.bb * Other->bb;
    pC->cr = CFactor.cr * Other->cr;
    pC->cg = CFactor.cg * Other->cg;
    pC->cb = CFactor.cb * Other->cb;
    pC2->ar = pC2->ag = pC2->ab = Local->aa;
    pC2->br = pC2->bg = pC2->bb = Local->ba;
    pC2->cr = pC2->cg = pC2->cb = Local->ca;
}

void ColorFunctionScaleOtherMinusLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * (Other->ar - Local->ar);
    pC->ag = CFactor.ag * (Other->ag - Local->ag);
    pC->ab = CFactor.ab * (Other->ab - Local->ab);
    pC->br = CFactor.br * (Other->br - Local->br);
    pC->bg = CFactor.bg * (Other->bg - Local->bg);
    pC->bb = CFactor.bb * (Other->bb - Local->bb);
    pC->cr = CFactor.cr * (Other->cr - Local->cr);
    pC->cg = CFactor.cg * (Other->cg - Local->cg);
    pC->cb = CFactor.cb * (Other->cb - Local->cb);
}

void ColorFunctionScaleOtherMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC->ar = Local->ar;
        pC->ag = Local->ag;
        pC->ab = Local->ab;
        pC->br = Local->br;
        pC->bg = Local->bg;
        pC->bb = Local->bb;
        pC->cr = Local->cr;
        pC->cg = Local->cg;
        pC->cb = Local->cb;
    }
    else
    {
		TColorStruct CFactor;
        ColorFactor3Func( &CFactor, Local, Other );
        pC->ar = CFactor.ar * (Other->ar - Local->ar);
        pC->ag = CFactor.ag * (Other->ag - Local->ag);
        pC->ab = CFactor.ab * (Other->ab - Local->ab);
        pC->br = CFactor.br * (Other->br - Local->br);
        pC->bg = CFactor.bg * (Other->bg - Local->bg);
        pC->bb = CFactor.bb * (Other->bb - Local->bb);
        pC->cr = CFactor.cr * (Other->cr - Local->cr);
        pC->cg = CFactor.cg * (Other->cg - Local->cg);
        pC->cb = CFactor.cb * (Other->cb - Local->cb);
        pC2->ar = Local->ar;
        pC2->ag = Local->ag;
        pC2->ab = Local->ab;
        pC2->br = Local->br;
        pC2->bg = Local->bg;
        pC2->bb = Local->bb;
        pC2->cr = Local->cr;
        pC2->cg = Local->cg;
        pC2->cb = Local->cb;
    }
}

void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC->ar = pC->ag = pC->ab = Local->aa;
        pC->br = pC->bg = pC->bb = Local->ba;
        pC->cr = pC->cg = pC->cb = Local->ca;
    }
    else
    {
		TColorStruct CFactor;
        ColorFactor3Func( &CFactor, Local, Other );
        pC->ar = CFactor.ar * (Other->ar - Local->ar);
        pC->ag = CFactor.ag * (Other->ag - Local->ag);
        pC->ab = CFactor.ab * (Other->ab - Local->ab);
        pC->br = CFactor.br * (Other->br - Local->br);
        pC->bg = CFactor.bg * (Other->bg - Local->bg);
        pC->bb = CFactor.bb * (Other->bb - Local->bb);
        pC->cr = CFactor.cr * (Other->cr - Local->cr);
        pC->cg = CFactor.cg * (Other->cg - Local->cg);
        pC->cb = CFactor.cb * (Other->cb - Local->cb);
        pC2->ar = pC2->ag = pC2->ab = Local->aa;
        pC2->br = pC2->bg = pC2->bb = Local->ba;
        pC2->cr = pC2->cg = pC2->cb = Local->ca;
    }
}

void ColorFunctionMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = ( 1.0f - CFactor.ar ) * Local->ar;
    pC->ag = ( 1.0f - CFactor.ag ) * Local->ag;
    pC->ab = ( 1.0f - CFactor.ab ) * Local->ab;
    pC->br = ( 1.0f - CFactor.br ) * Local->br;
    pC->bg = ( 1.0f - CFactor.bg ) * Local->bg;
    pC->bb = ( 1.0f - CFactor.bb ) * Local->bb;
    pC->cr = ( 1.0f - CFactor.cr ) * Local->cr;
    pC->cg = ( 1.0f - CFactor.cg ) * Local->cg;
    pC->cb = ( 1.0f - CFactor.cb ) * Local->cb;
    pC2->ar = Local->ar;
    pC2->ag = Local->ag;
    pC2->ab = Local->ab;
    pC2->br = Local->br;
    pC2->bg = Local->bg;
    pC2->bb = Local->bb;
    pC2->cr = Local->cr;
    pC2->cg = Local->cg;
    pC2->cb = Local->cb;
}

void ColorFunctionMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * -Local->ar;
    pC->ag = CFactor.ag * -Local->ag;
    pC->ab = CFactor.ab * -Local->ab;
    pC->br = CFactor.br * -Local->br;
    pC->bg = CFactor.bg * -Local->bg;
    pC->bb = CFactor.bb * -Local->bb;
    pC->cr = CFactor.cr * -Local->cr;
    pC->cg = CFactor.cg * -Local->cg;
    pC->cb = CFactor.cb * -Local->cb;
    pC2->ar = pC2->ag = pC2->ab = Local->aa;
    pC2->br = pC2->bg = pC2->bb = Local->ba;
    pC2->cr = pC2->cg = pC2->cb = Local->ca;
}
