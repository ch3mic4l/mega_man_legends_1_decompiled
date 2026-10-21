/* `pc_functest`: the native equivalence tests of the FUNCTIONAL game functions (`make pc-test`; docs/pc-port.md, "FUNCTIONAL equivalence
 * tests"). The program links the game's C (`libgame.a`, the overlays' `libpcovl.a`, the closure's `libpcstubs.a`, `libpcrt.a`) and
 * `syms.ld` the way `pc_game` does, no SDL3, with this `main`: a test calls the real compiled function of the PC build (`NON_MATCHING` C)
 * on synthetic data it writes into `ps1ram`. Prints one summary line `pc-functest: PASS (N checks)` / `FAIL (...)`; exit 0 / 1.
 *
 *     pc_functest [--only FUNCTION] [--list] */
#include "functest.h"

#include <stdio.h>
#include <string.h>

static int n_checks, n_failed;

void functest_check(int ok, const char *what, const char *file, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "%s:%d: FAILED: %s\n", file, line, what);
    }
}

static const struct {
    const char *name;
    void (*run)(void);
} tests[] = {
    {"func_8002D22C", functest_func_8002D22C},
    {"func_800176DC", functest_func_800176DC},
    {"func_80017734", functest_func_80017734},
    {"func_8001782C", functest_func_8001782C},
    {"func_800179FC", functest_func_800179FC},
    {"func_8001F798", functest_func_8001F798},
    {"func_800176A4", functest_func_800176A4},
    {"func_800177CC", functest_func_800177CC},
    {"func_8005D620", functest_func_8005D620},
    {"func_80048A40", functest_func_80048A40},
    {"func_8003777C", functest_func_8003777C},
    {"func_80037818", functest_func_80037818},
    {"func_80037890", functest_func_80037890},
    {"func_8003A218", functest_func_8003A218},
    {"func_80031824", functest_func_80031824},
    {"func_8001A6DC", functest_func_8001A6DC},
    {"func_80031418", functest_func_80031418},
    {"func_80031734", functest_func_80031734},
    {"func_800316BC", functest_func_800316BC},
    {"func_80031498", functest_func_80031498},
    {"func_80031618", functest_func_80031618},
    {"func_8001DCD0", functest_func_8001DCD0},
    {"func_80039820", functest_func_80039820},
    {"st00_func_80117740", functest_st00_func_80117740},
    {"func_80031AA4", functest_func_80031AA4},
    {"func_80031D5C", functest_func_80031D5C},
    {"func_800196A0", functest_func_800196A0},
    {"func_8005DC10", functest_func_8005DC10},
    {"func_8004E304", functest_func_8004E304},
    {"func_8003A154", functest_func_8003A154},
    {"func_800679B8", functest_func_800679B8},
    {"func_80022FD4", functest_func_80022FD4},
    {"func_8002D0D0", functest_func_8002D0D0},
    {"func_8002D004", functest_func_8002D004},
    {"func_80017B24", functest_func_80017B24},
    {"func_80019210", functest_func_80019210},
    {"func_8001840C", functest_func_8001840C},
    {"func_8003A744", functest_func_8003A744},
    {"func_80023728", functest_func_80023728},
    {"func_80012BC4", functest_func_80012BC4},
    {"func_8005D298", functest_func_8005D298},
    {"func_80044C94", functest_func_80044C94},
    {"func_8004E490", functest_func_8004E490},
    {"func_8004E750", functest_func_8004E750},
    {"func_8002D320", functest_func_8002D320},
    {"func_8005DCDC", functest_func_8005DCDC},
    {"func_80039A60", functest_func_80039A60},
    {"func_8001E6C0", functest_func_8001E6C0},
    {"func_8004B1E0", functest_func_8004B1E0},
    {"func_8005C8A4", functest_func_8005C8A4},
    {"func_80052528", functest_func_80052528},
    {"func_80067E6C", functest_func_80067E6C},
    {"func_800664BC", functest_func_800664BC},
    {"func_80042238", functest_func_80042238},
    {"func_800323FC", functest_func_800323FC},
    {"func_80031DCC", functest_func_80031DCC},
    {"func_80031EF0", functest_func_80031EF0},
    {"func_80051F08", functest_func_80051F08},
    {"func_80052674", functest_func_80052674},
    {"func_80052B04", functest_func_80052B04},
    {"func_8001F828", functest_func_8001F828},
    {"func_8001DA8C", functest_func_8001DA8C},
    {"func_8005851C", functest_func_8005851C},
    {"func_8001F5E4", functest_func_8001F5E4},
    {"func_8002E7A8", functest_func_8002E7A8},
    {"func_80033A28", functest_func_80033A28},
    {"func_8002FA38", functest_func_8002FA38},
    {"func_80014394", functest_func_80014394},
    {"func_800329D4", functest_func_800329D4},
    {"func_800325D4", functest_func_800325D4},
    {"func_800514FC", functest_func_800514FC},
    {"func_80050C2C", functest_func_80050C2C},
    {"func_80051A78", functest_func_80051A78},
    {"func_8004B6AC", functest_func_8004B6AC},
    {"func_8004B414", functest_func_8004B414},
    {"func_8002C794", functest_func_8002C794},
    {"func_80027BE0", functest_func_80027BE0},
    {"func_80027D94", functest_func_80027D94},
    {"func_8002786C", functest_func_8002786C},
    {"func_80027F78", functest_func_80027F78},
    {"func_80019C20", functest_func_80019C20},
    {"fntwins", functest_fntwins},
    {"func_8003BE6C", functest_func_8003BE6C},
    {"func_80036D40", functest_func_80036D40},
    {"func_80034EB8", functest_func_80034EB8},
    {"func_8002C8CC", functest_func_8002C8CC},
    {"func_8002CA10", functest_func_8002CA10},
    {"func_8002FBF4", functest_func_8002FBF4},
    {"func_8001E968", functest_func_8001E968},
    {"func_8001EC0C", functest_func_8001EC0C},
    {"func_8004A060", functest_func_8004A060},
    {"func_80048EA4", functest_func_80048EA4},
    {"func_8004AF28", functest_func_8004AF28},
    {"func_8004920C", functest_func_8004920C},
    {"func_800441CC", functest_func_800441CC},
    {"func_8004441C", functest_func_8004441C},
    {"func_80046B34", functest_func_80046B34},
    {"func_8003C88C", functest_func_8003C88C},
    {"func_800319F4", functest_func_800319F4},
    {"func_80031A4C", functest_func_80031A4C},
    {"func_80029608", functest_func_80029608},
    {"func_80023EA8", functest_func_80023EA8},
    {"func_80022A94", functest_func_80022A94},
    {"func_80029C18", functest_func_80029C18},
    {"func_8002A6E8", functest_func_8002A6E8},
    {"func_8002CBDC", functest_func_8002CBDC},
    {"func_8002D50C", functest_func_8002D50C},
    {"func_80025900", functest_func_80025900},
    {"func_8004EF90", functest_func_8004EF90},
    {"func_8004EA10", functest_func_8004EA10},
    {"func_8004ECD0", functest_func_8004ECD0},
    {"func_8004F150", functest_func_8004F150},
    {"func_8004F8BC", functest_func_8004F8BC},
    {"func_8004FBE8", functest_func_8004FBE8},
    {"func_8004FF14", functest_func_8004FF14},
    {"func_800501E8", functest_func_800501E8},
    {"func_80050400", functest_func_80050400},
    {"func_8004F44C", functest_func_8004F44C},
    {"func_800497CC", functest_func_800497CC},
    {"func_80040818", functest_func_80040818},
    {"func_80037440", functest_func_80037440},
    {"func_80040E9C", functest_func_80040E9C},
    {"func_80040E00", functest_func_80040E00},
    {"func_80040B68", functest_func_80040B68},
    {"func_8004BDC8", functest_func_8004BDC8},
    {"func_800341BC", functest_func_800341BC},
    {"func_8003430C", functest_func_8003430C},
    {"func_800318D8", functest_func_800318D8},
    {"func_80031930", functest_func_80031930},
    {"func_8002EE90", functest_func_8002EE90},
    {"func_8005E144", functest_func_8005E144},
    {"func_8003DA34", functest_func_8003DA34},
    {"func_8003DC5C", functest_func_8003DC5C},
    {"func_8003EEC0", functest_func_8003EEC0},
    {"func_8003F188", functest_func_8003F188},
    {"func_80042094", functest_func_80042094},
    {"func_80061E0C", functest_func_80061E0C},
    {"func_80061A2C", functest_func_80061A2C},
    {"func_80061C50", functest_func_80061C50},
    {"func_80058EA0", functest_func_80058EA0},
    {"func_80058788", functest_func_80058788},
    {"func_80046F38", functest_func_80046F38},
    {"func_80062028", functest_func_80062028},
    {"func_8005B5D8", functest_func_8005B5D8},
    {"func_8005B85C", functest_func_8005B85C},
    {"func_800564C8", functest_func_800564C8},
    {"func_80046A0C", functest_func_80046A0C},
    {"func_8002B2C8", functest_func_8002B2C8},
    {"func_8002B644", functest_func_8002B644},
    {"func_8002C0C4", functest_func_8002C0C4},
    {"func_8002BD48", functest_func_8002BD48},
    {"func_80058F18", functest_func_80058F18},
    {"func_800640F0", functest_func_800640F0},
    {"func_8006430C", functest_func_8006430C},
    {"func_8005ECE0", functest_func_8005ECE0},
    {"func_80039630", functest_func_80039630},
    {"func_8003D6DC", functest_func_8003D6DC},
    {"func_800394AC", functest_func_800394AC},
    {"func_80016E90", functest_func_80016E90},
    {"Nearobj_mask_clear", functest_Nearobj_mask_clear},
    {"func_8004AC8C", functest_func_8004AC8C},
    {"func_80035724", functest_func_80035724},
    {"func_8003545C", functest_func_8003545C},
    {"func_80031598", functest_func_80031598},
    {"func_8004174C", functest_func_8004174C},
    {"func_800411DC", functest_func_800411DC},
    {"func_800414F0", functest_func_800414F0},
    {"func_8003B140", functest_func_8003B140},
    {"func_8003B540", functest_func_8003B540},
    {"func_8003B5B4", functest_func_8003B5B4},
    {"func_800317AC", functest_func_800317AC},
    {"func_8005CCF4", functest_func_8005CCF4},
    {"func_8003AC24", functest_func_8003AC24},
    {"st00_func_8011216C", functest_st00_func_8011216C},
    {"st00_func_80111718", functest_st00_func_80111718},
    {"st00_func_80111810", functest_st00_func_80111810},
    {"st00_func_80115B64", functest_st00_func_80115B64},
    {"st00_func_80115D38", functest_st00_func_80115D38},
    {"st00_func_801159F8", functest_st00_func_801159F8},
    {"support_func_801D81B0", functest_support_func_801D81B0},
    {"support_func_801D8824", functest_support_func_801D8824},
    {"support_func_801D8F68", functest_support_func_801D8F68},
    {"support_func_801DAB58", functest_support_func_801DAB58},
    {"support_func_801D9C74", functest_support_func_801D9C74},
    {"support_func_801DA7DC", functest_support_func_801DA7DC},
    {"support_func_801DB8F8", functest_support_func_801DB8F8},
    {"support_func_801D99CC", functest_support_func_801D99CC},
    {"st05_func_801126CC", functest_st05_func_801126CC},
    {"st05_func_80111F80", functest_st05_func_80111F80},
    {"st05_func_8011B0B4", functest_st05_func_8011B0B4},
    {"st05_func_8011DA0C", functest_st05_func_8011DA0C},
    {"st05_func_8011D1E0", functest_st05_func_8011D1E0},
    {"st05_func_8011E92C", functest_st05_func_8011E92C},
    {"st05_func_8011EFF8", functest_st05_func_8011EFF8},
    {"st05_func_8012D61C", functest_st05_func_8012D61C},
    {"st0a_func_8010E164", functest_st0a_func_8010E164},
    {"support_func_801D8490", functest_support_func_801D8490},
    {"st00_func_80112568", functest_st00_func_80112568},
    {"func_80064A7C", functest_func_80064A7C},
    {"func_80064C08", functest_func_80064C08},
    {"card_layer", functest_card_layer},
    {"card_pack", functest_card_pack},
    {"func_80031518", functest_func_80031518},
    {"st00_func_80111CD0", functest_st00_func_80111CD0},
    {"st00_func_80104A08", functest_st00_func_80104A08},
    {"st00_func_80102600", functest_st00_func_80102600},
    {"st00_func_80102FC0", functest_st00_func_80102FC0},
    {"st00_func_80106B10", functest_st00_func_80106B10},
    {"st00_func_8010324C", functest_st00_func_8010324C},
    {"st00_func_80102C9C", functest_st00_func_80102C9C},
    {"func_8005382C", functest_func_8005382C},
    {"func_80066764", functest_func_80066764},
    {"func_8006689C", functest_func_8006689C},
    {"func_80065384", functest_func_80065384},
    {"func_80065E08", functest_func_80065E08},
    {"func_80067174", functest_func_80067174},
    {"func_8005AB78", functest_func_8005AB78},
    {"func_800346AC", functest_func_800346AC},
    {"func_8005BCE4", functest_func_8005BCE4},
    {"func_8005ACA8", functest_func_8005ACA8},
    {"func_80054E54", functest_func_80054E54},
    {"func_8001FE38", functest_func_8001FE38},
    {"func_8003D124", functest_func_8003D124},
    {"func_8003CD4C", functest_func_8003CD4C},
    {"func_8003F97C", functest_func_8003F97C},
    {"func_80049C54", functest_func_80049C54},
    {"func_8005A874", functest_func_8005A874},
    {"func_800557B8", functest_func_800557B8},
    {"func_800545C8", functest_func_800545C8},
    {"func_80065AA8", functest_func_80065AA8},
    {"func_8001E4C4", functest_func_8001E4C4},
    {"func_8003AC9C", functest_func_8003AC9C},
    {"st05_func_801008F4", functest_st05_func_801008F4},
    {"st05_func_801008F4_dbl", functest_st05_func_801008F4_dbl},
    {"st03_func_80100524", functest_st03_func_80100524},
    {"st03_func_8010A4EC", functest_st03_func_8010A4EC},
    {"st03_func_8010D3E4", functest_st03_func_8010D3E4},
    {"st05_func_80103B10", functest_st05_func_80103B10},
    {"st05_func_80118DE0", functest_st05_func_80118DE0},
    {"st05_func_8010A9EC", functest_st05_func_8010A9EC},
    {"st05_func_80122C54", functest_st05_func_80122C54},
    {"st05_func_80118FF8", functest_st05_func_80118FF8},
    {"st05_func_8010FE4C", functest_st05_func_8010FE4C},
    {"st05_func_80116A2C", functest_st05_func_80116A2C},
    {"st05_orb_shift", functest_st05_orb_shift},
    {"st05_near_obj_register", functest_st05_near_obj_register},
    {"func_800364B0", functest_func_800364B0},
    {"func_80033F04", functest_func_80033F04},
    {"func_80016798", functest_func_80016798},
    {"func_800625DC", functest_func_800625DC},
    {"func_80062880", functest_func_80062880},
    {"func_80060618", functest_func_80060618},
};

int main(int argc, char **argv) {
    const char *only = NULL;
    int ran = 0;
    size_t i;

    for (i = 1; i < (size_t)argc; i++) {
        if (!strcmp(argv[i], "--list")) {
            for (size_t k = 0; k < sizeof(tests) / sizeof(tests[0]); k++)
                puts(tests[k].name);
            return 0;
        }
        if (!strcmp(argv[i], "--only") && i + 1 < (size_t)argc) {
            only = argv[++i];
        } else {
            fprintf(stderr, "usage: pc_functest [--only FUNCTION] [--list]\n");
            return 2;
        }
    }
    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        if (only && strcmp(only, tests[i].name))
            continue;
        tests[i].run();
        ran++;
    }
    if (!ran) {
        printf("pc-functest: FAIL (no test named %s)\n", only ? only : "(none)");
        return 1;
    }
    if (n_failed) {
        printf("pc-functest: FAIL (%d of %d checks, %d function(s))\n", n_failed, n_checks, ran);
        return 1;
    }
    printf("pc-functest: PASS (%d checks, %d function(s))\n", n_checks, ran);
    return 0;
}
