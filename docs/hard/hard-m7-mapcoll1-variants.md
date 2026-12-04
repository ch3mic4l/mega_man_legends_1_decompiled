# Map probe bodies that are byte-identical except for the point copy (m7-mapcoll1fix1 r1)

Each body below replaces the function of the same name in `src/main/game_800485E4.c`. They copy the 8-byte point directly, which
overlaps when a caller passes scratchpad 0xBC, so they need `PS1_COPY_OVERLAP` in place of the first copy line before they can be
promoted (question MC-Q1, `hard-m7-mapcoll1.md`). Measured by name: 3, 4 and 12 differing lines, all address shifts.

## func_80048EA4

```c
s32 func_80048EA4(u8 *pos, s32 *vec, s32 dy, u32 cls) {
    typedef struct { u16 x1, x0, z1, z0, y1, y0; } Extents; /* what Map_set_probe_vector writes at 0x124 */
    PS1_LAYOUT(Extents, 12);
    s16 box[6];  /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3];  /* the cell record's position */
    s32 best = 0x7FFF;
    s32 n, prev, k, flip;

    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)pos;
    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    Map_set_probe_vector((Vec3i *)vec);
    flip = (Pool_class_of_id(cls) == 0) << 15;
    do {
        prev = best;
        k = n;
        while (k-- != 0) {
            s32 tile = Map_tile_by_index(((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k]);

            if (tile <= 0) {
                if (((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k] == Map_cell_index(MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
                    s32 h = ~((tile & 0x1F00) >> 1) - (s16)((Extents *)MEMMAP_PTR(SCRATCHPAD(0x124)))->y0;
                    if (h < best) {
                        best = h;
                    }
                }
            } else {
                MapCell *rec = PS1_P(MapCell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
                MapChain *chain = PS1_KUSEG_P(MapChain, rec->chain & PSX_TAG_ADDR_MASK);
                MapBox *ent;

                if (rec->flags & 0xFFF) {
                    ent = PS1_P(MapBox, chain->primary);
                } else {
                    ent = PS1_P(MapBox, chain->secondary);
                }
                org[0] = rec->x;
                org[1] = rec->y;
                org[2] = rec->z;
                if (ent->parts != 0) {
                    do {
                        MapPart *part;
                        u32 type;
                        s32 cnt;

                        /* PS1-layout: ent is the 16-byte entry (halfwords +0..+6, part pointer +8, count +0xC), part the 8-byte part (+0..+6) */
                        box[0] = org[0] + ent->x0;
                        box[1] = org[0] + ent->x1;
                        box[2] = org[2] + ent->z0;
                        box[3] = org[2] + ent->z1;
                        part = PS1_P(MapPart, ent->parts);
                        type = part->type;
                        if (type >= 0x100 || PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) == 0) {
                            ent++;
                            continue;
                        }
                        cnt = ent->count; /* PS1-layout */
                        do {
                            if (!(part->flags & (flip ^ 0x8000))) { /* PS1-layout */
                                box[4] = org[1] + part->y0;
                                box[5] = org[1] + part->y1; /* PS1-layout */
                                Map_part_slope_height(box, part->type); /* PS1-layout */
                                if (dy >= 0) {
                                    if (box[4] < best) {
                                        /* best is representable here: box[4] < best <= 0x7FFF. */
                                        s32 floor = ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy;

                                        if (best < floor) {
                                            floor = best;
                                        }
                                        if (floor < box[5]) {
                                            best = box[4];
                                        }
                                    }
                                } else if (box[4] < best && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy < box[5]) {
                                    best = box[4];
                                }
                            }
                            part++;
                        } while (--cnt != 0);
                        ent++;
                    } while (ent->parts != 0);
                }
            }
        }
    } while (best != prev);
    return best + (s16)((Extents *)MEMMAP_PTR(SCRATCHPAD(0x124)))->y0;
}
```

## Map_probe_ceiling

```c
s32 Map_probe_ceiling(SVECTOR *pos, s32 *vec, u32 cls) {
    typedef struct { u16 x1, x0, z1, z0, y1, y0; } Extents; /* what Map_set_probe_vector writes at 0x124 */
    PS1_LAYOUT(Extents, 12);
    s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights */
    u16 org[3]; /* the cell record's position */
    s32 best = -0x7FFF;
    s32 k, flip;

    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)pos;
    k = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    Map_set_probe_vector((Vec3i *)vec);
    flip = (Pool_class_of_id(cls) == 0) << 15;
    while (k-- != 0) {
        s16 *cp = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k];
        s32 tile = Map_tile_by_index(*cp);

        if (tile <= 0) {
            if (*cp == Map_cell_index(MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
                s32 h;
                s32 depth = tile & 0x6000;

                if (depth != 0) {
                    h = tile & 0x1F00;
                    h >>= 1;
                    h = -h;
                    depth >>= 13;
                    h -= depth * 0x180;
                    h++;
                    h -= *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x12C));
                    if (best < h) {
                        best = h;
                    }
                }
            }
        } else {
            MapCell *rec = PS1_P(MapCell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
            MapChain *chain = PS1_KUSEG_P(MapChain, rec->chain & PSX_TAG_ADDR_MASK);
            MapBox *ent;
            if (rec->flags & 0xFFF) {
                ent = PS1_P(MapBox, chain->primary);
            } else {
                ent = PS1_P(MapBox, chain->secondary);
            }
            org[0] = rec->x;
            org[1] = rec->y; /* PS1-layout */
            org[2] = rec->z; /* PS1-layout */
            if (ent->parts != 0) { /* PS1-layout: next part pointer at +8. */
                do {
                    MapPart *part;
                    u32 type;
                    s32 cnt;

                    box[0] = org[0] + ent->x0;
                    box[1] = org[0] + ent->x1;
                    box[2] = org[2] + ent->z0;
                    box[3] = org[2] + ent->z1;
                    part = PS1_P(MapPart, ent->parts);
                    type = part->type;
                    if (type >= 0x100 || PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) == 0) {
                        ent++;
                        continue;
                    }
                    cnt = ent->count;
                    do {
                        if (!(part->flags & (flip ^ 0x8000))) {
                            box[4] = org[1] + part->y0 - ((Extents *)MEMMAP_PTR(SCRATCHPAD(0x124)))->y0;
                            box[5] = org[1] + part->y1 - ((Extents *)MEMMAP_PTR(SCRATCHPAD(0x124)))->y1;
                            if (box[4] < ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy && best < box[5]) {
                                best = box[5];
                            }
                        }
                        part++;
                    } while (--cnt != 0);
                    ent++;
                } while (ent->parts != 0); /* PS1-layout: next part pointer at +8. */
            }
        }
    }
    return best;
}
```

## Map_wall_probe

```c
s32 Map_wall_probe(u8 *pos, s32 *vec, s32 dir, u32 cls) {
    s16 box[6];  /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3];  /* the cell record's position */
    s32 best = (dir & 2) ? 0x7FFF : -0x7FFF;
    s32 n, flip;

    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)pos;
    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    Map_set_probe_vector((Vec3i *)vec);
    flip = (Pool_class_of_id(cls) == 0) << 15;
    while (n-- != 0) {
        s16 cell = ((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n];
        s32 tile = Map_tile_by_index(cell);

        if (tile > 0) {
            MapCell *rec = PS1_P(MapCell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(MAPCOLL_SP_CELLS))) + tile;
            MapChain *chain = PS1_KUSEG_P(MapChain, rec->chain & PSX_TAG_ADDR_MASK);
            MapBox *ent;

            if (rec->flags & 0xFFF) {
                ent = PS1_P(MapBox, chain->primary);
            } else {
                ent = PS1_P(MapBox, chain->secondary);
            }
            org[0] = rec->x;
            org[1] = rec->y;
            org[2] = rec->z;
            while (ent->parts != 0) {
                MapPart *part;
                s32 cnt;

                box[0] = org[0] + ent->x0 - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x126));
                box[1] = org[0] + ent->x1 - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x124));
                box[2] = org[2] + ent->z0 - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12A));
                box[3] = org[2] + ent->z1 - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
                part = PS1_P(MapPart, ent->parts);
                switch (dir) {
                case 0:
                case 2:
                    if (((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vx > box[0] && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vx < box[1]) {
                        break;
                    }
                    goto next;
                case 1:
                case 3:
                    if (!(((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vz > box[2] && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vz < box[3])) {
                        ent++;
                        continue;
                    }
                    break;
                }
                cnt = ent->count;
                do {
                    if (part->flags & (flip ^ 0x8000)) {
                        part++;
                        continue;
                    }
                    box[4] = org[1] + part->y0;
                    box[5] = org[1] + part->y1;
                    Map_part_slope_height(box, part->type);
                    if (box[4] < ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy < box[5]) {
                        switch (dir) {
                        case 0:
                            if (best < box[3] && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vz > box[2]) {
                                best = box[3];
                            }
                            break;
                        case 1:
                            if (best < box[1] && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vx > box[0]) {
                                best = box[1];
                            }
                            break;
                        case 2:
                            if (box[2] < best && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vz < box[3]) {
                                best = box[2];
                            }
                            break;
                        case 3:
                            if (box[0] < best && ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vx < box[1]) {
                                best = box[0];
                            }
                            break;
                        }
                    }
                    part++;
                } while (--cnt != 0);
            next:
                ent++;
            }
        }
    }
    return best;
}
```

