#include <wx/wx.h>
#include <wx/xrc/xmlres.h>
#include <wx/xrc/xh_all.h>

#ifdef WIN32
#include <windows.h>
static HMODULE hGlide;
#else
#include <dlfcn.h>
static void* libGlide3x;
#endif

#include "openglide_config.h"
#include "wrapper_config.h"

PFN_GLIDE_GET_VERSION pfn_grGlideGetVersion;
FPN_GET_CONFIG_COUNT pfnGetConfigCount;
FPN_GET_CONFIG pfnGetConfig;
FPN_SET_CONFIG pfnSetConfig;
PFN_SAVE_CONFIG pfnSaveConfig;

extern void InitXmlResource();

class ConfigDialog : public wxDialog
{
public:
    ConfigDialog(wxWindow* parent, wxWindowID id, const wxString& title);

private:
    wxTextCtrl* m_textCtrl;

    void OnOk(wxCommandEvent& event);
    void OnCancel(wxCommandEvent& event);
    void Apply(wxCommandEvent& event); //parameter not used, maybe another button

    DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(ConfigDialog, wxDialog)
    EVT_BUTTON(wxID_OK, ConfigDialog::OnOk)
    EVT_BUTTON(wxID_CANCEL, ConfigDialog::OnCancel)
END_EVENT_TABLE()

ConfigDialog::ConfigDialog(wxWindow* parent, wxWindowID id, const wxString& title)
    : wxDialog(parent, id, title, wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
{
    char buff[256];
    pfn_grGlideGetVersion(buff);
    //the static build using 'OG_LIBNAME' may be mismatch if the source of dll/so is changed, but that of the configurator is not.
    //this way of parsing depends on the implementation of grGlideGetVersion anyways.
    const char* ver = strstr(buff, OG_LIBNAME);
    if(ver)
    {
        ver += sizeof(OG_LIBNAME);
        this->SetTitle( this->GetTitle() + " (wrapper version " + ver + ")");
    }

    const int BORDER = 2;

    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    //banner
    wxBitmap bmp = wxXmlResource::Get()->LoadBitmap("banner"); //embeded png in openglide-settings_rc.cpp
    wxStaticBitmap* staticbmp = new wxStaticBitmap(this, wxID_ANY, bmp);
    #ifdef __linux__
    staticbmp->SetScaleMode(wxStaticBitmap::Scale_Fill);
    #endif

    //staticbmp->SetWindowStyleFlag(staticbmp->GetWindowStyleFlag()|wxBORDER_SUNKEN);
    sizer->Add(staticbmp, 1, wxALL | wxEXPAND, BORDER);

    wxGridSizer* gridsizer = new wxGridSizer(2, 0, 0); //cols, vgap, hgap
    sizer->Add(gridsizer, 0, wxEXPAND | wxALL, BORDER);

    int count = pfnGetConfigCount();
    for(int i = 0; i < count; ++i)
    {
        ConfigMeta* metadata = pfnGetConfig(i);
        if(!metadata->visible)
            continue;

        gridsizer->Add(new wxStaticText(this, wxID_ANY, metadata->display_name), 0, wxALL | wxEXPAND, BORDER);

        if(metadata->boolean)
        {
            wxCheckBox* check = new wxCheckBox(this, i, "", wxDefaultPosition, wxDefaultSize, 0, wxDefaultValidator, metadata->name);
            check->SetValue( *metadata->current_value != 0);
            gridsizer->Add(check, 0, wxALL | wxEXPAND, BORDER);
        }
        else
        {
            wxComboBox* cb = new wxComboBox(this, i, "", wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_READONLY, wxDefaultValidator, metadata->name);
            gridsizer->Add(cb, 0, wxALL | wxEXPAND, BORDER);

            for(int j = 0; j < metadata->opt_count; ++j)
                cb->Append(metadata->opts[j].display_name);

            int choice = 0;
            for(; choice < metadata->opt_count; ++choice)
            {
                if( *metadata->current_value == metadata->opts[choice].val)
                    break;
            }
            cb->SetSelection(choice);
        }
    }

    wxStdDialogButtonSizer* buttonSizer = new wxStdDialogButtonSizer();
    buttonSizer->AddButton(new wxButton(this, wxID_OK));
    buttonSizer->AddButton(new wxButton(this, wxID_CANCEL));
    buttonSizer->Realize();
    sizer->Add(buttonSizer, 0, wxALIGN_RIGHT | wxALL, 10);

    sizer->Layout();
    SetSizerAndFit(sizer);
    CentreOnParent(); // Center the dialog relative to its parent
}

void ConfigDialog::Apply(wxCommandEvent& WXUNUSED(event))
{
    int count = pfnGetConfigCount();
    for(int i = 0; i < count; ++i)
    {
        ConfigMeta* metadata = pfnGetConfig(i);
        if(!metadata->visible)
            continue;
        wxWindow* child = this->FindWindow(metadata->name);

        if(!child) continue;

        //dirty casts
        if(metadata->boolean)
        {
            wxCheckBox* check = static_cast<wxCheckBox*>(child);
            //printf("%s=%d\n", metadata->name, check->GetValue());
            pfnSetConfig(metadata->name, check->GetValue() ? 1 : 0);
        }
        else
        {
            wxComboBox* cb = static_cast<wxComboBox*>(child);
            int sel = cb->GetSelection();
            int val = metadata->opts[sel].val;
            //printf("%s=%d\n", metadata->name, val);
            pfnSetConfig(metadata->name, val);
        }
    }
    //do a explicit save incase wxApp::Exit() calls exit to destruct static objects before DLL_PROCESS_DETACH
    pfnSaveConfig();
}

void ConfigDialog::OnOk(wxCommandEvent& event)
{
    this->Apply(event);
    wxApp::GetInstance()->Exit();
}

void ConfigDialog::OnCancel(wxCommandEvent& WXUNUSED(event))
{
    wxApp::GetInstance()->Exit();
}


class ConfigApp: public wxApp
{
public:
	virtual bool OnInit();
};

IMPLEMENT_APP(ConfigApp)

bool ConfigApp::OnInit()
{
#ifdef WIN32
    hGlide = LoadLibrary("glide3x.dll");
    if(!hGlide)
    {
        //MessageBox(NULL, "Failed to load glide3x.dll", "Error", MB_OK|MB_ICONEXCLAMATION);
        wxMessageBox("Failed to load glide3x.dll", "Error", wxOK | wxICON_EXCLAMATION);
        return false;
    }

    pfn_grGlideGetVersion = (PFN_GLIDE_GET_VERSION)GetProcAddress(hGlide, "_grGlideGetVersion@4");
    pfnGetConfigCount = (FPN_GET_CONFIG_COUNT)GetProcAddress(hGlide, "_getConfigCount@0");
    pfnGetConfig = (FPN_GET_CONFIG)GetProcAddress(hGlide, "_getConfig@4");
    pfnSetConfig = (FPN_SET_CONFIG)GetProcAddress(hGlide, "_setConfig@8");
    pfnSaveConfig = (PFN_SAVE_CONFIG)GetProcAddress(hGlide, "_saveConfig@0");
#else
    libGlide3x = dlopen("./libglide3x.so", RTLD_LAZY|RTLD_LOCAL);
    if(!libGlide3x)
        libGlide3x = dlopen("libglide3x.so", RTLD_LAZY|RTLD_LOCAL);
    if(!libGlide3x)
    {
        fprintf(stderr, "Failed to load libglide3x.so: %s\n", dlerror());
        wxMessageBox("Failed to load libglide3x.so", "Error", wxOK | wxICON_EXCLAMATION);
        return false;
    }

    pfn_grGlideGetVersion = (PFN_GLIDE_GET_VERSION)dlsym(libGlide3x, "grGlideGetVersion");
    pfnGetConfigCount = (FPN_GET_CONFIG_COUNT)dlsym(libGlide3x, "getConfigCount");
    pfnGetConfig = (FPN_GET_CONFIG)dlsym(libGlide3x, "getConfig");
    pfnSetConfig = (FPN_SET_CONFIG)dlsym(libGlide3x, "setConfig");
    pfnSaveConfig = (PFN_SAVE_CONFIG)dlsym(libGlide3x, "saveConfig");
#endif
    if(!pfn_grGlideGetVersion || !pfnGetConfigCount || !pfnGetConfig || !pfnSetConfig || !pfnSaveConfig)
    {
        fprintf(stderr, "failed to load symbol from openglide library: %x %x %x %x.\n",
            pfn_grGlideGetVersion, pfnGetConfigCount, pfnGetConfig, pfnSetConfig);

        wxMessageBox("Failed to load symbol from openglide library", "Error", wxOK | wxICON_EXCLAMATION);
        return false;
    }

    #if 0
    wxXmlResource::Get()->InitAllHandlers();
    wxInitAllImageHandlers();
    #else
    wxXmlResource::Get()->AddHandler(new wxBitmapXmlHandler);
    wxImage::AddHandler(new wxPNGHandler);
    #endif
    InitXmlResource();

    ConfigDialog* dlg = new ConfigDialog(NULL, wxID_ANY, "OpenGlide settings");
    dlg->Show(TRUE);
    SetTopWindow(dlg);
	return true;
}
