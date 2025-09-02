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

#ifndef __CFG_H__
#define __CFG_H__

bool CFG_Init(const char* fn, const char* infoheader);

//fail if entry already exists
bool CFG_AddInt(const char* name, const char* desc, int def);
bool CFG_AddString(const char*name, const char* desc, const char* def);

//get the config entry value, if not exist, creatd with one with value 'def'
int CFG_GetInt(const char* name, int def = 0);
const char* CFG_GetString(const char*name, const char* def = "");

//fail if entry doesn't exist
bool CFG_SetInt(const char* name, int val);
bool CFG_SetString(const char* name, const char* val);

//for iteration purpose
int CFG_GetCount();
bool CFG_GetEntry(int index, const char** name, const char** val);

const char* CFG_GetFullPath();

bool CFG_Save();

bool CFG_Close();

#endif