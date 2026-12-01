#pragma once

// Duo build: draws text with the game's own message-box font (nes_font_static, loaded at runtime from the
// player's archive through SoH's Ship_GetCharFontTexture / Ship_GetCharFontWidth) into whatever buffer is
// currently bound. Coordinates are in the native 320x240 space. Glyph cells are 16x16 at scale 1.0.

#include <libultraship/libultra.h>

#ifdef __cplusplus
extern "C" {
#endif

// Sets up the render state for DuoFont_Draw. Call once before a batch of DuoFont_Draw calls.
void DuoFont_Begin(Gfx** gfxp);

// Draws `text` with a drop shadow, its top-left at (x, y). Characters that would end past `maxX` are not
// drawn. Glyphs are clipped to rows [clipTop, clipBottom) in software (no RDP scissor: on the bottom-screen
// framebuffer the renderer places scissors differently from the drawing). Returns the x position after the
// last character drawn.
f32 DuoFont_Draw(Gfx** gfxp, f32 x, f32 y, f32 scale, const char* text, u8 r, u8 g, u8 b, f32 maxX, f32 clipTop,
                 f32 clipBottom);

// Width of `text` at `scale`, in native pixels.
f32 DuoFont_Width(const char* text, f32 scale);

#ifdef __cplusplus
}
#endif
