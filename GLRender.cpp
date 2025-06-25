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

#if OG_INTVERTEXCOLOR == GL_BYTE
#define glColor4_v glColor4bv
#define glSecondaryColor3_vEXT p_glSecondaryColor3bvEXT
#elif OG_INTVERTEXCOLOR == GL_SHORT
#define glColor4_v glColor4sv
#define glSecondaryColor3_vEXT p_glSecondaryColor3svEXT
#else
#define glColor4_v glColor4fv
#define glSecondaryColor3_vEXT p_glSecondaryColor3fvEXT
#endif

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

static inline void Render_Internal_DrawTriangles()
{
    if ( GLExt._GL_EXT_vertex_array )
    {
        //glEnable(GL_VERTEX_ARRAY_EXT); //statically enabled
        p_glVertexPointerEXT(3, GL_FLOAT, 4*sizeof(GLfloat), OGLRender.NumberOfTriangles * 3, OGLRender.TVertex);

        //glEnable(GL_COLOR_ARRAY_EXT); //statically enabled
        p_glColorPointerEXT(4, OG_INTVERTEXCOLOR ? OG_INTVERTEXCOLOR : GL_FLOAT, 0, OGLRender.NumberOfTriangles * 3, OGLRender.TColor);

        if (GLExt._GL_EXT_secondary_color)
        {
            //glEnable(GL_SECONDARY_COLOR_ARRAY_EXT); //statically enabled
            p_glSecondaryColorPointerEXT(3, OG_INTVERTEXCOLOR ? OG_INTVERTEXCOLOR : GL_FLOAT, 4*sizeof(OGLRender.TColor2[0].ar), OGLRender.TColor2);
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

        p_glDrawArraysEXT(GL_TRIANGLES, 0, OGLRender.NumberOfTriangles * 3);
    }
    else
    {
        glBegin( GL_TRIANGLES );
        for ( int i = 0; i < OGLRender.NumberOfTriangles; i++ )
        {
            glColor4_v( &OGLRender.TColor[ i ].ar );
            if(GLExt._GL_EXT_secondary_color)
                glSecondaryColor3_vEXT( &OGLRender.TColor2[ i ].ar );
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
            
            glColor4_v( &OGLRender.TColor[ i ].br );
            if(GLExt._GL_EXT_secondary_color)
                glSecondaryColor3_vEXT( &OGLRender.TColor2[ i ].br );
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
            
            glColor4_v( &OGLRender.TColor[ i ].cr );
            if(GLExt._GL_EXT_secondary_color)
                glSecondaryColor3_vEXT( &OGLRender.TColor2[ i ].cr );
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

    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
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
    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        delete[] OGLRender.TTexture[i];
    delete[] OGLRender.TVertex;
    delete[] OGLRender.TFog;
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
        
        Render_Internal_DrawTriangles();
        
        //resstore client states
        if(!OpenGL_IsAlphaTest_Enable())
            glDisable( GL_ALPHA_TEST );
        glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
    }
    else
        Render_Internal_DrawTriangles();
  
    if ( !GLExt._GL_EXT_secondary_color )
    {
        glBlendFunc( GL_ONE, GL_ONE );
        glEnable( GL_BLEND );
        glDisable( GL_TEXTURE_2D );

        if ( OpenGL.DepthBufferType == 1)
            glPolygonOffset( 1.0f, 0.5f );
        else
            glPolygonOffset( -1.0f, -0.5f );

        glEnable( GL_POLYGON_OFFSET_FILL );

        if (GLExt._GL_EXT_vertex_array )
        {
            p_glColorPointerEXT(4, OG_INTVERTEXCOLOR ? OG_INTVERTEXCOLOR : GL_FLOAT, 0, OGLRender.NumberOfTriangles * 3, OGLRender.TColor2);
            glDisable(GL_TEXTURE_COORD_ARRAY_EXT);
            glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);
            p_glDrawArraysEXT( GL_TRIANGLES, 0, OGLRender.NumberOfTriangles * 3 );
        }
        else
        {
            glBegin( GL_TRIANGLES );
            for ( int i = 0; i < OGLRender.NumberOfTriangles; i++ )
            {
                glColor4_v( &OGLRender.TColor2[ i ].ar );
                glVertex3fv( &OGLRender.TVertex[ i ].ax );

                glColor4_v( &OGLRender.TColor2[ i ].br );
                glVertex3fv( &OGLRender.TVertex[ i ].bx );

                glColor4_v( &OGLRender.TColor2[ i ].cr );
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
            glPolygonOffset( 1.0f, OpenGL.DepthBiasLevel );
        else
            glDisable( GL_POLYGON_OFFSET_FILL );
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
    TColorStruct     *pC, *pC2;
    TVertexStruct    *pV;
    TTextureStruct   *pTS[OG_NUM_TMU];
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

    TColorStruct i;
    i.ar = a->r; i.ag = a->g; i.ab = a->b; i.aa = a->a;
    i.br = b->r; i.bg = b->g; i.bb = b->b; i.ba = b->a;
    i.cr = c->r; i.cg = c->g; i.cb = c->b; i.ca = c->a;
    float z[3] = {a->z, b->z, c->z};
    ColorAlphaCombine3(pC, pC2, &i, z);
    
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

    TColorStruct i;
    i.ar = a->r; i.ag = a->g; i.ab = a->b; i.aa = a->a;
    i.br = b->r; i.bg = b->g; i.bb = b->b; i.ba = b->a;
    float z[2] = {a->z, b->z};
    ColorAlphaCombine2(pC, pC2, &i, z);
    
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
        glColor4_v( &pC->ar );
        if(GLExt._GL_EXT_secondary_color)
            glSecondaryColor3_vEXT( &pC2->ar );
        glTexCoord4fv( &pTS->as );
        p_glFogCoordfEXT( pF->af );
        glVertex3fv( &pV->ax );

        glColor4_v( &pC->br );
        if(GLExt._GL_EXT_secondary_color)
            glSecondaryColor3_vEXT( &pC2->br );
        glTexCoord4fv( &pTS->bs );
        p_glFogCoordfEXT( pF->bf );
        glVertex3fv( &pV->bx );
    glEnd();

    LOGD(OPENGL_DEBUG, "Render::AddLine" );
}

void RenderAddPoint( const GrVertex *a, bool unsnap )
{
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

    TColorStruct i;
    i.ar = a->r; i.ag = a->g; i.ab = a->b; i.aa = a->a;
    ColorAlphaCombine1(pC, pC2, &i, a->z);
    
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
        glColor4_v( &pC->ar );
        if(GLExt._GL_EXT_secondary_color)
            glSecondaryColor3_vEXT( &pC2->ar );
        glTexCoord4fv( &pTS->as );
        p_glFogCoordfEXT( pF->af );
        glVertex3fv( &pV->ax );
    glEnd();

    LOGD(OPENGL_DEBUG, "Render::AddPoint" );
}

