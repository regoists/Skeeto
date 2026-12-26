#include "ui_esc/art/skeeto_esc_art.h"
#include <initializer_list>

namespace skesc::art {
// These are 24-unit stencils. Leave open counters and broad strokes for the
// small editor preview, and keep the silhouette independent of theme tint.
void Icon(Gdiplus::Graphics& g, int key) {
	using namespace Gdiplus;
	SolidBrush ink(Color::White);
	Pen pen(Color::White, 2.2f);
	pen.SetLineJoin(LineJoinRound);
	pen.SetStartCap(LineCapRound);
	pen.SetEndCap(LineCapRound);
	auto path = [&](std::initializer_list<Point> points) {
		g.DrawLines(&pen,points.begin(),static_cast<int>(points.size()));
	};
	auto fill = [&](std::initializer_list<Point> points) {
		g.FillPolygon(&ink,points.begin(),static_cast<int>(points.size()));
	};
	auto bar = [&](int x,int y,int w,int h) { g.FillRectangle(&ink,x,y,w,h); };
	auto disc = [&](int x,int y,int d) { g.FillEllipse(&ink,x,y,d,d); };
	auto ring = [&](int x,int y,int d) { g.DrawEllipse(&pen,x,y,d,d); };
	auto person = [&]() {
		disc(4,3,8);
		g.FillPie(&ink,1,13,14,13,180,180);
	};
	switch (key) {
	case kResume: // Resume
		fill({{6,2},{21,12},{6,22}});
		break;
	case kAudio: // Headphones
		g.DrawArc(&pen,3,3,18,18,180,180);
		fill({{2,11},{7,11},{7,21},{4,21},{2,18}});
		fill({{22,11},{17,11},{17,21},{20,21},{22,18}});
		break;
	case kVideo: // Display
		g.DrawRectangle(&pen,2,4,20,13);
		path({{12,17},{12,20}});
		path({{7,21},{17,21}});
		break;
	case kKeyboard: // Keyboard
		g.DrawRectangle(&pen,2,5,20,14);
		for (int x : {5,9,13,17}) bar(x,8,2,2);
		bar(5,13,2,2); bar(9,13,6,2); bar(17,13,2,2);
		break;
	case kSkeeto: // Cut S
		fill({{8,3},{22,3},{19,7},{9,7},{7,10},{20,10},{18,16},{14,21},
			{1,21},{4,17},{13,17},{15,14},{2,14},{4,8}});
		break;
	case kDisconnect: // Disconnect
		path({{13,7},{13,3},{3,3},{3,21},{13,21},{13,17}});
		path({{9,12},{22,12}}); path({{18,8},{22,12},{18,16}});
		break;
	case kNative: // Native menu
		for (int y : {5,11,17}) { bar(2,y,3,3); bar(8,y,14,3); }
		break;
	case kIdle: // Idle
		person();
		bar(15,4,3,9); bar(20,4,3,9);
		break;
	case kInvite: // Invite
		person();
		path({{14,8},{22,8}}); path({{18,4},{18,12}});
		break;
	case kBoot: // Remove player
		person();
		path({{15,5},{21,11}}); path({{21,5},{15,11}});
		break;
	case kChapter: // Chapter
		fill({{2,5},{11,12},{2,19}});
		fill({{10,5},{19,12},{10,19}});
		bar(20,5,2,14);
		break;
	case kStats: // Achievement cup
		fill({{6,3},{18,3},{17,12},{14,15},{10,15},{7,12}});
		path({{6,5},{2,5},{3,10},{8,12}});
		path({{18,5},{22,5},{21,10},{16,12}});
		bar(10,14,4,6); bar(6,19,12,3);
		break;
	case kAddons: // Add-on package
		fill({{2,7},{12,2},{22,7},{12,12}});
		fill({{2,9},{11,14},{11,23},{2,18}});
		fill({{22,9},{13,14},{13,23},{22,18}});
		break;
	case kCommand: // Console
		path({{3,5},{10,12},{3,19}});
		path({{12,19},{21,19}});
		break;
	case kSlider: // Mixer
		for (int y : {5,12,19}) {
			const int x = y==12 ? 16 : 8;
			bar(2,y-1,20,2); disc(x-3,y-3,6);
		}
		break;
	case kFlyout: // Layers
		fill({{1,8},{12,2},{23,8},{12,14}});
		path({{3,13},{12,18},{21,13}});
		path({{3,17},{12,22},{21,17}});
		break;
	case kPinnedSlider: // Pinned slider
		fill({{6,3},{18,3},{18,6},{16,6},{16,11},{20,14},{20,16},
			{13,16},{12,23},{11,16},{4,16},{4,14},{8,11},{8,6},{6,6}});
		break;
	case kVote: case kNativeVote: // Voting slip
		path({{5,6},{5,3},{19,3},{19,15},{5,15},{5,6}});
		path({{9,9},{11,11},{15,7}});
		path({{3,13},{2,15},{2,21},{22,21},{22,15},{21,13}});
		break;
	case kQuit: // Quit
		g.DrawArc(&pen,3,3,18,18,-54,288);
		path({{12,2},{12,12}});
		break;
	case kDifficulty: // Difficulty stripes
		for (int y : {2,9,16})
			fill({{3,y+4},{12,y},{21,y+4},{21,y+7},{12,y+3},{3,y+7}});
		break;
	case kScenario: // Campaign
		path({{5,3},{5,21}});
		fill({{5,4},{12,2},{16,5},{22,4},{21,14},{15,15},{11,12},{5,14}});
		break;
	case kRestart: // Restart
		g.DrawArc(&pen,4,4,16,16,-145,298);
		fill({{2,2},{10,10},{2,10}});
		break;
	case kLobby: // Lobby
		path({{3,12},{12,4},{21,12}});
		disc(9,10,6);
		g.FillPie(&ink,5,17,14,10,180,180);
		break;
	case kAllTalk: // Voice
		disc(9,2,6); bar(9,5,6,6); disc(9,8,6);
		g.DrawArc(&pen,5,4,14,14,0,180);
		bar(11,18,2,4); bar(7,21,10,2);
		break;
	case kServerInfo: // Server rack
		for (int y : {4,14}) {
			g.DrawRectangle(&pen,3,y,18,6);
			disc(6,y+2,2); bar(12,y+2,6,2);
		}
		break;
	case kCvarPresets: // Preset bank
		path({{3,8},{3,21},{21,21},{21,8},{3,8}});
		bar(6,3,12,2); bar(9,12,6,3);
		break;
	case kBattleReport: // Report
		path({{8,4},{4,4},{4,21},{20,21},{20,4},{16,4}});
		bar(8,2,8,5);
		bar(7,13,2,5); bar(11,9,2,9); bar(15,11,2,7);
		break;
	case kMapInfo: // Map
		path({{2,6},{9,3},{15,6},{22,3},{22,18},{15,21},{9,18},{2,21},{2,6}});
		bar(8,4,2,14); bar(14,6,2,14);
		break;
	case kClock: // Wall clock
		ring(3,3,18);
		path({{12,6},{12,12},{16,14}});
		break;
	case kRoundTimer: // Stopwatch
		ring(4,6,16);
		bar(8,1,8,2); bar(11,3,2,3);
		path({{18,8},{20,6}}); path({{12,14},{15,11}});
		disc(10,12,4);
		break;
	case kNativeOptions: // Options
		ring(5,5,14); disc(9,9,6);
		bar(10,2,4,3); bar(10,19,4,3); bar(2,10,3,4); bar(19,10,3,4);
		for (int x : {4,17}) for (int y : {4,17}) bar(x,y,3,3);
		break;
	case IconPing: // Ping
		for (int i=0; i<4; ++i) bar(2+i*5,16-i*4,3,4+i*4);
		break;
	case IconPlayers: // Player count
		person(); disc(14,5,6);
		fill({{13,13},{18,13},{21,14},{23,17},{23,20},{17,20},{16,16}});
		break;
	case IconAddress: // Connection
		ring(3,3,18); g.DrawEllipse(&pen,8,3,8,18);
		path({{3,12},{21,12}});
		break;
	case IconMusic: // Music
		fill({{7,5},{21,2},{21,16},{18,16},{18,7},{10,9},{10,19},{7,19}});
		g.FillEllipse(&ink,2,15,8,6); g.FillEllipse(&ink,13,12,8,6);
		break;
	case IconSensitivity: // Sensitivity
		g.DrawArc(&pen,5,2,14,14,180,180);
		g.DrawArc(&pen,5,8,14,14,0,180);
		bar(4,9,2,6); bar(18,9,2,6); bar(11,6,2,5);
		break;
	case IconEdit: // Layout editor
		path({{10,4},{3,4},{3,21},{20,21},{20,14}});
		fill({{7,17},{8,12},{16,4},{20,8},{12,16}});
		fill({{17,3},{19,1},{23,5},{21,7}});
		break;
	case IconNext: path({{9,5},{16,12},{9,19}}); break;
	case IconBack: path({{11,5},{4,12},{11,19}}); path({{4,12},{21,12}}); break;
	case IconHome: // Home
		fill({{1,12},{12,2},{23,12},{20,12},{20,21},{14,21},{14,14},
			{10,14},{10,21},{4,21},{4,12}});
		break;
	case IconVolume: // Volume
		fill({{2,8},{6,8},{12,3},{12,21},{6,16},{2,16}});
		g.DrawArc(&pen,6,7,10,10,-49,98);
		g.DrawArc(&pen,3,3,18,18,-49,98);
		break;
	}
}
} // namespace skesc::art
