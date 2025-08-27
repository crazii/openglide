//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*               Linear Frame Buffer Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*              this file was added by crazii
//**************************************************************

//        name,                           required,           tunable. No=not tunable, On=tunable(through config), Off=tunable but disabled by default.
GLEXT_REF(GL_EXT_packed_pixels,           OGL_EXT_REQUIRED,   No,   "")
GLEXT_REF(GL_EXT_abgr,                    OGL_EXT_REQUIRED,   No,   "")
GLEXT_REF(GL_EXT_bgra,                    OGL_EXT_REQUIRED,   No,   "")
GLEXT_REF(GL_EXT_secondary_color,         OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_multitexture,            OGL_EXT_DESIRED,    No,   "Enable/disable multi-texture (multiple TMUs).")
GLEXT_REF(GL_EXT_fog_coord,               OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_texture_env_add,         OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_texture_env_combine,     OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_texture_lod_bias,        OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_SGIS_generate_mipmap,        OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_paletted_texture,        OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_blend_func_separate,     OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(WGL_EXT_swap_control,           OGL_EXT_DESIRED,    No,   "Enable/disable VSync.")
GLEXT_REF(GL_ARB_debug_output,            OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_SGIS_texture_lod,            OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_texture_non_power_of_two,OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_texture_compression,     OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_texture_compression_s3tc,OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_shader_objects,          OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_vertex_shader,           OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_fragment_shader,         OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_texture_swizzle,         OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_framebuffer_object,      OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_packed_depth_stencil,    OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_depth_texture,           OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_sampler_objects,         OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_multisample,             OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_framebuffer_multisample, OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_EXT_framebuffer_blit,        OGL_EXT_DESIRED,    No,   "")
GLEXT_REF(GL_ARB_imaging,                 OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_ARB_texture_env_add,         OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_ARB_transpose_matrix,        OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_compiled_vertex_array,   OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_draw_range_elements,     OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_multi_draw_arrays,       OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_point_parameters,        OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_rescale_normal,          OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_separate_specular_color, OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_stencil_wrap,            OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_texture_edge_clamp,      OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_texture_object,          OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_EXT_vertex_weighting,        OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_IBM_texture_mirrored_repeat, OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_KTX_buffer_region,           OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_NV_blend_square,             OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_NV_evaluators,               OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_NV_fog_distance,             OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_NV_packed_depth_stencil,     OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_NV_texgen_reflection,        OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_NV_texture_env_combine4,     OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_SGIS_multitexture,           OGL_EXT_UNUSED,     No,   "")
GLEXT_REF(GL_WIN_swap_hint,               OGL_EXT_UNUSED,     No,   "")
