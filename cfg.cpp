#include "OpenGlide.h"
#undef min
#undef max
#include <string>
#include <set>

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
    itoa(v, buff, 10);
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

    char buff[1024];

    #ifdef __WIN32__
    snprintf( buff, sizeof(buff)-1, "C:\\Users\\%s\\AppData\\Local\\" LIBNAME, getenv("USERNAME"));
	CreateDirectory(buff, NULL);
    int len = strlen(buff);
    buff[len++] = '\\';
    #else
    snprintf( buff, sizeof(buff)-1, "/home/%s/.config/" LIBNAME, getenv("$HOME"));
	mkdir(buff, S_IRWXU);
    int len = strlen(buff);
    buff[len++] = '/';
    #endif

    assert(len + sizeof(CFGFILE) + 1 < sizeof(buff));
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

        cfg_opt opt;
        if(buff[0] == ';')
        {
            int len = strlen(buff+1);
            if(buff[len] == '\n') buff[len]='\0';
            opt.desc = buff+1;
            fgets(buff, sizeof(buff), file);
        }
        else if(buff[0] == '[')
            continue;
        char* delim = strchr(buff, '=');
        if(!delim || delim == buff)
            continue;

        *delim = '\0';
        int len = strlen(delim+1);
        if(delim[len] == '\n') delim[len]='\0';//full line

        opt.name = buff;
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

bool CFG_Close()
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
        fprintf(file, ";%s\n", i->desc.c_str());
        fprintf(file, "%s=%s\n\n", i->name.c_str(), i->sval.c_str());
    }
    fclose(file);
    return true;
}