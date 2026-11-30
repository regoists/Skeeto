// Paint-owned homepage layout, live controls and action dispatch.
const wchar_t* MainUiSlotTitle(const MainUiLayoutSlot& b){
 if(b.id==0&&b.action==916&&!b.text[0])return UiText(UiId::MainUiCreateLobby,L"快速创建大厅");
 if(b.action>=930&&b.action<=937&&b.paramText[0])return b.paramText;
 if(b.text[0])return b.text;
 if(b.action==928){const auto state=SkeetoBackgroundGetPlayback();return !state.available?UiText(UiId::MainUiPlaybackUnavailable,L"MP4 不可用"):state.paused?UiText(UiId::MainUiPlaybackResume,L"继续"):UiText(UiId::MainUiPlaybackPause,L"暂停");}
 if(MainUiIsElement(b.action))return MainUiElementText(b.action);
 if(b.action==218)return UiText(UiId::MainUiExportButton,L"导出主菜单");
 if(b.action==219)return UiText(UiId::MainUiImportButton,L"导入主菜单");
 if(b.action==211)return UiText(UiId::MainUiHudProfiles,L"主菜单方案");
 if(b.id==644&&b.action==904)return UiText(UiId::SkeetoDeveloper,L"Skeeto开发者");
if(b.id==645&&b.action==904)return UiText(UiId::SkeetoOpenSource,L"skeeto开源仓库");
 if(b.id==620&&b.action==903)return UiText(UiId::MainUiRelated,L"Skeeto 相关");
 if(b.id==636&&b.action==905)return UiText(UiId::MainUiAutoexec,L"打开 autoexec.cfg");
 if(b.id==637&&b.action==906)return UiText(UiId::MainUiWorkshopL4d2,L"创意工坊");
 if(b.id==217&&b.action==903)return UiText(UiId::MainUiFavoritesTab,L"收藏服务器");
 if(b.id==621&&b.action==903)return UiText(UiId::MainUiWebPresets,L"常用网页");
 if(b.id==622&&b.action==901)return UiText(UiId::MainUiMapSample,L"地图入口：死亡中心");
 if(b.id==632&&b.action==906)return UiText(UiId::MainUiAssetsSample,L"预设素材包");
 if(b.id==634&&b.action==905)return UiText(UiId::MainUiProfileFolderSample,L"主菜单方案目录");
 if(b.id==635&&b.action==905)return UiText(UiId::MainUiFolderSample,L"打开 cfg 文件夹");
 if(b.action==904){switch(b.id){case 640:return UiText(UiId::MainUiWebSoda,L"汽水查服网页");case 641:return UiText(UiId::MainUiWebMaps,L"三方图下载");case 642:return UiText(UiId::MainUiWebSherlock,L"夏洛克查服网页");case 643:return UiText(UiId::MainUiWebCat,L"猫服查服网页");}}
 return MainUiActionTitle(b.action);
}
COLORREF MainUiSlotColor(int preset) {
	static const COLORREF colors[]={RGB(255,199,86),RGB(105,222,235),RGB(137,224,175),RGB(223,164,245),RGB(255,153,125),RGB(238,240,245),RGB(150,225,210),RGB(145,195,255),RGB(255,145,150),RGB(255,184,125),RGB(190,201,215),RGB(215,229,145)};
	return preset>=0x1000000&&preset<=0x1ffffff?(COLORREF)(preset&0xffffff):preset>=0&&preset<12?colors[preset]:MainUiAccentColor();
}
static MainUiLayoutSlot* MainUiLayoutFind(int id) {
	for(int i=0;i<g_mainUiAppliedLayout.count;++i)if(g_mainUiAppliedLayout.slots[i].id==id)return &g_mainUiAppliedLayout.slots[i];
	return nullptr;
}
static void MainUiHubSelect(int);
static void MainUiGameExecute(int action,const char* parameter){
 MainUiGameSpec v{};if(!MainUiGameSpecValid(action,parameter)||!MainUiGameTokens(parameter,&v)){g_mainUiNotice=2;return;}
 if(action>=911&&action<=915||action==924){const char* prefixes[]={"QuickMatch_","CustomMatch_","FriendsMatch_","GroupServer_","SoloPlay_"};char command[128]{};snprintf(command,sizeof(command),"%s%s",action==924?"FriendsMatch_":prefixes[action-911],v.token[0]);
  if(action==915)MainUiClearExpertPending();
  else if(action==911||action==912||action==913||action==924)MainUiPushExpertDifficulty();
  MainUiOpenNative(command);return;}
 if(action==916){if(v.count==1)MainUiOpenLobbyPreset("coop - - Impossible friends listen");else MainUiOpenLobbyPreset(parameter);return;}
 if(action==917||action==925){MainUiOpenNative(v.token[0]);return;}
 if(action>=919&&action<=921){void* var=CvarFind(v.token[0]);float current=0;if(!var||(CvarFlagsOf(var)&(kFCvarCheat|kFCvarDevOnly|kFCvarHidden))||!CvarReadPair(var,nullptr,&current)||!_finite(current)){g_mainUiNotice=2;return;}
  int next=1;if(action==920){if(current==strtof(v.token[1],nullptr))next=2;}else if(action==921){for(int i=1;i<v.count;++i)if(current==strtof(v.token[i],nullptr)){next=i+1<v.count?i+1:1;break;}}
  char command[192]{};snprintf(command,sizeof(command),"%s %s",v.token[0],v.token[next]);EngClientCmd(command);return;
 }
 char command[384]{};if(action==918){if(v.count==3)snprintf(command,sizeof(command),"z_difficulty %s; map %s %s",v.token[2],v.token[0],v.token[1]);else snprintf(command,sizeof(command),"z_difficulty Impossible; map %s %s",v.token[0],v.token[1]);}
 else if(action==922)snprintf(command,sizeof(command),"playdemo %s",v.token[0]);else return;
 MainUiRestore();g_mainUiFlyout=-1;g_mainUiPressed=-1;EngClientCmdUnrestricted(command);
}
static constexpr int kMainUiCustomItemAction=330;
static constexpr int kMainUiCustomItemMax=22;
static bool MainUiLayoutDispatch(int id) {
	if(g_mainUiPanel!=0)return false;
	auto* b=MainUiLayoutFind(id);if(!b)return false;if(!b->visible)return true;
	if(b->action==903){g_mainUiFlyout=g_mainUiFlyout==12&&g_mainUiCustomMenu==id?-1:12;
		g_mainUiCustomMenu=id;g_mainUiCustomPage=0;g_mainUiFlyAnchor=id;g_mainUiFocus=g_mainUiFlyout<0?id:kMainUiCustomItemAction;g_mainUiPressed=-1;return true;}
	if(b->action==910)return true;
 if(b->action>=911&&b->action<=925){if(!MainUiLayoutParamValid(b->action,b->parameter)){g_mainUiNotice=2;return true;}MainUiGameExecute(b->action,b->parameter);return true;}
	if(b->action>=904&&b->action<=909){
  if(!MainUiLayoutParamValid(b->action,b->parameter)){g_mainUiNotice=2;return true;}
  MainUiHubParameterized(b->action,b->parameter);return true;
 }
 if(b->action==900||b->action==901||b->action==902) {
		if(!MainUiLayoutParamValid(b->action,b->parameter)){g_mainUiNotice=2;return true;}
		char command[512]{},parameter[384]{};if(b->action==902)strcpy_s(command,b->parameter);else {MainUiServerConnectParameter(b->parameter,parameter,sizeof(parameter));snprintf(command,sizeof(command),"%s %s",b->action==900?"connect":"map",parameter);}
		g_mainUiNotice=0;g_mainUiFlyout=-1;if(b->action!=902)MainUiRestore();
		g_mainUiPressed=-1;g_mainUiInputSeed=true;g_mainUiPopupAt=0;EngClientCmdUnrestricted(command);return true;
	}
	{
		// Dispatch one resolved fixed action; never recurse through another slot.
		g_mainUiResolving=true;MainUiDispatch(b->action);g_mainUiResolving=false;
		if(g_mainUiFlyout>=0)g_mainUiFlyAnchor=id;return true;
	}
}
struct MainUiSliderCache {unsigned revision=0,version=0;DWORD readAt=0,lastSendAt=0;MainUiCvarSpec spec{};float value=0,lastSent=0;bool valid=false,available=false,sent=false,initialized=false;wchar_t number[48]{};};
static MainUiSliderCache g_mainUiCvarCache[kMainUiLayoutMax]{};
static MainUiLayoutSlot* MainUiCustomSliderSlot(int action){
 if(MainUiEditorActive()||g_mainUiPanel!=0)return nullptr;
 if(g_mainUiFlyout==12 && action>=kMainUiCustomItemAction && action<kMainUiCustomItemAction+kMainUiCustomItemMax){int count=0,perPage=MainUiCustomPageSize(),wanted=g_mainUiCustomPage*perPage+action-kMainUiCustomItemAction;
  for(int i=0;i<g_mainUiAppliedLayout.count;++i){auto& b=g_mainUiAppliedLayout.slots[i];if(!b.visible||b.parent!=g_mainUiCustomMenu)continue;if(count++==wanted)return b.action==910?&b:nullptr;}return nullptr;}
 auto* b=MainUiLayoutFind(action);return b&&b->visible&&b->parent<0&&b->action==910?b:nullptr;
}
static MainUiSliderCache* MainUiCvarCache(const MainUiLayoutSlot& slot){
 const uintptr_t offset=(uintptr_t)&slot-(uintptr_t)g_mainUiAppliedLayout.slots;if(offset>=sizeof(g_mainUiAppliedLayout.slots)||offset%sizeof(MainUiLayoutSlot))return nullptr;const int index=(int)(offset/sizeof(MainUiLayoutSlot));if(index>=g_mainUiAppliedLayout.count)return nullptr;
 auto& cache=g_mainUiCvarCache[index];if(cache.revision!=g_mainUiTextRevision||!cache.initialized){MainUiCvarSpec spec{};bool valid=MainUiCvarParse(slot.parameter,&spec);
  if(!cache.initialized||valid!=cache.valid||strcmp(cache.spec.name,spec.name)||cache.spec.minimum!=spec.minimum||cache.spec.maximum!=spec.maximum||cache.spec.step!=spec.step){unsigned version=cache.version+1;cache=MainUiSliderCache{};cache.version=version;cache.spec=spec;cache.valid=valid;wcscpy_s(cache.number,L"--");}
  cache.revision=g_mainUiTextRevision;cache.initialized=true;
 }
 if(!cache.valid)return &cache;DWORD now=GetTickCount();if(!cache.readAt||(DWORD)(now-cache.readAt)>=250u){
  cache.readAt=now;void* var=CvarFind(cache.spec.name);float current=0;bool available=var && !(CvarFlagsOf(var)&(kFCvarCheat|kFCvarDevOnly|kFCvarHidden)) && CvarReadPair(var,nullptr,&current) && _finite(current);
  if(available!=cache.available||available&&current!=cache.value||!cache.version){cache.sent=false;cache.available=available;cache.value=current;++cache.version;if(available)swprintf_s(cache.number,L"%.4g",double(current));else wcscpy_s(cache.number,L"--");}
 }return &cache;
}
static bool MainUiCustomSlider(int action){return MainUiCustomSliderSlot(action)!=nullptr;}
static bool MainUiPlaybackSlider(int action){
 if(MainUiEditorActive())return false;
 if(g_mainUiPanel==1)return action==929;
 if(g_mainUiPanel!=0)return false;
 if(g_mainUiFlyout==12&&action>=kMainUiCustomItemAction&&action<kMainUiCustomItemAction+kMainUiCustomItemMax){int count=0,wanted=g_mainUiCustomPage*MainUiCustomPageSize()+action-kMainUiCustomItemAction;for(int i=0;i<g_mainUiAppliedLayout.count;++i){const auto& b=g_mainUiAppliedLayout.slots[i];if(!b.visible||b.parent!=g_mainUiCustomMenu)continue;if(count++==wanted)return b.action==929;}return false;}
 auto* b=MainUiLayoutFind(action);return b&&b->visible&&b->parent<0&&b->action==929;
}
static void MainUiPlaybackDrag(int action,int x,bool final){
 const auto state=SkeetoBackgroundGetPlayback();if(!state.seekable){g_mainUiPlaybackDragId=-1;return;}
 for(int i=0;i<g_mainUiButtonCount;++i){const auto& b=g_mainUiButtons[i];if(b.action!=action)continue;int pad=(b.x1-b.x0)/24;if(pad<4)pad=4;int span=b.x1-b.x0-2*pad;if(span<=0)return;
  double fraction=double(x-b.x0-pad)/span;if(fraction<0)fraction=0;if(fraction>1)fraction=1;g_mainUiPlaybackFraction=fraction;g_mainUiPlaybackDragId=action;
  if(final){SkeetoBackgroundSeek((LONGLONG)(fraction*state.duration));g_mainUiPlaybackDragId=-1;}return;
 }
}
static void MainUiPlaybackStep(int action,int direction){if(!MainUiPlaybackSlider(action))return;const auto state=SkeetoBackgroundGetPlayback();if(state.seekable)SkeetoBackgroundSeek(state.position+direction*50000000LL);}
static void MainUiCustomSliderSet(int action,float fraction,int direction=0,bool throttled=false,bool final=false){auto* b=MainUiCustomSliderSlot(action);if(!b)return;auto* c=MainUiCvarCache(*b);if(!c||!c->available)return;
 const auto& spec=c->spec;double raw=direction?double(c->value)+direction*spec.step:spec.minimum+double(fraction)*(spec.maximum-spec.minimum);
 double steps=floor((raw-spec.minimum)/spec.step+.5);float value=(float)(spec.minimum+steps*spec.step);if(value<spec.minimum)value=spec.minimum;if(value>spec.maximum)value=spec.maximum;
 if(c->sent && c->lastSent==value)return;if(value==c->value)return;DWORD now=GetTickCount();if(throttled&&!final&&c->lastSendAt&&(DWORD)(now-c->lastSendAt)<50u)return;char command[128]{};snprintf(command,sizeof(command),"%s %.9g",spec.name,double(value));EngClientCmd(command);c->sent=true;c->lastSent=value;c->lastSendAt=now;c->value=value;c->readAt=now;++c->version;swprintf_s(c->number,L"%.4g",double(value));
}
static void MainUiCustomSliderDrag(int action,int x,bool final=false){for(int i=0;i<g_mainUiButtonCount;++i){const auto& b=g_mainUiButtons[i];if(b.action!=action)continue;int padding=(b.x1-b.x0)/24;if(padding<4)padding=4;int span=b.x1-b.x0-2*padding;if(span<=0)return;float f=float(x-b.x0-padding)/span;if(f<0)f=0;if(f>1)f=1;MainUiCustomSliderSet(action,f,0,true,final);return;}}
static void MainUiDrawSlot(const MainUiLayoutSlot& b,int x,int y,int w,int h,bool registration,int hoverId,int inputId=-1,int fontOverride=-1,const wchar_t* titleOverride=nullptr) {
	const int id=inputId<0?b.id:inputId;
	if((b.action==910||b.action==929)&&!titleOverride&&h<g_mainUiFontPx[2]+16)h=g_mainUiFontPx[2]+16;
	if(registration){if(g_mainUiButtonCount<kMainUiHitMax)g_mainUiButtons[g_mainUiButtonCount++]={x,y,x+w,y+h,id};return;}
	const bool addonButton=b.action==201||(b.action==917&&!strcmp(b.parameter,"Addons"));
	const int addonState=addonButton&&!MainUiEditorActive()?MainUiAddonsRead():0;
	const bool addonBadge=addonButton&&!MainUiEditorActive()&&addonState!=0&&w>=32&&h>=16;
	const bool enabled=b.action==928||b.action==929?SkeetoBackgroundGetPlayback().available:(!(b.action>=900&&b.action<=925)||b.action==903)||MainUiLayoutParamValid(b.action,b.parameter);
	bool hot=!g_mainUiUnderlay.load(std::memory_order_relaxed)&&(g_mainUiMouseMode?hoverId==id:g_mainUiFocus==id);
	COLORREF accent=MainUiSlotColor(b.color),color=!enabled?RGB(145,155,167):hot||b.color>=0?accent:RGB(244,245,246);
	int alpha=MulDiv(hot?244:216,b.opacity<0?g_mainUiBackdrop:b.opacity,100);
	if(alpha>0){COLORREF backdrop=MainUiBackdropColor(color);SurfColor(GetRValue(backdrop),GetGValue(backdrop),GetBValue(backdrop),alpha);SurfFill(x,y,x+w,y+h);}
	if(hot){SurfColor(GetRValue(accent),GetGValue(accent),GetBValue(accent),255);SurfFill(x,y,x+2,y+h);}
	int size=fontOverride<0?b.font:fontOverride;int f=size==0?2:size==2?3:1;
	int addonTitleWidth=0,addonRadius=h/5,addonGap=g_mainUiFontPx[f]/5;
	if(addonRadius<4)addonRadius=4;if(addonRadius>10)addonRadius=10;if(addonGap<4)addonGap=4;
	const wchar_t* addonCaption=addonBadge?UiText(UiId::MainUiAddonsLoading,L"Loading..."):nullptr;
	int addonReserve=0;
	if(addonBadge){
		// Font resizing reuses HFont: include the text revision to invalidate measured width.
		static unsigned long captionFont=0;static unsigned captionRevision=0;static int captionEpoch=0,captionWidth=0;static const wchar_t* caption=nullptr;
		if(captionFont!=g_mainUiFonts[2]||captionEpoch!=g_sktFontEpoch||captionRevision!=g_mainUiTextRevision||caption!=addonCaption){captionFont=g_mainUiFonts[2];captionEpoch=g_sktFontEpoch;captionRevision=g_mainUiTextRevision;caption=addonCaption;captionWidth=SurfTextWFont(captionFont,caption);}
		addonReserve=addonState<0?addonGap+16:addonGap*2+addonRadius*2+3+captionWidth;
		if(addonReserve>(w-16)/2)addonReserve=(w-16)/2;
	}
	bool arrow=(b.action>=100&&b.action<=108)||b.action==200||b.action==204||b.action==206||b.action==903;
    if(b.action==929&&!titleOverride){
        const auto state=SkeetoBackgroundGetPlayback();int pad=w/24;if(pad<4)pad=4;int span=w-2*pad;
        LONGLONG position=state.position;if(g_mainUiPlaybackDragId==id&&g_mainUiPressed==id)position=(LONGLONG)(g_mainUiPlaybackFraction*state.duration);
        struct TimeText{LONGLONG current=-2,total=-2;unsigned version=0;wchar_t text[64]{};};static TimeText times[2]{};auto& time=times[g_mainUiPlaybackDragId==id&&g_mainUiPressed==id?1:0];
        const LONGLONG current=state.available?position/10000000:-1,total=state.available?state.duration/10000000:-1;
        if(time.current!=current||time.total!=total){time.current=current;time.total=total;++time.version;if(state.available)swprintf_s(time.text,L"%02lld:%02lld / %02lld:%02lld",current/60,current%60,total/60,total%60);else wcscpy_s(time.text,L"--:-- / --:--");}
        MainUiText(g_mainUiFonts[2],x+pad,y+2,color,time.text,span,time.version);
        float fraction=state.duration>0?(float)((double)position/state.duration):0;if(fraction<0)fraction=0;if(fraction>1)fraction=1;
        int rail=y+h-8,cursor=x+pad+(int)(span*fraction);SurfColor(75,85,98,255);SurfFill(x+pad,rail,x+pad+span,rail+3);
        SurfColor(GetRValue(accent),GetGValue(accent),GetBValue(accent),enabled?255:90);SurfFill(x+pad,rail,cursor,rail+3);
        if(state.seekable){SurfColor(244,245,246,255);SurfFill(cursor-2,rail-3,cursor+2,rail+6);}
    }else if(b.action==910&&!titleOverride){auto* c=MainUiCvarCache(b);int pad=w/24;if(pad<4)pad=4;
        int numberWidth=w/3;if(numberWidth<28)numberWidth=28;
        MainUiText(g_mainUiFonts[2],x+pad,y+2,color,MainUiSlotTitle(b),w-2*pad-numberWidth-8);
        if(c)MainUiText(g_mainUiFonts[2],x+w-pad-numberWidth,y+2,c->available?color:RGB(145,155,167),c->number,numberWidth,c->version);
        int railY=y+h-7,span=w-2*pad;float fraction=c&&c->available?(c->value-c->spec.minimum)/(c->spec.maximum-c->spec.minimum):0;if(fraction<0)fraction=0;if(fraction>1)fraction=1;
        SurfColor(75,85,98,255);SurfFill(x+pad,railY,x+pad+span,railY+2);SurfColor(GetRValue(accent),GetGValue(accent),GetBValue(accent),255);SurfFill(x+pad,railY,x+pad+(int)(span*fraction),railY+2);SurfColor(244,245,246,255);int cursor=x+pad+(int)(span*fraction);SurfFill(cursor-2,railY-3,cursor+2,railY+5);
    }else if(b.action==900&&!titleOverride){const wchar_t* name=nullptr;const wchar_t* details=nullptr;unsigned version=0;MainUiServerPresentation(b,&name,&details,&version);
  if(h>=g_mainUiFontPx[2]*2+4){int nf=f;if(g_mainUiFontPx[nf]+g_mainUiFontPx[2]+4>h)nf=2;int top=y+(h-g_mainUiFontPx[nf]-g_mainUiFontPx[2]-2)/2;
   MainUiText(g_mainUiFonts[nf],x+8,top,color,name,w-16,version);MainUiText(g_mainUiFonts[2],x+8,top+g_mainUiFontPx[nf]+2,RGB(180,188,197),details,w-16,version);
  }else MainUiText(g_mainUiFonts[f],x+8,y+(h-g_mainUiFontPx[f])/2,color,name,w-16,version);
 }else MainUiText(g_mainUiFonts[f],x+8,y+(h-g_mainUiFontPx[f])/2,color,titleOverride?titleOverride:MainUiSlotTitle(b),w-(arrow?28:16)-addonReserve,0,&addonTitleWidth);
	if(arrow){SurfColor(GetRValue(accent),GetGValue(accent),GetBValue(accent),160);SurfLine(x+w-14,y+h/2-4,x+w-10,y+h/2);SurfLine(x+w-10,y+h/2,x+w-14,y+h/2+4);}
	if(addonBadge){
		int afterTitle=x+8+addonTitleWidth+addonGap,right=x+w-8;
		if(addonState<0)MainUiText(g_mainUiFonts[2],afterTitle,y+(h-g_mainUiFontPx[2])/2,RGB(180,188,197),L"?",right-afterTitle);
		else {
			// Anchor to the fitted label's actual end, including renamed labels.
			// The measured width comes from MainUiText's existing cache. Keep the
			// fixed eight dots and caption within the actual button's right edge.
			static const int dx[8]={10,7,0,-7,-10,-7,0,7},dy[8]={0,7,10,7,0,-7,-10,-7};
			int radius=addonRadius,dot=radius>=6?3:2,cx=afterTitle+radius+dot/2,cy=y+h/2;unsigned phase=(GetTickCount()/90u)%8u;
			if(cx+radius+dot<=right){
				for(unsigned i=0;i<8;++i){int alpha=96+int((i+8-phase)%8)*22;SurfColor(255,220,96,alpha);int px=cx+dx[i]*radius/10-dot/2,py=cy+dy[i]*radius/10-dot/2;SurfFill(px,py,px+dot,py+dot);}
				int captionX=cx+radius+dot+addonGap;
				MainUiText(g_mainUiFonts[2],captionX,y+(h-g_mainUiFontPx[2])/2,RGB(255,220,96),addonCaption,right-captionX);
			}
		}
	}
}
static void MainUiDrawLayout(bool registration) {
    // Any open flyout owns the screen. Home buttons stay out of both pixels and hits.
    if(g_mainUiFlyout>=0)return;
	float s=(g_mainUiSw-48.f)/1040.f;float v=(g_mainUiSh-48.f)/600.f;if(v<s)s=v;
	auto U=[=](int n){return(int)(n*s+.5f);};int ox=(g_mainUiSw-U(1040))/2,oy=(g_mainUiSh-U(600))/2;
	int mx=0,my=0,hover=-1;
	if(!registration&&g_mainUiMouseMode&&!g_mainUiUnderlay.load(std::memory_order_relaxed)&&MainUiMouse(&mx,&my))hover=MainUiHit(mx,my);
	for(int i=0;i<g_mainUiAppliedLayout.count;++i) {
		const auto& b=g_mainUiAppliedLayout.slots[i];if(!b.visible||b.parent>=0)continue;
        if(MainUiIsElement(b.action)){if(MainUiElementVisible(b.action)){if(b.action==937)MainUiDrawFriends(b,ox+U(b.x),oy+U(b.y),U(b.w),U(b.h),registration);else if(MainUiIsAccentLine(b.action)){if(!registration)MainUiDrawAccentLine(b,ox+U(b.x),oy+U(b.y),U(b.w),U(b.h));}else if(!registration)MainUiDrawElement(b,ox+U(b.x),oy+U(b.y),U(b.w),U(b.h));}continue;}
		MainUiDrawSlot(b,ox+U(b.x),oy+U(b.y),U(b.w),U(b.h),registration,hover);
	}
}
static int MainUiCustomChildren(int* indices) {
 int count=0;for(int i=0;i<g_mainUiAppliedLayout.count;++i)if(g_mainUiAppliedLayout.slots[i].visible&&g_mainUiAppliedLayout.slots[i].parent==g_mainUiCustomMenu)indices[count++]=i;return count;
}
static bool MainUiCustomServerList(){if(g_mainUiCustomMenu==217)return true;for(int i=0;i<g_mainUiAppliedLayout.count;++i)if(g_mainUiAppliedLayout.slots[i].visible&&g_mainUiAppliedLayout.slots[i].parent==g_mainUiCustomMenu&&g_mainUiAppliedLayout.slots[i].action==900)return true;return false;}
static int MainUiCustomPageSize(){if(MainUiCustomServerList())return kMainUiCustomServerPageSize;for(int i=0;i<g_mainUiAppliedLayout.count;++i)if(g_mainUiAppliedLayout.slots[i].visible&&g_mainUiAppliedLayout.slots[i].parent==g_mainUiCustomMenu&&g_mainUiAppliedLayout.slots[i].action==910)return 5;return 9;}
static void MainUiCustomBack() {
 auto* menu=MainUiLayoutFind(g_mainUiCustomMenu);int parent=menu?menu->parent:-1;
 if(parent>=0){g_mainUiCustomMenu=parent;g_mainUiCustomPage=0;g_mainUiFocus=kMainUiCustomItemAction;}
 else {g_mainUiFlyout=-1;g_mainUiFocus=g_mainUiCustomMenu;}g_mainUiPressed=-1;
}
static bool MainUiCustomDispatch(int action) {
 if(action==318){MainUiCustomBack();return true;}
 if(action==320){g_optMainUiServerQuery=!g_optMainUiServerQuery;MainUiSettingsChanged();++g_mainUiTextRevision;return true;}
 if(action==321){MainUiEditorAddServer(g_mainUiCustomMenu);return true;}
 int indices[kMainUiLayoutMax]{};int count=MainUiCustomChildren(indices),perPage=MainUiCustomPageSize();
 if(action==319){g_mainUiCustomPage=(g_mainUiCustomPage+1)%((count+perPage-1)/perPage? (count+perPage-1)/perPage:1);g_mainUiFocus=kMainUiCustomItemAction;return true;}
 if(action<kMainUiCustomItemAction||action>=kMainUiCustomItemAction+kMainUiCustomItemMax)return false;
 int at=g_mainUiCustomPage*perPage+action-kMainUiCustomItemAction;if(at>=count)return true;
 int id=g_mainUiAppliedLayout.slots[indices[at]].id;if(g_mainUiAppliedLayout.slots[indices[at]].action==910)return true;g_mainUiFlyout=-1;
 MainUiLayoutDispatch(id);return true;
}
static void MainUiDrawCustomFlyout(bool registration) {
 auto* menu=MainUiLayoutFind(g_mainUiCustomMenu);if(!menu||menu->action!=903)return;
 int indices[kMainUiLayoutMax]{};int count=MainUiCustomChildren(indices),perPage=MainUiCustomPageSize(),pages=(count+perPage-1)/perPage;
 if(g_mainUiCustomPage<0||g_mainUiCustomPage>=(pages?pages:1))g_mainUiCustomPage=0;
 float s=(g_mainUiSw-48.f)/1040.f;float v=(g_mainUiSh-48.f)/600.f;if(v<s)s=v;
 auto U=[=](int n){return(int)(n*s+.5f);};int ox=(g_mainUiSw-U(1040))/2,oy=(g_mainUiSh-U(600))/2;
 const bool servers=MainUiCustomServerList();
 // Server lists reuse the raised wide 2-column chrome from skeeto_mainui_hub.h (16/1008, list 140, footer 510, 11x2=22).
 int x=ox+U(servers?16:312),y=oy+U(servers?24:122),hover=-1,mx=0,my=0;COLORREF accent=MainUiAccentColor();
 if(!registration){if(!g_mainUiUnderlay&&MainUiMouse(&mx,&my))hover=MainUiHit(mx,my);
  COLORREF backdrop=MainUiBackdropColor(MainUiSlotColor(menu->color));SurfColor(GetRValue(backdrop),GetGValue(backdrop),GetBValue(backdrop),MulDiv(245,g_mainUiBackdrop,100));
  SurfFill(x,y,x+U(servers?1008:728),oy+U(servers?560:558));SurfColor(GetRValue(accent),GetGValue(accent),GetBValue(accent),255);SurfFill(x,y,x+U(3),oy+U(servers?560:558));
  MainUiText(g_mainUiFonts[1],x+U(18),oy+U(servers?40:136),accent,MainUiSlotTitle(*menu),U(servers?984:692));
  if(!count)MainUiText(g_mainUiFonts[2],x+U(18),oy+U(servers?140:192),RGB(180,188,197),UiText(UiId::MainUiCustomEmpty,L"暂无子项；进入编辑模式后新增按钮。"),U(servers?984:692));
 }
 if(servers){
  const int cols=2,gap=24,colW=(984-gap)/2,listY=140,pitch=33,rowH=31;
  for(int i=0;i<perPage&&g_mainUiCustomPage*perPage+i<count;++i){const auto& b=g_mainUiAppliedLayout.slots[indices[g_mainUiCustomPage*perPage+i]];
   const int col=i%cols,row=i/cols;
   MainUiDrawSlot(b,x+U(12+col*(colW+gap)),oy+U(listY+row*pitch),U(colW),U(rowH),registration,hover,kMainUiCustomItemAction+i);}
  const int fy=oy+U(510),btnW=234,btnGap=16;int bx=x+U(12);
  MainUiLayoutSlot chrome=MainUiLayoutBlank();chrome.font=0;chrome.id=320;
  MainUiDrawSlot(chrome,bx,fy,U(btnW),U(32),registration,hover,-1,-1,UiText(g_optMainUiServerQuery?UiId::MainUiQueryOn:UiId::MainUiQueryOff,g_optMainUiServerQuery?L"状态查询：开":L"状态查询：关"));
  bx+=U(btnW+btnGap);chrome.id=321;MainUiDrawSlot(chrome,bx,fy,U(btnW),U(32),registration,hover,-1,-1,UiText(UiId::MainUiAddServer,L"添加服务器"));
  bx+=U(btnW+btnGap);chrome.id=318;MainUiDrawSlot(chrome,bx,fy,U(btnW),U(32),registration,hover,-1,-1,UiText(UiId::MainUiCustomBack,L"返回上级"));
  if(pages>1){bx+=U(btnW+btnGap);chrome.id=319;MainUiDrawSlot(chrome,bx,fy,U(btnW),U(32),registration,hover,-1,-1,UiText(UiId::MainUiCustomNext,L"下一页"));}
 }else{
  for(int i=0;i<perPage&&g_mainUiCustomPage*perPage+i<count;++i){const auto& b=g_mainUiAppliedLayout.slots[indices[g_mainUiCustomPage*perPage+i]];
   MainUiDrawSlot(b,x+U(18),y+U(53+i*(perPage==5?60:36)),U(b.action==910?(b.w<320?b.w:320):692),U(b.action==910?36:perPage==5?56:32),registration,hover,kMainUiCustomItemAction+i);}
  MainUiLayoutSlot back=MainUiLayoutBlank();back.id=318;back.font=0;
  MainUiDrawSlot(back,x+U(18),oy+U(514),U(316),U(32),registration,hover,-1,-1,UiText(UiId::MainUiCustomBack,L"返回上级"));
  if(pages>1){back.id=319;MainUiDrawSlot(back,x+U(380),oy+U(514),U(330),U(32),registration,hover,-1,-1,UiText(UiId::MainUiCustomNext,L"下一页"));}
 }
}
