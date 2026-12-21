# Unused SUPPORT byte-load helper

The FUNCTIONAL census lists the `static inline sup_ld8` in
`src/ovl/support/support_screen.c` as `untested` with the evidence `not called`.
The helper has internal linkage and no call or address-taking reference after
its definition, including in the weapon-menu gauge draw `func_801DA7DC`.
No function table takes its address.

The four occurrences in the earlier `func_801D9C74` draw expand the
function-like macro defined above that draw. The source undefines the macro
before declaring the inline function, so those occurrences cannot reach the
inline helper. Both draw functions have registered equivalence fixtures.
The unused inline definition accounts for the remaining census row.
