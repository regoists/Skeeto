// Applied homepage layout and profile serialization, owned by the Paint host.
#pragma once
#include <cmath>
#include "skeeto_mainui_layout_types.h"
#include "skeeto_mainui_services.h"

static int g_mainUiButtonLimit=256;
static MainUiLayoutSlot g_mainUiLayout[kMainUiLayoutMax]{};
static int g_mainUiLayoutCount=0;
static bool g_mainUiHomeDecor=true;
static bool g_mainUiLayoutRead=false,g_mainUiLayoutBad=false,g_mainUiAccentLineMigrated=false;
static bool g_mainUiLayoutSeen[kMainUiLayoutMax]{};
static int g_mainUiLayoutVersion=0;

bool MainUiActionKnown(int action);
static bool MainUiLayoutActionValid(int action) { return MainUiActionKnown(action); }
// Subpages follow the same hint component visibility as the homepage preset.
static bool MainUiLayoutHasNavigationHint() {
 for(int i=0;i<g_mainUiLayoutCount;++i){const auto& b=g_mainUiLayout[i];if(b.action==935&&b.visible&&b.opacity!=0&&b.parent<0)return true;}
 return false;
}
static void MainUiLayoutReset() {
	MainUiLayoutDefault(g_mainUiLayout,&g_mainUiLayoutCount);g_mainUiHomeDecor=true;
	g_mainUiLayoutRead=false;g_mainUiLayoutBad=false;g_mainUiLayoutVersion=0;g_mainUiAccentLineMigrated=false;
	memset(g_mainUiLayoutSeen,0,sizeof(g_mainUiLayoutSeen));
}
static int MainUiHexDigit(char c) {
	return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;
}
template<class Append> static bool MainUiLayoutSerialize(Append append) {
 bool ok=append("mainmenu_layout_v=1\nmainmenu_layout_count=%d\nmainmenu_layout_decor=%d\nmainmenu_layout_accent_elem=1\n",g_mainUiLayoutCount,g_mainUiHomeDecor?1:0);
 for(int i=0;i<g_mainUiLayoutCount;++i){const auto& b=g_mainUiLayout[i];ok=append("mainmenu_layout_row_%d=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",i,b.id,b.action,b.x,b.y,b.w,b.h,b.visible,b.color,b.opacity,b.font)&&ok;ok=append("mainmenu_layout_parent_%d=%d\n",i,b.parent)&&ok;
  for(int field=0;field<2;++field){const char* text=field?b.parameter:b.title;int length=(int)strlen(text);for(int chunk=0;chunk<(field?8:4);++chunk){char hex[97]{};int n=0;for(int k=chunk*48;k<(chunk+1)*48&&k<length;++k){unsigned c=(unsigned char)text[k];hex[n++]="0123456789ABCDEF"[c>>4];hex[n++]="0123456789ABCDEF"[c&15];}ok=append("mainmenu_layout_%s_%d_%d=%s\n",field?"param":"title",i,chunk,hex)&&ok;}}
 }return ok;
}
// Used by offline serialization fixtures; runtime saves via the module's worker.
static void MainUiLayoutWrite(FILE* f){MainUiLayoutSerialize([&](const char* format,auto... args){return fprintf(f,format,args...)>=0;});}
static bool MainUiLayoutReadLine(const char* line) {
	if (strncmp(line,"mainmenu_layout_",16)) return false;
	g_mainUiLayoutRead=true;
	int v=0,index=-1,chunk=-1,pos=0;
	if (sscanf(line,"mainmenu_layout_v=%d",&v)==1) {g_mainUiLayoutVersion=v;return true;}
	if (sscanf(line,"mainmenu_layout_count=%d",&v)==1) {
		if(v<0||v>kMainUiLayoutMax)g_mainUiLayoutBad=true;else g_mainUiLayoutCount=v;return true;
	}
	if (sscanf(line,"mainmenu_layout_decor=%d",&v)==1) {g_mainUiHomeDecor=v!=0;return true;}
	if (sscanf(line,"mainmenu_layout_accent_elem=%d",&v)==1) {g_mainUiAccentLineMigrated=true;return true;}
	if (sscanf(line,"mainmenu_layout_row_%d=%n",&index,&pos)==1 && pos) {
		if(index<0||index>=kMainUiLayoutMax){g_mainUiLayoutBad=true;return true;}
		MainUiLayoutSlot b=MainUiLayoutBlank();b.parent=g_mainUiLayout[index].parent;int* fields[]={&b.id,&b.action,&b.x,&b.y,&b.w,&b.h,&b.visible,&b.color,&b.opacity,&b.font};
		const char* p=line+pos;
		for(int k=0;k<10;++k) {
			char* end=nullptr;const long n=strtol(p,&end,10);
			if(end==p||n<-100000||(k==7?!MainUiColorValid((int)n):n>100000)||(k<9?*end!=',':*end!='\r'&&*end!='\n'&&*end!=0)){g_mainUiLayoutBad=true;return true;}
			*fields[k]=(int)n;p=end+(k<9?1:0);
		}
		// Metadata may precede geometry: preserve accumulated text chunks.
		memcpy(b.title,g_mainUiLayout[index].title,sizeof(b.title));memcpy(b.parameter,g_mainUiLayout[index].parameter,sizeof(b.parameter));
		g_mainUiLayout[index]=b;g_mainUiLayoutSeen[index]=true;return true;
	}
	pos=0;
	if(sscanf(line,"mainmenu_layout_parent_%d=%n",&index,&pos)==1&&pos){
		char* end=nullptr;long parent=strtol(line+pos,&end,10);
		if(index<0||index>=kMainUiLayoutMax||end==line+pos||parent<-1||parent>=600+kMainUiLayoutMax||(*end&&*end!='\r'&&*end!='\n'))g_mainUiLayoutBad=true;
		else g_mainUiLayout[index].parent=(int)parent;return true;
	}
	pos=0;bool parameter=false;
	if(!(sscanf(line,"mainmenu_layout_title_%d_%d=%n",&index,&chunk,&pos)==2 && pos)) {
		pos=0;parameter=true;
		if(!(sscanf(line,"mainmenu_layout_param_%d_%d=%n",&index,&chunk,&pos)==2 && pos)){g_mainUiLayoutBad=true;return true;}
	}
	if(index<0||index>=kMainUiLayoutMax||chunk<0||chunk>=(parameter?8:4)){g_mainUiLayoutBad=true;return true;}
	char* dst=parameter?g_mainUiLayout[index].parameter:g_mainUiLayout[index].title;
	const int cap=parameter?384:192;const char* p=line+pos;const size_t n=strcspn(p,"\r\n");
	if(n>96||n%2){g_mainUiLayoutBad=true;return true;}
	memset(dst+chunk*48,0,48);
	for(size_t k=0;k<n/2;++k) {
		int a=MainUiHexDigit(p[2*k]),b=MainUiHexDigit(p[2*k+1]);int offset=chunk*48+(int)k;
		if(a<0||b<0||offset>=cap-1||!(a||b)){g_mainUiLayoutBad=true;return true;}
		dst[offset]=(char)((a<<4)|b);
	}
	return true;
}
static bool MainUiLayoutFinalize() {
	if(!g_mainUiLayoutRead)return true;
	bool good=!g_mainUiLayoutBad&&g_mainUiLayoutVersion==1;
	for(int i=0;i<g_mainUiLayoutCount && good;++i) {
		auto& b=g_mainUiLayout[i];good=g_mainUiLayoutSeen[i]&&MainUiLayoutActionValid(b.action)
			&& (!MainUiIsElement(b.action)||b.parent<0)
			&& (MainUiLayoutActionValid(b.id)||b.id>=600&&b.id<600+kMainUiLayoutMax);
		for(int j=0;j<i;++j) if(g_mainUiLayout[j].id==b.id)good=false;
		if(b.title[0]&&!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b.title,-1,b.text,64))good=false;
		for(const wchar_t* p=b.text;*p;++p)if(*p<32||*p==127)good=false;
		MainUiLayoutClamp(b);
		if(b.parameter[0]&&!MainUiLayoutParamValid(b.action,b.parameter))b.parameter[0]=0;
		if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,b.parameter,-1,b.paramText,384)){b.parameter[0]=0;b.paramText[0]=0;}
	}
 int parents[kMainUiLayoutMax]{};
 for(int i=0;i<g_mainUiLayoutCount&&good;++i){parents[i]=-1;if(g_mainUiLayout[i].parent<0)continue;
  for(int j=0;j<g_mainUiLayoutCount;++j)if(g_mainUiLayout[j].id==g_mainUiLayout[i].parent)parents[i]=j;
  if(parents[i]<0||g_mainUiLayout[parents[i]].action!=903)good=false;
 }
 for(int i=0;i<g_mainUiLayoutCount&&good;++i){int at=parents[i],steps=0;while(at>=0){if(at==i||++steps>g_mainUiLayoutCount){good=false;break;}at=parents[at];}}

	if(!good)MainUiLayoutReset();
	// Older saved layouts have no 938 slot; keep the previous hardcoded bar (0,101,46,3).
	if(good){
		bool has=false;for(int i=0;i<g_mainUiLayoutCount;++i)if(MainUiIsAccentLine(g_mainUiLayout[i].action))has=true;
		if(!has&&!g_mainUiAccentLineMigrated&&g_mainUiLayoutCount<kMainUiLayoutMax){
			int id=705;for(int offset=0;offset<kMainUiLayoutMax;++offset){int cand=705+(offset%(kMainUiLayoutMax));bool used=false;for(int i=0;i<g_mainUiLayoutCount;++i)if(g_mainUiLayout[i].id==cand)used=true;if(!used){id=cand;break;}}
			auto& b=g_mainUiLayout[g_mainUiLayoutCount++];b=MainUiLayoutBlank();b.id=id;b.action=938;b.x=0;b.y=101;b.w=46;b.h=3;b.color=-1;b.parent=-1;MainUiLayoutClamp(b);
		}
		g_mainUiAccentLineMigrated=true;
	}
	return good;
}
