//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                    Drawing Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include "OpenGlide.h"
#include "GLRender.h"

#include "GLExtensions.h"
#include "OGLShaders.h"
#include "PGTexture.h"

//*************************************************
//* Draws a Triangle on the screen
//*************************************************
#ifndef GLIDE3

static inline void _DrawTriangle(const GrVertex *a, const GrVertex *b, const GrVertex *c, bool unsnap)
{
    if(GLExt.ShaderEnabled)
    {
        #if RENDER_SHADER_BUFFER
        RenderAddPrimitives(GL_TRIANGLES, a, 1, unsnap );
        RenderAddPrimitives(GL_TRIANGLES, b, 1, unsnap );
        RenderAddPrimitives(GL_TRIANGLES, c, 1, unsnap );
        #else
        GrVertex tri[3]; tri[0] = *a; tri[1] = *b; tri[2] = *c;
        RenderAddPrimitives(GL_TRIANGLES, tri, 3, unsnap);
        #endif
    }
    else
    {
        //this is dirty but works, just cannot simply count the triangles
        RenderAddPrimitives(GL_TRIANGLES, a, 1, unsnap );
        RenderAddPrimitives(GL_TRIANGLES, b, 1, unsnap );
        RenderAddPrimitives(GL_TRIANGLES, c, 1, unsnap );
    }

    //RenderAddTriangle(a, b, c, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

static inline void _DrawLine(const GrVertex* a, const GrVertex* b)
{
    if(GLExt.ShaderEnabled)
    {
        #if RENDER_SHADER_BUFFER
        RenderAddPrimitives(GL_LINES, a, 1, true );
        RenderAddPrimitives(GL_LINES, b, 1, true );
        #else
        GrVertex ln[2]; ln[0] = *a; ln[1] = *b;
        RenderAddPrimitives(GL_LINES, ln, 2, true);
        #endif
    }
    else
    {
        RenderAddPrimitives(GL_LINES, a, 1, true );
        RenderAddPrimitives(GL_LINES, b, 1, true );
    }
}

static inline void _DrawPoint(const GrVertex* a)
{
    RenderAddPrimitives(GL_POINTS, a, 1, true );
}

FX_ENTRY void FX_CALL
grDrawTriangle( const GrVertex *a, const GrVertex *b, const GrVertex *c )
{
    LOGD(CRITICAL, "grDrawTriangle( ---, ---, --- )\n" );
    _DrawTriangle(a, b, c, true);
}


//*************************************************
//* Draws a Triangle on the screen
//*************************************************
FX_ENTRY void FX_CALL
grDrawPlanarPolygonVertexList( int nVertices, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grDrawPlanarPolygonVertexList( %d, --- )\n", nVertices );

    RenderAddPrimitives(GL_TRIANGLE_FAN, vlist, nVertices, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

//*************************************************
//* Draws a Line on the screen
//*************************************************
FX_ENTRY void FX_CALL
grDrawLine( const GrVertex *a, const GrVertex *b )
{
    LOGD(CRITICAL, "grDrawLine( ---, --- )\n");

    _DrawLine(a, b);
}

//*************************************************
//* Draws a Point on the screen
//*************************************************
FX_ENTRY void FX_CALL
grDrawPoint( const GrVertex *a )
{
    LOGD(CRITICAL, "grDrawPoint( --- )\n" );

    _DrawPoint(a);
}

//*************************************************
//* Draw a convex non-planar polygon
//*************************************************
FX_ENTRY void FX_CALL
grDrawPolygon( int nverts, const int ilist[], const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grDrawPolygon( %d, ---, --- )\n" );

    RenderDrawIndexedPrimitives(GL_TRIANGLE_FAN, vlist, nverts, (const FxU32*)ilist, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        glFlush( );
    }
}

//*************************************************
//* Draw a convex planar polygon
//*************************************************
FX_ENTRY void FX_CALL
grDrawPlanarPolygon( int nverts, const int ilist[], const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grDrawPlanarPolygon( %d, ---, --- )\n", nverts );

    RenderDrawIndexedPrimitives(GL_TRIANGLE_FAN, vlist, nverts, (const FxU32*)ilist, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        glFlush( );
    }
}

//*************************************************
//* Draw a convex non-planar polygon
//*************************************************
FX_ENTRY void FX_CALL
grDrawPolygonVertexList( int nVertices, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grDrawPolygonVertexList( %d, --- )\n", nVertices );

    RenderAddPrimitives(GL_TRIANGLE_FAN, vlist, nVertices, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
guAADrawTriangleWithClip( const GrVertex *a, const GrVertex *b, 
                          const GrVertex *c )
{
    LOGD(CRITICAL, "guAADrawTriangleWithClip( ---, ---, --- )\n");

    _DrawTriangle(a, b, c, false);

}

FX_ENTRY void FX_CALL
guDrawTriangleWithClip( const GrVertex *a,
                        const GrVertex *b,
                        const GrVertex *c )
{
    LOGD(CRITICAL, "guDrawTriangleWithClip( ---, ---, --- )\n");

    _DrawTriangle(a, b, c, false);
}

FX_ENTRY void FX_CALL
guDrawPolygonVertexListWithClip( int nverts, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "guDrawPolygonVertexListWithClip( %d, --- )\n", nverts );

    RenderAddPrimitives(GL_TRIANGLE_FAN, vlist, nverts, false);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
grAADrawLine( const GrVertex *a, const GrVertex *b )
{
    LOGD(CRITICAL, "grAADrawLine( ---, --- )\n" );

    _DrawLine(a, b);
}

FX_ENTRY void FX_CALL
grAADrawPoint(const GrVertex *a )
{
    LOGD(CRITICAL, "grAADrawPoint( --- )\n");

    _DrawPoint(a);
}

FX_ENTRY void FX_CALL
grAADrawPolygon( const int nverts, const int ilist[], const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grAADrawPolygon( %d, ---, --- )\n", nverts );

    RenderDrawIndexedPrimitives(GL_TRIANGLE_FAN, vlist, nverts, (const FxU32*)ilist, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
grAADrawPolygonVertexList( const int nverts, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grAADrawPolygonVertexList( %d, --- )\n", nverts );

    RenderAddPrimitives(GL_TRIANGLE_FAN, vlist, nverts, true);

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
grAADrawTriangle( const GrVertex *a, const GrVertex *b, const GrVertex *c,
                  FxBool ab_antialias, FxBool bc_antialias, FxBool ca_antialias )
{
    LOGD(CRITICAL, "grAADrawTriangle( ---, ---, ---, %d, %d, %d )\n",
        ab_antialias, bc_antialias, ca_antialias );

    _DrawTriangle(a, b, c, true);
}

#else //GLIDE3

FX_ENTRY void FX_CALL
grGlideGetVertexLayout( void *layout )
{
    LOGD(GLIDE3X, "grGlideGetVertexLayout()\n");
    if(!layout) return;
    memcpy(layout, &Glide.v3.VLayout, sizeof(Glide.v3.VLayout));
}

FX_ENTRY void FX_CALL
grGlideSetVertexLayout( const void *layout )
{
    if(!layout) return;
    
    //RenderDrawPrimitives( );
    LOGD(GLIDE3X, "grGlideSetVertexLayout()\n");

    memcpy(&Glide.v3.VLayout, layout, sizeof(Glide.v3.VLayout));
    Glide.v3.VLayoutDirty = FXTRUE;
}

FX_ENTRY void FX_CALL
grVertexLayout(FxU32 param, FxI32 offset, FxU32 mode)
{
    if(param == 0 || param >= ARRAYSIZE(Glide.v3.VLayout))
    {
        LOGE(DEFAULT|GLIDE3X|DRAW, "grVertexLayout: invalid parameters. param=%d offset=%d mode=%d\n", param, offset, mode);
        return;
    }

    LOGD(GLIDE3X, "grVertexLayout(%d %d %d)\n", param, offset, mode);
    //RenderDrawPrimitives( ); //called in UpdateVertexLayout
    Glide.v3.VLayoutDirty = Glide.v3.VLayoutDirty || Glide.v3.VLayout[param].offset != offset || Glide.v3.VLayout[param].enabled != mode;

    Glide.v3.VLayout[param].offset = offset;
    Glide.v3.VLayout[param].enabled = mode;
}

FX_ENTRY void FX_CALL 
grDrawVertexArray(FxU32 mode, FxU32 Count, const void *pointers[])
{
    //LOGD(DRAW|GLIDE3X, "grDrawVertexArray %d %d %x\n", mode, Count, pointers);
    if(GLExt.ShaderEnabled)
    {
        #if RENDER_SHADER_BUFFER
        if(mode == GR_TRIANGLES || mode == GR_LINES || mode == GR_POINTS)
        {
            for(FxU32 i = 0; i < Count; ++i)
                RenderDrawArray(mode, 1, pointers[i], 0);

            if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
            {
                RenderDrawPrimitives( );
                glFlush( );
            }
        }
        else
        {
            RenderDrawPrimitives();
            RenderUpdateLayout();
            assert(OGLRender.VertexCount == 0);
            FxU32 stride = OGLRender.VLInfo.Stride;
            memset(OGLRender.glide3xVertices, 0, stride*Count);
            for(FxU32 i = 0; i < Count; ++i)
                memcpy(OGLRender.glide3xVertices + i*stride, pointers[i], stride);
            RenderDrawArray(mode, Count, OGLRender.glide3xVertices, stride);
            //RenderDrawPrimitives();

            if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
                glFlush( );
        }
        #else
        RenderUpdateLayout();
        FxU32 stride = OGLRender.VLInfo.Stride;
        FxU8* buf = new FxU8 [Count*stride]; //TODO: buffering
        for(FxU32 i = 0; i < Count; ++i)
            memcpy(buf + i*stride, pointers[i], stride);
        RenderDrawArray(mode, Count, buf, stride);
        delete[] buf;
        #endif
    }
    else
    {
        for(FxU32 i = 0; i < Count; ++i)
            RenderDrawArray(mode, 1, pointers[i], 0);

        if(!(mode == GR_TRIANGLES || mode == GR_LINES || mode == GR_POINTS))
            RenderDrawPrimitives( );

        if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
        {
            RenderDrawPrimitives( );
            glFlush( );
        }
    }
}

FX_ENTRY void FX_CALL 
grDrawVertexArrayContiguous(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride)
{
    //LOGD(DRAW|GLIDE3X, "grDrawVertexArrayContiguous %d %d %x %d\n", mode, Count, pointer, stride);

    RenderDrawArray(mode, Count, pointer, stride);
    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
    //LOGD(DRAW|GLIDE3X, "grDrawVertexArrayContiguous end\n");
}

FX_ENTRY void FX_CALL
grDrawPoint( const void *pt )
{
	const void* ptr[] = {pt};
    grDrawVertexArray(GR_POINTS, 1, ptr);
}

FX_ENTRY void FX_CALL
grDrawLine( const void *v1, const void *v2 )
{
    const void* ptrs[] = {v1, v2};
    grDrawVertexArray(GR_LINES, 2, ptrs);
}

FX_ENTRY void FX_CALL
grDrawTriangle( const void *a, const void *b, const void *c )
{
    const void* ptrs[] = {a, b, c};
    grDrawVertexArray(GR_TRIANGLES, 3, ptrs);
}


FX_ENTRY void FX_CALL
grAADrawTriangle( const void *a, const void *b, const void *c,
                 FxBool /*ab_antialias*/, FxBool /*bc_antialias*/, FxBool /*ca_antialias*/ )
{
    grDrawTriangle(a, b, c);
}

#endif //GLIDE3