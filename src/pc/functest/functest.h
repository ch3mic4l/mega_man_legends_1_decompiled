/* The native equivalence tests of FUNCTIONAL game functions (`pc_functest`, docs/pc-port.md, "FUNCTIONAL equivalence tests"; docs/PLAN.md REQ-5).
 * One function per test file: `src/pc/functest/<function>.c` defines `void functest_<function>(void)`, which builds synthetic PS1-layout
 * data in `ps1ram` (no game data), calls the real compiled game function and compares its result with an expectation derived in the
 * test from the original asm, not by calling the C. main.c lists the tests in its table. */
#ifndef FUNCTEST_H
#define FUNCTEST_H

/* one check: `what` is the condition's text, printed with the failing line */
void functest_check(int ok, const char *what, const char *file, int line);

#define FT_CHECK(cond) functest_check((cond) != 0, #cond, __FILE__, __LINE__)

void functest_func_8002D22C(void);
void functest_func_800176DC(void);
void functest_func_80017734(void);
void functest_func_8001782C(void);
void functest_func_800179FC(void);
void functest_func_8001F798(void);
void functest_func_800176A4(void);
void functest_func_800177CC(void);
void functest_func_8003A218(void);
void functest_func_80031824(void);
void functest_func_8001A6DC(void);
void functest_func_80031418(void);
void functest_func_80031734(void);
void functest_func_800316BC(void);
void functest_func_80031498(void);
void functest_func_80031618(void);
void functest_func_8001DCD0(void);
void functest_func_80039820(void);
void functest_st00_func_80117740(void);
void functest_func_80031AA4(void);
void functest_func_800196A0(void);
void functest_func_8005DC10(void);
void functest_func_8004E304(void);
void functest_func_8003A154(void);
void functest_func_800679B8(void);
void functest_func_80022FD4(void);
void functest_func_8002D0D0(void);
void functest_func_8002D004(void);
void functest_func_80017B24(void);
void functest_func_80012BC4(void);
void functest_func_8005D298(void);
void functest_func_80044C94(void);
void functest_func_8004E490(void);
void functest_func_8004E750(void);
void functest_func_8002D320(void);
void functest_func_8005DCDC(void);
void functest_func_80039A60(void);
void functest_func_8001E6C0(void);
void functest_func_8004B1E0(void);
void functest_func_8005C8A4(void);
void functest_func_80052528(void);
void functest_func_80067E6C(void);
void functest_func_800664BC(void);
void functest_func_80042238(void);
void functest_func_800323FC(void);
void functest_func_8001DA8C(void);
void functest_func_8001F5E4(void);
void functest_func_8002E7A8(void);
void functest_func_80033A28(void);
void functest_func_8002FA38(void);
void functest_func_80014394(void);
void functest_func_800329D4(void);
void functest_func_800325D4(void);
void functest_func_800514FC(void);
void functest_func_80050C2C(void);
void functest_func_80051A78(void);
void functest_func_8004B6AC(void);
void functest_func_8004B414(void);
void functest_func_8002C794(void);
void functest_func_80027BE0(void);
void functest_func_80027D94(void);
void functest_func_8002786C(void);
void functest_func_80027F78(void);
void functest_func_80019C20(void);
void functest_func_8003BE6C(void);
void functest_func_80036D40(void);
void functest_func_80034EB8(void);
void functest_func_8002C8CC(void);
void functest_func_8001E968(void);
void functest_func_8001EC0C(void);
void functest_func_8004A060(void);
void functest_func_80048EA4(void);
void functest_func_8004AF28(void);
void functest_func_8003C88C(void);
void functest_func_800319F4(void);
void functest_func_80031A4C(void);
void functest_func_80029608(void);
void functest_func_80029C18(void);
void functest_func_8002A6E8(void);
void functest_func_8002CBDC(void);
void functest_func_8002D50C(void);
void functest_func_80025900(void);
void functest_func_8004EF90(void);
void functest_func_8004EA10(void);
void functest_func_8004ECD0(void);
void functest_func_8004F150(void);
void functest_func_8004F8BC(void);
void functest_func_8004FBE8(void);
void functest_func_8004FF14(void);
void functest_func_800501E8(void);
void functest_func_80050400(void);
void functest_func_8004F44C(void);
void functest_func_800497CC(void);
void functest_func_80040818(void);
void functest_func_80037440(void);
void functest_func_80040E9C(void);
void functest_func_80040E00(void);
void functest_func_80040B68(void);
void functest_func_8004BDC8(void);
void functest_func_800341BC(void);
void functest_func_800318D8(void);
void functest_func_80031930(void);
void functest_func_8002EE90(void);
void functest_func_8005E144(void);
void functest_func_8003DA34(void);
void functest_func_8004174C(void);
void functest_func_800411DC(void);
void functest_func_800414F0(void);
void functest_func_8003B140(void);
void functest_func_800317AC(void);
void functest_func_8005CCF4(void);
void functest_func_8003AC24(void);
void functest_st00_func_8011216C(void);
void functest_st00_func_80111718(void);

#endif
