// SunGlint AML - sun reflection on asphalt for GTA SA mobile (OpenGL ES 2 renderer, no real deferred rendering).
// Hooks RQShader::BuildSource and injects extra GLSL into the generated map-geometry shader.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <string>
#include "glint_patch.h"

MYMODCFG(net.kevinducts.sunglint, SunGlint Asphalt Reflection, 1.0, kevinducts)

typedef int (*BuildSource_t)(unsigned int, const char**, const char**);
static BuildSource_t BuildSource_orig = nullptr;

static GlintParams g_gp;
static bool g_enabled = true;
static std::string g_outV, g_outF; // keep alive: the game uses the returned pointers afterwards

static int BuildSource_hook(unsigned int flags, const char** vtx, const char** frg)
{
    int ret = BuildSource_orig(flags, vtx, frg);
    if (!g_enabled || !vtx || !frg || !*vtx || !*frg) return ret;

    if (PatchGlint(*vtx, *frg, g_gp, g_outV, g_outF))
    {
        *vtx = g_outV.c_str();
        *frg = g_outF.c_str();
    }
    return ret;
}

ON_MOD_LOAD()
{
    logger->SetTag("SunGlint");

    g_enabled      = cfg->Bind("Enabled",   true,  "SunGlint")->GetBool();
    g_gp.strength  = cfg->Bind("Strength",  1.0f,  "SunGlint")->GetFloat();
    g_gp.shininess = cfg->Bind("Shininess", 48.0f, "SunGlint")->GetFloat();
    g_gp.sheen     = cfg->Bind("Sheen",     0.15f, "SunGlint")->GetFloat();
    cfg->Save();

    void* hGame = aml->GetLibHandle("libGTASA.so");
    if (!hGame) hGame = aml->GetLibHandle("libGTASA64.so");
    if (!hGame) { logger->Error("GTA SA library not found"); return; }

    uintptr_t fn = aml->GetSym(hGame, "_ZN8RQShader11BuildSourceEjPPKcS2_");
    if (!fn) { logger->Error("RQShader::BuildSource not exported in this libGTASA build"); return; }

    if (!aml->Hook((void*)fn, (void*)BuildSource_hook, (void**)&BuildSource_orig))
    {
        logger->Error("Hook failed");
        return;
    }
    logger->Info("Hooked RQShader::BuildSource, sun glint enabled");
}
