// glint_patch.h - pure C++ (no Android deps), patches GTA SA mobile's generated GLSL ES 1.00 shaders.
// Adds a per-pixel sun reflection (glint) on dark, low-saturation, flat map surfaces (= asphalt).
#pragma once
#include <string>
#include <cstdio>

struct GlintParams {
    float strength  = 1.0f;   // overall intensity
    float shininess = 48.0f;  // sharpness of the sun glint (higher = smaller/sharper)
    float sheen     = 0.15f;  // broad soft sheen around the glint
};

static inline bool ReplaceFirst(std::string& s, const std::string& what, const std::string& with, bool after = false)
{
    size_t p = s.find(what);
    if (p == std::string::npos) return false;
    s.insert(after ? p + what.size() : p, with);
    return true;
}

// vtx / frg: original source. Returns true if patched (outputs written to outV / outF), false = left untouched.
static inline bool PatchGlint(const char* vtx, const char* frg, const GlintParams& gp, std::string& outV, std::string& outF)
{
    std::string v(vtx), f(frg);

    // Only the plain map-geometry variant: no normals, no env-map, no water.
    if (v.find("vec3 WorldNormal = vec3(0.0, 0.0, 0.0);") == std::string::npos) return false;
    if (v.find("Out_Refl")        != std::string::npos) return false;
    if (v.find("Out_WaterDetail") != std::string::npos) return false;
    if (f.find("Out_Refl")        != std::string::npos) return false;
    if (f.find("Out_WaterDetail") != std::string::npos) return false;
    if (v.find("Out_SunDir")      != std::string::npos) return false; // already patched

    // ---- vertex ----
    size_t fogPos = v.find("Out_FogAmt = clamp(");
    if (fogPos == std::string::npos) return false;
    size_t fogEnd = v.find(";", fogPos);
    if (fogEnd == std::string::npos) return false;
    if (v.find("void main()") == std::string::npos) return false;

    v.insert(fogEnd + 1,
        "\n\tOut_ViewRel = WorldPos.xyz - CameraPosition.xyz;"
        "\n\tOut_SunDir = DirLightDirection;"
        "\n\tOut_SunCol = DirLightDiffuseColor;\n");
    ReplaceFirst(v, "void main()",
        "varying mediump vec3 Out_ViewRel;\nvarying mediump vec3 Out_SunDir;\nvarying lowp vec3 Out_SunCol;\n");

    // ---- fragment ----
    const std::string fogMix = "fcolor.xyz = mix(fcolor.xyz, FogColor, Out_FogAmt);";
    if (f.find(fogMix) == std::string::npos) return false;
    if (f.find("diffuseColor") == std::string::npos) return false;
    if (f.find("void main()") == std::string::npos) return false;

    char code[1600];
    snprintf(code, sizeof(code),
        "{\n"
        "\tmediump vec3 gV = normalize(-Out_ViewRel);\n"          // surface -> eye
        "\tmediump vec3 gL = normalize(Out_SunDir);\n"            // surface -> sun
        "\tmediump vec3 gR = vec3(-gV.x, -gV.y, gV.z);\n"         // eye ray reflected on N=(0,0,1)
        "\tmediump float gRL = max(dot(gR, gL), 0.0);\n"
        "\tmediump float gFr = pow(1.0 - clamp(gV.z, 0.0, 1.0), 3.0);\n"
        "\tmediump float gMx = max(max(diffuseColor.x, diffuseColor.y), diffuseColor.z);\n"
        "\tmediump float gMn = min(min(diffuseColor.x, diffuseColor.y), diffuseColor.z);\n"
        "\tmediump float gRoad = (1.0 - clamp((gMx - gMn) * 5.0, 0.0, 1.0)) * (1.0 - clamp((gMx - 0.35) * 3.0, 0.0, 1.0));\n"
        "\tmediump float gGlint = (pow(gRL, %.1f) + pow(gRL, 6.0) * %.3f) * (0.35 + 1.5 * gFr) * gRoad * %.3f;\n"
        "\tfcolor.xyz += Out_SunCol * gGlint;\n"
        "}\n",
        gp.shininess, gp.sheen, gp.strength);

    ReplaceFirst(f, fogMix, code);
    ReplaceFirst(f, "void main()",
        "varying mediump vec3 Out_ViewRel;\nvarying mediump vec3 Out_SunDir;\nvarying lowp vec3 Out_SunCol;\n");

    outV.swap(v);
    outF.swap(f);
    return true;
}
