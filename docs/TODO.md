### Comments
- `BUGFIX` known bugs in original (vanilla) code
- `CODEFIX` redundant or clumsy code in the original without a behavioural effect
- `/* */` block comments are things to be fixed/checked
- `FIX_ME` bad data

Code issues (incorrect code that still works)
- Critical sections should be constructors using `CCritSect`
- Some functions/structures have incorrect signing (signed/unsigned BYTE)

Matching leftovers (see [MATCHING.md](MATCHING.md))
- [What to know first](MATCHING.md#the-versions-that-are-not-identical-yet). These differ in more than registers, the largest differences first
- 1.02: `StartWalk2`, `MAI_Sneak`, `MAI_Snake`, `scrollrt_draw_upper`, `scrollrt_draw_lower_2`, `DrawLine`
- 1.03: `scrollrt_draw_clipped_dungeon_2`, `DeltaLoadLevel`, `MAI_Rhino`
- 1.02 and 1.03: `OperateShrine`, `scrollrt_draw_lower`, `scrollrt_draw_dungeon`, `CelClippedDraw`, `CelClippedDrawSafe`, `MY_PlrStringXY`, `M_TryH2HHit`
- Spawn 1.00: `CheckInvPaste`, `DrawAutomap`, `T_DrawGame`, `scrollrt_draw_upper`, `town_draw_upper`, `town_draw_lower`, `L5roomGen`, `SHA1ProcessMessageBlock`
- Hellfire 1.00: `DRLG_CreateThemeRoom`, `missiles_steal_pots`, `DrawAutomapTile`, `SpawnWitch`, `M_Enemy`, `SHA1ProcessMessageBlock`, `CheckInvPaste`, `GetBookSpell`
