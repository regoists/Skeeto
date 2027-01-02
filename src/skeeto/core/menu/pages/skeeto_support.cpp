#include "menu/pages/skeeto_support.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "shared/ui_ids/menu.generated.h"

#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <array>
#include <memory>

#pragma comment(lib, "shlwapi.lib")

namespace sksupport {
namespace {
using namespace Gdiplus;

const Color kInk(31, 32, 57), kCream(255, 244, 219), kCoral(243, 102, 79);
// Module counts include each code's four-module quiet zone.
struct Code { const wchar_t* resource; int centre, modules; };
constexpr Code kCodes[] = {
	{L"SKEETO_SUPPORT_WECHAT", 562, 41},
	{L"SKEETO_SUPPORT_ALIPAY", 722, 41},
	{L"SKEETO_SUPPORT_AFDIAN", 882, 45},
};
constexpr int kCodeSide = 146, kCodeY = 263;

// Keep each image's stream alive until the last GDI+ read. No filesystem access on Paint.
bool Picture(Graphics& g, const wchar_t* name, const RectF& rect) {
	HMODULE dll = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&Picture), &dll);
	HRSRC res = FindResourceW(dll, name, MAKEINTRESOURCEW(10));
	const auto bytes = res ? static_cast<const BYTE*>(LockResource(LoadResource(dll, res))) : nullptr;
	IStream* stream = bytes ? SHCreateMemStream(bytes, SizeofResource(dll, res)) : nullptr;
	if (!stream) return false;
	bool ok;
	{
		Bitmap image(stream);
		ok = image.GetLastStatus() == Ok && g.DrawImage(&image, rect) == Ok;
	}
	stream->Release();
	return ok;
}

void Label(Graphics& g, const wchar_t* text, float x, float y, float size, Color color,
	int style = FontStyleRegular, const wchar_t* face = nullptr) {
	if (!face) face = g_uiEnglish.load(std::memory_order_relaxed) ? L"Segoe UI" : L"Microsoft YaHei UI";
	FontFamily family(face);
	Font font(family.IsAvailable() ? &family : FontFamily::GenericSansSerif(), size, style, UnitPixel);
	StringFormat format(StringFormat::GenericTypographic());
	format.SetLineAlignment(StringAlignmentCenter);
	SolidBrush ink(color);
	g.DrawString(text, -1, &font, PointF(x, y), &format, &ink);
}

void Heart(Graphics& g, float x, float y, float size, Color color) {
	const auto state = g.Save();
	g.TranslateTransform(x, y);
	g.ScaleTransform(size / 20.f, size / 20.f);
	GraphicsPath path;
	path.AddBezier(10, 5, 5, -2, -3, 5, 2, 11);
	path.AddLine(2, 11, 10, 19);
	path.AddLine(10, 19, 18, 11);
	path.AddBezier(18, 11, 23, 5, 15, -2, 10, 5);
	SolidBrush ink(color);
	g.FillPath(&ink, &path);
	g.Restore(state);
}

void Letter(Graphics& g, bool english) {
	// Keep the sunset visible below the letter. Darken only the sky behind the lower lines.
	const Color clear(0, 23, 24, 47), dim(205, 23, 24, 47);
	const Color stops[] = {clear, dim, dim, clear};
	const float positions[] = {0.f, .5f, .8f, 1.f};
	LinearGradientBrush shade(Point(0, 117), Point(0, 376), clear, clear);
	shade.SetInterpolationColors(stops, positions, 4);
	g.FillRectangle(&shade, 0, 117, 1000, 259);
	const Color peach(255, 171, 122);
	Pen edge(peach, 1.6f);
	g.DrawRectangle(&edge, 42, 26, 29, 19);
	g.DrawLine(&edge, 42, 26, 56, 37);
	g.DrawLine(&edge, 71, 26, 56, 37);
	Heart(g, 50, 30, 13, peach);
	Label(g, L"SKEETO", 84, 34, 20, peach, FontStyleItalic, L"Segoe UI Black");
	g.DrawLine(&edge, 177, 28, 177, 43);
	Label(g, L"MAKE L4D2 YOURS.", 192, 35, 13, peach, FontStyleBold, L"Segoe UI");

	Label(g, UiText(UiId::SupportThanks, L"谢谢你的支持"), 39, 77, 43, kCream, FontStyleBold);
	const float body = english ? 16.5f : 19.f;
	Label(g, UiText(UiId::SupportLetter, L"Skeeto 一路走来，\n我独自完成了绝大部分开发与维护工作。"),
		42, 134, body, kCream);
	Label(g, UiText(UiId::SupportDetails, L"由于我是一个对细节有着近乎偏执追求的\n完美主义者，总觉得还可以做得更好。\n小到一个图标、一次动画，大到一整套功能的\n设计与实现，我都愿意花上许多时间去反复打磨。"),
		42, 220, body, kCream);
	Label(g, UiText(UiId::SupportCosts, L"这份对极致的追求，也让我在 Skeeto 上\n投入了大量的时间成本和金钱成本。"),
		42, 306, body, kCream);
}

void Invitation(Graphics& g, bool english) {
	Label(g, UiText(UiId::SupportInvite, L"如果 Skeeto 让你玩得更开心，"),
		498, 66, english ? 20.f : 22.f, kInk, FontStyleBold);
	Label(g, UiText(UiId::SupportCoffee, L"欢迎请我喝杯咖啡，帮我缓解一些开发开销，\n也让屏幕这头的我，感受到来自你的那份温暖。"),
		499, 105, english ? 16.f : 18.f, kInk);

	const auto sticker = g.Save();
	g.TranslateTransform(918, 70);
	g.RotateTransform(-7);
	g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
	Picture(g, L"SKEETO_LOGO", RectF(-39, -28, 78, 56));
	g.Restore(sticker);

	const auto sign = g.Save();
	g.TranslateTransform(805, 146);
	g.RotateTransform(-4);
	const Color rust(156, 64, 52);
	Label(g, english ? L"—" : L"——", 0, 0, 17, rust);
	Label(g, L"regoists", 38, -2, 21, rust, FontStyleBold, L"Segoe Script");
	Pen pen(rust, 1.3f);
	g.DrawBezier(&pen, 34, 13, 62, 10, 103, 9, 130, 11);
	g.Restore(sign);
}

void TicketPath(GraphicsPath& path) {
	path.AddArc(474, 29, 32, 32, 180, 90);
	path.AddArc(938, 29, 32, 32, 270, 90);
	path.AddArc(959, 159, 22, 22, 270, -180);
	path.AddArc(938, 468, 32, 32, 0, 90);
	path.AddArc(474, 468, 32, 32, 90, 90);
	path.AddArc(463, 159, 22, 22, 90, -180);
	path.CloseFigure();
}

void RoundSquare(Graphics& g, int x, int y, int side, int radius, Color color) {
	GraphicsPath path;
	const int d = radius * 2;
	path.AddArc(x, y, d, d, 180, 90);
	path.AddArc(x + side - d, y, d, d, 270, 90);
	path.AddArc(x + side - d, y + side - d, d, d, 0, 90);
	path.AddArc(x, y + side - d, d, d, 90, 90);
	SolidBrush ink(color);
	g.FillPath(&ink, &path);
}

void Providers(Graphics& g, bool english) {
	for (const auto& code : kCodes)
		RoundSquare(g, code.centre - 76, kCodeY - 76, 152, 6, Color::White);

	int x = kCodes[0].centre - (english ? 66 : 52);
	SolidBrush green(Color(0, 174, 98));
	g.FillEllipse(&green, x, 352, 26, 22);
	const Point tail[] = {{x + 5, 370}, {x + 4, 376}, {x + 12, 372}};
	g.FillPolygon(&green, tail, 3);
	Pen check(Color::White, 2.4f);
	g.DrawLine(&check, x + 6, 361, x + 11, 366);
	g.DrawLine(&check, x + 11, 366, x + 21, 357);
	Label(g, UiText(UiId::SupportWeChat, L"微信支付"), float(x + 33), 362, 18, kInk, FontStyleBold);

	x = kCodes[1].centre - (english ? 44 : 42);
	RoundSquare(g, x, 351, 24, 5, Color(21, 116, 241));
	Label(g, L"\u652f", float(x + 2), 362, 19, Color::White, FontStyleBold, L"Microsoft YaHei UI");
	Label(g, UiText(UiId::SupportAlipay, L"支付宝"), float(x + 32), 362, 18, kInk, FontStyleBold);

	x = kCodes[2].centre - (english ? 44 : 42);
	RoundSquare(g, x, 351, 24, 6, Color(136, 87, 220));
	SolidBrush white(Color::White);
	const Point bolt[] = {{x+13,354}, {x+5,364}, {x+11,364}, {x+9,373},
		{x+20,361}, {x+13,361}, {x+17,354}};
	g.FillPolygon(&white, bolt, 7);
	Label(g, UiText(UiId::SupportAfdian, L"爱发电"), float(x + 32), 362, 18, kInk, FontStyleBold);
}

void Ticket(Graphics& g, bool english) {
	GraphicsPath ticket;
	TicketPath(ticket);
	const auto state = g.Save();
	g.TranslateTransform(3, 7);
	SolidBrush shade(Color(84, 16, 14, 38));
	g.FillPath(&shade, &ticket);
	g.Restore(state);
	LinearGradientBrush paper(Point(474, 29), Point(970, 500), Color(255, 248, 230), Color(249, 230, 203));
	g.FillPath(&paper, &ticket);

	const auto clip = g.Save();
	g.SetClip(&ticket);
	g.SetClip(Rect(474, 29, 496, 7), CombineModeIntersect);
	for (int i = 0; i < 18; ++i) {
		Pen stripe(i % 2 ? kCoral : kInk, 10.f);
		g.DrawLine(&stripe, 457 + i * 28, 46, 487 + i * 28, 16);
	}
	g.Restore(clip);

	Invitation(g, english);
	Pen tear(Color(166, 136, 110), 1.3f);
	tear.SetDashStyle(DashStyleDash);
	g.DrawLine(&tear, 493, 170, 951, 170);
	Providers(g, english);
	Pen rule(Color(211, 185, 155), 1.f);
	g.DrawLine(&rule, 499, 394, 945, 394);
	Heart(g, 500, 436, 20, kCoral);
	Label(g, UiText(UiId::SupportFree, L"Skeeto 将始终保持免费、开源。\n赞助完全自愿，所有玩家都享有同样完整的功能。"),
		531, 445, english ? 16.f : 17.f, kInk, FontStyleBold);
}

bool Bake(BYTE* bytes, int stride, int w, int h, bool english) {
	XhairGdiplusInit();
	XhairGdiBorrow borrow;
	if (!borrow.live) return false;
	Bitmap page(w, h, stride, PixelFormat32bppARGB, bytes);
	Graphics g(&page);
	g.Clear(kInk);
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
	g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	g.ScaleTransform(w / 1000.f, h / 540.f);
	Picture(g, L"SKEETO_SUPPORT_DUSK", RectF(0, -23, 1000, 563));
	Letter(g, english);
	Ticket(g, english);

	// Rasterize the original quiet zones and data modules at integral pixel widths.
	g.ResetTransform();
	g.SetInterpolationMode(InterpolationModeNearestNeighbor);
	for (const auto& code : kCodes) {
		const int cell = (std::max)(1, w * kCodeSide / (1000 * code.modules));
		const int side = cell * code.modules;
		const int x = w * code.centre / 1000 - side / 2, y = h * kCodeY / 540 - side / 2;
		if (!Picture(g, code.resource, RectF(float(x), float(y), float(side), float(side)))) return false;
	}
	return true;
}

// Surface keeps the backing dimensions of a texture ID. Chunk the finished
// page, not its artwork: text and QR codes can cross a tile without a seam.
constexpr int kTileW = 1024, kTileH = 512;
constexpr int TileCount(int w, int h) {
	return ((w + kTileW - 1) / kTileW) * ((h + kTileH - 1) / kTileH);
}

bool Upload(int id, const BYTE* data) {
	__try {
		SurfSetTextureRGBA(id, data, kTileW, kTileH, 0);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w = 0, h = 0;
	return SurfTryTextureSize(id, &w, &h) && w == kTileW && h == kTileH;
}

struct Postcard {
	void* surface = nullptr;
	int epoch = -1, width = 0, height = 0;
	std::array<int, TileCount(kMaxWidth, kMaxWidth * 54 / 100)> slots{};
	bool english = false, ready = false;

	bool Prepare() {
		const auto factory = SurfFindRgbaTextureFactory();
		if (!factory.create) return false;
		std::unique_ptr<BYTE[]> page(new (std::nothrow) BYTE[width * height * 4]);
		std::unique_ptr<BYTE[]> tile(new (std::nothrow) BYTE[kTileW * kTileH * 4]());
		if (!page || !tile || !Bake(page.get(), width * 4, width, height, english)) return false;
		int i = 0;
		for (int top = 0; top < height; top += kTileH) {
			for (int left = 0; left < width; left += kTileW) {
				const int tw = (std::min)(kTileW, width - left), th = (std::min)(kTileH, height - top);
				for (int r = 0; r < th; ++r) {
					const BYTE* src = page.get() + ((top + r) * width + left) * 4;
					BYTE* dst = tile.get() + r * kTileW * 4;
					for (int col = 0; col < tw; ++col, src += 4, dst += 4) {
						dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0]; dst[3] = src[3];
					}
				}
				int& id = slots[i++];
				if (id < 0) id = factory.create(factory.surface, true);
				if (id < 0 || !Upload(id, tile.get())) return false;
			}
		}
		return true;
	}

	bool Draw(int x, int y, int w, int h) {
		const int generation = SurfUiFontEpoch();
		const bool en = g_uiEnglish.load(std::memory_order_relaxed);
		if (g_surf != surface || epoch != generation || width != w || height != h || english != en) {
			if (g_surf != surface) slots.fill(-1);
			surface = g_surf;
			epoch = generation;
			english = en;
			width = w;
			height = h;
			ready = Prepare();
		}
		if (!ready) return false;
		SurfColor(255, 255, 255, 255);
		// DrawTexturedSubRect maps 0..1 between texel centres. Undo its inset
		// to put each screen pixel exactly on its corresponding source pixel.
		int i = 0;
		for (int top = 0; top < h; top += kTileH) {
			for (int left = 0; left < w; left += kTileW) {
				const int tw = (std::min)(kTileW, w - left), th = (std::min)(kTileH, h - top);
				if (!SurfDrawTexturedUv(x + left, y + top, x + left + tw, y + top + th, slots[i++],
					-.5f / (kTileW - 1), -.5f / (kTileH - 1),
					(tw - .5f) / (kTileW - 1), (th - .5f) / (kTileH - 1))) return false;
			}
		}
		return true;
	}
};
} // namespace

void Paint(int x, int y, int w, int h) {
	static Postcard postcard;
	if (w <= 0 || h <= 0 || postcard.Draw(x, y, w, h)) return;
	SurfColor(18, 20, 39, 245);
	SurfFill(x, y, x + w, y + h);
	const wchar_t* msg = UiText(UiId::SupportUnavailable, L"收款码暂时无法显示，可前往 Skeeto 的 GitHub 项目页查看赞助方式。");
	SurfText(x + (w - SurfTextW(msg)) / 2, y + h / 2, RGB(255, 241, 222), msg);
}
} // namespace sksupport
