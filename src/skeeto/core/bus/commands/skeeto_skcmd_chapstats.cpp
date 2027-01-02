#include "bus/commands/skeeto_skcmd_chapstats.h"
#include "settings/skeeto_chapstats_settings.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "chapstats/skeeto_chapstats_display.h"
#include "chapstats/skeeto_chapstats_score_config.h"

void SkCmd_ChapStatsDown(int*) {
	if (!g_chapStatsSettings.enabled || !g_engine || !EngInGame()) return;
	ChapStatsBeginHold();
}
void SkCmd_ChapStatsUp(int*) {
	ChapStatsEndHold();
}
void SkCmd_ChapStatsScoreReload(int*) {
	if (ChapStatsScoreLoad())
		ConEcho("chapstats: score weights reloaded from skeeto_chapstats_score.ini");
	else
		ConEcho("chapstats: score reload failed (see log)");
}
