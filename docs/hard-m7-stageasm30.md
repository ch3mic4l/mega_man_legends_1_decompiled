# m7-stageasm30: stage overlay forms

### func_80101A70 (`st05/text`, 372 B) FUNCTIONAL
The device-free C is 380 B against 372 B, 19 differing lines: addresses for the six blocks and two tiles are formed separately, and the final table-address and store scheduling differs. The prior 372 B match used a one-pass loop as a scheduling device (see `docs/hard-dwaudit.md`). The first block and the five later blocks are separate data objects, so the later calls use `D_8012E7FC` rather than indexing across the first object. The fixture checks call order and arguments, record and tile bytes; a wrong tile-width mutant is rejected. A farm permuter was submitted from the earlier eight-line form; that form indexed across data objects and any result needs the same legality review.

### func_801188C0 (`st05/text_80116F7C`, 784 B) FUNCTIONAL
The defined, device-free form is 788 B against 784 B and 59 differing lines (score 2149): the stack frame, motion update scheduling, signed-byte table lookup and call ordering differ. The earlier 784 B form (`hard-m7-sweep97.md`) used a frame pad and signed shifts; this form uses defined low-word arithmetic and translates the signed table address before reading it. Its fixture models the target's state, collision, allocation and call paths.
