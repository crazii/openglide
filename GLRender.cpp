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


#ifdef GLIDE3

static GLenum ModeMap[] =
{
    GL_POINTS, //GR_POINTS
    GL_LINE_STRIP, //GR_LINE_STRIP
    GL_LINES, //GR_LINES
    GL_POLYGON, //GR_POLYGON
    GL_TRIANGLE_STRIP, //GR_TRIANGLE_STRIP
    GL_TRIANGLE_FAN, //GR_TRIANGLE_FAN
    GL_TRIANGLES, //GR_TRIANGLES
    GL_TRIANGLE_STRIP, //GR_TRIANGLE_STRIP_CONTINUE, need special handling
    GL_TRIANGLE_FAN, //GR_TRIANGLE_FAN_CONTINUE, need special handling
};

static int PARAM_SIZE[] = 
{
	0, //0: unused
	8,  //1: GR_PARAM_XY
	4, //2: GR_PARAM_Z,
	4, //3: GR_PARAM_W
	4, //4: GR_PARAM_Q
	4, //5: GR_PARAM_FOG_EXT
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	4, //16: GR_PARAM_A
    //GR_PARAM_An, not used
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	12, //32: GR_PARAM_RGB
    //GR_PARAM_RGBn, not used
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	4, //48: GR_PARAM_PARGB
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	8, //64: GR_PARAM_ST0
    //GR_PARAM_STn
	8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	4, //80: GR_PARAM_Q0
    //GR_PARAM_Qn
    4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

#endif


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

    OGLRender.Mode = -1;
#ifdef GLIDE3
    OGLRender.Last.Mode = -1;

    OGLRender.Glide3Vertices.Mode = 0xFFFFFFFF;
    OGLRender.Glide3Vertices.Size = MAX_VERTCIES*(sizeof(Position)+sizeof(Color)+sizeof(float)/*fog*/+sizeof(TexStrq)*OG_NUM_TMU);
    OGLRender.Glide3Vertices.Data = new char[OGLRender.Glide3Vertices.Size];
    if(!OGLRender.Glide3Vertices.Data)
    {
        LOGE(INIT, "%s", error_msg);
        ReportError(error_msg);
        exit(1);
    }
#endif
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
    for(int i = 0; i < OG_NUM_TMU; ++i) //OK to delete NULL
        delete[] OGLRender.TexCoords[i];
    memset(OGLRender.TexCoords, 0, sizeof(OGLRender.TexCoords));
    delete[] OGLRender.Fogs;
    OGLRender.Fogs = NULL;
    
#ifdef GLIDE3
    delete[] OGLRender.Glide3Vertices.Data;
    OGLRender.Glide3Vertices.Data = NULL;
#endif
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

    pC_1[0].r = a->r*D1OVER255; pC_1[0].g = a->g*D1OVER255; pC_1[0].b = a->b*D1OVER255; pC_1[0].a = a->a*D1OVER255;
    pC_1[1].r = b->r*D1OVER255; pC_1[1].g = b->g*D1OVER255; pC_1[1].b = b->b*D1OVER255; pC_1[1].a = b->a*D1OVER255;
    pC_1[2].r = c->r*D1OVER255; pC_1[2].g = c->g*D1OVER255; pC_1[2].b = c->b*D1OVER255; pC_1[2].a = c->a*D1OVER255;
    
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

        pST[i][0].s = a->tmuvtx[ st ].sow;
        pST[i][0].t = a->tmuvtx[ st ].tow;
        pST[i][0].r = 0;
        pST[i][0].q = atmuoow;

        pST[i][1].s = b->tmuvtx[ st ].sow;
        pST[i][1].t = b->tmuvtx[ st ].tow;
        pST[i][1].r = 0;
        pST[i][1].q = btmuoow;
        
        pST[i][2].s = c->tmuvtx[ st ].sow;
        pST[i][2].t = c->tmuvtx[ st ].tow;
        pST[i][2].r = 0;
        pST[i][2].q = ctmuoow;
    }

    if( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        if ( Glide.State.FogMode == GR_FOG_WITH_TABLE )
        {
            pF[0] = FogWithTableOnQ(a->oow);
            pF[1] = FogWithTableOnQ(b->oow);
            pF[2] = FogWithTableOnQ(c->oow);
        }
        else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA)
        {
            pF[0] = a->a * D1OVER255;
            pF[1] = b->a * D1OVER255;
            pF[2] = c->a * D1OVER255;
        }
        else //GR_FOG_WITH_ITERATED_Z
        {
            pF[0] = a->z * D1OVER65535;
            pF[1] = b->z * D1OVER65535;
            pF[2] = c->z * D1OVER65535;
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
    //LOGD(OPENGL_DEBUG, "Render::AddTriangle" );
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

    pC_1[0].r = a->r*D1OVER255; pC_1[0].g = a->g*D1OVER255; pC_1[0].b = a->b*D1OVER255; pC_1[0].a = a->a*D1OVER255;
    pC_1[1].r = b->r*D1OVER255; pC_1[1].g = b->g*D1OVER255; pC_1[1].b = b->b*D1OVER255; pC_1[1].a = b->a*D1OVER255;
    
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

        pST[i][0].s = a->tmuvtx[ st ].sow;
        pST[i][0].t = a->tmuvtx[ st ].tow;
        pST[i][0].r = 0;
        pST[i][0].q = atmuoow;

        pST[i][1].s = b->tmuvtx[ st ].sow;
        pST[i][1].t = b->tmuvtx[ st ].tow;
        pST[i][1].r = 0;
        pST[i][1].q = btmuoow;
    }

    if ( GLExt._GL_EXT_fog_coord && OpenGL.Fog)
    {
        if ( Glide.State.FogMode == GR_FOG_WITH_TABLE )
        {
            pF[0] = FogWithTableOnQ(a->oow);
            pF[1] = FogWithTableOnQ(b->oow);
        }
        else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA)
        {
            pF[0] = a->a * D1OVER255;
            pF[1] = b->a * D1OVER255;
        }
        else //GR_FOG_WITH_ITERATED_Z
        {
            pF[0] = a->z * D1OVER65535;
            pF[1] = b->z * D1OVER65535;
        }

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

    pC_1[0].r = a->r*D1OVER255; pC_1[0].g = a->g*D1OVER255; pC_1[0].b = a->b*D1OVER255; pC_1[0].a = a->a*D1OVER255;
    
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

    int lastst = 0;
    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        int st = i;
        //GR_STWHINT_ST_DIFF_TMU0+i
        if(i > 0 && ((Glide.State.STWHint & FXBIT(i*2+2)) == 0) )
            st = lastst;
        else
            lastst = i;

        pST[i][0].s = a->tmuvtx[ st ].sow;
        pST[i][0].t = a->tmuvtx[ st ].tow;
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


static inline void Render_Internal_DrawPrimitives()
{
    if ( GLExt._GL_EXT_vertex_array )
    {
#ifdef GLIDE3
        if(Glide.State.v3.CS == GR_CLIP_COORDS)
            p_glVertexPointerEXT(4, GL_FLOAT, sizeof(Position), OGLRender.VertexCount, OGLRender.Positions);
        else
#endif
        {
            p_glVertexPointerEXT(3, GL_FLOAT, sizeof(Position), OGLRender.VertexCount, OGLRender.Positions);
        }

#ifdef GLIDE3
        if(OGLRender.VLInfo.HasColor)
#endif
        {
#ifdef GLIDE3
            if(OGLRender.VLInfo.VColorPacked )
            {
                p_glColorPointerEXT(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.VertexCount, OGLRender.PColor1);
                if (GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColorPointerEXT(3, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.PColor2);
            }
            else
#endif
            {
                p_glColorPointerEXT(4, GL_FLOAT, sizeof(Color), OGLRender.VertexCount, OGLRender.Color1);
                if (GLExt._GL_EXT_secondary_color)
                    p_glSecondaryColorPointerEXT(3, GL_FLOAT, sizeof(Color), OGLRender.Color2);
            }
        }

        if(OpenGL.ActiveTMUs)
        {
            glEnableClientState(GL_TEXTURE_COORD_ARRAY_EXT);
            #if 0 //there is a bug in OGL driver (nvdia 470xx linux) that if GL_TEXTURE0_ARB is activated at last, then GL_TEXTUREn_ARB will be lost
                for(int i = 1; i < OpenGL.ActiveTMUs; ++i)
                {
                    p_glClientActiveTexture(GL_TEXTURE0_ARB+i);
                    //TODO: for Glie2/3 compatibility, don't need r/q, always do perspective divide
                    p_glTexCoordPointerEXT(4, GL_FLOAT, sizeof(TexStrq), OGLRender.VertexCount, OGLRender.TexCoords[i]);
                }
                p_glClientActiveTexture(GL_TEXTURE0_ARB);
            p_glTexCoordPointerEXT(4, GL_FLOAT, sizeof(TexStrq), OGLRender.VertexCount, OGLRender.TexCoords[0]);
            #else
            for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
            {
                p_glClientActiveTexture(GL_TEXTURE0_ARB+i);
                //TODO: for Glie2/3 compatibility, don't need r/q, always do perspective divide
                p_glTexCoordPointerEXT(4, GL_FLOAT, sizeof(TexStrq), OGLRender.VertexCount, OGLRender.TexCoords[i]);
            }
            #endif
        }
        else
            glDisableClientState(GL_TEXTURE_COORD_ARRAY_EXT);

        if (GLExt._GL_EXT_fog_coord && OpenGL.Fog
#if defined(GLIDE3) && OG_FOG_EXT
                && (Glide.State.FogMode != GR_FOG_WITH_TABLE_ON_FOGCOORD_EXT || OGLRender.VLInfo.FOG_EXT.enabled) //stream invalid
#endif
        )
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
#ifdef GLIDE3
            if(OGLRender.VLInfo.HasColor)
#endif
            {
#ifdef GLIDE3
                if(OGLRender.VLInfo.VColorPacked)
                {
                    glColor4ubv( &OGLRender.PColor1[i].r );
                    if(GLExt._GL_EXT_secondary_color)
                        p_glSecondaryColor3ubvEXT( &OGLRender.PColor2[i].r );
                }
                else
#endif
                {
                    glColor4fv( &OGLRender.Color1[ i ].r );
                    if(GLExt._GL_EXT_secondary_color)
                        p_glSecondaryColor3fvEXT( &OGLRender.Color2[ i ].r );
                }
            }

            if(GLExt._GL_EXT_fog_coord && OpenGL.Fog
#if defined(GLIDE3) && OG_FOG_EXT
                && (Glide.State.FogMode != GR_FOG_WITH_TABLE_ON_FOGCOORD_EXT || OGLRender.VLInfo.FOG_EXT.enabled) //stream invalid
#endif
            )
            {
                p_glFogCoordfEXT( OGLRender.Fogs[ i ] );
            }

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

#ifdef GLIDE3
    if(OGLRender.VLInfo.VColorPacked)
        CombinePacked::ColorAlphaCombine(&OGLRender.PColor1[0].r, &OGLRender.PColor2[0].r, &OGLRender.Positions[0].z, OGLRender.VertexCount);
    else
#endif
    {
        CombineFloat::ColorAlphaCombine(&OGLRender.Color1[0].r, &OGLRender.Color2[0].r, &OGLRender.Positions[0].z, OGLRender.VertexCount);
    }
   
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
#ifdef GLIDE3
            if(OGLRender.VLInfo.VColorPacked )
                p_glColorPointerEXT(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.VertexCount, OGLRender.PColor2);
            else
#endif
            {
                p_glColorPointerEXT(4, GL_FLOAT, sizeof(Color), OGLRender.VertexCount, OGLRender.Color2);
            }
            glDisableClientState(GL_TEXTURE_COORD_ARRAY_EXT);
            glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);
            p_glDrawArraysEXT( OGLRender.Mode, 0, OGLRender.VertexCount );
        }
        else
        {
            glBegin( OGLRender.Mode );
            for ( int i = 0; i < OGLRender.VertexCount; i++ )
            {
#ifdef GLIDE3
                if(OGLRender.VLInfo.VColorPacked)
                    glColor4ubv(&OGLRender.PColor2[i].r);
                else
#endif
                {
                    glColor4fv( &OGLRender.Color2[i].r );
                }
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
            OpenGL_EnableTMU(j, Active_TMUs[j]);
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
    //LOGD(DRAW, "Render::RenderDrawPrimitives" );

    OGLState::apply_all();
    OGLRender.VertexCount = 0;
    OGLRender.PrimitiveCount = 0;
}

#ifdef GLIDE3

static inline void RenderUpdateLayout()
{
    if(!Glide.v3.VLayoutDirty)
        return;


    {
        int stride = 0;
        for(int i = 0; i < ARRAYSIZE(Glide.v3.VLayout); ++i)
        {
            const VertexLayout& l = Glide.v3.VLayout[i];
            if(l.enabled)
            {
                int size = l.offset + PARAM_SIZE[i];
                stride = max(size, stride);
            }
        }
        OGLRender.VLInfo.Stride = stride;
    }

    #define GET_VL(param) do { \
        OGLRender.VLInfo.param = Glide.v3.VLayout[GR_PARAM_##param]; OGLRender.VLInfo.param.size = PARAM_SIZE[GR_PARAM_##param]; \
        LOGD(GLIDE3X|DRAW, "vertex layout: [%d]=%d,%d,%s\n", GR_PARAM_##param, \
            OGLRender.VLInfo.param.offset, \
            OGLRender.VLInfo.param.size, \
            OGLRender.VLInfo.param.enabled ? "enabled" : "disabled" ); \
    }while(0)
    GET_VL(XY);
    GET_VL(Z);
    GET_VL(W);
    GET_VL(Q);
    GET_VL(RGB);
    GET_VL(A);
    GET_VL(PARGB);
    for(int i = 0; i < OG_NUM_TMU; ++i)
    {
        OGLRender.VLInfo.STn[i] = Glide.v3.VLayout[GR_PARAM_ST0 + i];
        OGLRender.VLInfo.STn[i].size = PARAM_SIZE[GR_PARAM_ST0 + i];
        OGLRender.VLInfo.Qn[i] = Glide.v3.VLayout[GR_PARAM_Q0 + i];
        OGLRender.VLInfo.Qn[i].size = PARAM_SIZE[GR_PARAM_Q0 + i];

        LOGD(GLIDE3X|DRAW, "vertex layout: [%d]=%d,%d,%s\n", GR_PARAM_ST0+i, 
            OGLRender.VLInfo.STn[i].offset, 
            OGLRender.VLInfo.STn[i].size,
            OGLRender.VLInfo.STn[i].enabled ? "enabled" : "disabled" );
        LOGD(GLIDE3X|DRAW, "vertex layout: [%d]=%d,%d,%s\n", GR_PARAM_Q0+i, 
            OGLRender.VLInfo.Qn[i].offset,
            OGLRender.VLInfo.Qn[i].size,
            OGLRender.VLInfo.Qn[i].enabled ? "enabled" : "disabled" );
    }
    #undef GET_VL

    OGLRender.VLInfo.VColorPacked = Glide.v3.VLayout[GR_PARAM_PARGB].enabled;

    OGLRender.VLInfo.XYZW = Glide.v3.VLayout[GR_PARAM_XY].enabled
        && Glide.v3.VLayout[GR_PARAM_Z].enabled && Glide.v3.VLayout[GR_PARAM_W].enabled
        && ( Glide.v3.VLayout[GR_PARAM_XY].offset + 8 == Glide.v3.VLayout[GR_PARAM_Z].offset)
        && (Glide.v3.VLayout[GR_PARAM_Z].offset + 4 == Glide.v3.VLayout[GR_PARAM_W].offset);

    FxBool rgb = Glide.v3.VLayout[GR_PARAM_RGB].enabled;
    FxBool a = Glide.v3.VLayout[GR_PARAM_A].enabled;

    //packed ARGB on little endian is BGRA byte order, doesn't match GL's RGBA. TODO: copy full vertices and swap B,R to for drawing directly?
    //and drawing directly doesn't do color combine, better need a shader to do so.
    /*
    OGLRender.VLInfo.RGBA = !OGLRender.VLInfo.VColorPacked &&
        ((rgb && !a) || (!rgb && !a) || 
            (rgb && a && (Glide.v3.VLayout[GR_PARAM_RGB].offset+4 == Glide.v3.VLayout[GR_PARAM_A].offset)));
    */
    OGLRender.VLInfo.RGBA = ((rgb && !a) || (!rgb && !a) || 
            (rgb && a && (Glide.v3.VLayout[GR_PARAM_RGB].offset+4 == Glide.v3.VLayout[GR_PARAM_A].offset)));

    OGLRender.VLInfo.HasColor = rgb || a || OGLRender.VLInfo.VColorPacked;

    Glide.v3.VLayoutDirty = FXFALSE;

    if(OGLRender.VLInfo.HasColor)
    {
        glEnableClientState(GL_COLOR_ARRAY_EXT);
        glEnableClientState(GL_SECONDARY_COLOR_ARRAY_EXT);
    }
    else
    {
        glDisableClientState(GL_COLOR_ARRAY_EXT);
        glDisableClientState(GL_SECONDARY_COLOR_ARRAY_EXT);
    }
}

#if OG_ENABLE_SHADER
static void RenderDrawArrayDirect(GLenum mode, GLuint count, void* pointers, GLuint stride)
{

}
#endif

void RenderAddArrayVertex(FxU32 mode, FxU32 count, const void* pointer)
{
    //LOGD(DRAW|GLIDE3X, "RenderAddArrayVertex %d %d %x\n", mode, count, pointer);

    OGLRender.Glide3Vertices.Mode = mode;
    //get minimal stride from vertex layout
    RenderUpdateLayout();

    FxU32 offset = OGLRender.Glide3Vertices.Count*OGLRender.VLInfo.Stride;
    if(offset + OGLRender.VLInfo.Stride*count >= OGLRender.Glide3Vertices.Size)
    {
        //do nothing, calling RenderDrawArrayVertices will possibly break the primitives anyways
    }
    else
    {
        memcpy(OGLRender.Glide3Vertices.Data + offset, pointer, OGLRender.VLInfo.Stride*count);
        OGLRender.Glide3Vertices.Count += count;
    }
}

void RenderDrawArrayVertices()
{
    //LOGD(DRAW|GLIDE3X, "RenderDrawArrayVertices\n");

    RenderDrawArray(OGLRender.Glide3Vertices.Mode, OGLRender.Glide3Vertices.Count, OGLRender.Glide3Vertices.Data, 0);
    OGLRender.Glide3Vertices.Mode = 0xFFFFFFFF;
    OGLRender.Glide3Vertices.Count = 0;
}

//directly assign instead of memcpy
template<typename T>
static inline CopyData(T* dst, const void* src, int offset)
{
    *dst = *(const T*)((const char*)src + offset);
}

void RenderDrawArray(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride)
{
    //LOGD(DRAW|GLIDE3X,"RenderDrawArray: mode=%d count=%d cc=%d\n", mode, Count, OGLRender.VertexCount);

    if(mode >= ARRAYSIZE(ModeMap) || !pointer || !Count)
    {
        LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid params: mode=%d Count=%d pointer=%x\n", mode, Count, pointer);
        return;
    }

    RenderUpdateLayout();
    if(!OGLRender.VLInfo.XY.enabled || OGLRender.VLInfo.XY.offset != 0)
    {
        LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid vertex layut: GR_PARAM_XY not enabled or offset not 0 (%d).\n", OGLRender.VLInfo.XY.offset);
        return;
    }
    if(Glide.State.v3.CS == GR_CLIP_COORDS && !OGLRender.VLInfo.W.enabled)
    {
        LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid vertex layut: GR_PARAM_W not enabled for clip coords.\n");
        return;
    }
    if(Glide.State.v3.CS == GR_WINDOW_COORDS && !OGLRender.VLInfo.Q.enabled)
    {
        LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid vertex layut: GR_PARAM_Q not enabled for window coords.\n");
        return;
    }

    if(stride == 0) stride = OGLRender.VLInfo.Stride; //should it work this way like GL?
    else if(stride < OGLRender.VLInfo.Stride)
    {
        LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid params: stride=%d, min stride=%d\n", stride, OGLRender.VLInfo.Stride);
        return;
    }

    GLenum glmode = ModeMap[mode];
    if((mode == GR_TRIANGLE_STRIP_CONTINUE && OGLRender.Last.Mode != GL_TRIANGLE_STRIP) || 
        (mode == GR_TRIANGLE_FAN_CONTINUE && OGLRender.Last.Mode != GL_TRIANGLE_FAN) )
    {
        LOGE(DRAW|GLIDE3X, "call GR_TRIANGLE_STRIP_CONTINUE/GR_TRIANGLE_FAN_CONTINUE without previous call.\n");
        return;   
    }

    bool continuing = (mode == GR_TRIANGLE_STRIP_CONTINUE || mode == GR_TRIANGLE_FAN_CONTINUE);

	bool direct = false;
#if OG_ENABLE_SHADER
    bool fullST = true;
    {
        for(int i = 0; i < OpenGL.Active_TMUs; ++i)
        {
            if(!OGLRender.VLInfo.STn[i].enabled || !OGLRender.VLInfo.Qn[i].enabled)
            {
                fullST = false; //inherited stq need additional process, cannot do direct.
                break;
            }
        }
    }

    //data are continguous, and using clip space, can be passtrough
    direct = (Glide.State.v3.CS == GR_CLIP_COORDS) && fullST && OGLRender.VLInfo.XYZW && OGLRender.VLInfo.RGBA;
    
    if(direct && (!continuing || LastDirect))
    {
        char* buff;
        if(continuing)
        {
            if(sizeof(LastDBuff) < stride*2 || !(buff = new char[(Count+2)*stride]) )
            {
                LOGE(DRAW|GLIDE3X, "RenderDrawArray: out of memeory.\n");
                return;
            }
            memcpy(buff, LastDBuff, stride*min(OGLRender.Last.Count,2));
            memcpy(buff + stride*min(OGLRender.Last.Count,2), pointers, Count*stride);
            Count += 2;
        }
        else
            buff = (char*)pointers;

        RenderDrawArrayDirct(glmode, Count, buff, stride);

        if(glmode == GL_TRIANGLE_STRIP)
            memcpy(LastDBuff, buff + stride * (Count-2), 2*stride);
        else if(glmde == GL_TRIANGLE_FAN)
        {
            memcpy(LastDBuff, buff, stride);
            memcpy(LastDBuff+stride, buff+(Count-1)*stride, stride);
        }
        if(buff != pointer)
            delete[] buff;

        OGLRender.LastDirect = direct;
        OGLRender.Last.Count = Count;
        return;
    }
#endif

    if(continuing && OGLRender.Last.Count)
    {
        int count = OGLRender.Last.Count;
        if(glmode == GL_TRIANGLE_STRIP )
        {
            if(count > 2)
            {
                memmove(OGLRender.Positions, OGLRender.Positions+count-2, sizeof(Position)*2);

                if(OGLRender.VLInfo.VColorPacked)
                    memmove(OGLRender.PColor1, OGLRender.PColor1+count-2, sizeof(PackedColor)*2);
                else if(OGLRender.VLInfo.RGB.enabled)
                    memmove(OGLRender.Color1, OGLRender.Color1+count-2, sizeof(Color)*2);

                for(int i = 0; i < OG_NUM_TMU; ++i)
                {
                    if(OGLRender.VLInfo.STn[i].enabled)
                        memmove(OGLRender.TexCoords[i], OGLRender.TexCoords[i]+count-2, sizeof(TexStrq)*2);
                }
                if(OGLRender.VLInfo.FOG_EXT.enabled)
                    memmove(OGLRender.Fogs, OGLRender.Fogs+count-2, sizeof(float)*2);

                OGLRender.VertexCount = 2;
            }
            else
                OGLRender.VertexCount = count;
        }
        else if(glmode == GL_TRIANGLE_FAN)
        {
            if(count > 2)
            {
                memmove(OGLRender.Positions+1, OGLRender.Positions+count-2, sizeof(Position));

                if(OGLRender.VLInfo.VColorPacked)
                    memmove(OGLRender.PColor1+1, OGLRender.PColor1+count-2, sizeof(PackedColor));
                else if(OGLRender.VLInfo.RGB.enabled)
                    memmove(OGLRender.Color1+1, OGLRender.Color1+count-2, sizeof(Color));

                for(int i = 0; i < OG_NUM_TMU; ++i)
                {
                    if(OGLRender.VLInfo.STn[i].enabled)
                        memmove(OGLRender.TexCoords[i]+1, OGLRender.TexCoords[i]+count-2, sizeof(TexStrq));
                }
                if(OGLRender.VLInfo.FOG_EXT.enabled)
                    memmove(OGLRender.Fogs+1, OGLRender.Fogs+count-2, sizeof(float));

                OGLRender.VertexCount = 2;
            }
            else
                OGLRender.VertexCount = count;
        }
        Count += OGLRender.VertexCount;
    }

    for(FxU32 i = 0; i < Count; ++i)
    {
        TexStrq* pST[OG_NUM_TMU];
        Position* pV = &OGLRender.Positions[OGLRender.VertexCount];
        Color* pC_1 = &OGLRender.Color1[OGLRender.VertexCount];
		PackedColor* pPC_1 = &OGLRender.PColor1[OGLRender.VertexCount];
        {for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
            pST[i] = &OGLRender.TexCoords[i][OGLRender.VertexCount];}
        float* pF = &OGLRender.Fogs[OGLRender.VertexCount];
       ++OGLRender.VertexCount;

        #define COPY_DATA(p, param) do{ \
            assert(sizeof(*p) == OGLRender.VLInfo.param.size); \
            if(OGLRender.VLInfo. param .enabled) \
                CopyData(p, pointer, OGLRender.VLInfo.param.offset); \
        }while(0)

        #define COPY_DATA_DEF(p, param, def) do{\
            assert(sizeof(*p) == OGLRender.VLInfo.param.size); \
            if(OGLRender.VLInfo. param .enabled) \
                CopyData(p, pointer, OGLRender.VLInfo.param.offset); \
            else \
                *(p) = (def); \
        }while(0)

        memcpy(pV, pointer, 8); //xy

        float q;
        COPY_DATA_DEF(&q, Q, 1.0f);
        COPY_DATA_DEF(&pV->z, Z, 1.0f);

        if(Glide.State.v3.CS == GR_CLIP_COORDS)
            COPY_DATA_DEF(&pV->w, W, 1.0f);
        else
            pV->w = 1.0f;

        if(OpenGL.DepthBufferType == 1)
        {
            if(Glide.State.v3.CS == GR_WINDOW_COORDS)
                pV->z *= D1OVER65535;
        }
        else if(OpenGL.DepthBufferType == 2)
            pV->z = q * pV->w;

        //LOGD(DRAW|GLIDE3X|DEFAULT, "xyzw=%f,%f,%f,%f \n", pV->x, pV->y, pV->z, pV->w);

        if(OGLRender.VLInfo.VColorPacked)
        {
            COPY_DATA(&pPC_1->abgr, PARGB);
            GLubyte t = pPC_1->r; pPC_1->r = pPC_1->b; pPC_1->b = t; //swap. really need a shader to save the cpu processing
        }
        else if(OGLRender.VLInfo.HasColor)
        {
            static const Color defclip = {1.0f,1.0f,1.0f,1.0f};
            static const Color defwindow = {255.0f,255.0f,255.0f,255.0f};
            const Color& def = ((Glide.State.v3.CS == GR_WINDOW_COORDS) ? defwindow : defclip);
            COPY_DATA_DEF(pC_1, RGB, def); //redundant copy of A
            COPY_DATA_DEF(&pC_1->a, A, def.a);
            if(Glide.State.v3.CS == GR_WINDOW_COORDS)
            {
                pC_1->r *= D1OVER255; pC_1->g *= D1OVER255; pC_1->b *= D1OVER255; pC_1->a *= D1OVER255;
            }
        }

        for(int j = 0; j < OpenGL.ActiveTMUs; ++j)
        {
            if(OGLRender.VLInfo.STn[j].enabled)
            {
                COPY_DATA(pST[j], STn[j]); //redundant copy of R,Q
                pST[j]->r = 0;
                COPY_DATA_DEF(&pST[j]->q, Qn[j], q /* interited from Q */);
            }
            else if(j > 0)//inherited from last
                memcpy(pST[j], pST[j-1], sizeof(TexStrq));
        }

        if (GLExt._GL_EXT_fog_coord && OpenGL.Fog)
        {
            if ( Glide.State.FogMode == GR_FOG_WITH_TABLE_ON_Q )
                pF[0] = FogWithTableOnQ(q);
            else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_Z)
                pF[0] = pV->z;
            else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA_EXT)
            {
				if(OGLRender.VLInfo.VColorPacked)
					pF[0] = pPC_1->a;
				else
					pF[0] = pC_1->a * D1OVER255;
            }
            else //GR_FOG_WITH_TABLE_ON_FOGCOORD_EXT.
                COPY_DATA(pF, FOG_EXT);
        }
        #undef COPY_DATA
        #undef COPY_DATA_DEF

        pointer = (char*)pointer + stride;
    }

    OGLRender.Mode = glmode;
    RenderDrawPrimitives();

    OGLRender.Last.Count = Count;
    OGLRender.Last.Mode = glmode;
    OGLRender.Last.Direct = direct;
}
#endif
