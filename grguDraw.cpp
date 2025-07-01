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


//*************************************************
//* Draws a Triangle on the screen
//*************************************************
#ifndef GLIDE3

FX_ENTRY void FX_CALL
grDrawTriangle( const GrVertex *a, const GrVertex *b, const GrVertex *c )
{
    //LOGD(CRITICAL, "grDrawTriangle( ---, ---, --- )\n" );

    RenderAddTriangle( a, b, c, true );

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}


//*************************************************
//* Draws a Triangle on the screen
//*************************************************
FX_ENTRY void FX_CALL
grDrawPlanarPolygonVertexList( int nVertices, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grDrawPlanarPolygonVertexList( %d, --- )\n", nVertices );

    for ( int i = 2; i < nVertices; i++ )
    {
        RenderAddTriangle( &vlist[ 0 ], &vlist[ i - 1 ], &vlist[ i ], true );
    }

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
    
   /*
    * RenderAddLine actually renders the line, so
    * we must render the queued triangles first to
    * avoid out-of-order rendering.
    */
    RenderAddLine( a, b, true );
}

//*************************************************
//* Draws a Point on the screen
//*************************************************
FX_ENTRY void FX_CALL
grDrawPoint( const GrVertex *a )
{
    LOGD(CRITICAL, "grDrawPoint( --- )\n" );

    RenderAddPoint( a, true );
}

//*************************************************
//* Draw a convex non-planar polygon
//*************************************************
FX_ENTRY void FX_CALL
grDrawPolygon( int nverts, const int ilist[], const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grDrawPolygon( %d, ---, --- )\n" );

    for ( int i = 2; i < nverts; i++ )
    {
        RenderAddTriangle( &vlist[ ilist[ 0 ] ], 
                           &vlist[ ilist[ i - 1 ] ], 
                           &vlist[ ilist[ i ] ],
                           true );
    }

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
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

    for ( int i = 2; i < nverts; i++ )
    {
        RenderAddTriangle( &vlist[ ilist[ 0 ] ], 
                           &vlist[ ilist[ i - 1 ] ],
                           &vlist[ ilist[ i ] ],
                           true );
    }

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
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

    for ( int i = 2; i < nVertices; i++ )
    {
        RenderAddTriangle( &vlist[ 0 ],
                           &vlist[ i - 1 ],
                           &vlist[ i ],
                           true );
    }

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

    RenderAddTriangle( a, b, c, false );

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
guDrawTriangleWithClip( const GrVertex *a,
                        const GrVertex *b,
                        const GrVertex *c )
{
    LOGD(CRITICAL, "guDrawTriangleWithClip( ---, ---, --- )\n");

    RenderAddTriangle( a, b, c, false );

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
guDrawPolygonVertexListWithClip( int nverts, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "guDrawPolygonVertexListWithClip( %d, --- )\n", nverts );

    for ( int i = 2; i < nverts; i++ )
    {
        RenderAddTriangle( &vlist[ 0 ], 
                           &vlist[ i - 1 ],
                           &vlist[ i ],
                           false );
    }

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

    RenderAddLine( a, b, true );
}

FX_ENTRY void FX_CALL
grAADrawPoint(const GrVertex *a )
{
    LOGD(CRITICAL, "grAADrawPoint( --- )\n");

    RenderAddPoint( a, true );
}

FX_ENTRY void FX_CALL
grAADrawPolygon( const int nverts, const int ilist[], const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grAADrawPolygon( %d, ---, --- )\n", nverts );

    for ( int i = 2; i < nverts; i++ )
    {
        RenderAddTriangle( &vlist[ ilist[ 0 ] ],
                           &vlist[ ilist[ i - 1 ] ],
                           &vlist[ ilist[ i ] ],
                           true );
    }

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

FX_ENTRY void FX_CALL
grAADrawPolygonVertexList( const int nverts, const GrVertex vlist[] )
{
    LOGD(CRITICAL, "grAADrawPolygonVertexList( %d, --- )\n", nverts );

    for ( int i = 2; i < nverts; i++ )
    {
        RenderAddTriangle( &vlist[ 0 ],
                           &vlist[ i - 1 ],
                           &vlist[ i ],
                           true );
    }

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

    RenderAddTriangle( a, b, c, true );

    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
}

#else //GLIDE3

FX_ENTRY void FX_CALL
grGlideGetVertexLayout( void *layout )
{
    if(!layout) return;
    memcpy(layout, &Glide.v3.VLayout, sizeof(Glide.v3.VLayout));
}

FX_ENTRY void FX_CALL
grGlideSetVertexLayout( const void *layout )
{
    if(!layout) return;
    
    RenderDrawPrimitives( );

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

    RenderDrawPrimitives( );

    Glide.v3.VLayout[param].offset = offset;
    Glide.v3.VLayout[param].enabled = (mode == GR_PARAM_ENABLE);
    Glide.v3.VLayoutDirty = FXTRUE;
}

FX_ENTRY void FX_CALL 
grDrawVertexArray(FxU32 mode, FxU32 Count, const void *pointers[])
{
    //LOGD(DRAW|GLIDE3X, "grDrawVertexArray %d %d %x\n", mode, Count, pointers);
    for(FxU32 i = 0; i < Count; ++i)
        RenderAddArrayVertex(mode, 1, pointers[i]);
    RenderDrawArrayVertices();
}

FX_ENTRY void FX_CALL 
grDrawVertexArrayContiguous(FxU32 mode, FxU32 Count, const void *pointer, FxU32 stride)
{
    RenderDrawArray(mode, Count, pointer, stride);
    if ( Glide.State.RenderBuffer == GR_BUFFER_FRONTBUFFER )
    {
        RenderDrawPrimitives( );
        glFlush( );
    }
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