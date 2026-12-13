### Comments
- `BUGFIX` known bugs in original (vanilla) code
- `CODEFIX` redundant or clumsy code in the original without a behavioural effect
- `/* */` block comments are things to be fixed/checked
- `FIX_ME` bad data

Code issues (incorrect code that still works)
- Critical sections should be constructors using `CCritSect`
- Some functions/structures have incorrect signing (signed/unsigned BYTE)

Matching leftovers (see [MATCHING.md](MATCHING.md))
- Fused config entries to check in 1.05, 1.07, 1.08 and Spawn 1.08: `SyncMonsterAnim`, `PosOkMonst`, `ParseCmd` in 1.07; `game_2_ui_class`, `pfile_archive_contains_game`, `pfile_get_player_class`/`file_name`, `mainmenu_change_name` in Spawn 1.08; 1.05's multi-`ret` functions
- 1.00-1.04: `CelDraw`/`CelDrawLight`/`CelBlitFrame` (1.00 has no NULL checks; retail reads the frame table in place), 1.00's hero conversion helper (0x4030CB), `mpqapi_alloc_block`'s tail merge, 1.00's WinMain and exception filter, `multi_send_zero_packet`, `control_update_life_mana`, `multi_process_network_packets` (1.02-1.04), `multi_upgrade`/`multi_event_handler`, 1.00's `Obj_Trap` loop, 1.00/1.02's `NetInit`, `crypt_plr` in 1.04
- 1.04: link order, imports, resources and most globals match retail (`OBJS_104`, names shared with 1.00, no `sginfinity`). Left: about 400 functions, `msg.obj`'s `sgLocals` spacing and `player.obj`'s order around `myplr`. 1.02 and 1.03 show the same global layout as 1.04 (the 1.00 names, `player_state` in nthread.cpp, no `sginfinity`), but their `PAD_NAMES` are tuned without it; widening the `VERSION == 104` guards to them needs those retuned
- 1.08: `gmenu_up_down`, `SpawnHealer`, `SHA1ProcessMessageBlock`, `CalcPlrItemVals`
- Hellfire 1.00: the smaller item packets and save structs (`TCmd*Item`, `DItem`, `PkItemStruct`), `AutoGetItem`'s `random_`, `SpawnWitch`'s seeds, `init_archives`, `OperateShrine`'s `ModifyPlrVit`
- Hellfire 1.01: `NetInit` and `diablo_reload_process` frame slots
