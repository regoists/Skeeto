# Numbered menu and settings

Use this guide for the in-game numbered menu and `skeeto_setting.ini`. The main-menu and ESC **setup pages** use the numbered menu. Their custom interfaces have separate input and rendering lifecycles. Main-menu layout, appearance and switches belong to `left4dead2/skeeto/mainmenu/current.hud`. Keep its action IDs independent of page IDs and row order.

Source paths below start at [src/skeeto/core](../../src/skeeto/core/). Run commands from the repository root. Start with the page's [route](../../src/skeeto/core/menu/shell/skeeto_menu_routes.inl), then read its painter, key handler, adjustment handler and settings owner together.

## 1. What the player sees and controls

### Choose the interaction before writing the row

| Row | Number key | Adjustment and feedback |
| --- | --- | --- |
| Boolean | Toggle once | Show the localized state using the shared on/off colors. |
| Editable number | Select, press again to deselect | Clamp on `- / +`. Show units and the current value. |
| Choice of styles, colors, languages or modes | Select, press again to deselect | Wrap in both directions in the displayed order. Keep a choice distinct from an on/off switch even with two values. |
| Subpage | Open at the intended subpage | One white entry with `【进入设置】` or `【进入说明】`. Omit the marker on the root. Put the feature switch inside the settings page, normally first. |
| Explicit action | Execute once | Name the effect, such as reset or preview. Explain destructive effects before activation. |
| Unavailable or empty | No action | Show a muted reason when useful. Clear stale text. Never dispatch an empty slot to a default action. |

**A selection is not an edit.** A number selects a standard editable row without changing its value, applying it or saving it. Only the selected row takes `- / +`. Another action, page turn, back or close clears standard selection. Check the number row and numpad, including equals and keypad plus. A page with one primary adjustable value may also accept bare `- / +` when advertised. Preserve documented modifier shortcuts.

Keep existing explicit reset shortcuts distinct. The volume mixer resets an already selected slider to 100% on a second press. The flashlight brightness row advertises a reset to 0.25. Do not copy those behaviors into ordinary numeric rows. An old digit handler that increments a value is not a precedent.

### Layout and copy

- Choose the position of every new option on the root menu and on each feature subpage. Group related controls together, order them by how players use them, and keep a dependent option near its parent. An empty slot at the end is not a reason to append. Move later rows as needed, keeping general information such as About Skeeto last on the root. Preserve persistent IDs and check both languages, digits, icons, search destinations and Back after reordering.
- Fill up to nine selectable rows before starting another subpage. Section headings consume no digits. Keep number, label, value and action on the same row. Use the shared paging footer. `0` backs out one level or closes the root. Esc closes the menu.
- Use `cText` for ordinary labels and values. The shared renderer colors the localized `- / +` hint and trailing active `<` orange. Use `MenuChoiceLabel` for standard selection, `MenuShortcutLabel` when translated text already includes the shortcut, and `MenuAdjustLabel` with an explicit selection predicate for specialized controls. Add the hint once. Never rely on color alone to show focus.
- Pass `MenuRowStyle` through paint callbacks unchanged. Plain `COLORREF` values are text colors. Use `MenuToggleStyle` for boolean state, `MenuPreviewLabel` for a swatch and `MenuShortcutMark` for a page with its own selection index and built-in hint. Allow the renderer to separate an existing tail when it fits. Never infer a control or selection from color or a localized phrase.
- Keep labels short. Reserve hints for consequences, shortcuts, file locations and real listen-host limits. In Chinese, distinguish client-side from local-server-only. Avoid the unsupported `±` glyph. Keep bracketed numbers in translated formats consistent with the visible digit after reordering.
- Use `UiText` or `UiTextEntry` with the Chinese fallback and matching English in the feature-owned `shared/ui_en/*.inc` file. Match placeholder types and order. Remove unused entries. `NavItem0` is the intentional blank. For SkeetoScript descriptions ending in `，即 <name>`, translate the name only and retain the number, marker and state.
- Free Mix keeps a four-channel summary over a plain numbered list, a red up/down category hint first and V for explicit preview or audition. Icon, audio, volume and throw controls belong to the Hit Feedback parent.

Add a label with `SKEETO_UI(Name, L"English")` on one line. Keep existing order numbers, which preserve the original ID sequence. New labels need no numbers or shared list. Choose the feature that owns the wording and reserve `common.inc` for labels shared across features. Run `python -X utf8 tools/generate_menu_discovery.py` after editing. The compiled `skeeto_ui_en.inc`, ID declarations and menu search catalog are generated together. To resolve a generated file conflict, merge the source edits and regenerate.

To remove a numbered label, replace its entire row with `SKEETO_UI_RETIRED(42)` using its original slot number, including for the last slot. Leave retired slots in place. They keep subsequent IDs stable and use the existing fallback without exporting a token. Delete unnumbered labels directly.

When removing or renaming a feature catalog, preserve its numbered slots and any retirement markers in the remaining sources. Update its includes and review the old `shared/ui_ids/<feature>.generated.h`. Remove that generated file in the same change after checking for local edits. The generator and build reject orphaned headers because their ordinals may now refer to another label.

Use `UiToken` for stored IDs and `UiId::Name` for a translated label. Include `shared/ui_ids/<feature>.generated.h` in each consumer that names a label. Include `shared/skeeto_ui_text.h` alone for language, lookup and types. This keeps a new local ID out of unrelated translation units. A text-only edit changes the compiled English table and any matching search rows, leaving ID declarations untouched. Language selection, lookup and Chinese fallback remain allocation-free. The Win32 table rounds to the next page of pointers, so the inlined index bound changes only when the table outgrows a page.

The numbered menu shell owns its appearance. The numbered menu defaults to RUSH. The custom main menu uses REGALIA and the ESC menu uses BLOOM when their respective theme settings are absent. Keep the theme picker first, followed by layout and palette settings. The second page groups language, typography and key bindings. Preserve explicit selections, including Classic. Keep content and actions in the same page painters for Classic and themed rendering. Add artwork under `menu/shell/art/` and compose it in `MenuChrome`. The numbered menu shares an atlas across pages and replaces it when the theme, UI scale, text height or resource epoch changes. Rasterize button icons at their display size because the procedural Surface texture uses point sampling. Keep real text, shortcuts and wrap measurements live. The standalone philosophy poster keeps its own artwork.

Only a missing settings file or an explicit re-enable of the forced bracket key can queue a default binding. Loading `menu_default_bind=0` from an existing file preserves the player’s key. `MenuBracketBinding` keeps the request in memory until Paint sees the registered menu command. Turning force off cancels a pending request without issuing an unbind.

Theme and layout ownership under `src/skeeto/core/`:

- Register numbered-menu styles in `menu/shell/art/skeeto_menu_themes.h`. The selector and saved range follow the table. Visible menus paint each frame through ISurface, so controls only need to invalidate the data they cache.
- Register main-menu art and labels in `ui_main/art/skeeto_mainui_themes.h`. Match `kMainUiThemeCount` in the layout contract. Use `MainUiFlyoutFor` for both the editor and the live submenu so visible entries determine the same grid and page size.
- Register ESC art and labels in `ui_esc/art/skeeto_esc_atlas.cpp` and match `kEscUiThemeCount` in settings. Append saved actions in `ui_esc/skeeto_escui_actions.h` and give each a label and optional native command in `kEscUiActions`. Contextual icons start after the action IDs.

Keep existing theme and action IDs stable. After adding a theme, check both the editor preview and the saved selection after a reload.

### Paging, movement and focus

| State | Arrow keys | Exit |
| --- | --- | --- |
| Single-page movable HUD | Move the HUD | Back or close |
| Multi-page HUD, browsing | Left/Right only turn pages | Select the localized position editor |
| Menu appearance, free positioning | Move the panel by one screen pixel, or ten with Shift. This is independent of the HUD step. | `0` or the same digit finishes. Changing alignment on page one resets only that axis. |
| Position editor | Move only, with paging hints suppressed | `0` leaves editing on the same subpage before another Back can return to search or the parent |
| Free Mix picker | Its own category and asset navigation | Follow the picker controls |

Keep kill-counter display style on page one and Tank counting on page two. Individual line switches stay on their own page. Use the same position editor contract when another movable HUD grows past nine rows.

## 2. Where the code belongs

### One route and one source of row order

1. For a new page, allocate the next stable ID in `menu/shell/skeeto_menu_page_ids.inl`. Leave existing IDs and gaps alone. Link the parent through its feature table. For a new row on an existing page, start in that table.
2. Put the ordered table, painter and input logic in a feature-owned `menu/pages/skeeto_*_menu.cpp`. Expose the entry points in a small matching header. Forward-declare `struct MenuPagePaint` there and include `menu/shell/skeeto_menu_page_paint.h` in the implementation. Take `MenuPagePaint&` in the painter so both renderers, measurement and fallback follow the same code.
3. In `menu/shell/skeeto_menu_routes.inl` include the owner header once in the `SKEETO_MENU_IMPORT_PAGES` branch. Add one route for each page in the `SKEETO_MENU_ROUTE` branch. Only `skeeto_menu_route_dispatch.cpp` imports all page declarations. Adding a page leaves the dispatcher and panel renderer unchanged.
4. The nine fields are page ID, search tables, digit handler, adjustment handler, page count, move operation, layout preview, menu-only HUD paint demand and a single painter name. Put page-specific drawing and footer calls in that painter. List shared tables on **every** route that paints them. The TAB and chapter style pages share `kPanelStyleMenuItems` and retain different destinations, paths and settings. Use `MenuIgnoreInput` for unused adjustment and `nullptr` for no movement. Keep the two paint flags independent.
5. Run `python -X utf8 tools/generate_core_sources.py` for a new translation unit. Regenerate discovery and typed labels as described in the acceptance checks below. Route order is the search order.

The [supply radar](../../src/skeeto/core/menu/pages/skeeto_supply_radar_menu.cpp) keeps its rows private. Only its header and route appear in the assembly file.

```cpp
// In the declaration branch
#include "menu/pages/skeeto_supply_radar_menu.h"

// In the route branch
SKEETO_MENU_ROUTE(kMenuPageSupplyRadar, (kRadarMainMenuItems), SupplyRadarMenuKey, RadarMenuAdjust,
    RadarMainMenuPageCount(), nullptr, false, false, SupplyRadarMenuPaint)
```

`HudLayoutSubPage()` controls participation in layout preview. `HudMenuCustomPaintPage()` requests HUD paint while the menu is visible and unparked. A large TAB panel can need its own paint without joining peer layout. The owner still controls live activation, sampling, resource lifetime and cleanup. A preview must not enable the feature or start unrelated work.

| Source of rows | Examples | Owner's contract |
| --- | --- | --- |
| Ordered feature table | Root, main-menu and ESC setup, combat information hub, FPB, Hit Feedback, overlay editors | Paint, count, key lookup and search use the same order. A custom count helper alone does not make a page dynamic. |
| Multiple tables or ID mapping | Mixer controls, sliders and auxiliary rows, radar main page, minimap display and route | Map the visible slot to the setting ID or named action. Check bounds, uniqueness and required IDs. Keep empty slots distinct from actions. |
| Runtime list or filtered descriptors | Music files, radar item and layout lists, chat and console fields, plugins, picker, search results | Resolve the same visible item for paint and input. Revalidate identity after a refresh. Ignore stale targets. Preserve the search edit row at `[1] 修改关键词`. |
| Contextual controls or read-only pages | World notice variants, character picker, disclaimer, philosophy, FPB diagnostics | Respect the opening context. World notices enable the originating entry on 1 and expose the applicable styles. Character slots use 1–8. Read-only bodies take no setting actions. |

For ordinary rows, derive count with `MenuRowPages`. For a private table, call it in the page count function and use that function in the route and `ui.PageNav`. The [extension fixture](../../tools/tests/data/menu_extension/skeeto_exercise_hud_menu.cpp) tests a movable page with persistent controls and checks that search and input follow its rows after reordering. Paint the half-open range from `MenuRowBegin` to `MenuRowEnd`, using `MenuRowDigit(i)` and `MenuRenumberItem` for numbered fallback strings. Resolve input with `MenuRowAt(table, g_menuSub, digit)`. Switch on the resolved action. Never store the digit as a setting ID or duplicate row order in a second switch.

### Handle an edit once

The shell dispatches one route per key. Its standard selection is scoped to page, subpage and digit. A feature can share a handler between a digit (`dir == 0`) and an adjustment (`dir == -1` or `+1`). The kill-feed language case illustrates the boundary.

```cpp
case KillFeedMenuAction::CycleSiLang:
    if (!dir) return MenuSelectChoice(digit);
    g_killFeedSiLang = MenuCycleWrap(g_killFeedSiLang, 0, 2, dir);
    break;
```

The adjustment handler passes `MenuChoiceDigit()` back through the same row lookup only when selected. Use `ClampAdd` for bounded numbers and `MenuCycleValue` for an ordered set of presets. Preserve owner-specific invalidation, click sounds and save timing. For commands missing `CLIENTCMD_CAN_EXECUTE`, check the existing `UnlockConCommand` / `EngClientCmdUnrestricted` path.

### Transitions, search and movement

- Use `MenuNavigate(page, sub)` for every page change, return, turn and subpage clamp. It is the sole writer of `g_menuPage` and `g_menuSub`. The shell owns the return stack. A valid frame takes precedence over the handler's fallback parent. Restore the parent subpage, search query, highlight and still-valid specialized selection.
- Give each feature a clear fresh-entry policy. Entering a filter from another page clears old drill-down context. Turning a page within that category keeps it. Never reset detail state every Paint. Returning to a search result must not replay a previous visit's digit.
- Search opens and highlights only. Require a deliberate key to edit. Keep search focus separate from an active adjustment. A role-specific bot editor requires a role, so search highlights the role on the parent. Live kill-counter line names and the style-dependent ammo position/reset action cannot be treated as stable standalone targets.
- Derive both languages, help and breadcrumbs from the same table and painter. Prefer localized descriptor fields. For action-only rows, resolve the label in the correct painter, especially when actions are shared. Check the destination in both directions. Exclude diagnostics, plugin menus and dynamic asset names. Skip only the contextual action if the rest of the table is stable. Reserve `CATALOG_EXCLUDE` for whole tables that lack safe standalone targets. Never edit generated catalog or ID files by hand.
- Feature search and the main menu editor share the game-window Unicode edit control. Enter confirms and Esc cancels after IME composition ends. Suppress menu key edges during editing and on return. Preview only changed queries, keeping the prior query and page until confirmation.
- Preserve up to five search results per page, fewer when space is limited. Show name, purpose and path. Keep the exclusive text-input ticket while parked. Consume or cancel only that ticket and cancel it on close or leave. Invalidate cached text after result, page, language or font changes. Search state stays out of the INI.
- Enter and leave multi-page movement with `MenuSetPositionEditing`. Navigation ends editing. `MenuMovePx<Nudge>` applies the global pixel step once. Independent pixel editors use `HudPositionStep(fast, largeStep)` once before converting coordinates. Keep percentage and zoom steps separate.
- Only the Paint/game path processes movement and its saves. Workers may signal cancellation through `MenuCancelHudHold()`. Cancel on focus loss, park, close, page switch or loss of edit ownership, even if a tick is skipped. Wait for **all four** arrows to be released. Opposing keys are still held. A fresh press moves once, then repeats after 220 ms at 40 ms intervals. Compare deadlines with `(LONG)(now - deadline)` across tick wrap.

### Persistence

The feature owns storage, defaults, validation, apply effects and cleanup. Use one registered owner per supported key. For ordinary values, add fields to that owner's table. The following example uses illustrative names.

```cpp
static bool enabled = false;
static int count = 3;
static const SkeetoSettingsField fields[] = {
    SkeetoField("example_enabled", enabled),
    SkeetoField("example_count", count).Clamp(1, 9),
};
```

- The initializer supplies the default. New active features default off. Register the table once through `SkeetoSettingsRegisterFields`. Independent defaults run before keys. Keep ordered preparation, reconciliation and cleanup in the owner's existing lifecycle. `core/bus/skeeto_settings_session.cpp` coordinates startup and cross-module finalizers. Keep registered modules in project link order to preserve the INI byte order.
- Strings, lists, masks, generated groups, derived and retired inputs may need custom logic. Custom save, load and field writers must supply claims for the additional keys they accept or write, including aliases and keys absent from default output. Generate claims from owner definitions. Do not claim unsupported suffixes. Cross-owner collisions are rejected case-insensitively. A failed registration must block dispatch and file replacement.
- `MenuActionSave` coalesces immediate save requests for one key or adjustment. Call `SaveSettings()` after applying the action or retain the owner's deferred schedule. Selection, painting, opening, searching and ordinary navigation do not save. An immediate save captures pending edits. A deferred request becomes an accepted save when Paint consumes its deadline and publishes the snapshot.
- Run all field and custom writers on the settings owner. Use `SkeetoSettingsSnapshot::Print` for custom lines. Overflow cancels publication. Preserve the currently accepted snapshot when serialization fails. Keep user comments outside the 128 KiB canonical settings buffer.
- Only the startup and worker paths call `SettingsWriterPump`. One buffer is being filled, one can wait, and one can be in flight. Newer full snapshots replace only the waiting one. On failure the worker retries after 1, 5 and 30 seconds, retaining the last bytes for a new edit or a final drain. An orderly worker shutdown closes admission before its last write. Never wait for file I/O in a callback or DLL detach. A forced process exit cannot guarantee completion.
- Use the physical-line reader and preserve supported values and user comments. Missing keys take defaults. Distinguish a missing file from an unreadable or partially read file. Block replacement after read failure. Write a same-directory temporary file and replace atomically. Preserve the original on failure. Do not ship user INIs or create backups. Only remove the historical `skeeto_setting.ini.before-key-cleanup.bak`. Format warnings C4477 and C4473 are build failures.
- When removing an option, check the descriptor, input, translation, claims, load/save or migration, runtime state and cleanup together. Preserve existing bindings, commands and separate file formats. Leave unrelated historical documentation intact.

### Hit-feedback settings

- Free Mix (`skeeto_feedback_picker`) sets `ci_kill_voice_id` and `si_kill_voice_id` separately. `follow` uses the channel's icon pack. `off` mutes only its kill voice. Use same-channel IDs. A missing pack or event follows normal fallback. Keep explicit mute, nonlethal audio and channel switches distinct.
- Throw callout replacement lives under Independent Feedback and defaults off. Use named `throw_molotov`, `throw_pipe`, or `throw_vomitjar` in the common-infected voice pack. When the equipped item has a usable line, suppress only the local survivor’s matching throw speech during preparation and its short delayed tail. Only a verified local projectile may play the pack line, once per projectile handle. Keep the original speech for missing assets and uncertain speakers. Preserve teammate speech, unrelated Tank warnings and throwable release, impact and explosion sounds. For pack fields and voice-list eligibility, use the [asset-authoring Skill](../../.agents/skills/skeeto-hit-feedback/SKILL.md).
- CF Bio/Challenge (`skeeto_cf_hud`) defaults off and leaves normal streak audio unchanged. Listen hosts use the existing damage-event listener. Remote scoring estimates contributions from available checkpoints and attribution data. The optional pack supplies art and sounds only.

## 3. Acceptance and regression checks

Use the smallest matching set below. Run the [project build and deployment checks](../../AGENTS.md#verify-before-reporting) after code changes. See [offline tests](../../tools/OFFLINE_TESTS.md) for prerequisites.

| Change | Run from the repository root |
| --- | --- |
| Menu rows, routes, labels or search | Regenerate with `python -X utf8 tools/generate_menu_discovery.py`, inspect the generated diff, then run `python -X utf8 tools/verify_refactor.py --check catalog --check menu --check ui-text --check menu-routes --check menu-discovery --check menu-navigation --check menu-navigation-owner` |
| Input, layout, movement, or save timing after a fresh build | `python -X utf8 tools/verify_refactor.py --check menu-page-actions --check menu-binding --check hud-move-save --check menu-smoke` |
| Shared input dispatch, pending saves, row reordering or parser ownership | Replace `--check menu-smoke` with `--check menu-behavior` for the exhaustive scenarios. |
| Settings or write failure handling | `python -X utf8 tools/verify_refactor.py --check settings-ownership --check settings-bytes --check settings-save-schedule --check settings-save-failures --check settings-writer` |
| Specialized UI | Select the matching mixer, radar, viewmodel or custom HUD check. For shared text-input services run `cmd /c tools\tests\test_mainui_services.bat`. |

For intended key changes, inspect the ownership diff and use `python -X utf8 tools/tests/test_settings_ownership.py --write-keys`. For intended byte changes, rebuild first and use `python -X utf8 tools/tests/test_settings_bytes.py --write-golden`. Review and rerun checks. Never refresh expected output just to silence a failure.

### What to prove beyond a green build

Use real handlers and compare rendered rows, actual setting changes, destinations and successful writes. A passing route check alone cannot detect a handler that increments on selection or a painter that omits the marker. Add focused assertions for changed controls.

| Scenario | Evidence to collect |
| --- | --- |
| Row insertion and reorder | Try a tenth row at the end, then move it to position two in a temporary tree. Verify the 9+1 split, digit, label, footer, action, search hit and return. Reverse tables including adapters. Verify stable IDs and effects, including adjustment results. Do not pin positions to satisfy a test. |
| Editable row | Capture state and file before the digit. Assert one visible trailing `<`, unchanged value and zero saves. Exercise both directions, boundaries, modifiers and deselection. Check that an unrelated value cannot change. Repeat with numpad input. Probe empty digits on the last page. |
| Search and return | Without resetting globals, search, open, drill down, go back, reopen the same result and act again. Repeat with another query, Esc/reopen, the normal parent and both languages. Verify the category, target and file. Check shared TAB and chapter styles independently. |
| Movable HUD | Add a temporary movable page without host cases. Check global step and Shift once, held arrows, opposite keys, lost focus, no tick while blocked, release/repress, close/reopen and worker passes. Assert no movement while paging and no page change while moving. Check preview, menu-only paint and live demand separately with the feature on/off. |
| Persistence | Exercise a toggle and a bounded integer with missing, valid and out-of-range values. Load twice in one process, save and reload through the real reader. Test LF, CRLF, long lines, collisions in either registration order, deferred edits followed by immediate saves and failed replacement. |

Keep temporary exercises out of the delivered tree. Report offline results, build, deployed DLL identity and live observations separately. Check real font rendering, clipping, IME, focus changes and key bindings in an authorized live session. Do not infer them from an offline paint record.
