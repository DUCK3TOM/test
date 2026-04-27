#include "oglx/text/OglxTextEngine.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

void OglxTextEngine::ReserveScratch(std::size_t maxVertices) {
	fontBatchScratch_.reserve(maxVertices);
}

void OglxTextEngine::BuildBuiltinFontAtlas(std::vector<unsigned char>& buf, int& w, int& h) {
// 每个字符 5 字节，每字节代表一行（bit4=左, bit0=右），共 7 行（第8行留空）
		// 覆盖 ASCII 32(' ') 到 126('~')，共 95 个字符
		static const uint8_t kFont5x7[95][7] = {
			{0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 32 ' '
			{0x04,0x04,0x04,0x04,0x00,0x04,0x00}, // 33 '!'
			{0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}, // 34 '"'
			{0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x00}, // 35 '#'
			{0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, // 36 '$'
			{0x18,0x19,0x02,0x04,0x08,0x13,0x03}, // 37 '%'
			{0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}, // 38 '&'
			{0x04,0x04,0x00,0x00,0x00,0x00,0x00}, // 39 '\''
			{0x02,0x04,0x08,0x08,0x08,0x04,0x02}, // 40 '('
			{0x08,0x04,0x02,0x02,0x02,0x04,0x08}, // 41 ')'
			{0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, // 42 '*'
			{0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, // 43 '+'
			{0x00,0x00,0x00,0x00,0x06,0x04,0x08}, // 44 ','
			{0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, // 45 '-'
			{0x00,0x00,0x00,0x00,0x00,0x06,0x00}, // 46 '.'
			{0x01,0x02,0x02,0x04,0x08,0x08,0x10}, // 47 '/'
			{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 48 '0'
			{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 49 '1'
			{0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, // 50 '2'
			{0x1F,0x01,0x02,0x06,0x01,0x11,0x0E}, // 51 '3'
			{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 52 '4'
			{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 53 '5'
			{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // 54 '6'
			{0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // 55 '7'
			{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 56 '8'
			{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // 57 '9'
			{0x00,0x06,0x00,0x00,0x06,0x00,0x00}, // 58 ':'
			{0x00,0x06,0x00,0x00,0x06,0x04,0x08}, // 59 ';'
			{0x02,0x04,0x08,0x10,0x08,0x04,0x02}, // 60 '<'
			{0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, // 61 '='
			{0x08,0x04,0x02,0x01,0x02,0x04,0x08}, // 62 '>'
			{0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, // 63 '?'
			{0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}, // 64 '@'
			{0x04,0x0A,0x11,0x11,0x1F,0x11,0x11}, // 65 'A'
			{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // 66 'B'
			{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // 67 'C'
			{0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, // 68 'D'
			{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // 69 'E'
			{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // 70 'F'
			{0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, // 71 'G'
			{0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // 72 'H'
			{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // 73 'I'
			{0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // 74 'J'
			{0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // 75 'K'
			{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // 76 'L'
			{0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // 77 'M'
			{0x11,0x11,0x19,0x15,0x13,0x11,0x11}, // 78 'N'
			{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // 79 'O'
			{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // 80 'P'
			{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // 81 'Q'
			{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // 82 'R'
			{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // 83 'S'
			{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // 84 'T'
			{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // 85 'U'
			{0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // 86 'V'
			{0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, // 87 'W'
			{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // 88 'X'
			{0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // 89 'Y'
			{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // 90 'Z'
			{0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, // 91 '['
			{0x10,0x08,0x08,0x04,0x02,0x02,0x01}, // 92 '\\'
			{0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, // 93 ']'
			{0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, // 94 '^'
			{0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, // 95 '_'
			{0x08,0x04,0x00,0x00,0x00,0x00,0x00}, // 96 '`'
			{0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F}, // 97 'a'
			{0x10,0x10,0x1E,0x11,0x11,0x11,0x1E}, // 98 'b'
			{0x00,0x00,0x0E,0x10,0x10,0x10,0x0E}, // 99 'c'
			{0x01,0x01,0x0F,0x11,0x11,0x11,0x0F}, // 100 'd'
			{0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E}, // 101 'e'
			{0x06,0x09,0x08,0x1C,0x08,0x08,0x08}, // 102 'f'
			{0x00,0x00,0x0F,0x11,0x11,0x0F,0x01}, // 103 'g' (下沉)
			{0x10,0x10,0x1E,0x11,0x11,0x11,0x11}, // 104 'h'
			{0x04,0x00,0x0C,0x04,0x04,0x04,0x0E}, // 105 'i'
			{0x02,0x00,0x06,0x02,0x02,0x12,0x0C}, // 106 'j'
			{0x10,0x10,0x11,0x12,0x1C,0x12,0x11}, // 107 'k'
			{0x0C,0x04,0x04,0x04,0x04,0x04,0x0E}, // 108 'l'
			{0x00,0x00,0x1A,0x15,0x15,0x11,0x11}, // 109 'm'
			{0x00,0x00,0x1E,0x11,0x11,0x11,0x11}, // 110 'n'
			{0x00,0x00,0x0E,0x11,0x11,0x11,0x0E}, // 111 'o'
			{0x00,0x00,0x1E,0x11,0x11,0x1E,0x10}, // 112 'p' (下沉)
			{0x00,0x00,0x0F,0x11,0x11,0x0F,0x01}, // 113 'q' (下沉)
			{0x00,0x00,0x16,0x19,0x10,0x10,0x10}, // 114 'r'
			{0x00,0x00,0x0E,0x10,0x0E,0x01,0x1E}, // 115 's'
			{0x08,0x08,0x1C,0x08,0x08,0x09,0x06}, // 116 't'
			{0x00,0x00,0x11,0x11,0x11,0x11,0x0F}, // 117 'u'
			{0x00,0x00,0x11,0x11,0x11,0x0A,0x04}, // 118 'v'
			{0x00,0x00,0x11,0x15,0x15,0x15,0x0A}, // 119 'w'
			{0x00,0x00,0x11,0x0A,0x04,0x0A,0x11}, // 120 'x'
			{0x00,0x00,0x11,0x11,0x0F,0x01,0x0E}, // 121 'y' (下沉)
			{0x00,0x00,0x1F,0x02,0x04,0x08,0x1F}, // 122 'z'
			{0x06,0x08,0x08,0x18,0x08,0x08,0x06}, // 123 '{'
			{0x04,0x04,0x04,0x00,0x04,0x04,0x04}, // 124 '|'
			{0x0C,0x02,0x02,0x03,0x02,0x02,0x0C}, // 125 '}'
			{0x08,0x15,0x02,0x00,0x00,0x00,0x00}, // 126 '~'
		};

		// 图集尺寸：16列 × 6行，每格 16×16 = 256×96 像素
		w = 256;
		h = 96;
		buf.assign(static_cast<size_t>(w * h), 0U);

		for (int charIdx = 0; charIdx < 95; ++charIdx) {
			const int col = charIdx % 16;
			const int row = charIdx / 16;
			// 字形在格内居中：16×16 格，字形 5×7，左偏移 5，上偏移 3
			const int baseX = col * 16 + 5;
			const int baseY = row * 16 + 3;
			for (int gy = 0; gy < 7; ++gy) {
				const uint8_t rowBits = kFont5x7[charIdx][gy];
				for (int gx = 0; gx < 5; ++gx) {
					// bit4 = 最左列，bit0 = 最右列
					const bool lit = ((rowBits >> (4 - gx)) & 1U) != 0U;
					if (lit) {
						const int px = baseX + gx;
						const int py = baseY + gy;
						if (px < w && py < h) {
							buf[static_cast<size_t>(py * w + px)] = 0xFFU;
						}
					}
				}
			}
		}
}

void OglxTextEngine::LoadFontsInto(sgl_font_entry* destTable, std::uint32_t* destCount,
                                   const sgl_font_entry* src, std::uint32_t srcCount) noexcept {
	if (destTable == nullptr || destCount == nullptr || src == nullptr || srcCount == 0U) {
		return;
	}
	const std::uint32_t loadCount = (srcCount < OGLX_MAX_FONT_ENTRIES) ? srcCount : OGLX_MAX_FONT_ENTRIES;
	for (std::uint32_t i = 0U; i < loadCount; ++i) {
		destTable[i] = src[i];
		destTable[i].valid = true;
		bool hasGlyphs = false;
		for (std::uint32_t g = 0U; g < OGLX_MAX_FONT_GLYPHS; ++g) {
			if (destTable[i].glyphs[g].advance > 0.0f) {
				hasGlyphs = true;
				break;
			}
		}
		if (!hasGlyphs) {
			const float em = destTable[i].em;
			const float cw = em * destTable[i].charAspect;
			constexpr float kCols = 16.0f;
			constexpr float kRows = 6.0f;
			const float cu = 1.0f / kCols;
			const float cv = 1.0f / kRows;
			for (std::uint32_t g = 32U; g < 127U; ++g) {
				sgl_glyph_metrics& gm = destTable[i].glyphs[g];
				gm.advance = cw;
				gm.bearingX = 0.0f;
				gm.bearingY = em;
				gm.width = cw;
				gm.height = em;
				const std::uint32_t idx = g - 32U;
				const std::uint32_t col = idx % static_cast<std::uint32_t>(kCols);
				const std::uint32_t row = idx / static_cast<std::uint32_t>(kCols);
				gm.u0 = static_cast<float>(col) * cu;
				gm.v0 = static_cast<float>(row) * cv;
				gm.u1 = gm.u0 + cu;
				gm.v1 = gm.v0 + cv;
			}
		}
	}
	*destCount = loadCount;
}

unsigned char OglxTextEngine::ToRenderableAscii(unsigned char c) noexcept {
	if (c == static_cast<unsigned char>('\t')) {
		return static_cast<unsigned char>(' ');
	}
	if (c >= 32U && c <= 126U) {
		return c;
	}
	return static_cast<unsigned char>('?');
}

float OglxTextEngine::GlyphAdvanceScaled(const sgl_font_entry& fe, unsigned char c, float em) const noexcept {
	const float emScale = em / ((fe.em > 0.0f) ? fe.em : 24.0f);
	const float fallbackW = em * fe.charAspect;
	if (c >= OGLX_MAX_FONT_GLYPHS) {
		return fallbackW;
	}
	const float adv = fe.glyphs[c].advance;
	return (adv > 0.0f) ? (adv * emScale) : fallbackW;
}

float OglxTextEngine::MeasureStringWidth(const OglxTextLayoutEnv& env, const SGLbyte* str) const noexcept {
	if (str == nullptr) {
		return 0.0f;
	}
	const sgl_font_entry& fe = env.activeFont;
	const float em = env.em;
	float w = 0.0f;
	for (const SGLbyte* p = str; *p != 0; ++p) {
		const auto c = ToRenderableAscii(static_cast<unsigned char>(*p));
		w += GlyphAdvanceScaled(fe, c, em);
	}
	return w;
}

void OglxTextEngine::ComputeAlignedOrigin(const OglxTextLayoutEnv& env, const SGLbyte* str,
                                          float x, float y, float& penX, float& baseY) const noexcept {
	const float totalW = MeasureStringWidth(env, str);
	const float charH = env.em;

	penX = x;
	if (env.textAlignH == SGL_ALIGN_CENTER) {
		penX = x - totalW * 0.5f;
	} else if (env.textAlignH == SGL_ALIGN_RIGHT) {
		penX = x - totalW;
	}

	baseY = y;
	if (env.textAlignV == SGL_ALIGN_TOP) {
		baseY = y + charH;
	} else if (env.textAlignV == SGL_ALIGN_MIDDLE) {
		baseY = y + charH * 0.5f;
	}
}

void OglxTextEngine::LogExceededBudget(const char* msg) {
	if (logFatal_) {
		logFatal_(std::string(msg));
	}
}

void OglxTextEngine::CommitScratchIfAny() {
	if (fontBatchScratch_.empty()) {
		return;
	}
	if (quadCommit_) {
		quadCommit_(fontBatchScratch_);
	}
	fontBatchScratch_.clear();
}

void OglxTextEngine::LayoutAndDrawString(const OglxTextLayoutEnv& env, const SGLbyte* str, float penX, float baseY) {
	if (str == nullptr) {
		return;
	}
	const sgl_font_entry& fe = env.activeFont;
	const float em = env.em;
	const float charH = em;
	fontBatchScratch_.clear();
	std::size_t drawn = 0U;
	const float emScale = em / ((fe.em > 0.0f) ? fe.em : 24.0f);

	for (const SGLbyte* s = str; *s != 0 && drawn < OGLX_TEXT_MAX_CHARS_PER_CALL; ++s) {
		const auto c = ToRenderableAscii(static_cast<unsigned char>(*s));
		const sgl_glyph_metrics& gm = fe.glyphs[c];
		const float cw = (gm.advance > 0.0f) ? (gm.advance * emScale) : (em * fe.charAspect);
		const float gw = (gm.width > 0.0f) ? (gm.width * emScale) : cw;
		const float bx = gm.bearingX * emScale;
		const float u0 = gm.u0;
		const float u1 = (gm.u1 > gm.u0) ? gm.u1 : (u0 + 1.0f / 16.0f);
		const float v0 = gm.v0;
		const float v1 = (gm.v1 > gm.v0) ? gm.v1 : (v0 + 1.0f / 6.0f);

		const float x0 = penX + bx;
		const float x1 = x0 + gw;
		const float yt = baseY - charH;
		const float yb = baseY;

		OglxVertex vbl{};
		vbl.pos = { x0, yb };
		vbl.texCoord = { u0, v0 };
		OglxVertex vbr{};
		vbr.pos = { x1, yb };
		vbr.texCoord = { u1, v0 };
		OglxVertex vtr{};
		vtr.pos = { x1, yt };
		vtr.texCoord = { u1, v1 };
		OglxVertex vtl{};
		vtl.pos = { x0, yt };
		vtl.texCoord = { u0, v1 };

		if ((fontBatchScratch_.size() + 4U) > (OGLX_TEXT_MAX_CHARS_PER_CALL * 4U)) {
			LogExceededBudget("Exceeded font batch scratch budget.");
			break;
		}
		fontBatchScratch_.push_back(vbl);
		fontBatchScratch_.push_back(vbr);
		fontBatchScratch_.push_back(vtr);
		fontBatchScratch_.push_back(vtl);

		penX += cw;
		++drawn;
	}
	CommitScratchIfAny();
}

static std::uint32_t CountPrintable(const SGLbyte* str) noexcept {
	if (str == nullptr) {
		return 0U;
	}
	std::uint32_t n = 0U;
	for (const SGLbyte* p = str; *p != 0; ++p) {
		const auto c = static_cast<unsigned char>(*p);
		if (c >= 32U && c <= 126U) {
			++n;
		}
	}
	return n;
}

void OglxTextEngine::DrawString8Legacy(const OglxTextLayoutEnv& env, const SGLbyte* str, float x, float y) {
	if (str == nullptr) {
		return;
	}
	const SGLbyte* s = str;
	const std::size_t printableTotal = CountPrintable(s);
	const std::size_t charCount = std::min(printableTotal, OGLX_TEXT_MAX_CHARS_PER_CALL);
	if (charCount == 0U) {
		return;
	}

	const float em = env.em;
	const float charW = em * 0.62f;
	const float charH = em;
	const float totalW = charW * static_cast<float>(charCount);

	float penX = x;
	if (env.textAlignH == SGL_ALIGN_CENTER) {
		penX = x - totalW * 0.5f;
	} else if (env.textAlignH == SGL_ALIGN_RIGHT) {
		penX = x - totalW;
	}

	float baseY = y;
	if (env.textAlignV == SGL_ALIGN_TOP) {
		baseY = y + charH;
	} else if (env.textAlignV == SGL_ALIGN_MIDDLE) {
		baseY = y + charH * 0.5f;
	}

	constexpr float kCols = 16.0f;
	constexpr float kRows = 6.0f;
	const float cu = 1.0f / kCols;
	const float cv = 1.0f / kRows;

	fontBatchScratch_.clear();
	std::size_t drawn = 0U;

	for (; *s != 0 && drawn < charCount; ++s) {
		const auto c = static_cast<unsigned char>(*s);
		if (c < 32U || c > 126U) {
			continue;
		}
		const int idx = static_cast<int>(c) - 32;
		const int col = idx % static_cast<int>(kCols);
		const int row = idx / static_cast<int>(kCols);
		const float u0 = static_cast<float>(col) * cu;
		const float u1 = u0 + cu;
		const float v0 = static_cast<float>(row) * cv;
		const float v1 = v0 + cv;

		const float x0 = penX;
		const float x1 = penX + charW;
		const float yb = baseY;
		const float yt = baseY - charH;

		OglxVertex vbl{};
		vbl.pos = { x0, yb };
		vbl.texCoord = { u0, v0 };
		OglxVertex vbr{};
		vbr.pos = { x1, yb };
		vbr.texCoord = { u1, v0 };
		OglxVertex vtr{};
		vtr.pos = { x1, yt };
		vtr.texCoord = { u1, v1 };
		OglxVertex vtl{};
		vtl.pos = { x0, yt };
		vtl.texCoord = { u0, v1 };

		if ((fontBatchScratch_.size() + 4U) > (OGLX_TEXT_MAX_CHARS_PER_CALL * 4U)) {
			LogExceededBudget("Exceeded font batch scratch budget.");
			return;
		}
		fontBatchScratch_.push_back(vbl);
		fontBatchScratch_.push_back(vbr);
		fontBatchScratch_.push_back(vtr);
		fontBatchScratch_.push_back(vtl);

		penX += charW;
		++drawn;
	}
	CommitScratchIfAny();
}

void OglxTextEngine::DrawTextArea(const OglxTextAreaEnv& env, const SGLbyte* str,
                                  float par_f_x1, float par_f_y1, float par_f_x2, float par_f_y2,
                                  std::uint8_t par_b_wrap_mode) {
	if (str == nullptr) {
		return;
	}
	const sgl_font_entry& fe = env.activeFont;
	const float em = env.em;
	const float lineH = (fe.lineSpacing > 0.0f) ? (fe.lineSpacing * (em / ((fe.em > 0.0f) ? fe.em : 24.0f))) : em;
	const float boxW = (par_f_x2 > par_f_x1) ? (par_f_x2 - par_f_x1) : 0.0f;
	if (boxW <= 0.0f || lineH <= 0.0f) {
		return;
	}

	static SGLbyte lineBuf[OGLX_MAX_TEXTAREA_LINES][256]{};
	static std::uint32_t lineCount = 0U;
	lineCount = 0U;

	const SGLbyte* src = str;
	std::uint32_t col = 0U;
	std::uint32_t lineIdx = 0U;
	lineBuf[0][0] = 0;

	while (*src != 0 && lineIdx < OGLX_MAX_TEXTAREA_LINES) {
		const auto rawCh = static_cast<unsigned char>(*src);
		++src;
		const auto ch = ToRenderableAscii(rawCh);

		bool isLineSep = (ch == static_cast<unsigned char>('\n'));
		for (std::uint32_t si = 0U; si < env.lineSepCount && !isLineSep; ++si) {
			isLineSep = (ch == static_cast<unsigned char>(env.lineSeparators[si]));
		}
		if (isLineSep) {
			lineBuf[lineIdx][col] = 0;
			++lineIdx;
			col = 0U;
			if (lineIdx < OGLX_MAX_TEXTAREA_LINES) {
				lineBuf[lineIdx][0] = 0;
			}
			continue;
		}

		if (par_b_wrap_mode == SGL_TEXTAREA_CHAR_WRAP || par_b_wrap_mode == SGL_TEXTAREA_WORD_WRAP) {
			const float cw = GlyphAdvanceScaled(fe, ch, em);
			float lineW = 0.0f;
			for (std::uint32_t ci = 0U; ci < col; ++ci) {
				const auto cc = ToRenderableAscii(static_cast<unsigned char>(lineBuf[lineIdx][ci]));
				lineW += GlyphAdvanceScaled(fe, cc, em);
			}
			if (lineW + cw > boxW && col > 0U && par_b_wrap_mode != SGL_TEXTAREA_NO_WRAP) {
				if (par_b_wrap_mode == SGL_TEXTAREA_WORD_WRAP) {
					std::int32_t breakPos = -1;
					for (std::int32_t wi = static_cast<std::int32_t>(col) - 1; wi >= 0; --wi) {
						if (lineBuf[lineIdx][wi] == static_cast<SGLbyte>(' ')) {
							breakPos = wi;
							break;
						}
					}
					if (breakPos >= 0) {
						const std::uint32_t carry = col - static_cast<std::uint32_t>(breakPos + 1);
						SGLbyte carryBuf[256]{};
						for (std::uint32_t ci = 0U; ci < carry && ci < 255U; ++ci) {
							carryBuf[ci] = lineBuf[lineIdx][static_cast<std::uint32_t>(breakPos + 1) + ci];
						}
						lineBuf[lineIdx][static_cast<std::uint32_t>(breakPos)] = 0;
						++lineIdx;
						col = 0U;
						if (lineIdx < OGLX_MAX_TEXTAREA_LINES) {
							for (std::uint32_t ci = 0U; ci < carry && ci < 255U; ++ci) {
								lineBuf[lineIdx][col++] = carryBuf[ci];
							}
							lineBuf[lineIdx][col] = 0;
						}
					} else {
						lineBuf[lineIdx][col] = 0;
						++lineIdx;
						col = 0U;
						if (lineIdx < OGLX_MAX_TEXTAREA_LINES) {
							lineBuf[lineIdx][0] = 0;
						}
					}
				} else {
					lineBuf[lineIdx][col] = 0;
					++lineIdx;
					col = 0U;
					if (lineIdx < OGLX_MAX_TEXTAREA_LINES) {
						lineBuf[lineIdx][0] = 0;
					}
				}
			}
		}

		if (col < 255U) {
			lineBuf[lineIdx][col] = static_cast<SGLbyte>(ch);
			++col;
		}
	}
	if (col > 0U && lineIdx < OGLX_MAX_TEXTAREA_LINES) {
		lineBuf[lineIdx][col] = 0;
		lineCount = lineIdx + 1U;
	} else {
		lineCount = lineIdx;
	}

	float curY = par_f_y2;
	for (std::uint32_t li = 0U; li < lineCount; ++li) {
		if (curY - lineH < par_f_y1) {
			break;
		}
		OglxTextLayoutEnv lineEnv = env;
		float penX = par_f_x1;
		if (env.textAlignH == SGL_ALIGN_CENTER) {
			penX = par_f_x1 + (boxW - MeasureStringWidth(env, lineBuf[li])) * 0.5f;
		} else if (env.textAlignH == SGL_ALIGN_RIGHT) {
			penX = par_f_x2 - MeasureStringWidth(env, lineBuf[li]);
		}
		LayoutAndDrawString(lineEnv, lineBuf[li], penX, curY);
		curY -= lineH;
	}
}

void OglxTextEngine::DrawFormattedLong(const OglxTextLayoutEnv& env, std::int32_t value, std::int32_t nbDigits,
                                       float x, float y) {
	char buf[32]{};
	const int digits = (nbDigits > 0 && nbDigits < 30) ? nbDigits : 10;
	(void)std::snprintf(buf, sizeof(buf), "%*d", digits, value);
	float penX = 0.0f;
	float baseY = 0.0f;
	ComputeAlignedOrigin(env, reinterpret_cast<const SGLbyte*>(buf), x, y, penX, baseY);
	LayoutAndDrawString(env, reinterpret_cast<const SGLbyte*>(buf), penX, baseY);
}

void OglxTextEngine::DrawFormattedFloat(const OglxTextLayoutEnv& env, float value,
                                        std::int32_t nbIntDigits, std::int32_t nbFracDigits, std::int32_t format,
                                        float x, float y) {
	char buf[64]{};
	const int intDig = (nbIntDigits > 0 && nbIntDigits < 20) ? nbIntDigits : 6;
	const int fracDig = (nbFracDigits >= 0 && nbFracDigits < 10) ? nbFracDigits : 2;
	const bool signAlways = (format & SGL_FORMAT_SIGN_ALWAYS) != 0;
	const int totalWidth = intDig + 1 + fracDig + (signAlways ? 1 : 0);
	if (signAlways && value >= 0.0f) {
		(void)std::snprintf(buf, sizeof(buf), "%+*.*f", totalWidth, fracDig, static_cast<double>(value));
	} else {
		(void)std::snprintf(buf, sizeof(buf), "%*.*f", totalWidth, fracDig, static_cast<double>(value));
	}
	float penX = 0.0f;
	float baseY = 0.0f;
	ComputeAlignedOrigin(env, reinterpret_cast<const SGLbyte*>(buf), x, y, penX, baseY);
	LayoutAndDrawString(env, reinterpret_cast<const SGLbyte*>(buf), penX, baseY);
}

void OglxTextEngine::DrawAlignedString(const OglxTextLayoutEnv& env, const SGLbyte* str, float x, float y) {
	if (str == nullptr) {
		return;
	}
	float penX = 0.0f;
	float baseY = 0.0f;
	ComputeAlignedOrigin(env, str, x, y, penX, baseY);
	LayoutAndDrawString(env, str, penX, baseY);
}
