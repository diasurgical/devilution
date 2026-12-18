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
- 1.00: `DRLG_L4`, `CheckCursMove`, `CheckInvPaste`, `OperateShrine`, `ParseCmd`, `LoadGame`, `SaveGame`, `GetLevelMTypes`; the rest of what differs is register choice (name padding)
- 1.02-1.04: `CelDraw`/`CelDrawLight`, `mpqapi_alloc_block`'s tail merge, `multi_send_zero_packet`, `multi_event_handler` and `multi_process_network_packets` in 1.02, `Obj_Trap`, `NetInit` in 1.02, `crypt_plr`, `AutoGetItem`, `CalcPlrItemVals`, `SHA1ProcessMessageBlock`, `pfile_get_file_name`
- 1.05 and 1.07: `SHA1ProcessMessageBlock`, `CalcPlrItemVals`, `AutoGetItem`, `OperateShrine`; `SpawnHealer` in 1.07
- 1.08 and Spawn 1.08: `SpawnHealer`, `OperateShrine`, `ParseCmd`
- Hellfire 1.00: `SpawnWitch`'s seeds, `SHA1ProcessMessageBlock`, `CalcPlrItemVals`, `SyncMonsterAnim`
