template <class Line, class Rule, class Footer, class OutlineTip>
bool HitFeedbackMenuPaint(Line line, Rule rule, Footer footer, OutlineTip outlineTip,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cSection, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageHitFeedback) return false;
	wchar_t buf[192]{};
	if (g_menuSub == 2) {
		swprintf_s(buf, 192, UiText(UiId::FeedbackPickerPageTitle, L"命中反馈 (3/3)  v%s"), SKEETO_VERSION_W);
		line(10, cTitle, buf);
		rule();
		const int lh = MenuDesignLineH();
		int y = 48;
		wchar_t entry[192]{};
		wcsncpy_s(entry, UiText(UiId::FeedbackPickerEnter, L"[1] 自由组合（独立图标/配音选择） 【进入】"), _TRUNCATE);
		MenuRenumberItem(entry, _countof(entry), 1);
		line(y, cText, entry);
		y += lh;
		wchar_t cfEntry[192]{};
		wcsncpy_s(cfEntry, UiText(UiId::CfHudEntry, L"[2] CF 生化 / 挑战反馈 【进入设置】"), _TRUNCATE);
		MenuRenumberItem(cfEntry, _countof(cfEntry), 2);
		line(y, cText, cfEntry);
		y += lh;
		line(y, cHint, UiText(UiId::FeedbackPickerHint, L"    自由组合：浏览/搜索全部素材，图标与配音可分别选不同包"));
		y = SurfWrapDesign(y + lh, cHint, UiText(UiId::FeedbackPickerHint2,
			L"    自由组合进入后 Tab 切换角色，F 搜索，V 预览/试听，0 返回本页"), MenuHintGap());
		HitFeedbackMenuNoteBottom(y);
		footer();
		return true;
	}
	const auto adjustLine = [&](int y, int digit) {
		const auto color = MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
		line(y, color, buf);
	};
	if (g_menuSub == 1) {
		swprintf_s(buf, 192, UiText(UiId::Text_ddf09c3d, L"命中反馈 (2/3)  v%s"), SKEETO_VERSION_W);
		line(10, cTitle, buf);
		rule();
		const int lh = MenuDesignLineH();
		int y = 42;
		line(y, cSection, UiText(UiId::HitFeedbackHitSection, L"—— 击中反馈 ——"));
		y += lh;
		const wchar_t* hitLabel = UiText(UiId::Text_78a5ae16, L"【特感+普感】");
		if (g_optHitMode == 0)
			hitLabel = UiText(UiId::Text_4ab87984, L"【全部关闭】");
		else if (g_optHitMode == 1)
			hitLabel = UiText(UiId::Text_499b751d, L"【仅特感】");
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 1), hitLabel);
		MenuRenumberItem(buf, _countof(buf), 1);
		adjustLine(y, 1);
		y += lh;
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 2), MenuOnOff(g_optHitHead));
		line(y, MenuToggleRgb(g_optHitHead), buf);
		y = SurfWrapDesign(y + lh, cHint, UiText(UiId::FeedbackHeadHitHint, L"    需要素材包配置 hit_head。本地服优先使用服务端命中部位，远端使用客户端估算。"), MenuHintGap());
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 3), g_optBossHitActiveOnly
			? UiText(UiId::BossHitRecentAttack, L"近期攻击 + 伤害") : UiText(UiId::BossHitAnyDamage, L"造成伤害"));
		MenuRenumberItem(buf, _countof(buf), 3);
		line(y, cText, buf);
		y += lh;
		y = SurfWrapDesign(y, cHint, UiText(UiId::BossHitTriggerHint,
			L"    默认仅近期本地枪击或近战时触发，减少持续燃烧刷提示；切换为造成伤害可恢复原行为。不影响伤害数字和击杀反馈。"), MenuHintGap());
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 4), MenuOnOff(g_optBloodSplat));
		MenuRenumberItem(buf, _countof(buf), 4);
		line(y, MenuToggleRgb(g_optBloodSplat), buf);
		y += lh;
		y = SurfWrapDesign(y, cHint, UiText(UiId::BloodSplatHint,
			L"    击中、击杀、刀杀和爆头击杀时播放血肉音。击中跟随击中反馈，击杀跟随击杀反馈。需要总音效。"), MenuHintGap());
		line(y, cSection, UiText(UiId::HitFeedbackFriendlySection, L"—— 友伤反馈 ——"));
		y += lh;
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 5), MenuOnOff(g_optFf));
		MenuRenumberItem(buf, _countof(buf), 5);
		line(y, MenuToggleRgb(g_optFf), buf);
		y += lh;
		y = SurfWrapDesign(y, cHint, UiText(UiId::Text_c1ac693f, L"    使用客户端收到的真实掉血事件，不靠瞄准方向推断"), MenuHintGap());
		y = SurfWrapDesign(y, RGB(120, 180, 220), UiText(UiId::Text_dab3f710, L"    可自行DIY新增，JSON文件可配置所有路径与规则"), MenuHintGap());
		line(y, cSection, UiText(UiId::HitFeedbackVolumeSection, L"—— 反馈音量 ——"));
		y += lh;
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 6), g_optSfxVol);
		MenuRenumberItem(buf, _countof(buf), 6);
		adjustLine(y, 6);
		y = SurfWrapDesign(y + lh, cHint, UiText(UiId::Text_d3e32b3f, L"    只调命中反馈音效，不影响游戏音量/音乐音量"), MenuHintGap());
		line(y, cSection, UiText(UiId::HitFeedbackLimitSection, L"—— 数量上限 ——"));
		y += lh;
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 7), DlcStyleLimit());
		MenuRenumberItem(buf, _countof(buf), 7);
		adjustLine(y, 7);
		y += lh;
		y = SurfWrapDesign(y, cHint, UiText(UiId::FeedbackJsonLimitHint,
			L"    默认 64，最高 512。修改后返回游戏主菜单生效，不在对局中重新扫描。"), MenuHintGap());
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 8), g_skeetoParticleManifestLimit);
		MenuRenumberItem(buf, _countof(buf), 8);
		adjustLine(y, 8);
		y += lh;
		y = SurfWrapDesign(y, cHint, UiText(UiId::ParticleManifestLimitHint,
			L"    循环：16 / 32 / 48，默认 32。只统计 Skeeto 粒子清单，游戏启动时注册；修改后下次启动生效。平台关闭时不注册。"), MenuHintGap());
		line(y, cSection, UiText(UiId::FeedbackWorkshopSection, L"—— 工坊素材 ——"));
		y += lh;
		swprintf_s(buf, 192, HitFeedbackMenuLabel(1, 9), MenuOnOff(g_optFeedbackWorkshopRecovery));
		MenuRenumberItem(buf, _countof(buf), 9);
		line(y, MenuToggleRgb(g_optFeedbackWorkshopRecovery), buf);
		y += lh;
		y = SurfWrapDesign(y, cHint, UiText(UiId::FeedbackWorkshopRecoveryHint,
			L"    默认关闭。仅用于工坊订阅版很晚才挂上时再补读；本地 addons 不依赖此项。若游戏推迟工坊挂载，可能需返回游戏主菜单。"), MenuHintGap());
		HitFeedbackMenuNoteBottom(y);
		outlineTip(UiText(UiId::Text_465c2dbc, L"← 上一页（←键）"));
		footer();
	} else {
		swprintf_s(buf, 192, UiText(UiId::Text_36c7273e, L"命中反馈 (1/3)  v%s"), SKEETO_VERSION_W);
		line(10, cTitle, buf);
		rule();

		auto srcLabel = [](bool useSiPack) {
			return useSiPack ? UiText(UiId::Text_ece2df2b, L"【使用特感专用素材】") : UiText(UiId::Text_a8730bf5, L"【使用当前普感素材】");
		};
		auto styleNameToWide = [](const char* name, wchar_t* out, int outN) {
			if (!out || outN <= 0) return;
			out[0] = 0;
			wchar_t raw[64]{};
			if (!name || MultiByteToWideChar(CP_UTF8, 0, name, -1, raw, 64) <= 0)
				return;
			int w = 0;
			for (int r = 0; raw[r] && w + 1 < outN; ++r) {
				if (raw[r] == L'\u00B7') {
					out[w++] = L' ';
					if (w + 1 < outN) out[w++] = L' ';
				} else {
					out[w++] = raw[r];
				}
			}
			out[w] = 0;
		};

		const char* ciId = DlcGetSelected("ci");
		const int ciIdx = DlcIndexOfSelected("ci");
		const char* ciNameA = (ciIdx >= 0) ? DlcChannelNameAt("ci", ciIdx) : nullptr;
		wchar_t ciNameW[64]{};
		styleNameToWide(ciNameA, ciNameW, 64);
		if (!ciNameW[0]) wcsncpy_s(ciNameW, ciId && ciId[0]
			? (g_optFeedbackWorkshopRecovery && !HitFeedbackMenuCatalogRecoveryDone()
				? UiText(UiId::FeedbackStyleWaiting, L"等待素材加载") : UiText(UiId::FeedbackStyleMissing, L"未找到素材"))
			: UiText(UiId::StyleOff, L"关"), _TRUNCATE);

		const int siIdx = DlcIndexOfSelected("si");
		const bool siOn = siIdx >= 0;
		const char* siNameA = siOn ? DlcChannelNameAt("si", siIdx) : nullptr;
		wchar_t siNameW[64]{};
		styleNameToWide(siNameA, siNameW, 64);
		if (!siNameW[0]) wcsncpy_s(siNameW, DlcGetSelected("si")[0]
			? (g_optFeedbackWorkshopRecovery && !HitFeedbackMenuCatalogRecoveryDone()
				? UiText(UiId::FeedbackStyleWaiting, L"等待素材加载") : UiText(UiId::FeedbackStyleMissing, L"未找到素材"))
			: UiText(UiId::StyleOff, L"关"), _TRUNCATE);

		line(42, cSection, UiText(UiId::Text_e8edbc11, L"—— 1. 粒子平台 ——"));
		const bool particleEffective = HitFeedbackMenuParticlePlatformEffective();
		if (HitFeedbackMenuParticlePlatformCmdOverride() >= 0)
			swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 1, true),
				MenuOnOff(particleEffective), MenuOnOff(g_optSkeetoParticlePlatform));
		else
			swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 1), MenuOnOff(particleEffective));
		MenuRenumberItem(buf, _countof(buf), 1);
		line(64, MenuToggleRgb(particleEffective), buf);
		int particleHintY = SurfWrapDesign(84, cHint,
			UiText(UiId::Text_b05fe064, L"    菜单保存默认值；启动项 -skeeto_particle_platform 1/0 仅覆盖本次启动"), 0);
		particleHintY = SurfWrapDesign(particleHintY, cHint,
			UiText(UiId::Text_7828a916, L"    匹配粒子清单相对路径particles/skeeto_*.txt，不依赖传统particle_manifest.txt加载粒子，解决粒子平台冲突问题。"), 4);
		const int hitY = particleHintY + 4;

		line(hitY + 0, cSection, UiText(UiId::Text_904721b9, L"—— 2. 总开关 ——"));
		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 2), MenuOnOff(g_optSound));
		MenuRenumberItem(buf, _countof(buf), 2);
		line(hitY + 22, MenuToggleRgb(g_optSound), buf);
		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 3), MenuOnOff(g_optIcon));
		MenuRenumberItem(buf, _countof(buf), 3);
		line(hitY + 42, MenuToggleRgb(g_optIcon), buf);
		line(hitY + 62, cHint, UiText(UiId::Text_c252955c, L"    隐藏全部图标与粒子"));

		if (g_feedbackStreakWindowSec > 0)
			swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 4), g_feedbackStreakWindowSec);
		else
			swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 4, true));
		MenuRenumberItem(buf, _countof(buf), 4);
		adjustLine(hitY + 86, 4);
		line(hitY + 106, cHint, UiText(UiId::Text_cb0c7ca7, L"    超时从第一杀重计；无连杀档位的素材包不受影响"));

		line(hitY + 138, cSection, UiText(UiId::Text_42da727e, L"—— 3. 选素材包 ——"));
		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 5), ciNameW);
		MenuRenumberItem(buf, _countof(buf), 5);
		adjustLine(hitY + 160, 5);
		line(hitY + 180, cHint, UiText(UiId::Text_42889ed1, L"    按数字选中素材包，再用 - / + 切换"));

		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 6), siNameW);
		MenuRenumberItem(buf, _countof(buf), 6);
		adjustLine(hitY + 206, 6);
		line(hitY + 226, cHint, UiText(UiId::Text_584a2c77, L"    关=关闭特感命中/击杀反馈，不跟普感"));
		const int playbackY = SurfWrapDesign(hitY + 246, RGB(255, 70, 70),
			UiText(UiId::FeedbackPackLocalWarning,
				L"建议将 Skeeto 预设素材包的 VPK 放到 left4dead2\\addons\\，不要只靠 addons\\workshop\\ 中的工坊订阅版。"), MenuHintGap()) + 4;

		line(playbackY + 0, cSection, UiText(UiId::Text_51a55f5c, L"—— 4. 特感反馈怎么播 ——"));
		line(playbackY + 20, cHint, siOn ? UiText(UiId::Text_38d6b1f0, L"    （画面与音效可分开选，互不影响）")
			: UiText(UiId::Text_a74e9b45, L"    （先在 [6] 选特感素材包，画面和音效这两项才生效）"));

		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 7), srcLabel(g_optSiVisual));
		MenuRenumberItem(buf, _countof(buf), 7);
		line(playbackY + 44, siOn ? cText : cMuted, buf);
		line(playbackY + 64, cHint, UiText(UiId::Text_eacd0f8a, L"    图标+粒子来源；缺失不借另一套"));

		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 8), srcLabel(g_optSiSound));
		MenuRenumberItem(buf, _countof(buf), 8);
		line(playbackY + 90, siOn ? cText : cMuted, buf);
		line(playbackY + 110, cHint, UiText(UiId::SiSoundEmptyHint, L"    所选来源没有声音时保持静音，不自动借用另一套"));

		swprintf_s(buf, 192, HitFeedbackMenuLabel(0, 9), MenuOnOff(g_optKillFx));
		MenuRenumberItem(buf, _countof(buf), 9);
		line(playbackY + 136, MenuToggleRgb(g_optKillFx), buf);
		line(playbackY + 156, cHint, UiText(UiId::Text_09e31d65, L"    空爆 / 断舌 / Crown 等"));
		HitFeedbackMenuNoteBottom(playbackY + 184);
		outlineTip((g_menuSub <= 0) ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
			: UiText(UiId::Text_465c2dbc, L"← 上一页（←键）"));
		HitFeedbackMenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
		footer();
	}
	return true;
}