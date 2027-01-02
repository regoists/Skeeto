#include "menu/pages/skeeto_hit_feedback_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "clientux/combat/skeeto_particle_manifest.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "skeeto_version.generated.h"
#include "shared/ui_ids/feedback.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_page.h"
#include "settings/skeeto_clientux_settings.h"
#include "clientux/system/skeeto_catalog_precache.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/combat/skeeto_style.h"
#include "shared/skeeto_runtime.h"

bool HitFeedbackMenuKey(int digit) {
	if (g_menuPage != kMenuPageHitFeedback) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const HitFeedbackMenuItem* item = HitFeedbackMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	if (item->targetPage >= 0) {
		MenuNavigate(item->targetPage);
		if (item->action == HitFeedbackMenuAction::OpenFeedbackPicker) FeedbackPickerPreparePage();
		return true;
	}
	switch (item->action) {
	case HitFeedbackMenuAction::ToggleSpecialKill:
		g_optKillFx = !g_optKillFx;
		AttackClearUnusedTrackers();
		Log("menu: killFx=%d", g_optKillFx ? 1 : 0);
		if (g_optKillFx) PrecacheFeedbackSelectionInGame("menu-selection");
		break;
	case HitFeedbackMenuAction::ToggleFriendlyFire:
		g_optFf = !g_optFf;
		if (g_optFf && g_optIcon) PrecacheFeedbackSelectionInGame("menu-friendly-fire");
		Log("menu: ff=%d", g_optFf ? 1 : 0);
		break;
	case HitFeedbackMenuAction::AdjustVolume:
	case HitFeedbackMenuAction::CycleJsonLimit:
	case HitFeedbackMenuAction::CycleParticleManifestLimit:
	case HitFeedbackMenuAction::CycleHitMode:
	case HitFeedbackMenuAction::CycleStreakWindow:
	case HitFeedbackMenuAction::CycleCommonStyle:
	case HitFeedbackMenuAction::CycleSpecialStyle:
	case HitFeedbackMenuAction::CycleBossHitTrigger:
		return MenuSelectChoice(digit);
	case HitFeedbackMenuAction::ToggleBloodSplat:
		HitFeedbackToggleBloodSplat();
		break;
	case HitFeedbackMenuAction::ToggleHeadHit:
		HitFeedbackSetHeadHitEnabled(!g_optHitHead);
		if (g_optHitHead && g_optIcon) PrecacheFeedbackSelectionInGame("menu-head-hit");
		break;
	case HitFeedbackMenuAction::ToggleWorkshopRecovery:
		g_optFeedbackWorkshopRecovery = !g_optFeedbackWorkshopRecovery;
		break;
	case HitFeedbackMenuAction::ToggleThrowVoice:
		g_optCfThrowVoice = !g_optCfThrowVoice;
		if (!g_optCfThrowVoice) CfThrowVoiceInvalidate();
		break;
	case HitFeedbackMenuAction::ToggleParticlePlatform:
		g_optSkeetoParticlePlatform = !g_optSkeetoParticlePlatform;
		Log("menu: skeetoParticlePlatform saved=%d effective=%d cmdOverride=%d (restart required)",
			g_optSkeetoParticlePlatform ? 1 : 0,
			SkeetoParticlePlatformEffectiveEnabled() ? 1 : 0,
			SkeetoParticlePlatformCmdOverride());
		break;
	case HitFeedbackMenuAction::ToggleSound:
		AudioMixerToggleFeedback();
		Log("menu: sound=%d", g_optSound ? 1 : 0);
		break;
	case HitFeedbackMenuAction::ToggleInterruptSound:
		return MenuSelectChoice(digit);
	case HitFeedbackMenuAction::ToggleIcon:
		HitFeedbackToggleIcon();
		Log("menu: icon=%d", g_optIcon ? 1 : 0);
		break;
	case HitFeedbackMenuAction::ToggleSpecialVisual:
	case HitFeedbackMenuAction::ToggleSpecialSound:
		return MenuSelectChoice(digit);
	default:
		return false;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool HitFeedbackMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageHitFeedback) return false;
	const auto* item = HitFeedbackMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	switch (item->action) {
	case HitFeedbackMenuAction::CycleBossHitTrigger:
		g_optBossHitActiveOnly = !g_optBossHitActiveOnly;
		break;
	case HitFeedbackMenuAction::ToggleInterruptSound:
		g_optFeedbackInterruptSound = !g_optFeedbackInterruptSound;
		break;
	case HitFeedbackMenuAction::ToggleSpecialVisual:
		g_optSiVisual = !g_optSiVisual;
		if (g_optSiVisual && g_optIcon) PrecacheFeedbackSelectionInGame("menu-si-visual");
		Log("menu: siVisual=%d", g_optSiVisual ? 1 : 0);
		break;
	case HitFeedbackMenuAction::ToggleSpecialSound:
		g_optSiSound = !g_optSiSound;
		Log("menu: siSound=%d", g_optSiSound ? 1 : 0);
		break;
	case HitFeedbackMenuAction::AdjustVolume:
		AudioMixerEdit(kAudioMixerHit, g_optSfxVol + dir * 10, AudioMixerInput::HitFeedback);
		Log("menu: sfxVol=%d", g_optSfxVol);
		break;
	case HitFeedbackMenuAction::CycleJsonLimit:
		DlcSetStyleLimit(MenuCycleValue(kDlcStyleLimits, DlcStyleLimit(), dir));
		break;
	case HitFeedbackMenuAction::CycleParticleManifestLimit:
		g_skeetoParticleManifestLimit = MenuCycleValue(kSkeetoParticleManifestLimits, g_skeetoParticleManifestLimit, dir);
		break;
	case HitFeedbackMenuAction::CycleHitMode:
		g_optHitMode = (g_optHitMode + dir + 3) % 3;
		Log("menu: hitMode=%d", g_optHitMode);
		break;
	case HitFeedbackMenuAction::CycleStreakWindow:
		HitFeedbackCycleStreakWindow(dir);
		Log("menu: feedbackStreakWindow=%d", g_feedbackStreakWindowSec);
		break;
	case HitFeedbackMenuAction::CycleCommonStyle:
	case HitFeedbackMenuAction::CycleSpecialStyle: {
		const char* channel = item->action == HitFeedbackMenuAction::CycleCommonStyle ? "ci" : "si";
		const char* id = DlcCycleChannel(channel, dir);
		HitFeedbackResetStyleStreaks();
		Log("menu: %sStyle=%s", channel, id);
		PrecacheFeedbackSelectionInGame("menu-selection");
		break;
	}
	default:
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void HitFeedbackMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	swprintf_s(buf, _countof(buf), UiText(UiId::HitFeedbackMenuTitle, L"命中反馈 (%d/%d)  v%s"), g_menuSub + 1,
	    kHitFeedbackMenuPageCount, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 42;
	const int lh = MenuDesignLineH();

	const auto toggle = [&](const wchar_t* label, bool on, MenuRowStyle& color) {
		swprintf_s(buf, _countof(buf), label, MenuOnOff(on));
		color = MenuToggleStyle(on);
	};
	const auto packName = [](const char* channel, wchar_t(&name)[64]) {
		const int index = DlcIndexOfSelected(channel);
		const char* selected = DlcGetSelected(channel);
		const char* text = index >= 0 ? DlcChannelNameAt(channel, index) : nullptr;
		if (text && MultiByteToWideChar(CP_UTF8, 0, text, -1, name, _countof(name)) > 0) {
			for (auto& c : name)
				if (c == L'\u00B7') c = L' ';
			return;
		}
		const wchar_t* fallback =
		    selected && selected[0]
		        ? (FeedbackCatalogAwaitingWorkshop() ? UiText(UiId::FeedbackStyleWaiting, L"等待素材加载")
		                                             : UiText(UiId::FeedbackStyleMissing, L"未找到素材"))
		        : UiText(UiId::StyleOff, L"关");
		wcsncpy_s(name, fallback, _TRUNCATE);
	};

	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const auto* item = HitFeedbackMenuItemAt(g_menuSub, digit);
		if (!item) break;
		const wchar_t* section = nullptr;
		switch (item->action) {
		case HitFeedbackMenuAction::ToggleSound:
			section = UiText(UiId::HitFeedbackGroupMain, L"—— 总设置 ——");
			break;
		case HitFeedbackMenuAction::CycleCommonStyle:
			section = UiText(UiId::HitFeedbackPackSection, L"—— 素材包与特感反馈 ——");
			break;
		case HitFeedbackMenuAction::OpenFeedbackPicker:
			if (digit == 1) section = UiText(UiId::HitFeedbackPackSection, L"—— 素材包与特感反馈 ——");
			break;
		case HitFeedbackMenuAction::OpenCfFeedback:
			section = UiText(UiId::HitFeedbackExtraSection, L"—— 独立反馈 ——");
			break;
		case HitFeedbackMenuAction::CycleHitMode:
			section = UiText(UiId::HitFeedbackHitSection, L"—— 击中反馈 ——");
			break;
		case HitFeedbackMenuAction::CycleBossHitTrigger:
			if (digit == 1) section = UiText(UiId::HitFeedbackHitSection, L"—— 击中反馈 ——");
			break;
		case HitFeedbackMenuAction::ToggleParticlePlatform:
			section = UiText(UiId::HitFeedbackOtherSection, L"—— 其他设置 ——");
			break;
		default:
			break;
		}
		if (section) {
			if (digit != 1) y += 4;
			ui.Line(y, ui.cSection, section);
			y += lh;
		}
		const wchar_t* label = UiText(item->labelId, item->label);
		const wchar_t* hint = nullptr;
		MenuRowStyle color = ui.cText;
		bool choice = false;
		buf[0] = 0;
		switch (item->action) {
		case HitFeedbackMenuAction::OpenFeedbackPicker:
		case HitFeedbackMenuAction::OpenCfFeedback:
		case HitFeedbackMenuAction::OpenDamageNumbers:
			wcsncpy_s(buf, label, _TRUNCATE);
			break;
		case HitFeedbackMenuAction::ToggleSound:
			toggle(label, g_optSound, color);
			break;
		case HitFeedbackMenuAction::ToggleInterruptSound:
			choice = true;
			swprintf_s(buf, _countof(buf), label,
			    g_optFeedbackInterruptSound ? UiText(UiId::FeedbackSoundInterrupt, L"打断播放")
			                                : UiText(UiId::FeedbackSoundOverlap, L"叠加播放"));
			break;
		case HitFeedbackMenuAction::ToggleIcon:
			toggle(label, g_optIcon, color);
			break;
		case HitFeedbackMenuAction::AdjustVolume:
			swprintf_s(buf, _countof(buf), label, g_optSfxVol);
			choice = true;
			hint = UiText(UiId::Text_d3e32b3f, L"    只调命中反馈音效，不影响游戏音量/音乐音量");
			break;
		case HitFeedbackMenuAction::CycleCommonStyle:
		case HitFeedbackMenuAction::CycleSpecialStyle: {
			const bool common = item->action == HitFeedbackMenuAction::CycleCommonStyle;
			wchar_t name[64]{};
			packName(common ? "ci" : "si", name);
			swprintf_s(buf, _countof(buf), label, name);
			choice = true;
			if (!common) hint = UiText(UiId::Text_584a2c77, L"    关=关闭特感命中/击杀反馈，不跟普感");
			break;
		}
		case HitFeedbackMenuAction::CycleStreakWindow:
			if (g_feedbackStreakWindowSec > 0)
				swprintf_s(buf, _countof(buf), label, g_feedbackStreakWindowSec);
			else
				wcsncpy_s(buf, UiText(item->alternateLabelId, item->alternateLabel), _TRUNCATE);
			choice = true;
			hint = UiText(UiId::Text_cb0c7ca7, L"    超时从第一杀重计；无连杀档位的素材包不受影响");
			break;
		case HitFeedbackMenuAction::CycleHitMode: {
			const wchar_t* mode = g_optHitMode == 0   ? UiText(UiId::Text_4ab87984, L"【全部关闭】")
			                      : g_optHitMode == 1 ? UiText(UiId::Text_499b751d, L"【仅特感】")
			                                          : UiText(UiId::Text_78a5ae16, L"【特感+普感】");
			swprintf_s(buf, _countof(buf), label, mode);
			choice = true;
			break;
		}
		case HitFeedbackMenuAction::ToggleHeadHit:
			toggle(label, g_optHitHead, color);
			hint = UiText(UiId::FeedbackHeadHitHint,
			    L"    需要素材包配置 hit_head。本地服优先使用服务端命中部位，远端使用客户端估算。");
			break;
		case HitFeedbackMenuAction::CycleBossHitTrigger:
			choice = true;
			swprintf_s(buf, _countof(buf), label,
			    g_optBossHitActiveOnly ? UiText(UiId::BossHitRecentAttack, L"近期攻击 + 伤害")
			                           : UiText(UiId::BossHitAnyDamage, L"造成伤害"));
			hint = UiText(UiId::BossHitTriggerHint,
			    L"    默认仅近期本地枪击或近战时触发，减少持续燃烧刷提示；切换为造成伤害可恢复原行为。不影响伤害数字和击杀反馈。");
			break;
		case HitFeedbackMenuAction::ToggleBloodSplat:
			toggle(label, g_optBloodSplat, color);
			hint = UiText(UiId::BloodSplatHint,
			    L"    击中、击杀、刀杀和爆头击杀时播放血肉音。击中跟随击中反馈，击杀跟随击杀反馈。需要总音效。");
			break;
		case HitFeedbackMenuAction::ToggleFriendlyFire:
			toggle(label, g_optFf, color);
			break;
		case HitFeedbackMenuAction::ToggleSpecialVisual:
		case HitFeedbackMenuAction::ToggleSpecialSound: {
			choice = true;
			const bool visual = item->action == HitFeedbackMenuAction::ToggleSpecialVisual;
			const bool separate = visual ? g_optSiVisual : g_optSiSound;
			swprintf_s(buf, _countof(buf), label,
			    separate ? UiText(UiId::Text_ece2df2b, L"【使用特感专用素材】")
			             : UiText(UiId::Text_a8730bf5, L"【使用当前普感素材】"));
			if (DlcIndexOfSelected("si") < 0) color = ui.cMuted;
			if (!visual) hint = UiText(UiId::SiSoundEmptyHint, L"    所选来源没有声音时保持静音，不自动借用另一套");
			break;
		}
		case HitFeedbackMenuAction::ToggleSpecialKill:
			toggle(label, g_optKillFx, color);
			hint = UiText(UiId::Text_09e31d65, L"    空爆 / 断舌 / Crown 等");
			break;
		case HitFeedbackMenuAction::ToggleParticlePlatform: {
			const bool effective = SkeetoParticlePlatformEffectiveEnabled();
			if (SkeetoParticlePlatformCmdOverride() >= 0)
				swprintf_s(buf, _countof(buf), UiText(item->alternateLabelId, item->alternateLabel),
				    MenuOnOff(effective), MenuOnOff(g_optSkeetoParticlePlatform));
			else
				toggle(label, effective, color);
			color = MenuToggleStyle(effective);
			hint = UiText(UiId::Text_b05fe064,
			    L"    菜单保存默认值；启动项 -skeeto_particle_platform 1/0 仅覆盖本次启动");
			break;
		}
		case HitFeedbackMenuAction::CycleJsonLimit:
			swprintf_s(buf, _countof(buf), label, DlcStyleLimit());
			choice = true;
			hint = UiText(UiId::FeedbackJsonLimitHint,
			    L"    默认 64，最高 512。修改后返回游戏主菜单生效，不在对局中重新扫描。");
			break;
		case HitFeedbackMenuAction::CycleParticleManifestLimit:
			swprintf_s(buf, _countof(buf), label, g_skeetoParticleManifestLimit);
			choice = true;
			hint = UiText(UiId::ParticleManifestLimitHint,
			    L"    循环：16 / 32 / 48 / 64 / 96 / 128，默认 32。只统计 Skeeto 粒子清单，游戏启动时注册；修改后下次启动生效。平台关闭时不注册。");
			break;
		case HitFeedbackMenuAction::ToggleWorkshopRecovery:
			toggle(label, g_optFeedbackWorkshopRecovery, color);
			hint = UiText(UiId::FeedbackWorkshopRecoveryHint,
			    L"    默认关闭。仅用于工坊订阅版很晚才挂上时再补读；本地 addons 不依赖此项。若游戏推迟工坊挂载，可能需返回游戏主菜单。");
			break;
		case HitFeedbackMenuAction::ToggleThrowVoice:
			if (g_optCfThrowVoice && !g_cfThrowVoiceReady.load(std::memory_order_relaxed)) {
				swprintf_s(buf, _countof(buf), label, UiText(UiId::FeedbackPickerMissingThrows, L"未就绪"));
				color = ui.cMuted;
			} else {
				toggle(label, g_optCfThrowVoice, color);
			}
			hint =
			    UiText(UiId::FeedbackThrowVoiceHint, L"    投出后才播放普感配音包的喊话，缺少对应语音时保留原声。");
			break;
		default:
			continue;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		if (choice) color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, color, buf);
		y += lh;
		if (hint) y = SurfWrapDesign(y, ui.cHint, hint, MenuHintGap());
		if (item->action == HitFeedbackMenuAction::OpenFeedbackPicker)
			y = SurfWrapDesign(y + 4, ui.cHint,
			    UiText(UiId::FeedbackPackLocalWarning,
			        L"建议将 Skeeto 预设素材包的 VPK 放到 left4dead2\\addons\\，不要只靠 addons\\workshop\\ 中的工坊订阅版。"),
			    MenuHintGap());
	}

	MenuNoteBottom(y);
	ui.Footer();
	ui.PageNav(kHitFeedbackMenuPageCount);
}
