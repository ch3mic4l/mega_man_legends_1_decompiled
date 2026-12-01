#ifndef STAGE_ID_H
#define STAGE_ID_H

/* The stage index (Game_stage, Game_work +0x50, a signed byte): one name per stage unit. The units keep their stNN ids, folders and
 * symbols (named after the disc files, ST0D.BIN = stage 0x0D); these names come from docs/stages.md, "Verified by playthrough
 * (2026-11)": the game's save-location label (the 13-glyph row Save_location_labels[stage]) where it names a place, else the scene the input
 * routes identified. Where two units share a label the name says which one (docs/naming.md, "Stage names"). */
enum StageId {
    STAGE_OPENING_RUIN = 0x00,          /* st00, ST00.BIN, label "No data." (the empty-slot label): the opening ruin */
    STAGE_TITLE = 0x01,                 /* st01, ST01.BIN, label "STAGE1": the intro and title */
    STAGE_OPENING_FLIGHT = 0x02,        /* st02, ST02.BIN, label "STAGE2": the opening flight */
    STAGE_CARDON_FOREST = 0x03,         /* st03, ST03.BIN, label "Cardon Forest": the island arrival (the Support Car) */
    STAGE_APPLE_MARKET = 0x04,          /* st04, ST04.BIN, label "Apple Market" */
    STAGE_DOWNTOWN = 0x05,              /* st05, ST05.BIN, label "Downtown" */
    STAGE_CITY_HALL = 0x06,             /* st06, ST06.BIN, label "City Hall" */
    STAGE_ATTRACT_DEMO = 0x07,          /* st07, ST07.BIN, label "STAGE7": the attract demo */
    STAGE_UPTOWN = 0x08,                /* st08, ST08.BIN, label "Uptown" */
    STAGE_RUINS = 0x09,                 /* st09, ST09.BIN, label "Ruins": the Kattelox Island underground ruins */
    STAGE_CLOZER_WOODS_SUB_GATE = 0x0A, /* st0a, ST0A.BIN, label "Clozer Woods": the Clozer Woods sub-gate */
    STAGE_LAKE_JYUN = 0x0B,             /* st0b, ST0B.BIN, label "Lake Jyun" */
    STAGE_SOUTH_CARDON = 0x0C,          /* st0c, ST0C.BIN, label "South Cardon" */
    STAGE_BOAT_SHOP = 0x0D,             /* st0d, ST0D.BIN, label "Boat Shop" */
    STAGE_CARDON_RUINS = 0x0E,          /* st0e, ST0E.BIN, label "Cardon Ruins" */
    STAGE_CITY_HALL_RETURN = 0x0F,      /* st0f, ST0F.BIN, label "City Hall": the City Hall return room */
    STAGE_YASS_PLATEAU = 0x10,          /* st10, ST10.BIN, label "Yass Plateau" */
    STAGE_CLOZER_WOODS = 0x11,          /* st11, ST11.BIN, label "Clozer Woods" */
    STAGE_OLD_CITY_SOUTH_GATE = 0x12,   /* st12, ST12.BIN, label "Main Gate": the Old City south gate */
    STAGE_CLOZER_RUINS = 0x13,          /* st13, ST13.BIN, label "Clozer Ruins" */
    STAGE_LAKE_RUINS = 0x14,            /* st14, ST14.BIN, label "Lake Ruins" */
    STAGE_EPILOGUE = 0x15,              /* st15, ST15.BIN, label "STAGE15": the epilogue */
    STAGE_FLUTTER_FLIGHT = 0x16,        /* st16, ST16.BIN, label "STAGE16": the Flutter's flight before the air battle */
    STAGE_AIR_BATTLE = 0x17,            /* st17, ST17.BIN, label "STAGE17": the air battle */
    STAGE_FLUTTER_TAKEOFF = 0x18,       /* st18, ST18.BIN, label "STAGE18": the Flutter's takeoff */
    STAGE_OLD_CITY = 0x19,              /* st19, ST19.BIN, label "Old City" */
    STAGE_MAIN_GATE = 0x1A,             /* st1a, ST1A.BIN, label "Main Gate" */
    STAGE_CARDON_FOREST_FLUTTER = 0x1B, /* st1b, ST1B.BIN, label "Cardon Forest": where the takeoff scene leads (area 6 holds the Flutter) */
    STAGE_ART_MUSEUM = 0x1C,            /* st1c, ST1C.BIN, label "Uptown": the Kattelox Art Museum */
    STAGE_SUB_CITY = 0x1D,              /* st1d, ST1D.BIN, label "Sub-City" */
    STAGE_ENDING = 0x1E,                /* st1e, ST1E.BIN, label "STAGE1E": the ending */
    STAGE_COUNT = 0x1F
};

/* The halfword at Game_stage read as one value (some tests do: `*(u16 *)Game_stage == ...`): the stage byte, then the area byte
 * (Game_work +0x51, D_800C1B61) above it, little-endian. */
#define STAGE_AREA(stage, area) ((stage) | ((area) << 8))

#endif
