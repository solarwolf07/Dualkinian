#ifndef DUO_CHECK_LIST_PROTOTYPE_H
#define DUO_CHECK_LIST_PROTOTYPE_H

// Duo test build: prototype checklist of Kokiri Forest randomizer checks, drawn on the bottom screen.
// Proves we can read per-check collected / in-logic state from SoH's randomizer at runtime.
// Throwaway layout; the real tracker UI comes later (PROJECT_PLAN.md Phase 3).

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __cplusplus
// Appends the checklist's draw commands to *gfxp (call while the Dual Screen HUD framebuffer is bound).
void DuoCheckList_Draw(Gfx** gfxp);
#endif

#ifdef __cplusplus
}
#endif

#endif // DUO_CHECK_LIST_PROTOTYPE_H
