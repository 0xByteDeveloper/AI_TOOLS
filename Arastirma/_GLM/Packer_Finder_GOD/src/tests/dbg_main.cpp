// tek-DLL import fixture'ını birebir üret — güncel buildParrPe ile
#include "selftest_parr.cpp"
#include <cstdio>
using namespace pfgtest;
int main() {
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imports.push_back({"KERNEL32.DLL", {"ExitProcess", "GetModuleHandleA", "VirtualAlloc"}});
        auto pe = buildParrPe(o);
        auto bin = parseOf(pe);
        printf("[imp1] isPE=%d imp=%zu total=%zu err='%s' secs=%zu\n",
               bin.isPE, bin.imports.size(), bin.totalImports, bin.error.c_str(),
               bin.sections.size());
        for (auto& d : bin.imports) {
            printf("  dll '%s' n=%zu:", d.name.c_str(), d.funcs.size());
            for (auto& f : d.funcs) printf(" %s", f.c_str());
            printf("\n");
        }
        printf("  dd1 rva kontrol: pe[0x100..0x108] = %02x %02x %02x %02x %02x %02x %02x %02x\n",
               pe[0x100],pe[0x101],pe[0x102],pe[0x103],pe[0x104],pe[0x105],pe[0x106],pe[0x107]);
    }
    // 12 işlevli (pe4 benzeri)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imports.push_back({"KERNEL32.DLL", {"ExitProcess","GetModuleHandleA","VirtualAlloc",
                                              "LoadLibraryA","GetProcAddress","VirtualProtect",
                                              "CreateFileA","ReadFile","WriteFile","CloseHandle",
                                              "HeapAlloc","HeapFree"}});
        auto pe = buildParrPe(o);
        auto bin = parseOf(pe);
        printf("[imp12] total=%zu\n", bin.totalImports);
    }
    return 0;
}
