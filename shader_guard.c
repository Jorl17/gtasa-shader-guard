/* AppRecipes.ShaderGuard.asi 1.0.0: makes the constant tables of d3dx9_43.dll work above 2 GB.
 *
 * D3DX identifies a constant of a shader by a handle: the negated address of the constant, or the address of its name. It
 * tells them apart by the highest bit. For a constant above 2 GB that is wrong, and D3DX takes the handle for a name and
 * reads memory at a wrong place. gta_sa.exe can use 4 GB, so this happens once the game has used much memory.
 *
 * Microsoft has a flag for such programs, D3DXCONSTTABLE_LARGEADDRESSAWARE. With it a handle is always a constant, and
 * names cannot be used as handles. Proper Shaders calls the function without flags, and it always looks up a constant by
 * its name first and then uses the handle, so the flag is right for it. D3DX also calls the function itself, and we leave
 * those calls as they are.
 *
 * AppRecipes.ShaderGuard.log, next to the .asi, contains whether the add-on is on. */

#include <windows.h>
#include "plugin_log.h"
#include <d3dx9.h>
#include <stdint.h>
#include <string.h>

static const uint8_t START[] = {0x8B, 0xFF, 0x55, 0x8B, 0xEC}; /* mov edi, edi; push ebp; mov ebp, esp */
static HMODULE g_d3dx;

static HRESULT WINAPI get_table(const DWORD *shader, ID3DXConstantTable **table) {
    HMODULE caller = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, __builtin_return_address(0), &caller);
    return D3DXGetShaderConstantTableEx(shader, caller == g_d3dx ? 0 : D3DXCONSTTABLE_LARGEADDRESSAWARE, table);
}

static void log_line(const char *path, const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(path, format, args);
    va_end(args);
}

static int install(void) {
    g_d3dx = GetModuleHandleA("d3dx9_43.dll");
    uint8_t *code = g_d3dx ? (uint8_t *)(void *)GetProcAddress(g_d3dx, "D3DXGetShaderConstantTable") : NULL;
    DWORD protection;
    if (!code || memcmp(code, START, sizeof START) || !VirtualProtect(code, sizeof START, PAGE_EXECUTE_READWRITE, &protection)) return 0;
    int32_t offset = (int32_t)((uint8_t *)(void *)get_table - (code + 5));
    code[0] = 0xE9;
    memcpy(code + 1, &offset, sizeof offset);
    VirtualProtect(code, sizeof START, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, sizeof START);
    return 1;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        char log[MAX_PATH];
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, log, MAX_PATH);
        char *dot = strrchr(log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        log_line(log, install() ? "1.0.0 on." : "1.0.0 off: d3dx9_43.dll is not what we expect.");
    }
    return TRUE;
}
