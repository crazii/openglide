//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                      Fog Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include <math.h>
#include <string.h>

#include "OpenGlide.h"
#include "GLRender.h"
#include "OGLTables.h"
#include "GLExtensions.h"
#include "OGLShaders.h"

//*************************************************
//* download a fog table
//* Fog is applied after color combining and before alpha blending.
//*************************************************
FX_ENTRY void FX_CALL
grFogTable( const GrFog_t *ft )
{
    LOGD(FOG|DONE, "grFogTable( --- )\n" );
    if(LOG_ENABLED(FOG, 'D'))
    {
        for(int j = 0; j < GR_FOG_TABLE_SIZE; ++j)
            LOGD(FOG, "%d ", ft[j]);
        LOGD(FOG, "\n");
    }
  
    if ( GLExt._GL_EXT_fog_coord || GLExt.ShaderSupported)
    {
        memcpy( Glide.FogTable, (GrFog_t *)ft, GR_FOG_TABLE_SIZE * sizeof( FxU8 ) );
        Glide.FogTable[ GR_FOG_TABLE_SIZE ] = 255;

        if(!GLExt.ShaderSupported)
        {
            for ( int i = 0; i < GR_FOG_TABLE_SIZE; i++ )
            {
                for ( unsigned int j = intStartEnd[ i ]; j < intStartEnd[ i + 1 ]; j++ )
                {
                    OpenGL.FogTable[ j ] = ((FxU8)( Glide.FogTable[ i ] + 
                        ( Glide.FogTable[ i + 1 ] - Glide.FogTable[ i ] ) * ( j - intStartEnd[ i ] ) / 
                        intEndMinusStart[ i ] )) * D1OVER255;
                }
            }
        }
    }

    OGLShaders_UpdateUniform(SU_FOGTABLE);
}

//*************************************************
FX_ENTRY void FX_CALL
grFogColorValue( GrColor_t fogcolor )
{
    if(Glide.State.FogColorValue == fogcolor)
        return;

    RenderDrawPrimitives( );

    LOGD(FOG|PARTDONE, "grFogColorValue( %x )\n", fogcolor );

    Glide.State.FogColorValue = fogcolor;

    ConvertColorF( fogcolor, 
                   OpenGL.FogColor[ 0 ], 
                   OpenGL.FogColor[ 1 ], 
                   OpenGL.FogColor[ 2 ], 
                   OpenGL.FogColor[ 3 ] );
    if(!GLExt.ShaderSupported)
        glFogfv( GL_FOG_COLOR, &OpenGL.FogColor[0] );
 
    OGLShaders_UpdateUniform(SU_FOGCOLOR);
}

//*************************************************
FX_ENTRY void FX_CALL
grFogMode( GrFogMode_t mode )
{
    LOGD(FOG|PARTDONE, "grFogMode( %d )\n", mode );

    static GLfloat      ZeroColor[ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

    GrFogMode_t modeSource, 
                modeAdd;
#ifdef GLIDE3
	modeSource = mode & ( GR_FOG_WITH_TABLE_ON_Q | GR_FOG_WITH_ITERATED_ALPHA_EXT | GR_FOG_WITH_TABLE_ON_FOGCOORD_EXT);
#else
    modeSource = mode & ( GR_FOG_WITH_TABLE | GR_FOG_WITH_ITERATED_ALPHA | GR_FOG_WITH_ITERATED_Z);
#endif
    modeAdd = mode & ( GR_FOG_MULT2 | GR_FOG_ADD2 );

    OpenGL.Fog = (GLExt._GL_EXT_fog_coord || GLExt.ShaderSupported) ? modeSource : GR_FOG_DISABLE;
    
    if(!OpenGL.Fog.changed())
       return;

    RenderDrawPrimitives( );

    Glide.State.FogMode = modeSource; //needed by OGLShaders_UpdateUniform

    if(!GLExt.ShaderSupported)
    {
        if (OpenGL.Fog)
        {
            glEnable( GL_FOG );
            LOGD(FOG, "Fog enabled, mode=%x\n", modeSource);
        }
        else
        {
            glDisable( GL_FOG );
            LOGD(FOG, "Fog disabled\n");
        }
        
        switch ( modeAdd )
        {
        case GR_FOG_MULT2:
        case GR_FOG_ADD2:
            glFogfv( GL_FOG_COLOR, &ZeroColor[ 0 ] );
            break;

        default:
            glFogfv( GL_FOG_COLOR, &OpenGL.FogColor[ 0 ] );
            break;
        }        
    }
    else
        OGLShaders_UpdateUniform(SU_FOG);
}

//*************************************************
FX_ENTRY void FX_CALL
guFogGenerateExp( GrFog_t *fogtable, float density )
{
    LOGD(FOG|PARTDONE, "guFogGenerateExp( ---, %-4.6f )\n", density );
    
    float f;
    float scale;
    float dp;
    
    dp = density * tableIndexToW[GR_FOG_TABLE_SIZE - 1];
    scale = 255.0F / ( 1.0F - (float) exp( -dp ) );
    
    for ( int i = 0; i < GR_FOG_TABLE_SIZE; i++ )
    {
        dp = density * tableIndexToW[i];
        f = ( 1.0F - (float) exp( -dp ) ) * scale;
        f = CLAMP(f, 0.0f, 255.0f);
        fogtable[ i ] = (GrFog_t) f;
        LOGD(FOG, "Exp Fog table [%d]: %d\n", i, fogtable[i]);
    }
}

//*************************************************
FX_ENTRY void FX_CALL
guFogGenerateExp2( GrFog_t *fogtable, float density )
{
    LOGD(FOG|PARTDONE, "guFogGenerateExp2( ---, %-4.2f )\n", density );

    float Temp;

    for ( int i = 0; i < GR_FOG_TABLE_SIZE; i++ )
    {
        Temp = ( 1.0f - (float) exp( ( -density)  * tableIndexToW[i] ) * 
               (float)exp( (-density)  * tableIndexToW[i] ) )  * 255.0f;
        fogtable[ i ] = (FxU8) Temp;
    }
}

//*************************************************
FX_ENTRY void FX_CALL
guFogGenerateLinear( GrFog_t *fogtable,
                     float nearZ, float farZ )
{
    LOGD(FOG|PARTDONE, "guFogGenerateLinear( ---, %-4.2f, %-4.2f )\n", nearZ, farZ );

    int Start, 
        End, 
        i;

    for( Start = 0; Start < GR_FOG_TABLE_SIZE; Start++ )
    {
        if ( guFogTableIndexToW( Start ) >= nearZ )
        {
            break;
        }
    }
    for( End = 0; End < GR_FOG_TABLE_SIZE; End++ )
    {
        if ( guFogTableIndexToW( End ) >= farZ )
        {
            break;
        }
    }

    ZeroMemory( fogtable, GR_FOG_TABLE_SIZE );
    for( i = Start; i <= End; i++ )
    {
        fogtable[ i ] = (FxU8)((float)( End - Start ) / 255.0f * (float)( i - Start ));
    }

    for( i = End; i < GR_FOG_TABLE_SIZE; i++ )
    {
        fogtable[ i ] = 255;
    }
}

//*************************************************
//* convert a fog table index to a floating point eye-space w value
//*************************************************
FX_ENTRY float FX_CALL
guFogTableIndexToW( int i )
{
    LOGD(FOG|DONE, "guFogTableIndexToW( %d )\n", i );

    if ( ( i < 0 ) ||
         ( i >= GR_FOG_TABLE_SIZE ) )
    {
        LOGD(CRITICAL, "Error on guFogTableIndexToW( %d )\n", i );
    }
    return tableIndexToW[ i ];
}

