#include "bus/helpers/skeeto_recv_table.h"

#include <cstring>

int FindOffset(RecvTable* table, const char* propName) {
	if (!table || !table->props) return -1;
	auto* props = (uint8_t*)table->props;
	for (int i = 0; i < table->nProps; ++i) {
		uint8_t* prop = props + i * 0x3C;
		const char* vn = *(const char**)prop;
		RecvTable* child = *(RecvTable**)(prop + 0x28);
		int off = *(int*)(prop + 0x2C);
		if (vn && !strcmp(vn, propName)) return off;
		if (child) {
			int c = FindOffset(child, propName);
			if (c >= 0) return off + c;
		}
	}
	return -1;
}

// RecvProp layout (MSVC, size 0x3C): m_pVarName@0, m_pDataTable@0x28, m_Offset@0x2C, m_ProxyFn@0x20
uint8_t* FindRecvProp(RecvTable* table, const char* propName) {
	if (!table || !table->props) return nullptr;
	auto* props = (uint8_t*)table->props;
	for (int i = 0; i < table->nProps; ++i) {
		uint8_t* prop = props + i * 0x3C;
		const char* vn = *(const char**)prop;
		RecvTable* child = *(RecvTable**)(prop + 0x28);
		if (vn && !strcmp(vn, propName)) return prop;
		if (child) {
			uint8_t* c = FindRecvProp(child, propName);
			if (c) return c;
		}
	}
	return nullptr;
}
