# QuickHUD retail slot recovery v2

Native Font v1 EE build fits GameLoop_ResetSystems and GameLoop_Run, but GameLoop_DrawFrame is 1840 bytes against its 1832-byte slot. Replace the consecutive Hud_Draw and KF4QuickHud_ProbeDraw calls with a single extension wrapper, preserving native HUD drawing even when QuickHUD is hidden. No changes to frame ordering, animation, resources or MEM_END.

Message_GetFontTexture returns a 32-bit address. On the EE ABI, pointers are 32-bit while unsigned long is 64-bit; use a direct u32-to-pointer conversion on MIPS and retain the unsigned long bridge for the LP64 host fixture. Host tests passed on synthetic and original gage/QHUD/font data, including wrapper ordering and hidden HUD passthrough. EE compilation, slot fit and actual GS font appearance remain to be verified.
