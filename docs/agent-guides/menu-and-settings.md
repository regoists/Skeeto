# Menu and settings rules

These rules apply to the numbered in-game settings menu. Custom main-menu UI, ESC UI, and HUD have separate config and input gating. Read the target page, input path, and save path together.

## Adding a menu page

1. Register the next ID in `menu/shell/skeeto_menu_page_ids.inl`; do not renumber existing pages to fill gaps. These IDs are not INI values.
2. Declare the page once in `menu/shell/skeeto_menu_routes.inl`: row tables, key, adjust, page count, move operation, layout preview and paint. Paint, digit input, `- / +`, page count, HUD movement, preview and search all expand from that row; do not add a page case anywhere else. A feature header also needs an include in `skeeto_menu_paint_engine.cpp` and `skeeto_menu_route_dispatch.cpp`.
3. Keep rows in one ordered table. Use `MenuRowPages` for the count, `MenuRowBegin` / `MenuRowEnd` / `MenuRowDigit` to paint and `MenuRowAt(table, subpage, digit)` for input, so inserting or moving a row changes only the table. Switch on the row's action, never on the digit. Do not add dual-write exceptions or raise registry ceilings. Persisted `current.hud` action IDs are independent of visual order.
4. Search reads row tables from the route's table list. `CATALOG_EXCLUDE` in `tools/generate_menu_discovery.py` is only for tables without stable localized row labels in either the descriptor or painter; dynamic row numbers alone do not qualify. A table without such labels fails generation.

## Numbered interaction and layout

- Navigate only through `MenuNavigate(page, sub)` (`menu/shell/skeeto_menu_navigate.h`), including page back/return, subpage entry and same-page subpage clamps. It owns page, subpage, choice focus, nav/radar selection and the search highlight; `tools/tests/test_menu_navigation_owner.py` fails on any other write of `g_menuPage` / `g_menuSub`. Leaving through `0` lands on the return-stack frame when there is one; the handler target only applies without it. Entering a page from another page is a fresh visit: the feature owner clears drill-down state that the page ID does not record. A same-page subpage change keeps that state. Search opens and highlights; it does not replay the previous visit's detail.
- Give a movable screen HUD its move operation in the route (`&MenuMovePx<Nudge>` applies the global pixel step once). Independent pixel editors use `HudPositionStep(fast, largeStep)` once before converting to stored coordinates. Keep zoom and percentage-based controls separate. Left/Right page multi-page menus. A movable page with more than one page needs a visible localized position-edit entry and exit: normal Left/Right only turns the page, and arrows move the HUD only while that edit mode is active. Single-page movable pages keep the existing arrow shortcuts. Use `MenuSetPositionEditing` for the modal entry and exit. Navigation cancels that mode and releases any held movement.

- Use up to nine numbered items per page, filling preceding pages first. Group titles do not count. Reordering changes the descriptor, not separate paint and key lists. A parent has one white settings entry (`【进入设置】`); put toggles in the subpage, normally first. Use `【进入说明】` for read-only pages and no marker in the root. Localize both.
- Digits toggle booleans or run actions directly. For editable values, a digit selects/deselects the row; `- / +` wraps choices and clamps numbers. Enter with no selection and clear it on another action, page turn, back, or close. A one-value page can adjust directly if it advertises the keys. Use `MenuSelectChoice`, `MenuChoiceDigit`, `MenuChoiceLabel` / `MenuAdjustLabel` and the route's `adjust(int dir)` operation; keyboard equals and numpad plus use the same increment path. Use `MenuShortcutLabel` for a row whose translated text already describes modifier shortcuts. Keep adjustment effects and save timing in the page owner.
- Keep the number, label, value, and action together. Reuse shared on/off and unavailable colors; normal option text uses `cText`. The shared renderer highlights the localized adjustment hint and active `<` in orange. Keep left/right paging in the shared footer and do not advertise competing shortcuts. Free Mix shows a four-channel summary above a plain numbered list, shows a red up/down category hint as its first content row, and V for explicit preview or audition; keep icon, audio, volume, and throw settings on the Hit Feedback parent menu rather than duplicating them in Free Mix.
- Preserve save timing, click sounds, target page and subpage, and dirty marks. Empty/unknown actions do not fall through; unavailable paint clears any previous row text. Compare deadline deltas with `(LONG)(now - deadline)` for tick wrap.
- Prefer short, visible labels and grouped shortcuts to repeated hints. Explain only non-obvious results, irreversible effects, file placement, or real local-server limits. Do not use “本地” to mean client-side. Verify glyphs; avoid `±`, which renders as `?` in game.
- For engine commands without `CLIENTCMD_CAN_EXECUTE`, use the existing `UnlockConCommand` / `EngClientCmdUnrestricted` route where appropriate; basic `EngClientCmd` can silently drop them.

### Rows that do not come from a route table

These keep their own digit mapping because the row set is not a fixed descriptor list. Key handler and painter must read the same source.

| Pages | Required behavior |
| --- | --- |
| Root, main-menu setup, ESC setup, custom HUD hub, FPB, overlay editors, hit-feedback | Own item tables with their own paging size; digit is the table position. |
| Navigation display and route pages | Row arrays hold a navigation setting index or an action row (`kNavRow*`). |
| Chat UI, console UI | Rows are the native UI descriptors of the current target; the step between categories skips hidden entries. |
| Safe music, supply radar, plugin pages, feedback picker, search results | Rows come from a runtime list (catalog, plugins, query). Search keeps `[1] 修改关键词`. |
| World notice settings | `[1]` enables the entry that opened the page; style rows depend on the page variant (`WorldNoticeMenuStyleBadge`, interaction bar style), and the crown page has two. |
| Local character pick | `1`–`8` are the survivor character slots. |
| Disclaimer, philosophy, FPB diagnostics | Read-only; only `0` acts. |

## Search and localization

- List shared tables on every route that paints them. A row may refer to a stable setting ID, but its index is only its display position. Check uniqueness and range instead of pinning positions. The behavior fixture reverses the tables, including the minimap, radar and volume adapters.
- Keep search targets usable without a previous visit. Bot names highlight the role row on the parent page. The role-specific editor, live kill-counter line labels and the style-dependent ammo position/reset action do not have stable standalone search targets.
- The root search catalog is generated, not hand-edited. Match names, descriptions, paths, and aliases; exclude internal diagnostics, plugin menus, and dynamic asset names. Do not add a parallel feature overview. Show name, purpose, and path; keep at most five results (less if constrained) and `[1] 修改关键词`. Selecting navigates and highlights; it never executes the setting. Back retains query and page.
- Text input uses an exclusive ticket. Consume/cancel only that ticket; cancel on close or page leave, but preserve an active transaction while temporarily parked. Evaluate on confirmation and invalidate page text cache on changed results, page, language, or font. Search state is not saved.
- Use `UiText` / `UiTextEntry` for Chinese and `skeeto_ui_en.inc` for English; match formatter types and remove unused entries. `NavItem0` is the only intentional blank. For SkeetoScript descriptions ending in `，即 <name>`, translate the name only and retain the number, marker, and state.

## Persistence

- Route dispatch holds saves for one key or adjust (`MenuActionSave`), so a handler may call `SaveSettings()` wherever an action changes a setting and the file is written once, after the handler returns. A deferred edit calls `RequestDeferredSettingsSave` or its owner's schedule instead. Selecting a row, opening a page, searching and painting never save. An immediate save writes all current values, including an outstanding deferred edit.
- Ordinary settings use `skeeto_setting.ini`; main-menu layout, appearance, and switches use `left4dead2/skeeto/mainmenu/current.hud`. Main-menu schemes do not include other modules. Installers never ship a user INI.
- Each supported key has one owner. Declare a plain bool or int as one row in that owner's `SkeetoSettingsField` table (`settings/skeeto_settings_fields.h`): the row is its key, storage, range and place in the file, and the storage's initializer is its default. Keep a custom load or save callback only for strings, lists, masks, derived values, retired keys and generated groups. A module with a save, load or custom field write must publish the keys it writes or accepts, including generated families, aliases, legacy inputs and keys absent from default output. Enumerate supported suffixes from the owner definitions. An ignored suffix does not reserve a key. Registration compares those claims case-insensitively and rejects a second owner. After changing keys or saved bytes, run `test_settings_ownership.py --write-keys`, then build and run `test_settings_bytes.py --write-golden`, and review both diffs.
- Register one module owner for save/load; independent defaults run before keys, ordered initialization and runtime cleanup remain in LoadBegin/End or existing preparation. A rejected registration disables INI replacement. Preserve values for existing supported keys and use defaults for missing keys. Test round trips through the actual file reader, including line endings, not only direct callbacks with clean tokens.
- Atomically replace via a same-directory temp file; on read or write failure preserve the original. Keep supported keys and user comments only. No backup is created; the only historical backup removed is `skeeto_setting.ini.before-key-cleanup.bak`. Match multi-line `fprintf` format and arguments; C4477/C4473 are build failures.
- When removing an option, check the descriptor, input, copy, INI load/save/migration, live state and cleanup, then search for remaining live references. Do not edit unrelated historical docs.

### Hit-feedback settings

- Free Mix (`skeeto_feedback_picker`) sets `ci_kill_voice_id` and `si_kill_voice_id` separately. `follow` uses the channel's icon pack; `off` mutes only its kill voice. Use same-channel IDs. A missing pack/event follows normal fallback; explicit mute, nonlethal audio, and channel switches remain distinct.
- Throw callout replacement lives under Independent Feedback and defaults off. Use named `throw_molotov`, `throw_pipe`, or `throw_vomitjar` in the common-infected voice pack. Replace only a confirmed local speaker and throw. On the sentence-audio route, silence the stock line only after the matching replacement has been submitted. Preserve stock speech when the speaker, throw, or replacement cannot be matched. Do not replace teammate speech, shared Tank callouts, or throwable release/impact/explosion audio. For pack fields and voice-list eligibility, use the [asset-authoring Skill](../../.agents/skills/skeeto-hit-feedback/SKILL.md).
- CF Bio/Challenge (`skeeto_cf_hud`) defaults off and leaves normal streak audio unchanged. Listen hosts use the existing damage-event listener, not VScript. Remote scoring uses available checkpoints and attribution estimates, not an authoritative damage report; the optional pack supplies art and sounds only.

## Verify

- Regenerate with `python tools/generate_menu_discovery.py` (also part of the build). Run `tools/tests/test_menu_registry.py`, `tools/tests/test_menu_discovery.py`, and `tools/check_ui_text.py` through Python for menu, copy, or catalog changes.
- For rows, digits, `- / +`, movement or save timing, run `tools/tests/test_menu_behavior.py`. It drives every route through the production lookup, painter and handlers, and derives its pages from the route list.
- For search/navigation or text input changes, also select `tools/tests/test_menu_discovery_navigation.py` and the `tools/tests/test_mainui_services.bat` batch fixture as applicable; for custom HUD use `tools/tests/test_custom_hud_menu.py`. Live focus, IME, readability, and binding behavior need separate authorized verification.
