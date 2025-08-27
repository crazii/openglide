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
#include "OGLShaders.h"
#include "OGLFBO.h"
#include "platform/error.h"
#include <stdio.h>

//**************************************************************
// Defines
//**************************************************************

#define DEBUG_MIN_MAX( var, maxvar, minvar )    \
    if ( var > maxvar ) maxvar = var;           \
    if ( var < minvar ) minvar = var;

#define SINGLESTEP_DRAW_DEBUG_WIN32 0
static bool GLRENDER_DEBUG_singlestep;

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
#ifdef GLIDE3
void (*RenderDrawArray)(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride) = NULL;
void RenderDrawArrayFFP(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride);
void RenderDrawArrayShader(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride);
#else
void (*RenderAddPrimitives)(GLenum mode, const GrVertex* v, int count, bool unsnap) = NULL;
void (*RenderDrawIndexedPrimitives)(GLenum mode, const GrVertex* v, int count, const FxU32* indices, bool unsnap) = NULL;
#endif

static void (*Render_Internal_DrawPrimitives)() = NULL;
static void Render_Internal_DrawPrimitivesFFP();
static void Render_Internal_DrawPrimitivesShader();
static void Render_Internal_DrawPrimitivesShader3x();

static void RenderAddPrimitivesFFP(GLenum mode, const GrVertex* v, int count, bool unsnap);
static void RenderAddPrimitivesShader(GLenum mode, const GrVertex* v, int count, bool unsnap);
static void RenderDrawIndexedPrimitivesFFP(GLenum mode, const GrVertex* v, int count, const FxU32* indices, bool unsnap);
static void RenderDrawIndexedPrimitivesShader(GLenum mode, const GrVertex* v, int count, const FxU32* indices, bool unsnap);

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

    const char error_msg[] = "GLRenderer: failed to allocate rendering data.";
    //if(GLExt.ShaderEnabled) //not avialable.
    {
#ifdef GLIDE3
        #if RENDER_SHADER_BUFFER
        FxU32 maxstride = 0;
        for(int i = 0; i < ARRAYSIZE(PARAM_SIZE); ++i)
            maxstride += PARAM_SIZE[i];

        OGLRender.glide3xVertexSize = RENDER_MAX_VERTCIES*maxstride;
        OGLRender.glide3xVertices = new FxU8[OGLRender.glide3xVertexSize];
        OGLRender.glide3xDrawVertices = OGLRender.glide3xVertices;
        if(!OGLRender.glide3xVertices)
        {
            LOGE(INIT, "%s", error_msg);
            ReportError(error_msg);
            exit(1);
        }
        #endif
#else
        #if RENDER_SHADER_BUFFER
        OGLRender.glideVertices = new GrVertex[RENDER_MAX_VERTCIES];
        OGLRender.glideDrawVertices = OGLRender.glideVertices;
        if(!OGLRender.glideVertices)
        {
            LOGE(INIT, "%s", error_msg);
            ReportError(error_msg);
            exit(1);
        }
        #endif        

        LOGD(INIT, "GrVertex offset: [%d %d %d] [%d %d %d] [%d %d %d] [%d %d]\n", offsetof(GrVertex, x), offsetof(GrVertex, y), offsetof(GrVertex, z),
            offsetof(GrVertex, r), offsetof(GrVertex, g), offsetof(GrVertex, b), 
            offsetof(GrVertex, ooz), offsetof(GrVertex, a), offsetof(GrVertex, oow),
            offsetof(GrVertex, tmuvtx[0]), offsetof(GrVertex, tmuvtx[1]));
#endif
    }
    //else
    {
        OGLRender.Positions = new Position[RENDER_MAX_VERTCIES];
        OGLRender.Color1 = new Color[RENDER_MAX_VERTCIES];
        OGLRender.Color2 = new Color[RENDER_MAX_VERTCIES];
        OGLRender.PColor1 = new PackedColor[RENDER_MAX_VERTCIES];
        OGLRender.PColor2 = new PackedColor[RENDER_MAX_VERTCIES];
        memset(OGLRender.TexCoords, 0, sizeof(OGLRender.TexCoords));
        for(int i = 0; i < OG_NUM_TMU; ++i)
            OGLRender.TexCoords[i] = new TexStrq[RENDER_MAX_VERTCIES];
        OGLRender.Fogs = new float[RENDER_MAX_VERTCIES];

        if(!OGLRender.Positions || !OGLRender.Color1 || !OGLRender.Color2 ||
            !OGLRender.PColor1 || !OGLRender.PColor2 || !OGLRender.TexCoords[OG_NUM_TMU -1] || !OGLRender.Fogs)
        {
            LOGE(INIT, "%s", error_msg);
            ReportError(error_msg);
            exit(1);
        }
    }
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
    delete [] OGLRender.glide3xVertices;
    OGLRender.glide3xDrawVertices = OGLRender.glide3xVertices = NULL;
#endif
}

void RenderReset()
{
    //Note: since the testing-mode in grGlideInit not always works,
    //the shader/ffp path is inited here.
    if (GLExt.ShaderEnabled)
    {
#ifdef GLIDE3
        Render_Internal_DrawPrimitives = Render_Internal_DrawPrimitivesShader3x;
        RenderDrawArray = RenderDrawArrayShader;
#else
        RenderAddPrimitives = RenderAddPrimitivesShader;
        Render_Internal_DrawPrimitives = Render_Internal_DrawPrimitivesShader;
        RenderDrawIndexedPrimitives = RenderDrawIndexedPrimitivesShader;
#endif
    }
    else
    {
#ifdef GLIDE3
        Render_Internal_DrawPrimitives = Render_Internal_DrawPrimitivesFFP;
        RenderDrawArray = RenderDrawArrayFFP;
#else
        Render_Internal_DrawPrimitives = Render_Internal_DrawPrimitivesFFP;
        RenderAddPrimitives = RenderAddPrimitivesFFP;
        RenderDrawIndexedPrimitives = RenderDrawIndexedPrimitivesFFP;
#endif
    }

    OGLRender.VertexCount = 0;
    OGLRender.PrimitiveCount = 0;

    OGLRender.Mode = -1;
#ifdef GLIDE3
    OGLRender.Last.Mode = -1;
    OGLRender.Last.Count = 0;
#endif
    OGLState::apply_all();
}

//fixed function pipeline
void RenderAddPrimitivesFFP(GLenum mode, const GrVertex* v, int count, bool unsnap)
{
    if(count == 0) return;

    //extra 2 for triangle added by 1 vertex. don't break 3 verteices
    const int PRIMITIVES_LEFT = 5;
    //triangle fan cannnot be buffered. theoretically it can be, but need extra hanlding.
    if((OGLRender.VertexCount && (OGLRender.Mode != mode || mode == GL_TRIANGLE_FAN || OGLRender.VertexCount+count >= RENDER_MAX_VERTCIES-PRIMITIVES_LEFT)))
        RenderDrawPrimitives();
    
    OGLRender.Mode = mode;
    //LOGD(OPENGL_DEBUG|DEFAULT, "RenderAddPrimitives %d\n", mode);

    bool do_unsnap = unsnap && (v[0].x > vertex_snap_compare);

    for(int i = 0; i < count; ++i)
    {
        TexStrq* pST[OG_NUM_TMU];
        Position* pV = &OGLRender.Positions[OGLRender.VertexCount];
        Color* pC_1 = &OGLRender.Color1[OGLRender.VertexCount];
        PackedColor* pPC_1 = &OGLRender.PColor1[OGLRender.VertexCount];
        {for(int k = 0; k < OpenGL.ActiveTMUs; ++k)
            pST[k] = &OGLRender.TexCoords[k][OGLRender.VertexCount];}
        float* pF = &OGLRender.Fogs[OGLRender.VertexCount];
        ++OGLRender.VertexCount;

        pC_1->r = v[i].r*D1OVER255; pC_1->g = v[i].g*D1OVER255; pC_1->b = v[i].b*D1OVER255; pC_1->a = v[i].a*D1OVER255;
    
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
            pV->z = 0.0f;
        else if ( OpenGL.DepthBufferType == 1 )
            pV->z = v[i].ooz * D1OVER65535;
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
            // if ( v[i].oow > 1.0f )
            // {
            //     pV->z = 1.0f;
            // }
            //else 
            if ( precisionFix )
            {   // Fix precision to 16 integer bits.
                // this round the depth to nearest integer. no effect on my PC (16 bit depth). I checked the OpenGL 1.0/1.1 spec,
                // whether OpenGL will round the float-points to integer is no specfied (not mentioned, only mentioned for color)
                // so this could be useful, probably for old hardware.
                FxU32 w = (FxU32)((v[i].oow * 65535.0f) + 0.5f);
                pV->z = (float)w * D1OVER65535;
            }
            else
                pV->z = v[i].oow;
        }

        if ( do_unsnap )
        {
            pV->x = v[i].x - vertex_snap;
            pV->y = v[i].y - vertex_snap;
        }
        else
        {
            pV->x = v[i].x;
            pV->y = v[i].y;
        }
        
        for(int j = 0; j < OpenGL.ActiveTMUs; ++j)
        {
            //GR_STWHINT_ST_DIFF_TMU0+i
            int st = (j == 0 || (Glide.State.STWHint & FXBIT(j*2+2)) == 0) ? 0 : 1; //this function is for glide2x, j can be only 1,2
            pST[j]->s = v[i].tmuvtx[ st ].sow;
            pST[j]->t = v[i].tmuvtx[ st ].tow;
            pST[j]->r = 0;
            //GR_STWHINT_W_DIFF_TMU0+i
            pST[j]->q = (( ( Glide.State.STWHint & FXBIT(j*2+1) ) ) ? v[i].tmuvtx[j].oow : v[i].oow);
        }

        if( OpenGL.Fog)
        {
            if ( Glide.State.FogMode == GR_FOG_WITH_TABLE )
            {
                *pF = FogWithTableOnQ(v[i].oow);
            }
            else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA)
            {
                *pF = v[i].a * D1OVER255;
            }
            else //GR_FOG_WITH_ITERATED_Z
            {
                *pF = v[i].z * D1OVER65535;
            }

    //        if ( Glide.State.FogMode & GR_FOG_ADD2 )
    //        {
    //        }
            
            if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
                DEBUG_MIN_MAX( *pF, OGLRender.MaxF, OGLRender.MinF );
        }

        if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        {
            DEBUG_MIN_MAX( pC_1->r, OGLRender.MaxR, OGLRender.MinR );
            DEBUG_MIN_MAX( pC_1->g, OGLRender.MaxG, OGLRender.MinG );
            DEBUG_MIN_MAX( pC_1->b, OGLRender.MaxB, OGLRender.MinB );

            DEBUG_MIN_MAX( pC_1->a, OGLRender.MaxA, OGLRender.MinA );
            DEBUG_MIN_MAX( pC_1->a, OGLRender.MaxA, OGLRender.MinA );
            DEBUG_MIN_MAX( pC_1->a, OGLRender.MaxA, OGLRender.MinA );

            DEBUG_MIN_MAX( pV->z, OGLRender.MaxZ, OGLRender.MinZ );
            DEBUG_MIN_MAX( pV->x, OGLRender.MaxX, OGLRender.MinX );
            DEBUG_MIN_MAX( pV->y, OGLRender.MaxY, OGLRender.MinY );

            if(OpenGL.ActiveTMUs)
            {
                DEBUG_MIN_MAX( pST[0]->s, OGLRender.MaxS, OGLRender.MinS );
                DEBUG_MIN_MAX( pST[0]->t, OGLRender.MaxT, OGLRender.MinT );
            }
        }
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        if(mode == GL_TRIANGLES)
        {
            static int n = 0;
            if((n+=count) >= 3)
            {
                ++OGLRender.FrameTriangles;
                n = n%3; //n = 0;
            }
        }
        else if(mode == GL_TRIANGLE_FAN)
            OGLRender.FrameTriangles += count - 2;
    }

    OGLRender.PrimitiveCount++;

    if(mode == GL_TRIANGLE_FAN)
        RenderDrawPrimitives();

    //LOGD(OPENGL_DEBUG, "RenderAddPrimitives End\n" );
}


static void Render_Internal_DrawPrimitivesFFP()
{

    #ifdef GLIDE3
    #if 0
    #define DRAW DEFAULT
    static char buffer[1024*64];
    static char* p = buffer;

    if(buffer+sizeof(buffer)-p-1 < 64+128*OGLRender.VertexCount)
    {
        LOGD(DRAW|GLIDE3X, buffer);
        p = buffer;
    }

    p += snprintf(p, buffer+sizeof(buffer)-p-1, "count=%d glmode=%x\n", OGLRender.VertexCount, OGLRender.Mode);

    for(int i = 0; i < OGLRender.VertexCount; ++i)
    {
        p += snprintf(p, buffer+sizeof(buffer)-p-1, "v[%d/%d]=%f %f ", i+1, OGLRender.VertexCount, OGLRender.Positions[i].x, OGLRender.Positions[i].y);
        if(OGLRender.VLInfo.Z.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "z=%f ", OGLRender.Positions[i].z);
        if(OGLRender.VLInfo.W.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "w=%f ", OGLRender.Positions[i].w);
        // if(OGLRender.VLInfo.Q.enabled)
        //     p += snprintf(p, buffer+sizeof(buffer)-p-1, "q=%f ", );
        if(OGLRender.VLInfo.PARGB.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "pargb=%x ", OGLRender.PColor1[i].abgr);
        if(OGLRender.VLInfo.ST0.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "st0=%f %f ", OGLRender.TexCoords[0][i].s, OGLRender.TexCoords[0][i].t);
        if(OGLRender.VLInfo.Q0.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "q0=%f ", OGLRender.TexCoords[0][i].q);
        if(OGLRender.VLInfo.ST1.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "st1=%f %f ", OGLRender.TexCoords[1][i].s, OGLRender.TexCoords[1][i].t);
        if(OGLRender.VLInfo.Q1.enabled)
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "q1=%f ", OGLRender.TexCoords[1][i].q);
        p += snprintf(p, buffer+sizeof(buffer)-p-1, "\n");
    }
    #undef DRAW
    #endif
    #endif

#ifdef GLIDE3
    if(Glide.State.v3.CS == GR_CLIP_COORDS)
        glVertexPointer(4, GL_FLOAT, sizeof(Position), OGLRender.Positions);
    else
#endif
    {
        glVertexPointer(3, GL_FLOAT, sizeof(Position), OGLRender.Positions);
    }

#ifdef GLIDE3
    if(OGLRender.VLInfo.HasColor)
#endif
    {
#ifdef GLIDE3
        if(OGLRender.VLInfo.PARGB.enabled )
        {
            glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.PColor1);
            if (GLExt._GL_EXT_secondary_color)
                p_glSecondaryColorPointerEXT(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.PColor2);
        }
        else
#endif
        {
            glColorPointer(4, GL_FLOAT, sizeof(Color), OGLRender.Color1);
            if (GLExt._GL_EXT_secondary_color)
                p_glSecondaryColorPointerEXT(3, GL_FLOAT, sizeof(Color), OGLRender.Color2);
        }
    }

    if(OpenGL.ActiveTMUs)
    {
        glEnableClientState(GL_TEXTURE_COORD_ARRAY_EXT);
        for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        {
            p_glClientActiveTexture(GL_TEXTURE0_ARB+i); //OpenGL 1.3 function or ext
            glTexCoordPointer(4, GL_FLOAT, sizeof(TexStrq), OGLRender.TexCoords[i]);
        }
    }
    else
        glDisableClientState(GL_TEXTURE_COORD_ARRAY_EXT);

    if (OpenGL.Fog
#if defined(GLIDE3) && OG_FOG_EXT
            && (Glide.State.FogMode != GR_FOG_WITH_TABLE_ON_FOGCOORD_EXT || OGLRender.VLInfo.FOG_EXT.enabled) //stream invalid
#endif
    )
    {
        //glEnable does not work. //https://registry.khronos.org/OpenGL/extensions/EXT/EXT_fog_coord.txt
        //GL_EXT_fog_coord && glEnableClientState needs OpenGL 1.1
        //glFogCoordPointer became standard in OpenGL 1.4 (we're using 1.1 with this extension)
        glEnableClientState(GL_FOG_COORDINATE_ARRAY_EXT);
        p_glFogCoordPointerEXT(GL_FLOAT, sizeof(float), OGLRender.Fogs);
    }
    else
        glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);

    if(!OGLRender.indices)
        glDrawArrays(OGLRender.Mode, 0, OGLRender.VertexCount);
    else
        glDrawElements(OGLRender.Mode, OGLRender.VertexCount, GL_UNSIGNED_INT, OGLRender.indices); //opengl 1.1
}

// Draw the current saved geometries
void RenderDrawPrimitives( )
{
    ENSURE_GLCONTEXT(); //easy check context because other gl calls usually call this

    if (!OGLRender.VertexCount)
    {
        OGLState::apply_all();
        return;
    }

    #if SINGLESTEP_DRAW_DEBUG_WIN32
    if(::GetAsyncKeyState(VK_SPACE)&0x8000)
    {
        GLRENDER_DEBUG_singlestep = true;
        LOG_EnableChannel(CRITICAL, true); //grgudraws, or enable all (0xFFFFFFFF).
    }
    if(GLRENDER_DEBUG_singlestep)
        OGLFbo.DrawBuffer(GL_FRONT);
    #endif

    {for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        Textures[i]->MakeReady();}

    if(!GLExt.ShaderEnabled)
    {
#ifdef GLIDE3
        if(OGLRender.VLInfo.PARGB.enabled)
            CombinePacked::ColorAlphaCombine(&OGLRender.PColor1[0].r, &OGLRender.PColor2[0].r, &OGLRender.Positions[0].z, OGLRender.VertexCount);
        else
#endif
        {
            CombineFloat::ColorAlphaCombine(&OGLRender.Color1[0].r, &OGLRender.Color2[0].r, &OGLRender.Positions[0].z, OGLRender.VertexCount);
        }
    }
   
    if((GLExt.ShaderEnabled && !OGLFbo.MSAA_Enabled()) || (!OpenGL.ChromaKey/* || OpenGL.Blend*/)) //the blend function may not utilize alpha.
        Render_Internal_DrawPrimitives();
    else
    {
        //not always working because chromakey should be applied before color/alpha combine, it cannot be fully emulated by alpha tests
        //i.e. when alpha combine result is 0, but chromakey test not match.
        //so alpha combine is hacked to 1 to make it work, see @OGLColorAlphaTables.h:858,950,1272,1364
        if(!OpenGL_IsAlphaTest_Enable())
        {
            glAlphaFunc( GL_GEQUAL, 0.5 );
            glEnable( GL_ALPHA_TEST );
        }
        
        Render_Internal_DrawPrimitives();
        
        //resstore client states
        if(!OpenGL_IsAlphaTest_Enable())
        {
            glDisable( GL_ALPHA_TEST );
            glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
        }
    }   
  
    //Note: 2nd color is needed if the result of color/alpha combine functions are: texcolor*vertex_color(iterated rgb) + secondary_color 
    //as the secondary_color is not applied to texture color.
    if ( !GLExt.ShaderEnabled && !GLExt._GL_EXT_secondary_color )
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
            glPolygonOffset( (OpenGL.DepthBiasLevel+1)*OG_SLOPE_BIAS, (OpenGL.DepthBiasLevel+1)*OG_BIAS_SCALE );
        else
            glPolygonOffset( -(OpenGL.DepthBiasLevel+1)*OG_SLOPE_BIAS, -(OpenGL.DepthBiasLevel+1)*OG_BIAS_SCALE );

        glEnable( GL_POLYGON_OFFSET_FILL );

#ifdef GLIDE3
        if(OGLRender.VLInfo.PARGB.enabled )
            glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(PackedColor), OGLRender.PColor2);
        else
#endif
        {
            glColorPointer(4, GL_FLOAT, sizeof(Color), OGLRender.Color2);
        }
        glDisableClientState(GL_TEXTURE_COORD_ARRAY_EXT);
        glDisableClientState(GL_FOG_COORDINATE_ARRAY_EXT);
        glDrawArrays( OGLRender.Mode, 0, OGLRender.VertexCount );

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

    #if SINGLESTEP_DRAW_DEBUG_WIN32
    if(GLRENDER_DEBUG_singlestep)
    {
        glFlush();
        LOGD(CRITICAL, "RenderDrawPrimitives\n");
        while((::GetAsyncKeyState(VK_SPACE)&0x8000)) Sleep_millisec(50); //wait key up
        while(!(::GetAsyncKeyState(VK_SPACE)&0x8000)) Sleep_millisec(50); //check new key down
    }
    #endif
}

void RenderDrawIndexedPrimitivesFFP(GLenum mode, const GrVertex* v, int count, const FxU32* indices, bool unsnap)
{
    RenderDrawPrimitives(); //indexed mode are different, don't buffer

    //if(count > RENDER_MAX_VERTCIES) return; //not likely
    OGLRender.indices = indices; //the parameter indices on 64bit platform may have problem
    RenderAddPrimitives(mode, v, count, unsnap);
    RenderDrawPrimitives(); 
    OGLRender.indices = NULL;
}

#ifdef GLIDE3

void RenderUpdateLayout()
{
    if(!Glide.v3.VLayoutDirty)
        return;

    Glide.v3.VLayoutDirty = FXFALSE;

    RenderDrawPrimitives();

    int stride = 0;
    {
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

    OGLRender.VLInfo.HasColor = OGLRender.VLInfo.RGB.enabled || OGLRender.VLInfo.A.enabled || OGLRender.VLInfo.PARGB.enabled;

    OGLRender.VLInfo.ValidXY = OGLRender.VLInfo.XY.enabled && OGLRender.VLInfo.XY.offset == 0;
    OGLRender.VLInfo.ValidW = Glide.State.v3.CS != GR_CLIP_COORDS || OGLRender.VLInfo.W.enabled;
    OGLRender.VLInfo.ValidQ = Glide.State.v3.CS != GR_WINDOW_COORDS || OGLRender.VLInfo.Q.enabled;
    if(!OGLRender.VLInfo.ValidQ)
        LOGE(DRAW|GLIDE3X, "invalid vertex layut: GR_PARAM_Q not enabled for window coords, default to 1.\n");

    if(GLExt.ShaderEnabled)
    {
        if(OGLRender.VLInfo.Z.enabled)
            p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_Z);
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_Z);
            p_glVertexAttrib1fARB(SHADER3_ATTRIB_Z, 0.0f);
        }

        if(OGLRender.VLInfo.W.enabled)
            p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_W);
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_W);
            p_glVertexAttrib1fARB(SHADER3_ATTRIB_W, 1.0f);
        }

        if(OGLRender.VLInfo.Q.enabled)
            p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_Q);
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_Q);
            //LOGD(DRAW|GLIDE3X, "vertex layout use default q=1\n");
            p_glVertexAttrib1fARB(SHADER3_ATTRIB_Q, 1.0f);
        }

        const float color = (Glide.State.v3.CS == GR_CLIP_COORDS ? 1.0f : 255.0f);
        if(OGLRender.VLInfo.PARGB.enabled)
        {
            p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_PARGB);
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_RGB);
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_A);
            p_glVertexAttrib3fARB(SHADER3_ATTRIB_RGB, color, color, color);
            p_glVertexAttrib1fARB(SHADER3_ATTRIB_A, color);
        }
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_PARGB);
            p_glVertexAttrib4NubARB(SHADER3_ATTRIB_PARGB, 255, 255, 255, 255);

            if(OGLRender.VLInfo.RGB.enabled)
                p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_RGB);
            else
            {
                p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_RGB);
                p_glVertexAttrib3fARB(SHADER3_ATTRIB_RGB, color, color, color);
            }

            if(OGLRender.VLInfo.A.enabled)
                p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_A);
            else
            {
                p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_A);
                p_glVertexAttrib1fARB(SHADER3_ATTRIB_A, color);
            }
        }
        
        for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        {
            if(OGLRender.VLInfo.STn[i].enabled)
                p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_ST0+i);
            else
            {
                p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_ST0+i);
                p_glVertexAttrib2fARB(SHADER3_ATTRIB_ST0+i, 0.0f, 0.0f);
            }
            
            if(OGLRender.VLInfo.Qn[i].enabled)
                p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_Q0+i);
            else
            {
                p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_Q0+i);
                p_glVertexAttrib1fARB(SHADER3_ATTRIB_Q0+i, 1.0f);
            }
        }

        OGLShaders_UpdateUniform(SU_VERTEX_LAYOUT);
    }
    else
    {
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
}

//directly assign instead of memcpy
template<typename T>
static inline void CopyData(T* dst, const void* src, int offset)
{
    *dst = *(const T*)((const char*)src + offset);
}

void RenderDrawArrayFFP(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride)
{
    //LOGD(DRAW|GLIDE3X,"RenderDrawArray: mode=%d count=%d cc=%d\n", mode, Count, OGLRender.VertexCount);

    if(mode >= ARRAYSIZE(ModeMap) || !pointer || !Count)
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "RenderDrawArray: invalid params: mode=%d Count=%d pointer=%x\n", mode, Count, pointer);
        return;
    }

    RenderUpdateLayout();

    if(!OGLRender.VLInfo.ValidXY)
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "RenderDrawArray: invalid vertex layut: GR_PARAM_XY not enabled or offset not 0 (%d).\n", OGLRender.VLInfo.XY.offset);
        return;
    }
    if(!OGLRender.VLInfo.ValidW)
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "RenderDrawArray: invalid vertex layut: GR_PARAM_W not enabled for clip coords.\n");
        return;
    }

    if(stride == 0) stride = OGLRender.VLInfo.Stride;
    else if(stride < OGLRender.VLInfo.Stride)
    {
        LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid params: stride=%d, min stride=%d\n", stride, OGLRender.VLInfo.Stride);
        return;
    }

    GLenum glmode = ModeMap[mode];
    if((mode == GR_TRIANGLE_STRIP_CONTINUE && OGLRender.Last.Mode != GL_TRIANGLE_STRIP) || 
        (mode == GR_TRIANGLE_FAN_CONTINUE && OGLRender.Last.Mode != GL_TRIANGLE_FAN) )
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "call GR_TRIANGLE_STRIP_CONTINUE/GR_TRIANGLE_FAN_CONTINUE without previous call.\n");
        return;   
    }

    bool drawDirect = ((glmode == GL_TRIANGLE_FAN || glmode == GL_TRIANGLE_STRIP || glmode == GL_POLYGON) && Count >= 3) || (glmode == GL_LINE_STRIP && Count >= 2);
    if(OGLRender.VertexCount && (OGLRender.Mode != glmode || drawDirect || OGLRender.VertexCount+5+Count >= RENDER_MAX_VERTCIES))
       RenderDrawPrimitives();

    bool continuing = (mode == GR_TRIANGLE_STRIP_CONTINUE || mode == GR_TRIANGLE_FAN_CONTINUE);

    if(continuing && OGLRender.Last.Count)
    {
        int count = OGLRender.Last.Count;
        if(glmode == GL_TRIANGLE_STRIP )
        {
            if(count > 2)
            {
                memmove(OGLRender.Positions, OGLRender.Positions+count-2, sizeof(Position)*2);

                if(OGLRender.VLInfo.PARGB.enabled)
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

                if(OGLRender.VLInfo.PARGB.enabled)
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
            /*assert(sizeof(*p) == OGLRender.VLInfo.param.size);*/ \
            if(OGLRender.VLInfo. param .enabled) \
                CopyData(p, pointer, OGLRender.VLInfo.param.offset); \
        }while(0)

        #define COPY_DATA_DEF(p, param, def) do{\
            /*assert(sizeof(*p) == OGLRender.VLInfo.param.size);*/ \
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
                pV->z *= D1OVER65536; //glide3 Z ranges [0,65536] while glide2x Z is 65535/z
        }
        else if(OpenGL.DepthBufferType == 2)
        {
            if(Glide.State.v3.CS == GR_WINDOW_COORDS)
                pV->z = q * pV->w;
            else
                pV->z = (-2.0f*q+1.0f) * pV->w;
        }

        //LOGD(DRAW|GLIDE3X|DEFAULT, "xyzw=%f,%f,%f,%f \n", pV->x, pV->y, pV->z, pV->w);

        if(OGLRender.VLInfo.PARGB.enabled)
        {
            COPY_DATA(&pPC_1->abgr, PARGB);
            GLubyte t = pPC_1->r; pPC_1->r = pPC_1->b; pPC_1->b = t; //swap.
        }
        else if(OGLRender.VLInfo.HasColor)
        {
            static const Color defclip = {1.0f,1.0f,1.0f,1.0f};
            static const Color defwindow = {255.0f,255.0f,255.0f,255.0f};
            const Color& def = ((Glide.State.v3.CS == GR_WINDOW_COORDS) ? defwindow : defclip);
            COPY_DATA_DEF(pC_1, RGB, def); //redundant copy of A (assertion failure)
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
                COPY_DATA(pST[j], STn[j]); //redundant copy of R,Q (assertion failure)
                pST[j]->s = CLAMP(pST[j]->s, -99999.0f, 99999.0f);
                pST[j]->t = CLAMP(pST[j]->t, -99999.0f, 99999.0f);
                pST[j]->r = 0;
            }
            else if(j > 0)//inherited from last
                pST[j] = pST[j-1];

            COPY_DATA_DEF(&pST[j]->q, Qn[j], j == 0 ? q : pST[j-1]->q /* interited from Q */);
            //LOGD(DRAW|GLIDE3X|DEFAULT, "stq%d=%f,%f,%f,%f \n", j, pST[j]->s, pST[j]->t, pST[j]->r, pST[j]->q);
        }

        if (OpenGL.Fog)
        {
            if ( Glide.State.FogMode == GR_FOG_WITH_TABLE_ON_Q )
                pF[0] = FogWithTableOnQ(q);
            else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_Z)
                pF[0] = pV->z;
            else if(Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA_EXT)
            {
				if(OGLRender.VLInfo.PARGB.enabled)
					pF[0] = pPC_1->a * D1OVER255;
				else
					pF[0] = pC_1->a * D1OVER255;
            }
            else //GR_FOG_WITH_TABLE_ON_FOGCOORD_EXT.
                COPY_DATA(pF, FOG_EXT);
        }
        #undef COPY_DATA
        #undef COPY_DATA_DEF

        pointer = (const char*)pointer + stride;
    }

    OGLRender.Mode = glmode;
    if(drawDirect)
        RenderDrawPrimitives();

    OGLRender.Last.Count = Count;
    OGLRender.Last.Mode = glmode;
}
#endif


//**************************************************************
// Shader functions
//**************************************************************

static void Render_Internal_DrawPrimitivesShader()
{
    OGLShaders_Apply();

    p_glVertexAttribPointerARB(SHADER2_ATTRIB_XYZ, 2, GL_FLOAT, GL_FALSE, sizeof(GrVertex), &OGLRender.glideDrawVertices[0].x);
    p_glVertexAttribPointerARB(SHADER2_ATTRIB_RGB, 3, GL_FLOAT, GL_FALSE, sizeof(GrVertex), &OGLRender.glideDrawVertices[0].r);
    p_glVertexAttribPointerARB(SHADER2_ATTRIB_OOZ_A_OOW, 3, GL_FLOAT, GL_FALSE, sizeof(GrVertex), &OGLRender.glideDrawVertices[0].ooz);

    //LOGD(DEFAULT, "dp: %d rgb[0]=%f %f %f\n", OGLRender.VertexCount, OGLRender.glideDrawVertices[0].r, OGLRender.glideDrawVertices[0].g, OGLRender.glideDrawVertices[0].b);
    //LOGD(DEFAULT, "dp: %d xy=%f %f\n", OGLRender.VertexCount, OGLRender.glideDrawVertices[0].x, OGLRender.glideDrawVertices[0].y);

    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        if((Glide.State.STWHint & (FXBIT(i*2+2)))) //GR_STWHINT_ST_DIFF_TMU0+i
        {
            p_glEnableVertexAttribArrayARB(SHADER2_ATTRIB_ST0+i);
            p_glVertexAttribPointerARB(SHADER2_ATTRIB_ST0+i, 2, GL_FLOAT, GL_FALSE, sizeof(GrVertex), &OGLRender.glideDrawVertices[0].tmuvtx[i]);
        }
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER2_ATTRIB_ST0+i);
            p_glVertexAttrib2fARB(SHADER2_ATTRIB_ST0+i, 0.0f, 0.0f);
        }

        if((Glide.State.STWHint & (FXBIT(i*2+1)))) //GR_STWHINT_W_DIFF_TMU0+i
        {
            p_glEnableVertexAttribArrayARB(SHADER2_ATTRIB_Q0+i);
            p_glVertexAttribPointerARB(SHADER2_ATTRIB_Q0+i, 1, GL_FLOAT, GL_FALSE, sizeof(GrVertex), &OGLRender.glideDrawVertices[0].tmuvtx[i].oow);
        }
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER2_ATTRIB_Q0+i);
            p_glVertexAttrib1fARB(SHADER2_ATTRIB_Q0+i, 1.0f);
        }

    }
    for(int j = OpenGL.ActiveTMUs; j < OpenGL.MultiTextureTMUs; ++j)
    {
        p_glDisableVertexAttribArrayARB(SHADER2_ATTRIB_ST0+j);
        p_glDisableVertexAttribArrayARB(SHADER2_ATTRIB_Q0+j);
        p_glVertexAttrib2fARB(SHADER2_ATTRIB_ST0+j, 0.0f, 0.0f);
        p_glVertexAttrib1fARB(SHADER2_ATTRIB_Q0+j, 1.0f);
    }

    if(!OGLRender.indices)
        glDrawArrays(OGLRender.Mode, 0, OGLRender.VertexCount);
    else
        glDrawElements(OGLRender.Mode, OGLRender.VertexCount, GL_UNSIGNED_INT, OGLRender.indices);
}

void RenderAddPrimitivesShader(GLenum mode, const GrVertex* v, int count, bool /*unsnap*/ /*unsnap is (always performed for each vertex) done in shader*/)
{
    #if SINGLESTEP_DRAW_DEBUG_WIN32
    #define DRAW DEFAULT
    if(GLRENDER_DEBUG_singlestep)
    {
        for(int i = 0; i < count; ++i)
        {
            LOGD(DRAW, "[%d/%d]: xyq=%f %f %f\n", i, count, v[i].x, v[i].y, v[i].oow);
        }
    }
    #undef DRAW
    #endif

#if RENDER_SHADER_BUFFER
    //extra 2 for triangle added by 1 vertex. don't break 3 verteices
    const int PRIMITIVES_LEFT = 5; //2(line)*3(triangle)-1
    if(OGLRender.VertexCount && (mode == GL_TRIANGLE_FAN || OGLRender.Mode != mode || OGLRender.VertexCount+count >= RENDER_MAX_VERTCIES-PRIMITIVES_LEFT))
        RenderDrawPrimitives();

    if(mode != GL_TRIANGLE_FAN)
    {
        OGLRender.Mode = mode;
        memcpy(&OGLRender.glideVertices[OGLRender.VertexCount], v, sizeof(GrVertex)*count);
        OGLRender.VertexCount += count;
    }
    else
#endif
    {
        OGLRender.Mode = mode;
        OGLRender.glideDrawVertices = v;
        OGLRender.VertexCount = count;
        RenderDrawPrimitives();
        OGLRender.glideDrawVertices = OGLRender.glideVertices;
    }
    //LOGD(DRAW, "RenderAddPrimitivesShader done\n");
}

void RenderDrawIndexedPrimitivesShader(GLenum mode, const GrVertex* v, int count, const FxU32* indices, bool unsnap)
{
#if RENDER_SHADER_BUFFER
    if(OGLRender.VertexCount)
        RenderDrawPrimitives();
#endif

    OGLRender.Mode = mode;
    OGLRender.glideDrawVertices = v;
    OGLRender.VertexCount = count;
    OGLRender.indices = indices;
    RenderDrawPrimitives();
    OGLRender.indices = NULL;
    OGLRender.glideDrawVertices = OGLRender.glideVertices;
}

#ifdef GLIDE3
static void Render_Internal_DrawPrimitivesShader3x()
{
    OGLShaders_Apply();

    FxU32 stride = OGLRender.glide3xstride;

    #if 0
    #define DRAW DEFAULT
    {
        static char buffer[1024*64];
        static char* p = buffer;
        #define CACHE 0

        #if CACHE
        if(buffer+sizeof(buffer)-p-1 < 64+128*OGLRender.VertexCount)
        {
            LOGD(DRAW|GLIDE3X, buffer);
            p = buffer;
        }
        #endif

        p += snprintf(p, buffer+sizeof(buffer)-p-1, "count=%d ptr=%x glmode=%x\n", OGLRender.VertexCount, OGLRender.glide3xDrawVertices, OGLRender.Mode);
        const float* f = (const float*)OGLRender.glide3xDrawVertices;
        for(int i = 0; i < OGLRender.VertexCount; ++i)
        {
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "v[%d/%d]=%f %f ", i+1, OGLRender.VertexCount, f[0], f[1]);
            if(OGLRender.VLInfo.Z.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "z=%f ", f[OGLRender.VLInfo.Z.offset/4]);
            if(OGLRender.VLInfo.W.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "w=%f ", f[OGLRender.VLInfo.W.offset/4]);
            if(OGLRender.VLInfo.Q.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "q=%f ", f[OGLRender.VLInfo.Q.offset/4]);
            if(OGLRender.VLInfo.PARGB.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "pargb=%x ", f[OGLRender.VLInfo.PARGB.offset/4]);
            if(OGLRender.VLInfo.ST0.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "st0=%f %f ", f[OGLRender.VLInfo.ST0.offset/4], f[OGLRender.VLInfo.ST0.offset/4 + 1]);
            if(OGLRender.VLInfo.Q0.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "q0=%f ", f[OGLRender.VLInfo.Q0.offset/4]);
            if(OGLRender.VLInfo.ST1.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "st1=%f %f ", f[OGLRender.VLInfo.ST1.offset/4], f[OGLRender.VLInfo.ST1.offset/4 + 1]);
            if(OGLRender.VLInfo.Q1.enabled)
                p += snprintf(p, buffer+sizeof(buffer)-p-1, "q1=%f ", f[OGLRender.VLInfo.Q1.offset/4]);
            f += stride/4;
            p += snprintf(p, buffer+sizeof(buffer)-p-1, "\n");
        }
        #if !CACHE
        LOGD(DRAW|GLIDE3X, buffer);
        p = buffer;
        #endif
    }
    #undef CACHE
    #undef DRAW
    #endif

    p_glVertexAttribPointerARB(SHADER3_ATTRIB_XY, 2, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices);

    if(OGLRender.VLInfo.Z.enabled)
        p_glVertexAttribPointerARB(SHADER3_ATTRIB_Z, 1, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.Z.offset);

    if(OGLRender.VLInfo.W.enabled)
        p_glVertexAttribPointerARB(SHADER3_ATTRIB_W, 1, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.W.offset);

    if(OGLRender.VLInfo.Q.enabled)
        p_glVertexAttribPointerARB(SHADER3_ATTRIB_Q, 1, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.Q.offset);

    if(OGLRender.VLInfo.PARGB.enabled)
        p_glVertexAttribPointerARB(SHADER3_ATTRIB_PARGB, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.PARGB.offset);
    else
    {
        if(OGLRender.VLInfo.RGB.enabled)
            p_glVertexAttribPointerARB(SHADER3_ATTRIB_RGB, 3, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.RGB.offset);

        if(OGLRender.VLInfo.A.enabled)
            p_glVertexAttribPointerARB(SHADER3_ATTRIB_A, 1, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.A.offset);
    }
    
    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        if(OGLRender.VLInfo.STn[i].enabled)
        {
            p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_ST0+i);
            p_glVertexAttribPointerARB(SHADER3_ATTRIB_ST0+i, 2, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.STn[i].offset);
        }
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_ST0+i);   
            p_glVertexAttrib2fARB(SHADER3_ATTRIB_ST0+i, 0.0f, 0.0f);
        }
        
        if(OGLRender.VLInfo.Qn[i].enabled)
        {
            p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_Q0+i);
            p_glVertexAttribPointerARB(SHADER3_ATTRIB_Q0+i, 1, GL_FLOAT, GL_FALSE, stride, OGLRender.glide3xDrawVertices + OGLRender.VLInfo.Qn[i].offset);
        }
        else
        {
            p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_Q0+i);   
            p_glVertexAttrib1fARB(SHADER3_ATTRIB_Q0+i, 1.0f);
        }
    }

    for(int j = OpenGL.ActiveTMUs; j < OpenGL.MultiTextureTMUs; ++j)
    {
        p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_ST0+j);
        p_glDisableVertexAttribArrayARB(SHADER3_ATTRIB_Q0+j);
        p_glVertexAttrib2fARB(SHADER3_ATTRIB_ST0+j, 0.0f, 0.0f);
        p_glVertexAttrib1fARB(SHADER3_ATTRIB_Q0+j, 1.0f);
    }

    //LOGD(DRAW, "glDrawArrays\n");
    glDrawArrays(OGLRender.Mode, 0, OGLRender.VertexCount);
    //LOGD(DRAW, "glDrawArrays end\n");
}

void RenderDrawArrayShader(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride)
{
    if(mode >= ARRAYSIZE(ModeMap) || !pointer || !Count)
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "RenderDrawArray: invalid params: mode=%d Count=%d pointer=%x\n", mode, Count, pointer);
        return;
    }

    RenderUpdateLayout();

    if(!OGLRender.VLInfo.ValidXY)
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "RenderDrawArray: invalid vertex layut: GR_PARAM_XY not enabled or offset not 0 (%d).\n", OGLRender.VLInfo.XY.offset);
        return;
    }
    if(!OGLRender.VLInfo.ValidW)
    {
        LOGE(DRAW|GLIDE3X|DEFAULT, "RenderDrawArray: invalid vertex layut: GR_PARAM_W not enabled for clip coords.\n");
        return;
    }
    if(!OGLRender.VLInfo.ValidQ)
    {
        //LOGE(DRAW|GLIDE3X, "RenderDrawArray: invalid vertex layut: GR_PARAM_Q not enabled for window coords.\n");
        //return; //Diablo II has draw calls without Q.
    }

    if(stride == 0) stride = OGLRender.VLInfo.Stride;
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

    //LOGD(DRAW|GLIDE3X, "mode=%x glmode=%x\n", mode, glmode);

    //handle GR_TRIANGLE_FAN_CONTINUE & GR_TRIANGLE_STRIP_CONTINUE
    bool continuing = (mode == GR_TRIANGLE_STRIP_CONTINUE || mode == GR_TRIANGLE_FAN_CONTINUE);

#if RENDER_SHADER_BUFFER
    bool drawDirect = (glmode == GL_TRIANGLE_FAN || glmode == GL_TRIANGLE_STRIP || glmode == GL_LINE_STRIP || glmode == GL_POLYGON);
    //extra 2 for triangle added by 1 vertex. don't break 3 verteices
    const int PRIMITIVES_LEFT = 5; //2(line)*3(triangle)-1
    if(OGLRender.VertexCount && (drawDirect || OGLRender.Mode != glmode || OGLRender.glide3xstride != stride || OGLRender.VertexCount+Count >= RENDER_MAX_VERTCIES-PRIMITIVES_LEFT))
        RenderDrawPrimitives();

    if(!drawDirect || continuing)
    {
        //LOGD(DRAW|GLIDE3X, "count=%d ptr=%x mode=%x glmode=%x\n", Count, pointer, mode, glmode);
        if(continuing && OGLRender.Last.Count)
        {
            int count = min(OGLRender.Last.Count,2);
            memcpy(OGLRender.glide3xVertices+OGLRender.VertexCount*stride, OGLRender.Last.DBuff, stride*count);
            OGLRender.VertexCount += count;
        }

        OGLRender.Mode = glmode;
        OGLRender.glide3xstride = stride;
        memcpy(OGLRender.glide3xVertices+OGLRender.VertexCount*stride, pointer, stride*Count);
        OGLRender.VertexCount += Count;

        if(continuing)
        {
            LOGD(DRAW|GLIDE3X, "continue mode: %x\n", mode);
            RenderDrawPrimitives();
        }
    }
    else
#endif
    {
        #if 0
        //#define DRAW DEFAULT
        LOGD(DRAW|GLIDE3X, "count=%d ptr=%x mode=%x glmode=%x\n", Count, pointer, mode, glmode);
        const float* f = (const float*)pointer;
        for(int i = 0; i < Count; ++i)
        {
            LOGD(DRAW|GLIDE3X, "v[%d/%d]=%f %f ", i+1, Count, f[0], f[1]);
            if(OGLRender.VLInfo.Z.enabled)
                LOGD(DRAW|GLIDE3X, "z=%f ", f[OGLRender.VLInfo.Z.offset/4]);
            if(OGLRender.VLInfo.W.enabled)
                LOGD(DRAW|GLIDE3X, "w=%f ", f[OGLRender.VLInfo.W.offset/4]);
            if(OGLRender.VLInfo.Q.enabled)
                LOGD(DRAW|GLIDE3X, "q=%f ", f[OGLRender.VLInfo.Q.offset/4]);
            if(OGLRender.VLInfo.PARGB.enabled)
                LOGD(DRAW|GLIDE3X, "pargb=%x ", f[OGLRender.VLInfo.PARGB.offset/4]);
            if(OGLRender.VLInfo.ST0.enabled)
                LOGD(DRAW|GLIDE3X, "st0=%f %f ", f[OGLRender.VLInfo.ST0.offset/4], f[OGLRender.VLInfo.ST0.offset/4 + 1]);
            if(OGLRender.VLInfo.Q0.enabled)
                LOGD(DRAW|GLIDE3X, "q0=%f ", f[OGLRender.VLInfo.Q0.offset/4]);
            f += stride/4;
            LOGD(DRAW|GLIDE3X, "\n");
        }
        #endif

        OGLRender.Mode = glmode;
        OGLRender.glide3xDrawVertices = (const FxU8*)pointer;
        OGLRender.VertexCount = Count;
        OGLRender.glide3xstride = stride;
        RenderDrawPrimitives();
        OGLRender.glide3xDrawVertices = OGLRender.glide3xVertices;
    }

    if(glmode == GL_TRIANGLE_STRIP)
    {
        int offset = max( (int)(Count-2), 0);
        int count = CLAMP( offset, 1, 2);
        memcpy(OGLRender.Last.DBuff, (char*)pointer + stride * offset, count*stride); //last 2 vertices
    }
    else if(glmode == GL_TRIANGLE_FAN)
    {
        if(mode == GR_TRIANGLE_FAN_CONTINUE)
            memcpy(OGLRender.Last.DBuff+stride, (char*)pointer+(Count-1)*stride, stride); //last vertex
        else
        {
            memcpy(OGLRender.Last.DBuff, pointer, stride); //vertex 0
            if(Count > 1)
                memcpy(OGLRender.Last.DBuff+stride, (char*)pointer+(Count-1)*stride, stride); //last vertex
        }
    }
    OGLRender.Last.Count = Count;
    OGLRender.Last.Mode = glmode;
}
#endif