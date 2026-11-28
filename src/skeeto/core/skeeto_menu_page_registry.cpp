#include "skeeto_menu_page_registry.h"

static SkeetoMenuPageDesc g_pages[kSkeetoMenuPageMax]{};
static int g_pageN = 0;

bool SkeetoMenuPageRegister(const SkeetoMenuPageDesc& desc) {
	if (desc.pageId < 0 || !desc.name || !desc.name[0]) return false;
	if (g_pageN >= kSkeetoMenuPageMax) return false;
	for (int i = 0; i < g_pageN; ++i) {
		if (g_pages[i].pageId == desc.pageId) {
			g_pages[i] = desc;
			return true;
		}
	}
	g_pages[g_pageN++] = desc;
	return true;
}

const SkeetoMenuPageDesc* SkeetoMenuPageFind(int pageId) {
	for (int i = 0; i < g_pageN; ++i) {
		if (g_pages[i].pageId == pageId)
			return &g_pages[i];
	}
	return nullptr;
}

int SkeetoMenuPageCount() {
	return g_pageN;
}
