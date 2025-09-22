#ifndef WRAPPER_CONFIG_H
#define WRAPPER_CONFIG_H

#include "sdk2_3dfx.h"
#include <string.h>

//use meta data to de-couple from actuall settings
//the config UI should populate UIs based on the meta data
//don't use bools/bitfields to gain better portability

#define CONFIG_MAX_OPT 16

struct ConfigMeta
{
    struct ConfigValue
    {
        int val;
        const char* display_name; //display name for value (UI)
    };

    const char* name; //key
    const char* display_name; //display name for key (UI)
    const char* description;
    const int* current_value;

    ConfigValue opts[CONFIG_MAX_OPT];
    int opt_count;

    int visible; //hide in UI. 
    int boolean; //specialized true/false

    ConfigMeta()
    {
        memset(this, 0, sizeof(*this));
        name = display_name = "";
    }
};

#ifdef __cplusplus
extern "C" {
#endif

FX_ENTRY int FX_CALL getConfigCount(void);

FX_ENTRY ConfigMeta* FX_CALL getConfig(int index);

FX_ENTRY void FX_CALL setConfig(const char* name, int val);

FX_ENTRY void FX_CALL saveConfig();

typedef int (FX_CALL *FPN_GET_CONFIG_COUNT)(void);
typedef ConfigMeta* (FX_CALL *FPN_GET_CONFIG)(int);
typedef void (FX_CALL *FPN_SET_CONFIG)(const char*, int);
typedef void (FX_CALL *PFN_SAVE_CONFIG)(void);

typedef void (FX_CALL *PFN_GLIDE_GET_VERSION)(char*); //grGlideGetVersion

#ifdef __cplusplus
}
#endif

//internally used
bool CFG_SetMetadata(const char* name, const char* display_name, int count, int boolean, const ConfigMeta::ConfigValue* options);
ConfigMeta* CFG_GetMetadata(const char* name);

#define BEGIN_CFG_METADATA_T(_name, _display_name, _boolean) do { const char* NM = _name; int BOOLEAN = _boolean; const char* DNM = _display_name; \
    ConfigMeta::ConfigValue opts[] = {
    
#define END_CFG_METADATA() };\
    CFG_SetMetadata(NM, DNM, ARRAYSIZE(opts), BOOLEAN, opts); \
} while(0)

#define BEGIN_CFG_METADATA(_name, _display_name) BEGIN_CFG_METADATA_T(_name, _display_name, 0)
#define CFG_METADATA_BOOL(_name, _display_name) BEGIN_CFG_METADATA_T(_name, _display_name, 1) 1, "TRUE", 0, "FALSE", END_CFG_METADATA()

#endif /* WRAPPER_CONFIG_H */
