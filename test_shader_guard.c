/* Reads the constants of a shader while all memory below 2 GB is in use.   test_shader_guard.exe [path of AppRecipes.ShaderGuard.asi]
 * Without the add-on, D3DX reads at a wrong address, which the test reports as FAILED. */
#include <windows.h>
#include <d3dx9.h>
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char SHADER[] = "float4x4 g_mWorld; float4 g_vColour[3]; float g_fScale;\n"
                             "float4 main(float4 p : POSITION, out float4 c : COLOR0) : POSITION { c = g_vColour[1] * g_fScale; return mul(p, g_mWorld); }";
static int failed;
static void check(int ok, const char *what) {
    printf("%s  %s\n", ok ? "ok    " : "FAILED", what);
    failed += !ok;
}

static void use_low_memory(void) {
    static const size_t sizes[] = {1 << 20, 1 << 16, 8192, 4096, 2048, 1024, 512, 256, 128, 80, 64, 32, 16};
    MEMORY_BASIC_INFORMATION m;
    for (uintptr_t at = 0x10000; at < 0x80000000u && VirtualQuery((void *)at, &m, sizeof m); at = (uintptr_t)m.BaseAddress + m.RegionSize) {
        uintptr_t start = ((uintptr_t)m.BaseAddress + 0xFFFF) & ~0xFFFFu, end = (uintptr_t)m.BaseAddress + m.RegionSize;
        if (end > 0x80000000u) end = 0x80000000u;
        if (m.State == MEM_FREE && start < end) VirtualAlloc((void *)start, end - start, MEM_RESERVE, PAGE_NOACCESS);
    }
    for (size_t i = 0; i < sizeof sizes / sizeof *sizes; i++) {
        for (int high = 0; high < 200;) {
            void *a = malloc(sizes[i]), *b = HeapAlloc(GetProcessHeap(), 0, sizes[i]);
            if (!a || !b) break;
            high = (uintptr_t)a >= 0x80000000u && (uintptr_t)b >= 0x80000000u ? high + 1 : 0;
        }
    }
}

static LONG WINAPI crashed(EXCEPTION_POINTERS *e) {
    printf("FAILED  crash %08lX at %p, address %08lX\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (unsigned long)e->ExceptionRecord->ExceptionInformation[1]);
    fflush(stdout);
    ExitProcess(99);
}

static int all_constants_can_be_read(ID3DXConstantTable *table, UINT expected) {
    D3DXCONSTANTTABLE_DESC all;
    UINT good = 0;
    if (FAILED(table->lpVtbl->GetDesc(table, &all))) return 0;
    for (UINT i = 0; i < all.Constants; i++) {
        D3DXCONSTANT_DESC d;
        UINT count = 1;
        D3DXHANDLE handle = table->lpVtbl->GetConstant(table, NULL, i);
        if (SUCCEEDED(table->lpVtbl->GetConstantDesc(table, handle, &d, &count)) && count == 1 && table->lpVtbl->GetConstantByName(table, NULL, d.Name) == handle &&
            table->lpVtbl->GetConstantByName(table, NULL, "no_such_constant") == NULL) good++;
    }
    return good == expected && all.Constants == expected;
}

int main(int argc, char **argv) {
    ID3DXBuffer *code = NULL, *errors = NULL;
    ID3DXConstantTable *table = NULL;
    SetUnhandledExceptionFilter(crashed);
    HRESULT result = D3DXCompileShader(SHADER, sizeof SHADER - 1, NULL, NULL, "main", "vs_2_0", 0, &code, &errors, &table);
    check(SUCCEEDED(result) && all_constants_can_be_read(table, 3), "with free memory below 2 GB, D3DX reads the constants");
    if (argc > 1) check(LoadLibraryA(argv[1]) != NULL, "the add-on loads");
    table->lpVtbl->Release(table);
    use_low_memory();
    check((uintptr_t)malloc(100) >= 0x80000000u, "new blocks are above 2 GB");
    int good = 1;
    ID3DXConstantTable *tables[3000];
    for (int round = 0; round < 3; round++) {
        for (int i = 0; i < 3000; i++) {
            tables[i] = NULL;
            good &= SUCCEEDED(D3DXGetShaderConstantTable(code->lpVtbl->GetBufferPointer(code), &tables[i])) && all_constants_can_be_read(tables[i], 3);
        }
        for (int i = 0; i < 3000; i++) good &= tables[i] && tables[i]->lpVtbl->Release(tables[i]) == 0;
    }
    check(good, "D3DX reads the constants of 9000 tables, 3000 at the same time");
    code->lpVtbl->Release(code);
    printf("%d failed\n", failed);
    return failed;
}
