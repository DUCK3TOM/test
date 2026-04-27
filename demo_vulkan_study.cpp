#include <algorithm>
#include <cmath>
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "oglx/api/sgl_types.hpp"
#include "oglx/api/sgl_api.hpp"
#include "oglx/api/sglu_api.hpp"
#include "oglx/platform/DesktopHostServices.hpp"
#include "oglx/platform/VulkanStudyAppEntry.hpp"
#include "oglx/platform/VulkanStudyDemoRunner.hpp"
namespace demo {

enum class DemoPageId : std::uint8_t {
	kAdiFlow = 0,
	kTest,
};

constexpr int kDemoPageCount = 2;

static DemoPageId g_demo_current_page = DemoPageId::kAdiFlow;
static int g_demo_fb_w = 1180;
static int g_demo_fb_h = 860;

void SetDemoFramebufferPixelSize(int w, int h) noexcept {
	g_demo_fb_w = w > 0 ? w : 1;
	g_demo_fb_h = h > 0 ? h : 1;
}

// 返回页面枚举对应的标题字符串。
const char* DemoPageTitle(DemoPageId p) noexcept {
	switch (p) {
	case DemoPageId::kAdiFlow:
		return "ADI";
	case DemoPageId::kTest:
		return "Test";
	}
	return "?";
}

void DemoNextPage() noexcept {
	const int i = static_cast<int>(g_demo_current_page);
	g_demo_current_page = static_cast<DemoPageId>((i + 1) % kDemoPageCount);
}

void DemoPrevPage() noexcept {
	const int i = static_cast<int>(g_demo_current_page);
	g_demo_current_page = static_cast<DemoPageId>((i + kDemoPageCount - 1) % kDemoPageCount);
}

struct DemoLayout {
	float left;
	float right;
	float top;
	float bottom;
	float tab_top;
	float tab_bottom;
	float content_top;
	float content_bottom;
};

DemoLayout GetDemoLayout() noexcept {
	DemoLayout l{};
	l.left = -995.0f;
	l.right = 995.0f;
	l.top = -995.0f;
	l.bottom = 995.0f;
	
	constexpr float kTabStripHeight = 180.0f;
	l.tab_top = l.bottom - kTabStripHeight;
	l.tab_bottom = l.bottom;
	l.content_top = l.top;
	l.content_bottom = l.tab_top - 8.0f;
	return l;
}

void DemoWriteStringScaled(const SGLbyte* text, float x, float y, float scale) noexcept {
	sglPushMatrix();
	sglTranslatef(x, y);
	sglScalef(scale, scale);
	sgluWriteString(text, 0.0f, 0.0f);
	sglPopMatrix();
}

void DemoWriteLongScaled(long value, int digits, float x, float y, float scale) noexcept {
	sglPushMatrix();
	sglTranslatef(x, y);
	sglScalef(scale, scale);
	sgluWriteLong(value, digits, 0.0f, 0.0f);
	sglPopMatrix();
}

constexpr float kDemoTextScale = 8.0f;
constexpr float kDemoTabTextScale = 13.0f;

void DemoDrawPageTabs(DemoPageId current_page) {
	const DemoLayout layout = GetDemoLayout();
	const float tab_top = layout.tab_top;
	const float tab_bottom = layout.tab_bottom;
	const float left = layout.left;
	const float right = layout.right;
	const float tab_w = (right - left) / static_cast<float>(kDemoPageCount);

	for (int i = 0; i < kDemoPageCount; ++i) {
		const float x0 = left + tab_w * static_cast<float>(i);
		const float x1 = x0 + tab_w;
		const DemoPageId page = static_cast<DemoPageId>(i);
		const bool selected = (page == current_page);
		sglIndexColori(selected ? 49 : 48);
		sglTransparency8(selected ? 100 : 80);
		sglBegin(GraphicType::SGL_POLYGON);
		sglVertex2f(x0, tab_top);
		sglVertex2f(x1, tab_top);
		sglVertex2f(x1, tab_bottom);
		sglVertex2f(x0, tab_bottom);
		sglEnd();
		sglTransparency8(100);
		sglIndexColori(0);
		sglIndexLineWidthi(2);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(x0, tab_top);
		sglVertex2f(x1, tab_top);
		sglVertex2f(x1, tab_bottom);
		sglVertex2f(x0, tab_bottom);
		sglEnd();

		sglIndexColori(selected ? 0 : 50);
		sglIndexFonti(16);
		sglIndexFontLineWidthi(4);
		sglSetTextAlignment(SGL_ALIGN_CENTER, SGL_ALIGN_CENTER);
		DemoWriteStringScaled(reinterpret_cast<const SGLbyte*>(DemoPageTitle(page)),
		                      (x0 + x1) * 0.5f,
		                      (tab_top + tab_bottom) * 0.5f,
		                      kDemoTabTextScale);
	}
}

void DemoDrawAdiFlowPage(float time_sec) {
	(void)time_sec;

	const DemoLayout layout = GetDemoLayout();
	const float content_left = layout.left;
	const float content_right = layout.right;
	const float content_top = layout.content_top;
	const float content_bottom = layout.content_bottom;
	const float content_w = content_right - content_left;
	const float content_h = content_bottom - content_top;

	const float design_w = 1860.0f;
	const float design_h = 1220.0f;
	const float s_w_adi = content_w / design_w;
	const float s_h_adi = content_h / design_h;
	const float page_scale = (s_w_adi < s_h_adi ? s_w_adi : s_h_adi) * 1.48f;
	const float page_cx = (content_left + content_right) * 0.5f;
	const float page_cy = (content_top + content_bottom) * 0.5f;

	const float adi_cx = 0.0f;
	const float adi_cy = 70.0f;
	const float pitch_shift = 0.0f;

	sglPushMatrix();
	sglTranslatef(page_cx, page_cy);
	sglScalef(page_scale, page_scale);

	
	sglPushMatrix();
	sglTranslatef(adi_cx - 0.029f, adi_cy - 0.02f);

	// SkyEarth
	sglPushMatrix();
	sglTranslatef(0.0f, pitch_shift);
	sglIndexColori(18);
	sglBegin(GraphicType::SGL_POLYGON);
	sglVertex2f(-350.0f, 0.0f);
	sglVertex2f(350.0f, 0.0f);
	sglVertex2f(350.0f, 430.0f);
	sglVertex2f(-350.0f, 430.0f);
	sglEnd();
	sglIndexColori(33);
	sglBegin(GraphicType::SGL_POLYGON);
	sglVertex2f(-350.0f, -430.0f);
	sglVertex2f(350.0f, -430.0f);
	sglVertex2f(350.0f, 0.0f);
	sglVertex2f(-350.0f, 0.0f);
	sglEnd();
	sglPopMatrix();

	// PitchScale + HorizonLine
	sglPushMatrix();
	sglTranslatef(0.0f, pitch_shift);
	sglIndexColori(41);
	sglIndexFonti(16);
	sglIndexFontLineWidthi(4);
	sglIndexLineWidthi(2);
	for (int i = -6; i <= 6; ++i) {
		const float y = static_cast<float>(i) * 24.5f;
		const bool major = (i % 2 == 0);
		const float half_w = major ? 62.0f : 30.0f;
		sglBegin(GraphicType::SGL_LINES);
		sglVertex2f(-half_w, y);
		sglVertex2f(half_w, y);
		sglEnd();
		if (major && i != 0) {
			const long pitch_label = std::abs(i) * 5L;
			sglSetTextAlignment(SGL_ALIGN_RIGHT, SGL_ALIGN_CENTER);
			DemoWriteLongScaled(pitch_label, 2, -72.0f, y, kDemoTextScale);
			sglSetTextAlignment(SGL_ALIGN_LEFT, SGL_ALIGN_CENTER);
			DemoWriteLongScaled(pitch_label, 2, 72.0f, y, kDemoTextScale);
		}
	}
	sglIndexLineWidthi(3);
	sglBegin(GraphicType::SGL_LINES);
	sglVertex2f(-196.0f, 0.0f);
	sglVertex2f(196.0f, 0.0f);
	sglEnd();
	sglPopMatrix();

	// High/Low warning + alarm
	sglIndexColori(36);
	sglIndexLineWidthi(2);
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(-30.0f, 210.0f);
	sglVertex2f(-15.0f, 210.0f);
	sglVertex2f(0.0f, 195.0f);
	sglVertex2f(15.0f, 210.0f);
	sglVertex2f(30.0f, 210.0f);
	sglVertex2f(0.0f, 180.0f);
	sglEnd();
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(0.0f, -180.0f);
	sglVertex2f(30.0f, -210.0f);
	sglVertex2f(15.0f, -210.0f);
	sglVertex2f(0.0f, -195.0f);
	sglVertex2f(-15.0f, -210.0f);
	sglVertex2f(-30.0f, -210.0f);
	sglEnd();
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(0.0f, 260.0f);
	sglVertex2f(-68.0f, 332.0f);
	sglVertex2f(-16.0f, 332.0f);
	sglVertex2f(-16.0f, 318.0f);
	sglVertex2f(-38.0f, 318.0f);
	sglVertex2f(0.0f, 280.0f);
	sglVertex2f(38.0f, 318.0f);
	sglVertex2f(16.0f, 318.0f);
	sglVertex2f(16.0f, 332.0f);
	sglVertex2f(68.0f, 332.0f);
	sglEnd();
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(0.0f, -260.0f);
	sglVertex2f(68.0f, -332.0f);
	sglVertex2f(16.0f, -332.0f);
	sglVertex2f(16.0f, -318.0f);
	sglVertex2f(38.0f, -318.0f);
	sglVertex2f(0.0f, -280.0f);
	sglVertex2f(-38.0f, -318.0f);
	sglVertex2f(-16.0f, -318.0f);
	sglVertex2f(-16.0f, -332.0f);
	sglVertex2f(-68.0f, -332.0f);
	sglEnd();

	// BugRef
	sglIndexColori(17);
	sglBegin(GraphicType::SGL_POLYGON);
	sglVertex2f(-0.2f, 8.8f);
	sglVertex2f(-16.5f, 0.0f);
	sglVertex2f(-0.2f, -8.8f);
	sglVertex2f(16.5f, 0.0f);
	sglEnd();
	sglIndexColori(1);
	sglIndexLineWidthi(2);
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(-0.2f, 8.8f);
	sglVertex2f(-16.5f, 0.0f);
	sglVertex2f(-0.2f, -8.8f);
	sglVertex2f(16.5f, 0.0f);
	sglEnd();

	// RollIndex
	sglIndexColori(41);
	sglIndexLineWidthi(3);
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(-0.6f, 194.0f);
	sglVertex2f(-10.4f, 171.7f);
	sglVertex2f(9.2f, 171.7f);
	sglEnd();

	sglPopMatrix();

	// RollFix + RollGraduations（静态）
	sglIndexColori(41);
	sglIndexLineWidthi(2);
	for (int i = -4; i <= 4; ++i) {
		const float t = static_cast<float>(i) * 10.0f;
		const float rad = t * 3.14159265f / 180.0f;
		const float r0 = 355.0f;
		const float r1 = (i % 2 == 0) ? 385.0f : 370.0f;
		const float x0 = std::sin(rad) * r0;
		const float y0 = -std::cos(rad) * r0 + 28.0f;
		const float x1 = std::sin(rad) * r1;
		const float y1 = -std::cos(rad) * r1 + 28.0f;
		sglBegin(GraphicType::SGL_LINES);
		sglVertex2f(x0, y0);
		sglVertex2f(x1, y1);
		sglEnd();
	}
	sglIndexColori(1);
	sglBegin(GraphicType::SGL_POLYGON);
	sglVertex2f(0.0f, -362.0f);
	sglVertex2f(-14.0f, -330.0f);
	sglVertex2f(14.0f, -330.0f);
	sglEnd();
	sglIndexColori(41);
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(0.0f, -362.0f);
	sglVertex2f(-14.0f, -330.0f);
	sglVertex2f(14.0f, -330.0f);
	sglEnd();

	sglPopMatrix();

	// AirSpeed/Altitude 侧尺（静态），并补齐文字数字。
	const float tape_spacing = 42.0f;
	const float center_y = adi_cy;
	const long ias_center = 142L;
	const long alt_center = 8400L;
	sglIndexColori(46);
	sglIndexFonti(16);
	sglIndexFontLineWidthi(4);
	sglIndexLineWidthi(2);
	for (int s = -8; s <= 8; ++s) {
		const float y = center_y + static_cast<float>(s) * tape_spacing;
		sglBegin(GraphicType::SGL_LINES);
		sglVertex2f(-820.0f, y);
		sglVertex2f(-760.0f, y);
		sglEnd();
		if ((s % 2) == 0) {
			const long v = ias_center - s * 5L;
			sglSetTextAlignment(SGL_ALIGN_RIGHT, SGL_ALIGN_CENTER);
			DemoWriteLongScaled(v, 3, -835.0f, y, kDemoTextScale);
		}
	}
	for (int a = -8; a <= 8; ++a) {
		const float y = center_y + static_cast<float>(a) * tape_spacing;
		sglBegin(GraphicType::SGL_LINES);
		sglVertex2f(760.0f, y);
		sglVertex2f(820.0f, y);
		sglEnd();
		if ((a % 2) == 0) {
			const long v = alt_center - a * 100L;
			sglSetTextAlignment(SGL_ALIGN_LEFT, SGL_ALIGN_CENTER);
			DemoWriteLongScaled(v, 5, 835.0f, y, kDemoTextScale);
		}
	}

	sglIndexColori(0);
	sglIndexLineWidthi(2);
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(-780.0f, center_y - 34.0f);
	sglVertex2f(-670.0f, center_y - 34.0f);
	sglVertex2f(-670.0f, center_y + 34.0f);
	sglVertex2f(-780.0f, center_y + 34.0f);
	sglEnd();
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(670.0f, center_y - 34.0f);
	sglVertex2f(780.0f, center_y - 34.0f);
	sglVertex2f(780.0f, center_y + 34.0f);
	sglVertex2f(670.0f, center_y + 34.0f);
	sglEnd();

	sglIndexColori(46);
	sglSetTextAlignment(SGL_ALIGN_CENTER, SGL_ALIGN_CENTER);
	DemoWriteLongScaled(ias_center, 3, -725.0f, center_y, kDemoTextScale);
	DemoWriteLongScaled(alt_center, 5, 725.0f, center_y, kDemoTextScale);
	sglSetTextAlignment(SGL_ALIGN_LEFT, SGL_ALIGN_TOP);
	DemoWriteStringScaled(reinterpret_cast<const SGLbyte*>("KIAS"), -910.0f, center_y - 22.0f, kDemoTextScale);
	DemoWriteStringScaled(reinterpret_cast<const SGLbyte*>("FT"), 860.0f, center_y - 22.0f, kDemoTextScale);

	sglIndexColori(0);
	sglIndexLineWidthi(3);
	sglBegin(GraphicType::SGL_LINE_LOOP);
	sglVertex2f(-940.0f, -520.0f);
	sglVertex2f(940.0f, -520.0f);
	sglVertex2f(940.0f, 600.0f);
	sglVertex2f(-940.0f, 600.0f);
	sglEnd();

	sglPopMatrix();
}

// Test 页：与 example 中 Phase Closure 同序、同图元的阶段收敛回归展示（坐标缩放到内容区，底栏不遮挡）。
void DemoDrawTestPage(float time) {
	const DemoLayout layout = GetDemoLayout();
	sglIndexColori(1);
	sglBegin(GraphicType::SGL_POLYGON);
	sglVertex2f(layout.left, layout.content_top);
	sglVertex2f(layout.right, layout.content_top);
	sglVertex2f(layout.right, layout.content_bottom);
	sglVertex2f(layout.left, layout.content_bottom);
	sglEnd();

	const float content_cx = (layout.left + layout.right) * 0.5f;
	const float content_cy = (layout.content_top + layout.content_bottom) * 0.5f;
	const float content_w = layout.right - layout.left;
	const float content_h = layout.content_bottom - layout.content_top;
	// 与 example 中 DemoDrawPhaseClosurePage 使用的大致包围盒 [(-980,900),(-980,920)] 对齐
	constexpr float kSceneW = 1880.0f;
	constexpr float kSceneH = 1900.0f;
	constexpr float kSceneCenterX = (-980.0f + 900.0f) * 0.5f;
	constexpr float kSceneCenterY = (-980.0f + 920.0f) * 0.5f;
	const float s = std::fminf(content_w / kSceneW, content_h / kSceneH);
	sglPushMatrix();
	sglTranslatef(content_cx, content_cy);
	sglScalef(s, s);
	sglTranslatef(-kSceneCenterX, -kSceneCenterY);

		sglIndexColori(0);
		sglEnable(RenderState::SGL_TEXTURE_2D);
		sglBegin(GraphicType::SGL_POLYGON);
		sglTexVertex4f(-400.0f, -600.0f, 0.0f, 1.0f);
		sglTexVertex4f(500.0f, -600.0f, 1.0f, 1.0f);
		sglTexVertex4f(500.0f, 300.0f, 1.0f, 0.0f);
		sglTexVertex4f(-400.0f, 300.0f, 0.0f, 0.0f);
		sglEnd();
		sglDisable(RenderState::SGL_TEXTURE_2D);

		sglIndexColori(46);
		sglIndexLineWidthi(76);
		sglSetTextAlignment(SGL_ALIGN_LEFT, SGL_ALIGN_TOP);
		{
			const char kLabel[] = "OGLX R8 ATLAS";
			sglDrawString8(reinterpret_cast<const SGLbyte*>(kLabel), -980.0f, -980.0f);
		}

		sglPushMatrix();
		sglTranslatef(-345.5f, -11.0f);
		sglRotatef(time * 50.0f);

		sglIndexColori(23);
		sglTransparency8(50);
		sglBegin(GraphicType::SGL_POLYGON);
		sglVertex2f(-497.0F, 137.0F);
		sglVertex2f(-194.0F, 137.0F);
		sglVertex2f(-194.0F, -159.0F);
		sglVertex2f(-497.0F, -159.0F);
		sglEnd();

		sglIndexColori(41);
		sglIndexLineWidthi(10);
		sglIndexLineStipplei(0);
		sglEnable(RenderState::SGL_LINE_HALOING);
		sglIndexHaloColori(6);
		sglSetLineCaps(SGL_ROUNDED_CAPS);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(-497.0F, 137.0F);
		sglVertex2f(-194.0F, 137.0F);
		sglVertex2f(-194.0F, -159.0F);
		sglVertex2f(-497.0F, -159.0F);
		sglEnd();
		sglDisable(RenderState::SGL_LINE_HALOING);

		sglPopMatrix();

		float arc_x1 = -400.0f, arc_y1 = -300.0f;
		float arc_x2 = -200.0f, arc_y2 = -500.0f;
		float arc_angle = 90.0f;
		bool arc_clockwise = 0;

		float b_min_x, b_min_y, b_max_x, b_max_y;
		sglGetArcSegmentBounds(arc_clockwise, arc_angle,
			arc_x1, arc_y1, arc_x2, arc_y2,
			&b_min_x, &b_min_y, &b_max_x, &b_max_y);

		sglIndexColori(0);
		sglIndexLineWidthi(3);
		sglIndexLineStipplei(0);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(b_min_x, b_min_y);
		sglVertex2f(b_max_x, b_min_y);
		sglVertex2f(b_max_x, b_max_y);
		sglVertex2f(b_min_x, b_max_y);
		sglEnd();

		sglIndexColori(41);
		sglIndexLineWidthi(4);
		sglIndexLineStipplei(0);
		sglSetLineCaps(SGL_ROUNDED_CAPS);

		sglBegin(GraphicType::SGL_LINES);
		sglVertex2f(100.0f, 300.0f);
		sglVertex2f(300.0f, 300.0f);
		sglVertex2f(100.0f, 220.0f);
		sglVertex2f(300.0f, 220.0f);
		sglVertex2f(0.0f, 0.0f);
		sglEnd();

		sglIndexColori(23);
		sglIndexLineWidthi(7);
		sglIndexLineStipplei(1);
		sglBegin(GraphicType::SGL_LINE_STRIP);
		sglVertex2f(arc_x1, arc_y1);
		sgluArcSegment(arc_clockwise, arc_angle);
		sglVertex2f(arc_x2, arc_y2);
		sglVertex2f(0.0f, -400.0f);
		sglEnd();

		sglIndexColori(41);
		sglBegin(GraphicType::SGL_POLYGON);
		sglVertex2f(200.0f, -500.0f);
		sgluArcSegment(0, 50.0f);
		sglVertex2f(400.0f, -500.0f);
		sglVertex2f(300.0f, -350.0f);
		sglEnd();

		sglIndexColori(23);
		sglTransparency8(50);
		sgluArcSector2f(600.0f, 300.0f, 150.0f, 30.0f, 90.0f, 0, SGL_ARC_FILLED);

		sglIndexColori(41);
		sglTransparency8(100);
		sglIndexLineWidthi(5);
		sgluArcSector2f(600.0f, 0.0f, 150.0f, 30.0f, 90.0f, 0, SGL_ARC_CIRCLE_LINE);

		sglIndexColori(0);
		sglIndexLineWidthi(4);
		sgluArcSector2f(600.0f, -300.0f, 150.0f, 30.0f, 90.0f, 0, SGL_ARC_OUTLINE);

		sglIndexColori(23);
		sglTransparency8(70);
		sgluArcEllipse2f(0.0f, 600.0f, 200.0f, 100.0f, 0.0f, 360.0f, 0, SGL_ELLIPSE_FILLED);

		sglIndexColori(41);
		sglTransparency8(100);
		sglIndexLineWidthi(4);
		sgluArcEllipse2f(0.0f, 600.0f, 200.0f, 100.0f, 45.0f, 270.0f, 0, SGL_ELLIPSE_OUTLINE);

		sglIndexColori(0);
		sglIndexLineWidthi(0);
		sgluArcEllipse2f(-300.0f, 600.0f, 0.5f, 100.0f, 0.0f, 360.0f, 0, SGL_ELLIPSE_OUTLINE);

		sglIndexColori(23);
		sglTransparency8(70);
		sgluCrown2f(-600.0f, 300.0f, 150.0f, 50.0f, 45.0f, 135.0f, 0, SGL_CROWN_FILLED);

		sglIndexColori(41);
		sglTransparency8(100);
		sglIndexLineWidthi(4);
		sgluCrown2f(-600.0f, 300.0f, 150.0f, 50.0f, 45.0f, 135.0f, 0, SGL_CROWN_OUTLINE);

		sglIndexColori(23);
		sglTransparency8(75);
		sglBeginPath(SGL_FILL);
		sglMoveTo(-700.0f, -100.0f);
		sglLineTo(-740.0f, -250.0f);
		sglLineTo(-900.0f, -300.0f);
		sglLineTo(-760.0f, -350.0f);
		sglLineTo(-800.0f, -500.0f);
		sglLineTo(-700.0f, -400.0f);
		sglLineTo(-600.0f, -500.0f);
		sglLineTo(-640.0f, -350.0f);
		sglLineTo(-500.0f, -300.0f);
		sglLineTo(-660.0f, -250.0f);
		sglClosePath();
		sglEndPath();

		sglIndexColori(0);
		sglTransparency8(100);
		sglIndexLineWidthi(3);

		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(-800.0f, -600.0f);
		sglLineTo(-600.0f, -600.0f);
		sglLineTo(-600.0f, -800.0f);
		sglLineTo(-800.0f, -800.0f);
		sglClosePath();
		sglMoveTo(-800.0f, -800.0f);
		sglCubicBezier(
			-800.0f, -900.0f,
			-600.0f, -900.0f,
			-600.0f, -800.0f
		);
		sglEndPath();

		float p0_x = 100.0f, p0_y = -600.0f;
		float p1_x = 300.0f, p1_y = -800.0f;
		float p2_x = 300.0f, p2_y = -400.0f;
		float p3_x = 500.0f, p3_y = -600.0f;

		sglCubicBezierBounds(
			p0_x, p0_y, p1_x, p1_y, p2_x, p2_y, p3_x, p3_y,
			&b_min_x, &b_min_y, &b_max_x, &b_max_y
		);
		sglIndexColori(0);
		sglIndexLineWidthi(5);
		sglIndexLineStipplei(2);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(b_min_x, b_min_y);
		sglVertex2f(b_max_x, b_min_y);
		sglVertex2f(b_max_x, b_max_y);
		sglVertex2f(b_min_x, b_max_y);
		sglEnd();
		sglIndexColori(41);
		sglIndexLineWidthi(3);
		sglIndexLineStipplei(0);

		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(p0_x, p0_y);
		sglCubicBezier(p1_x, p1_y, p2_x, p2_y, p3_x, p3_y);
		sglEndPath();

		float q_p0_x = -900.0f, q_p0_y = 300.0f;
		float q_p1_x = -700.0f, q_p1_y = 600.0f;
		float q_p2_x = -500.0f, q_p2_y = 300.0f;

		sglQuadraticBezierBounds(q_p0_x, q_p0_y, q_p1_x, q_p1_y, q_p2_x, q_p2_y,
			&b_min_x, &b_min_y, &b_max_x, &b_max_y);
		sglIndexColori(0); sglIndexLineWidthi(5); sglIndexLineStipplei(2);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(b_min_x, b_min_y); sglVertex2f(b_max_x, b_min_y); sglVertex2f(b_max_x, b_max_y); sglVertex2f(b_min_x, b_max_y);
		sglEnd();

		sglIndexColori(41); sglIndexLineWidthi(5); sglIndexLineStipplei(0);
		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(q_p0_x, q_p0_y);
		sglQuadraticBezier(q_p1_x, q_p1_y, q_p2_x, q_p2_y);
		sglEndPath();

		float s_p0_x = -900.0f, s_p0_y = 100.0f;
		float s_p1_x = -850.0f, s_p1_y = 200.0f;
		float s_p2_x = -750.0f, s_p2_y = 0.0f;
		float s_p3_x = -700.0f, s_p3_y = 100.0f;

		float s_p4_x = -650.0f, s_p4_y = 200.0f;
		float s_p5_x = -500.0f, s_p5_y = 100.0f;

		sglSmoothCubicBezierBounds(s_p3_x, s_p3_y, s_p2_x, s_p2_y,
			s_p4_x, s_p4_y, s_p5_x, s_p5_y,
			&b_min_x, &b_min_y, &b_max_x, &b_max_y);
		sglIndexColori(0); sglIndexLineWidthi(5); sglIndexLineStipplei(2);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(b_min_x, b_min_y); sglVertex2f(b_max_x, b_min_y); sglVertex2f(b_max_x, b_max_y); sglVertex2f(b_min_x, b_max_y);
		sglEnd();

		sglIndexColori(41); sglIndexLineWidthi(3); sglIndexLineStipplei(0);
		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(s_p0_x, s_p0_y);
		sglCubicBezier(s_p1_x, s_p1_y, s_p2_x, s_p2_y, s_p3_x, s_p3_y);
		sglSmoothCubicBezier(s_p4_x, s_p4_y, s_p5_x, s_p5_y);
		sglEndPath();

		float sq_p0_x = -900.0f, sq_p0_y = -100.0f;
		float sq_p1_x = -800.0f, sq_p1_y = -50.0f;
		float sq_p2_x = -700.0f, sq_p2_y = -100.0f;
		float sq_p3_x = -500.0f, sq_p3_y = -100.0f;

		sglSmoothQuadraticBezierBounds(sq_p2_x, sq_p2_y, sq_p1_x, sq_p1_y,
			sq_p3_x, sq_p3_y,
			&b_min_x, &b_min_y, &b_max_x, &b_max_y);
		sglIndexColori(0); sglIndexLineWidthi(5); sglIndexLineStipplei(2);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(b_min_x, b_min_y); sglVertex2f(b_max_x, b_min_y); sglVertex2f(b_max_x, b_max_y); sglVertex2f(b_min_x, b_max_y);
		sglEnd();

		sglIndexColori(41); sglIndexLineWidthi(3); sglIndexLineStipplei(0);
		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(sq_p0_x, sq_p0_y);
		sglQuadraticBezier(sq_p1_x, sq_p1_y, sq_p2_x, sq_p2_y);
		sglSmoothQuadraticBezier(sq_p3_x, sq_p3_y);
		sglEndPath();

		float e_p0_x = 600.0f, e_p0_y = 300.0f;
		float e_p1_x = 900.0f, e_p1_y = 300.0f;
		float e_rx = 150.0f, e_ry = 75.0f;
		float e_rot = 30.0f;
		SGLubyte e_large_arc = 1U;
		SGLubyte e_sweep = 1U;

		sglEllipticalArcBounds(e_p0_x, e_p0_y, e_rx, e_ry, e_rot,
			e_large_arc, e_sweep, e_p1_x, e_p1_y,
			&b_min_x, &b_min_y, &b_max_x, &b_max_y);
		sglIndexColori(0); sglIndexLineWidthi(5); sglIndexLineStipplei(1);
		sglBegin(GraphicType::SGL_LINE_LOOP);
		sglVertex2f(b_min_x, b_min_y); sglVertex2f(b_max_x, b_min_y); sglVertex2f(b_max_x, b_max_y); sglVertex2f(b_min_x, b_max_y);
		sglEnd();

		sglIndexColori(41); sglIndexLineWidthi(3); sglIndexLineStipplei(0);
		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(e_p0_x, e_p0_y);
		sglEllipticalArc(e_rx, e_ry, e_rot, e_large_arc, e_sweep, e_p1_x, e_p1_y);
		sglEndPath();

		sglIndexColori(46);
		sglIndexLineWidthi(3); sglIndexLineStipplei(0);
		sglBeginPath(SGL_OUTLINE);
		sglMoveTo(600.0f, 100.0f);
		sglHorizontalLineTo(700.0f);
		sglVerticalLineTo(0.0f);
		sglHorizontalLineTo(800.0f);
		sglVerticalLineTo(-100.0f);
		sglEndPath();

		sglIndexColori(46);
		sglIndexLineWidthi(76);
		sglSetTextAlignment(SGL_ALIGN_CENTER, SGL_ALIGN_BOTTOM);
		{
			const char kBottomLabel[] = "OGLX Vulkan SC | Phase 8 Closure Demo";
			sgluWriteString(reinterpret_cast<const SGLbyte*>(kBottomLabel), 0.0f, 920.0f);
		}

	sglPopMatrix();
}

} // namespace demo

namespace {
constexpr int kKeyRight = 262;
constexpr int kKeyLeft = 263;
constexpr int kKey1 = 49;
constexpr int kKey2 = 50;
}

// 轮询宿主输入并处理页签带点击切换（与窗口顶部或底部光栅对齐见 py 翻转）。
void VulkanStudyDemoPollHostInput(oglx::platform::DesktopWindowHandle window) {
	// Keyboard switching: H/N and arrow/number keys.
	if (oglx::platform::OglxDesktopHostKeyPressedEdge(window, 'H')) {
		demo::DemoNextPage();
	}
	if (oglx::platform::OglxDesktopHostKeyPressedEdge(window, 'N')) {
		demo::DemoPrevPage();
	}
	if (oglx::platform::OglxDesktopHostKeyCodePressedEdge(window, kKeyRight)) {
		demo::DemoNextPage();
	}
	if (oglx::platform::OglxDesktopHostKeyCodePressedEdge(window, kKeyLeft)) {
		demo::DemoPrevPage();
	}
	if (oglx::platform::OglxDesktopHostKeyCodePressedEdge(window, kKey1)) {
		demo::g_demo_current_page = demo::DemoPageId::kAdiFlow;
	}
	if (oglx::platform::OglxDesktopHostKeyCodePressedEdge(window, kKey2)) {
		demo::g_demo_current_page = demo::DemoPageId::kTest;
	}

	if (oglx::platform::OglxDesktopHostMouseLeftPressedEdge(window)) {
		std::int32_t win_w = 0;
		std::int32_t win_h = 0;
		oglx::platform::OglxDesktopHostGetWindowSize(window, &win_w, &win_h);
		if (win_w < 1) {
			win_w = 1;
		}
		if (win_h < 1) {
			win_h = 1;
		}
		double sx = 0.0;
		double sy = 0.0;
		oglx::platform::OglxDesktopHostGetCursorPos(window, &sx, &sy);
		const double scale_x = static_cast<double>(demo::g_demo_fb_w) / static_cast<double>(win_w);
		const double scale_y = static_cast<double>(demo::g_demo_fb_h) / static_cast<double>(win_h);
		const SGLfloat px = static_cast<SGLfloat>(sx * scale_x);
		const SGLfloat py = static_cast<SGLfloat>(sy * scale_y);
		const int fbh = (demo::g_demo_fb_h > 0) ? demo::g_demo_fb_h : 1;
		// 顶点着色器按 glm::ortho 直出 NDC，Vulkan 视口 y 与 sgl 内部像素/世界映射存在竖直对侧；对 framebuffer 坐标的 y 做镜像再反投影，命中与几何在屏上位置一致。
		const SGLfloat py_for_sgl = static_cast<SGLfloat>(fbh - 1) - py;
		SGLfloat wx = 0.0f;
		SGLfloat wy = 0.0f;
		sglConvertPixelToPoint(px, py_for_sgl, &wx, &wy);
		const demo::DemoLayout layout = demo::GetDemoLayout();
		if (wy >= std::fminf(layout.tab_top, layout.tab_bottom) &&
		    wy <= std::fmaxf(layout.tab_top, layout.tab_bottom)) {
			const float tab_w = (layout.right - layout.left) / static_cast<float>(demo::kDemoPageCount);
			int idx = static_cast<int>((wx - layout.left) / tab_w);
			if (idx < 0) {
				idx = 0;
			}
			if (idx >= demo::kDemoPageCount) {
				idx = demo::kDemoPageCount - 1;
			}
			demo::g_demo_current_page = static_cast<demo::DemoPageId>(idx);
		}
	}
}

// 根据当前页面分发对应的绘制函数。
void VulkanStudyDemoFrame(float wallTime) {
	const demo::DemoPageId page = demo::g_demo_current_page;
	const float frameTime = wallTime;
	switch (page) {
	case demo::DemoPageId::kAdiFlow:
		demo::DemoDrawAdiFlowPage(frameTime);
		break;
	case demo::DemoPageId::kTest:
		demo::DemoDrawTestPage(frameTime);
		break;
	}
	demo::DemoDrawPageTabs(page);
}

namespace oglx::app {

// 组装回调并启动桌面演示主循环。
int RunVulkanStudyDemo(int /*argc*/, char** /*argv*/) noexcept {
	oglx::platform::VulkanStudyDemoCallbacks cb{};
	cb.on_poll_host_input = VulkanStudyDemoPollHostInput;
	cb.on_frame = VulkanStudyDemoFrame;
	return oglx::platform::RunVulkanStudyDesktopDemo(&cb);
}

} // namespace oglx::app

