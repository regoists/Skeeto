#include "shared/ui_ids/count.generated.h"

const wchar_t* const g_uiEnglishText[kUiTextCapacity] = {
#define SKEETO_UI(id, text) text,
#include "shared/skeeto_ui_en.inc"
#undef SKEETO_UI
};

static constexpr std::size_t TranslatedLabelCount() {
    constexpr bool labels[] = {
#define SKEETO_UI(id, text) true,
#include "shared/skeeto_ui_en.inc"
#undef SKEETO_UI
    };
    return sizeof(labels) / sizeof(*labels);
}
static_assert(TranslatedLabelCount() == static_cast<std::size_t>(UiId::Count));
