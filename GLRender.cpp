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
#include "OGLTables.h"
#include "platform/error.h"

//**************************************************************
// Defines
//**************************************************************

#define DEBUG_MIN_MAX( var, maxvar, minvar )    \
    if ( var > maxvar ) maxvar = var;           \
    if ( var < minvar ) minvar = var;


static inline float FogWithTableOnQ(FxFloat q)
{
#if GR_FOG_TABLE_SIZE == 64 && 0 //experimental, a little bit noticeable banding
    FxU w = (FxU16)(1/q) | 0x1;
    FxU32 log2 = BSR(w);
    FxU32 i4 = log2*4;
	i4 += (w>>(log2-2))&0x3; //shfiting overflow is OK.
	FxU32 base = 1<<(log2-2);
	FxU32 lefts = (base-1)&w;
	FxU8 u8 = Glide.FogTable[i4] + (Glide.FogTable[i4+1]-Glide.FogTable[i4])*lefts/base;
    return (float)u8*D1OVER255;
#else
    return OpenGL.FogTable[(FxU16)(1/q)]; //orignal openglide implementation using 64K table 
 #endif
}

static inline void Render_Internal_DrawPrimitives()
{
    if ( GLExt._GL_EXT_vertex_array )
    {
        p_glVertexPointerEXT(3, GL_FLOAT, sizeof(Position), OGLRender.VertexCount, OGLRender.Positions);

        if(Glide.vcolorpacked )
        {
            p_glColorPointerEXT(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.VertexCount, OGLRender.PColor1);
            if (GLExt._GL_EXT_secondary_color)
                p_glSecondaryColorPointerEXT(3, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.PColor2);
        }
        else
        {
            p_glColorPointerEXT(4, GL_FLOAT, sizeof(Color), OGLRender.VertexCount, OGLRender.Color1);
            if (GLExt._GL_EXT_secondary_color)
                p_glSecondaryColorPointerEXT(3, GL_FLOAT, sizeof(Color), OGLRender.Color2);
        }

        if(OpenGL.ActiveTMUs)
        {
            glEnable(GL_TEXTURE_COORD_ARRAY_EXT);
            if (GLExt._GL_ARB_multitexture)
            {
                for(int i = 1; i < OpenGL.ActiveTMUs; ++i)
                {
                    p_glClientActiveTexture(GL_TEXTURE0_ARB+i);
                    //TODO: for Glie2/3 compatibility, don't need r/q, always do perspective divide
                    p_glTexCoordPointerEXT(4, GL_FLOAT, sizeof(TexStrq), OGLRender.VertexCount, OGLRender.TexCoords[i]);
                }
                p_glClientActiveTexture(GL_TEXTURE0_ARB);
            }
            p_glTexCoordPointerEXT(4, GL_FLOAT, sizeof(TexStrq), OGLRender.VertexCount, OGLRender.TexCoords[0]);
        }
        else
            glDisable(GL_TEXTURE_COORD_ARRAY_EXT);

        if (GLExt._GL_EXT_fog_coord && OpenGL.Fog)
        {
            //glEnable does not work. //https://registry.khronos.org/OpenGL/extensions/EXT/EXT_fog_coord.txt
            //GL_EXT_fog_coord && glEnableClientState needs OpenGL 1.1
            glEnableClientState(GL_FOG_COORDINATE_ARRAY_EXT);
            p_glFogCoordPointerEXT(GL_FLOAT, sizeof(float), OGLRender.Fogs);
        }
        else
            glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);        

        p_glDrawArraysEXT(OGLRender.Mode, 0, OGLRender.VertexCount);
    }
    else
    {
        glBegin( OGLRender.Mode );
        for ( int i = 0; i < OGLRender.VertexCount; i++ )
        {
            if(Glide.vcolorpacked)
            {
                glColor4ubv( &OGLRender.PColor1[i].r );
                if(GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColor3ubvEXT( &OGLRender.PColor2[i].r );
            }
            else
            {
                glColor4fv( &OGLRender.Color1[ i ].r );
                if(GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColor3fvEXT( &OGLRender.Color2[ i ].r );
            }

            if(GLExt._GL_EXT_fog_coord && OpenGL.Fog)
                p_glFogCoordfEXT( OGLRender.Fogs[ i ] );
            if(OpenGL.ActiveTMUs)
            {
                glTexCoord4fv( &OGLRender.TexCoords[0][i].s );
                if(p_glMultiTexCoord4fvARB)
                {
                    for(int j = 1; j < OpenGL.ActiveTMUs; ++j)
                        p_glMultiTexCoord4fvARB( GL_TEXTURE0_ARB+j, &OGLRender.TexCoords[j][i].s );
                }
            }
            glVertex3fv( &OGLRender.Positions[ i ].x );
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
    OGLRender.PrimitiveCount = 0;
    OGLRender.VertexCount = 0;

    OGLRender.Positions = new Position[MAX_VERTCIES];
	OGLRender.Color1 = new Color[MAX_VERTCIES];
    OGLRender.Color2 = new Color[MAX_VERTCIES];
    OGLRender.PColor1 = new PackedColor[MAX_VERTCIES];
    OGLRender.PColor2 = new PackedColor[MAX_VERTCIES];
	memset(OGLRender.TexCoords, 0, sizeof(OGLRender.TexCoords));
    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        OGLRender.TexCoords[i] = new TexStrq[MAX_VERTCIES];
    OGLRender.Fogs = new float[MAX_VERTCIES];
    const char error_msg[] = "GLRenderer: failed to allocate rendering data.";
    if(!OGLRender.Positions || !OGLRender.Color1 || !OGLRender.Color2 ||
        !OGLRender.PColor1 || !OGLRender.PColor2 || !OGLRender.TexCoords[OpenGL.MultiTextureTMUs-1] || !OGLRender.Fogs)
    {
        LOGE(INIT, "%s", error_msg);
        ReportError(error_msg);
        exit(1);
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

    memcpy(Glide.vertexLayout, VertexLayout20, sizeof(VertexLayout20));
    OGLRender.Mode = -1;
    Glide.vcolorpacked = 1;
}

// Shutdowns the render and frees memory
void RenderFree( void )
{
    delete[] OGLRender.Positions;
    OGLRender.Positions = NULL;
    delete[] OGLRender.Color1;
    OGLRender.Color1 = NULL;
    delete[] OGLRender.Color2;
    OGLRender.Color2 = NULL;
    delete[] OGLRender.PColor1;
    OGLRender.PColor1 = NULL;
    delete[] OGLRender.PColor2;
    OGLRender.PColor2 = NULL;
    for(int i = 0; i < OG_NUM_TMU; ++i)
        delete[] OGLRender.TexCoords[i];
    delete[] OGLRender.Fogs;
    OGLRender.Fogs = NULL;
    memset(OGLRender.TexCoords, 0, sizeof(OGLRender.TexCoords));
}

// Draw the current saved geometries
void RenderDrawPrimitives( )
{
    ENSURE_GLCONTEXT(); //easy check context because other draws usually call this
    if ( !OGLRender.VertexCount)
    {
        OGLState::apply_all();
        return;
    }

    // if(::GetAsyncKeyState(VK_SPACE))
    // {
    //     LOGE(TEXTURE, "cleanup texture.\n");
    //     TexDB_Instance->WipeRange(0, TexDB_Instance->GetMemSize(), NULL);
    // }

    {
        for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        {
            Textures[i]->MakeReady();
        }
    }

    if(Glide.vcolorpacked)
        CombinePacked::ColorAlphaCombine(&OGLRender.PColor1[0].r, &OGLRender.PColor2[0].r, &OGLRender.Positions[0].z, OGLRender.VertexCount);
    else
        CombineFloat::ColorAlphaCombine(&OGLRender.Color1[0].r, &OGLRender.Color2[0].r, &OGLRender.Positions[0].z, OGLRender.VertexCount);
   
    if( !(!OpenGL.Blend && Glide.State.ChromaKeyMode) )
        Render_Internal_DrawPrimitives();
    else
    {
        glAlphaFunc( GL_GEQUAL, 0.5 );
        if(!OpenGL_IsAlphaTest_Enable())
            glEnable( GL_ALPHA_TEST );
        
        Render_Internal_DrawPrimitives();
        
        //resstore client states
        if(!OpenGL_IsAlphaTest_Enable())
            glDisable( GL_ALPHA_TEST );
        glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
    }   
  
    //Note: 2nd color is needed bascically if texturing only apply to 1st color (result of color/alpha combine functions). 
    if ( !GLExt._GL_EXT_secondary_color )
    {
        glBlendFunc( GL_ONE, GL_ONE );
        glEnable( GL_BLEND );
        bool Active_TMUs[OG_NUM_TMU];
        for(int i = 0; i < OG_NUM_TMU; ++i)
        {
            Active_TMUs[i] = OpenGL.ActiveTMUBits[i];
            OpenGL_EnableTMU(i, false);
        }
        
        if ( OpenGL.DepthBufferType == 1)
            glPolygonOffset( 1.0f, 0.5f );
        else
            glPolygonOffset( -1.0f, -0.5f );

        glEnable( GL_POLYGON_OFFSET_FILL );

        if (GLExt._GL_EXT_vertex_array )
        {
            if(Glide.vcolorpacked )
                p_glColorPointerEXT(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.VertexCount, OGLRender.PColor2);
            else
                p_glColorPointerEXT(4, GL_FLOAT, sizeof(Color), OGLRender.VertexCount, OGLRender.Color2);
            glDisable(GL_TEXTURE_COORD_ARRAY_EXT);
            glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);
            p_glDrawArraysEXT( OGLRender.Mode, 0, OGLRender.VertexCount );
        }
        else
        {
            glBegin( OGLRender.Mode );
            for ( int i = 0; i < OGLRender.VertexCount; i++ )
            {
                if(Glide.vcolorpacked)
                    glColor4ubv(&OGLRender.PColor2[i].r);
                else
                    glColor4fv( &OGLRender.Color2[i].r );
                glVertex3fv( &OGLRender.Positions[i].x );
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
        for(int j = 0; j < OpenGL.MultiTextureTMUs; ++j)
            OpenGL_EnableTMU(i, Active_TMUs[j]);
        if ( Glide.State.DepthBiasLevel )
            glPolygonOffset( OG_SLOPE_BIAS, OpenGL.DepthBiasLevel*OG_BIAS_SCALE );
        else
            glDisable( GL_POLYGON_OFFSET_FILL );
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        if ( OGLRender.PrimitiveCount > OGLRender.MaxSequencedTriangles )
        {
            OGLRender.MaxSequencedTriangles = OGLRender.PrimitiveCount;
        }
    }
    LOGD(DRAW, "Render::RenderDrawPrimitives" );

    OGLState::apply_all();
    OGLRender.VertexCount = 0;
    OGLRender.PrimitiveCount = 0;
}

void RenderAddTriangle( const GrVertex *a, const GrVertex *b, const GrVertex *c, bool unsnap )
{
    if(OGLRender.VertexCount && OGLRender.Mode != GL_TRIANGLES || OGLRender.VertexCount >= MAX_VERTCIES-3)
        RenderDrawPrimitives();
    OGLRender.Mode = GL_TRIANGLES;

    TexStrq* pST[OG_NUM_TMU];
    Position* pV = &OGLRender.Positions[OGLRender.VertexCount];
    Color* pC_1 = &OGLRender.Color1[OGLRender.VertexCount];
    PackedColor* pPC_1 = &OGLRender.PColor1[OGLRender.VertexCount];
    {for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        pST[i] = &OGLRender.TexCoords[i][OGLRender.VertexCount];}
    float* pF = &OGLRender.Fogs[OGLRender.VertexCount];
    OGLRender.VertexCount += 3;

    if(Glide.vcolorpacked)
    {
        pPC_1[0].r = a->r; pPC_1[0].g = a->g; pPC_1[0].b = a->b; pPC_1[0].a = a->a;
        pPC_1[1].r = b->r; pPC_1[1].g = b->g; pPC_1[1].b = b->b; pPC_1[1].a = b->a;
        pPC_1[2].r = c->r; pPC_1[2].g = c->g; pPC_1[2].b = c->b; pPC_1[2].a = c->a;
    }
    else
    {
        pC_1[0].r = a->r*D1OVER255; pC_1[0].g = a->g*D1OVER255; pC_1[0].b = a->b*D1OVER255; pC_1[0].a = a->a*D1OVER255;
        pC_1[1].r = b->r*D1OVER255; pC_1[1].g = b->g*D1OVER255; pC_1[1].b = b->b*D1OVER255; pC_1[1].a = b->a*D1OVER255;
        pC_1[2].r = c->r*D1OVER255; pC_1[2].g = c->g*D1OVER255; pC_1[2].b = c->b*D1OVER255; pC_1[2].a = c->a*D1OVER255;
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
        pV[0].z = 0.0f;
        pV[1].z = 0.0f;
        pV[2].z = 0.0f;
    }
    else if ( OpenGL.DepthBufferType == 1 )
    {
        pV[0].z = a->ooz * D1OVER65535;
        pV[1].z = b->ooz * D1OVER65535;
        pV[2].z = c->ooz * D1OVER65535;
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
            pV[0].z = (float)w * D1OVER65535;
            w      = (FxU32)((b->oow * 65535.0f) + 0.5f);
            pV[1].z = (float)w * D1OVER65535;
            w      = (FxU32)((c->oow * 65535.0f) + 0.5f);
            pV[2].z = (float)w * D1OVER65535;
        }
        else
        {
            pV[0].z = a->oow;
            pV[1].z = b->oow;
            pV[2].z = c->oow;
        }
    }

    if ( ( unsnap ) &&
         ( a->x > vertex_snap_compare ) )
    {
        pV[0].x = a->x - vertex_snap;
        pV[0].y = a->y - vertex_snap;
        pV[1].x = b->x - vertex_snap;
        pV[1].y = b->y - vertex_snap;
        pV[2].x = c->x - vertex_snap;
        pV[2].y = c->y - vertex_snap;
    }
    else
    {
        pV[0].x = a->x;
        pV[0].y = a->y;
        pV[1].x = b->x;
        pV[1].y = b->y;
        pV[2].x = c->x;
        pV[2].y = c->y;
    }
    
    float hAspect, wAspect;
    float atmuoow,btmuoow,ctmuoow;
    int lastst = 0;
    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        int st = i;
        //GR_STWHINT_ST_DIFF_TMU0+i
        if(i > 0 && ((Glide.State.STWHint & FXBIT(i*2+2)) == 0) )
            st = lastst;
        else
            lastst = i;

        //GR_STWHINT_W_DIFF_TMU0+i
        if ( ( Glide.State.STWHint & FXBIT(i*2+1) ) == 0 )
        {
            atmuoow = a->oow;
            btmuoow = b->oow;
            ctmuoow = c->oow;
        }
        else
        {
            atmuoow = a->tmuvtx[i].oow;
            btmuoow = b->tmuvtx[i].oow;
            ctmuoow = c->tmuvtx[i].oow;
        }

        //TODO: use texture matrices so that if no diff st&w, the streams can be shared.
        //or shared st should have the same texture size?
        Textures[i]->GetAspect( &hAspect, &wAspect );

        pST[i][0].s = a->tmuvtx[ st ].sow * wAspect;
        pST[i][0].t = a->tmuvtx[ st ].tow * hAspect;
        pST[i][0].r = 0;
        pST[i][0].q = atmuoow;

        pST[i][1].s = b->tmuvtx[ st ].sow * wAspect;
        pST[i][1].t = b->tmuvtx[ st ].tow * hAspect;
        pST[i][1].r = 0;
        pST[i][1].q = btmuoow;
        
        pST[i][2].s = c->tmuvtx[ st ].sow * wAspect;
        pST[i][2].t = c->tmuvtx[ st ].tow * hAspect;
        pST[i][2].r = 0;
        pST[i][2].q = ctmuoow;
    }

    if( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        if ( Glide.State.FogMode == GR_FOG_WITH_TABLE )
//        if ( Glide.State.FogMode & GR_FOG_WITH_TABLE )
        {
            pF[0] = FogWithTableOnQ(a->oow);
            pF[1] = FogWithTableOnQ(b->oow);
            pF[2] = FogWithTableOnQ(c->oow);
        }
        else
        {
            pF[0] = a->a * D1OVER255;
            pF[1] = b->a * D1OVER255;
            pF[2] = c->a * D1OVER255;
        }
//        if ( Glide.State.FogMode & GR_FOG_ADD2 )
//        {
//        }
        
        if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        {
            DEBUG_MIN_MAX( pF[0], OGLRender.MaxF, OGLRender.MinF );
            DEBUG_MIN_MAX( pF[1], OGLRender.MaxF, OGLRender.MinF );
            DEBUG_MIN_MAX( pF[2], OGLRender.MaxF, OGLRender.MinF );
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        DEBUG_MIN_MAX( pC_1[0].r, OGLRender.MaxR, OGLRender.MinR );
        DEBUG_MIN_MAX( pC_1[1].r, OGLRender.MaxR, OGLRender.MinR );
        DEBUG_MIN_MAX( pC_1[2].r, OGLRender.MaxR, OGLRender.MinR );
        
        DEBUG_MIN_MAX( pC_1[0].g, OGLRender.MaxG, OGLRender.MinG );
        DEBUG_MIN_MAX( pC_1[1].g, OGLRender.MaxG, OGLRender.MinG );
        DEBUG_MIN_MAX( pC_1[2].g, OGLRender.MaxG, OGLRender.MinG );

        DEBUG_MIN_MAX( pC_1[0].b, OGLRender.MaxB, OGLRender.MinB );
        DEBUG_MIN_MAX( pC_1[1].b, OGLRender.MaxB, OGLRender.MinB );
        DEBUG_MIN_MAX( pC_1[2].b, OGLRender.MaxB, OGLRender.MinB );

        DEBUG_MIN_MAX( pC_1[0].a, OGLRender.MaxA, OGLRender.MinA );
        DEBUG_MIN_MAX( pC_1[1].a, OGLRender.MaxA, OGLRender.MinA );
        DEBUG_MIN_MAX( pC_1[2].a, OGLRender.MaxA, OGLRender.MinA );

        DEBUG_MIN_MAX( pV[0].z, OGLRender.MaxZ, OGLRender.MinZ );
        DEBUG_MIN_MAX( pV[1].z, OGLRender.MaxZ, OGLRender.MinZ );
        DEBUG_MIN_MAX( pV[2].z, OGLRender.MaxZ, OGLRender.MinZ );

        DEBUG_MIN_MAX( pV[0].x, OGLRender.MaxX, OGLRender.MinX );
        DEBUG_MIN_MAX( pV[1].x, OGLRender.MaxX, OGLRender.MinX );
        DEBUG_MIN_MAX( pV[2].x, OGLRender.MaxX, OGLRender.MinX );

        DEBUG_MIN_MAX( pV[0].y, OGLRender.MaxY, OGLRender.MinY );
        DEBUG_MIN_MAX( pV[1].y, OGLRender.MaxY, OGLRender.MinY );
        DEBUG_MIN_MAX( pV[2].y, OGLRender.MaxY, OGLRender.MinY );

        if(OpenGL.ActiveTMUs)
        {
            DEBUG_MIN_MAX( pST[0][0].s, OGLRender.MaxS, OGLRender.MinS );
            DEBUG_MIN_MAX( pST[0][1].s, OGLRender.MaxS, OGLRender.MinS );
            DEBUG_MIN_MAX( pST[0][2].s, OGLRender.MaxS, OGLRender.MinS );

            DEBUG_MIN_MAX( pST[0][0].t, OGLRender.MaxT, OGLRender.MinT );
            DEBUG_MIN_MAX( pST[0][1].t, OGLRender.MaxT, OGLRender.MinT );
            DEBUG_MIN_MAX( pST[0][2].t, OGLRender.MaxT, OGLRender.MinT );
        }
        ++OGLRender.FrameTriangles;
    }
    
    OGLRender.PrimitiveCount++;
    LOGD(OPENGL_DEBUG, "Render::AddTriangle" );
}

void RenderAddLine( const GrVertex *a, const GrVertex *b, bool unsnap )
{
    if(OGLRender.VertexCount && OGLRender.Mode != GL_LINES || OGLRender.VertexCount >= MAX_VERTCIES-2)
        RenderDrawPrimitives();
    OGLRender.Mode = GL_LINES;

    TexStrq* pST[OG_NUM_TMU];
    Position* pV = &OGLRender.Positions[OGLRender.VertexCount];
    Color* pC_1 = &OGLRender.Color1[OGLRender.VertexCount];
    Color* pC_2 = &OGLRender.Color2[OGLRender.VertexCount];
    PackedColor* pPC_1 = &OGLRender.PColor1[OGLRender.VertexCount];
    PackedColor* pPC_2 = &OGLRender.PColor2[OGLRender.VertexCount];
    {for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        pST[i] = &OGLRender.TexCoords[i][OGLRender.VertexCount];}
    float* pF = &OGLRender.Fogs[OGLRender.VertexCount];
    OGLRender.VertexCount += 2;

    if(Glide.vcolorpacked)
    {
        pPC_1[0].r = a->r; pPC_1[0].g = a->g; pPC_1[0].b = a->b; pPC_1[0].a = a->a;
        pPC_1[1].r = b->r; pPC_1[1].g = b->g; pPC_1[1].b = b->b; pPC_1[1].a = b->a;
    }
    else
    {
        pC_1[0].r = a->r*D1OVER255; pC_1[0].g = a->g*D1OVER255; pC_1[0].b = a->b*D1OVER255; pC_1[0].a = a->a*D1OVER255;
        pC_1[1].r = b->r*D1OVER255; pC_1[1].g = b->g*D1OVER255; pC_1[1].b = b->b*D1OVER255; pC_1[1].a = b->a*D1OVER255;
    }
    
    // Z-Buffering
    if (OpenGL.DepthBufferType == 0 || OpenGL.DepthFunction == GL_ALWAYS)
    {
        pV[0].z = 0.0f;
        pV[1].z = 0.0f;
    }
    else if ( OpenGL.DepthBufferType == 1 )
    {
        pV[0].z = a->ooz * D1OVER65535;
        pV[1].z = b->ooz * D1OVER65535;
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
            pV[0].z = (float)w * D1OVER65535;
            w      = (FxU32)((b->oow * 65535.0f) + 0.5f);
            pV[1].z = (float)w * D1OVER65535;
        }
        else
        {
            pV[0].z = a->oow;
            pV[1].z = b->oow;
        }
    }

    if ( ( unsnap ) &&
         ( a->x > vertex_snap_compare ) )
    {
        pV[0].x = a->x - vertex_snap;
        pV[0].y = a->y - vertex_snap;
        pV[1].x = b->x - vertex_snap;
        pV[1].y = b->y - vertex_snap;
    }
    else
    {
        pV[0].x = a->x;
        pV[0].y = a->y;
        pV[1].x = b->x;
        pV[1].y = b->y;
    }

    float hAspect, wAspect;
    float atmuoow,btmuoow;
    int lastst = 0;
    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        int st = i;
        //GR_STWHINT_ST_DIFF_TMU0+i
        if(i > 0 && ((Glide.State.STWHint & FXBIT(i*2+2)) == 0) )
            st = lastst;
        else
            lastst = i;

        //GR_STWHINT_W_DIFF_TMU0+i
        if ( ( Glide.State.STWHint & FXBIT(i*2+1) ) == 0 )
        {
            atmuoow = a->oow;
            btmuoow = b->oow;
        }
        else
        {
            atmuoow = a->tmuvtx[i].oow;
            btmuoow = b->tmuvtx[i].oow;
        }

        Textures[i]->GetAspect( &hAspect, &wAspect );

        pST[i][0].s = a->tmuvtx[ st ].sow * wAspect;
        pST[i][0].t = a->tmuvtx[ st ].tow * hAspect;
        pST[i][0].r = 0;
        pST[i][0].q = atmuoow;

        pST[i][1].s = b->tmuvtx[ st ].sow * wAspect;
        pST[i][1].t = b->tmuvtx[ st ].tow * hAspect;
        pST[i][1].r = 0;
        pST[i][1].q = btmuoow;
    }

    if ( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        pF[0] = FogWithTableOnQ(a->oow);
        pF[1] = FogWithTableOnQ(b->oow);

        if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        {
            DEBUG_MIN_MAX( pF[0], OGLRender.MaxF, OGLRender.MinF );
            DEBUG_MIN_MAX( pF[1], OGLRender.MaxF, OGLRender.MinF );
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        DEBUG_MIN_MAX( pC_1[0].r, OGLRender.MaxR, OGLRender.MinR );
        DEBUG_MIN_MAX( pC_1[1].r, OGLRender.MaxR, OGLRender.MinR );
        
        DEBUG_MIN_MAX( pC_1[0].g, OGLRender.MaxG, OGLRender.MinG );
        DEBUG_MIN_MAX( pC_1[1].g, OGLRender.MaxG, OGLRender.MinG );

        DEBUG_MIN_MAX( pC_1[0].b, OGLRender.MaxB, OGLRender.MinB );
        DEBUG_MIN_MAX( pC_1[1].b, OGLRender.MaxB, OGLRender.MinB );

        DEBUG_MIN_MAX( pC_1[0].a, OGLRender.MaxA, OGLRender.MinA );
        DEBUG_MIN_MAX( pC_1[1].a, OGLRender.MaxA, OGLRender.MinA );

        DEBUG_MIN_MAX( pV[0].z, OGLRender.MaxZ, OGLRender.MinZ );
        DEBUG_MIN_MAX( pV[1].z, OGLRender.MaxZ, OGLRender.MinZ );

        DEBUG_MIN_MAX( pV[0].x, OGLRender.MaxX, OGLRender.MinX );
        DEBUG_MIN_MAX( pV[1].x, OGLRender.MaxX, OGLRender.MinX );

        DEBUG_MIN_MAX( pV[0].y, OGLRender.MaxY, OGLRender.MinY );
        DEBUG_MIN_MAX( pV[1].y, OGLRender.MaxY, OGLRender.MinY );

        if(OpenGL.ActiveTMUs)
        {
            DEBUG_MIN_MAX( pST[0][0].s, OGLRender.MaxS, OGLRender.MinS );
            DEBUG_MIN_MAX( pST[0][1].s, OGLRender.MaxS, OGLRender.MinS );

            DEBUG_MIN_MAX( pST[0][0].t, OGLRender.MaxT, OGLRender.MinT );
            DEBUG_MIN_MAX( pST[0][1].t, OGLRender.MaxT, OGLRender.MinT );
        }
    }

    LOGD(OPENGL_DEBUG, "Render::AddLine" );
}

void RenderAddPoint( const GrVertex *a, bool unsnap )
{
    if(OGLRender.VertexCount && OGLRender.Mode != GL_POINTS || OGLRender.VertexCount >= MAX_VERTCIES-1 )
        RenderDrawPrimitives();
    OGLRender.Mode = GL_POINTS;

    TexStrq* pST[OG_NUM_TMU];
    Position* pV = &OGLRender.Positions[OGLRender.VertexCount];
    Color* pC_1 = &OGLRender.Color1[OGLRender.VertexCount];
    Color* pC_2 = &OGLRender.Color2[OGLRender.VertexCount];
    PackedColor* pPC_1 = &OGLRender.PColor1[OGLRender.VertexCount];
    PackedColor* pPC_2 = &OGLRender.PColor2[OGLRender.VertexCount];
    {for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        pST[i] = &OGLRender.TexCoords[i][OGLRender.VertexCount];}
    float* pF = &OGLRender.Fogs[OGLRender.VertexCount];
    ++OGLRender.VertexCount;

    if(Glide.vcolorpacked)
    {
        pPC_1[0].r = a->r; pPC_1[0].g = a->g; pPC_1[0].b = a->b; pPC_1[0].a = a->a;
    }
    else
    {
        pC_1[0].r = a->r*D1OVER255; pC_1[0].g = a->g*D1OVER255; pC_1[0].b = a->b*D1OVER255; pC_1[0].a = a->a*D1OVER255;
    }
    
    // Z-Buffering
    if (OpenGL.DepthBufferType == 0 || OpenGL.DepthFunction == GL_ALWAYS)
    {
        pV[0].z = 0.0f;
    }
    else if ( OpenGL.DepthBufferType == 1 )
    {
        pV[0].z = a->ooz * D1OVER65535;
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
            pV[0].z = (float)w * D1OVER65535;
        }
        else
        {
            pV[0].z = a->oow;
        }
    }

    if ( ( unsnap ) &&
         ( a->x > vertex_snap_compare ) )
    {
        pV[0].x = a->x - vertex_snap;
        pV[0].y = a->y - vertex_snap;
    }
    else
    {
        pV[0].x = a->x;
        pV[0].y = a->y;
    }

    float hAspect, wAspect;

    int lastst = 0;
    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        int st = i;
        //GR_STWHINT_ST_DIFF_TMU0+i
        if(i > 0 && ((Glide.State.STWHint & FXBIT(i*2+2)) == 0) )
            st = lastst;
        else
            lastst = i;

        Textures[i]->GetAspect( &hAspect, &wAspect );

        pST[i][0].s = a->tmuvtx[ st ].sow * wAspect;
        pST[i][0].t = a->tmuvtx[ st ].tow * hAspect;
        pST[i][0].r = 0;
        pST[i][0].q = a->oow;
    }

    if( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        pF[0] = FogWithTableOnQ(a->oow);

        if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
            DEBUG_MIN_MAX( pF[0], OGLRender.MaxF, OGLRender.MinF );
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        DEBUG_MIN_MAX( pC_1[0].r, OGLRender.MaxR, OGLRender.MinR );
        
        DEBUG_MIN_MAX( pC_1[0].g, OGLRender.MaxG, OGLRender.MinG );

        DEBUG_MIN_MAX( pC_1[0].b, OGLRender.MaxB, OGLRender.MinB );

        DEBUG_MIN_MAX( pC_1[0].a, OGLRender.MaxA, OGLRender.MinA );

        DEBUG_MIN_MAX( pV[0].z, OGLRender.MaxZ, OGLRender.MinZ );

        DEBUG_MIN_MAX( pV[0].x, OGLRender.MaxX, OGLRender.MinX );

        DEBUG_MIN_MAX( pV[0].y, OGLRender.MaxY, OGLRender.MinY );

        if(OpenGL.ActiveTMUs)
        {
            DEBUG_MIN_MAX( pST[0][0].s, OGLRender.MaxS, OGLRender.MinS );
            DEBUG_MIN_MAX( pST[0][1].s, OGLRender.MaxS, OGLRender.MinS );

            DEBUG_MIN_MAX( pST[0][0].t, OGLRender.MaxT, OGLRender.MinT );
            DEBUG_MIN_MAX( pST[0][1].t, OGLRender.MaxT, OGLRender.MinT );
        }
    }

    LOGD(OPENGL_DEBUG, "Render::AddPoint" );
}

