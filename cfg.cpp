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

#include "OpenGlide.h"
#include "platform/error.h"
#include "wrapper_config.h"
#undef min
#undef max
#include <string>
#include <set>
#include <sys/stat.h>

using namespace std;

enum opt_type
{
    ot_undef,
    ot_num,
    ot_str,
};

struct cfg_opt
{
    string name;
    mutable string desc;
    mutable string sval;
    mutable int ival;
    mutable int type;
    bool operator<(const cfg_opt& rhs) const
    {
        return name < rhs.name;
    }

    mutable ConfigMeta metadata;
};

typedef set<cfg_opt> ConfigSet;
typedef ConfigSet::iterator ConfigIter;

static ConfigSet configs;
static string filename;
static string header;

//to_string is not used for legacy (vc6) reason
static const char* from_int(int v)
{
    static char buff[16];
    //itoa(v, buff, 10);
    snprintf(buff, sizeof(buff-1), "%d", v);
    return buff;
}

static int to_int(const char* s)
{
    if(!s)
        return 0;
    int v = 0;
    sscanf(s, "%d", &v);
    return v;
}

bool CFG_Init(const char* fn, const char* infoheader)
{
    //DO NOT use log function here, it's not ready. log needs read log configs so configs init before log.

    char buff[2048];

    do
    {
        if(GetLocalPath(buff, sizeof(buff))) //try to load cfg in current dll/so location first (NFS3)
        {
            char fullpath[2048];

            //dirty and not optimized
            strcpy(fullpath,buff);
            strcat(fullpath, PATH_SEPARATOR_S);
            strcat(fullpath, fn);
            
            struct stat st;
            if( stat(fullpath, &st) == 0 && ((st.st_mode & S_IFMT) == S_IFREG))
                break;
        }

        #ifdef __WIN32__
        const char* userprofile = getenv("USERPROFILE");
        //defulat location
        snprintf( buff, sizeof(buff)-1, "%s\\AppData\\Local" /*\\" OG_LIBNAME*/, userprofile); //change: don't use subfolder
        //4.x
        DWORD attrib = GetFileAttributes(buff);
        if( attrib == INVALID_FILE_ATTRIBUTES || !(attrib&FILE_ATTRIBUTE_DIRECTORY))
        {
            snprintf( buff, sizeof(buff)-1, "C:\\Windows" /*\\" OG_LIBNAME*/);
            DWORD attrib = GetFileAttributes(buff);
            if(attrib == INVALID_FILE_ATTRIBUTES || !(attrib&FILE_ATTRIBUTE_DIRECTORY))
            {
                LOGE(INIT, "cannot determine user profile path.\n");
                ReportError("cannot determine user profile path.\n");
                exit(1);
            }
        }
        #else
        snprintf( buff, sizeof(buff)-1, "/home/%s/.config" /*"/" OG_LIBNAME*/, getenv("$HOME")); //change: don't use subfolder
        //mkdir(buff, S_IRWXU);
        #endif
    }while(0);

    int len = strlen(buff);
    buff[len++] = PATH_SEPARATOR;

    assert(len + sizeof(OG_CFGFILE) + 1 < sizeof(buff));
    strncpy(buff+len, fn, sizeof(buff)-len-1);

    filename = buff;
    if(infoheader)
        header = infoheader;
    
    FILE* file = fopen(buff, "r");
    if(!file)
        return false;

    while(!feof(file))
    {
        memset(buff, 0, sizeof(buff));
        fgets(buff, sizeof(buff), file);
        char* line = buff;
        while(*line == ' ' || *line == '\t') ++line;

        cfg_opt opt;
        if(line[0] == ';')
        {
            opt.desc.reserve(1024);
            opt.desc = line+1;
            do {
                fgets(buff, sizeof(buff), file);
                line = buff;
                while(*line == ' ' || *line == '\t') ++line;
                if(line[0] == ';')
                    opt.desc += line+1;
            } while(line[0] == ';');
            if(opt.desc[opt.desc.size()-1] == '\n') opt.desc.resize(opt.desc.size()-1);
        }
        else if(line[0] == '[')
            continue;
        char* delim = strchr(line, '=');
        if(!delim || delim == line)
            continue;

        *delim = '\0';
        int len = strlen(delim+1);
        if(delim[len] == '\n') delim[len]='\0';//full line

        opt.name = line;
        opt.type = ot_undef;
        opt.sval = delim+1;
        opt.ival = to_int(delim+1);
        configs.insert(opt);
    }
    fclose(file);
    return true;
}

bool CFG_AddInt(const char* name, const char* desc, int def)
{
    cfg_opt opt;
    opt.name = name;
    pair<ConfigIter,bool> ret = configs.insert(opt);
    const cfg_opt& entry = *ret.first;

    if(ret.second)
    {
        entry.desc = desc;
        entry.sval = from_int(def);
        entry.ival = def;
        entry.type = ot_num;
    }
    else if(entry.type == ot_undef)
    {
        entry.type = ot_num;
        entry.desc = desc;
    }
    return ret.second;
}

bool CFG_AddString(const char*name, const char* desc, const char* def)
{
    cfg_opt opt;
    opt.name = name;
    pair<ConfigIter,bool> ret = configs.insert(opt);
    const cfg_opt& entry = *ret.first;
    
    if(ret.second)
    {
        entry.desc = desc;
        entry.sval = def;
        entry.ival = to_int(def);
        entry.type = ot_str;
    }
    else if(entry.type == ot_undef)
    {
        entry.type = ot_str;
        entry.desc = desc;
    }
    return ret.second;
}

int CFG_GetInt(const char* name, int def)
{
    cfg_opt opt;
    opt.name = name;
    pair<ConfigIter,bool> ret = configs.insert(opt);
    const cfg_opt& entry = *ret.first;
    if(ret.second)
    {
        entry.sval = from_int(def);
        entry.ival = def;
        entry.type = ot_num;
    }
    // else if(entry.type == ot_undef) //may cause desc lost if added later
    //     entry.type = ot_num;
    return entry.ival;
}

const char* CFG_GetString(const char* name, const char* def)
{
    cfg_opt opt;
    opt.name = name;
    pair<ConfigIter,bool> ret = configs.insert(opt);
    const cfg_opt& entry = *ret.first;
    if(ret.second)
    {
        entry.sval = def;
        entry.ival = to_int(def);
        entry.type = ot_str;
    }
    // else if(entry.type == ot_undef)
    //     entry.type = ot_str;
    return entry.sval.c_str();
}

bool CFG_SetInt(const char* name, int val)
{
    cfg_opt dummy;
    dummy.name = name;
    ConfigIter i = configs.find(dummy);
    if(i == configs.end() || (i->type != ot_undef && i->type != ot_num))
        return false;
    i->ival = val;
    i->sval = from_int(val);
    return true;
}

bool CFG_SetString(const char* name, const char* val)
{
    cfg_opt dummy;
    dummy.name = name;
    ConfigIter i = configs.find(dummy);
    if(i == configs.end() || (i->type != ot_undef && i->type != ot_str))
        return false;
    i->ival = to_int(val);
    i->sval = val;
    return true;
}

int CFG_GetCount()
{
    return (int)configs.size();
}

bool CFG_GetEntry(int index, const char** name, const char** val)
{
    if(index > configs.size())
        return false;

    ConfigIter i = configs.begin();
    int n = 0;
    while(n < index && i != configs.end()) {++n; ++i;}
    *name = i->name.c_str();
    *val = i->sval.c_str();
    return true;
}

const char* CFG_GetFullPath()
{
    return filename.c_str();
}

bool CFG_Save()
{
    FILE* file = fopen(filename.c_str(), "w");
    if(!file)
    {
        LOGE(INIT, "Cannot save config file: %s\n", filename.c_str());
        return false;
    }

    fprintf(file, "%s%s", header.c_str(), header[header.size()-1] == '\n' ? "" : "\n");

    for(ConfigIter i = configs.begin(); i != configs.end(); ++i)
    {
        string& desc = i->desc;
        int crlf, start = 0;
        while ((crlf=desc.find_first_of('\n', start)) != string::npos)
        {
            desc[crlf] = '\0';
            fprintf(file, ";%s\n", &desc[start]);
            desc[crlf] = '\n';
            start = crlf+1;
        }
        fprintf(file, ";%s\n", &desc[start]);
        fprintf(file, "%s=%s\n\n", i->name.c_str(), i->sval.c_str());
    }
    fclose(file);
    return true;
}

bool CFG_Close()
{
    return CFG_Save();
}

//**************************************************************
//wrapper_config.h
//**************************************************************

bool CFG_SetMetadata(const char* name, const char* display_name, int count, int boolean, const ConfigMeta::ConfigValue* options)
{
    cfg_opt dummy;
    dummy.name = name;
    ConfigIter it = configs.find(dummy);
    if(it == configs.end())
        return false;

    //store raw pointers instead of string objects
    //this is safe if: 1.string literals are passed as paramters, and 2. the library doesn't unload when the string literal is used.
    it->metadata.name = it->name.c_str();
    it->metadata.display_name = display_name;
    it->metadata.description = it->desc.c_str();
    it->metadata.current_value = &it->ival;

    it->metadata.opt_count = count;
    memcpy(it->metadata.opts, options, sizeof(ConfigMeta::ConfigValue)*count);
    it->metadata.visible = true;
    it->metadata.boolean = boolean;
    return true;
}

ConfigMeta* CFG_GetMetadata(const char* name)
{
    cfg_opt dummy;
    dummy.name = name;
    ConfigIter it = configs.find(dummy);
    if(it == configs.end())
        return NULL;
    return &it->metadata;
}
