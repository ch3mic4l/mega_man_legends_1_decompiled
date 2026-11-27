#ifndef PCBOUNDS5_HOOKS_H
#define PCBOUNDS5_HOOKS_H
#include "wraps.h"
enum { PB5_TRANSITION=680510, PB5_BUSY, PB5_TRON, PB5_UPTOWN, PB5_SLOT_A };
enum { PB5_CLEAR_TRACKING=680520, PB5_SPAWN_LIST, PB5_BOAT_TILE, PB5_BOAT_ENTRY, PB5_BOAT_LOAD };
enum { PB5_RESET=680530, PB5_COUNT };
enum { PB5_PAIR_FLAGS=680540, PB5_PRESERVE_SLOT };
typedef void (*FtPB5Fn)(void);
typedef FtPB5Fn FtPB5Resolve(u32,u32);
extern FtPB5Resolve *ft_hook_pb5_resolve;
enum { PB5_DRAW=680550, PB5_DISP, PB5_BUF_RESET, PB5_FAR, PB5_FOG, PB5_ALLOC };
typedef void *FtPB5Env(int,void *,s32,s32,s32,s32);
extern FtPB5Env *ft_hook_pb5_env;
#endif
