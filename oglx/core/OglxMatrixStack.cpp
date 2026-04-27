#include "oglx/core/OglxMatrixStack.hpp"
#include <glm/gtc/matrix_inverse.hpp>
#include <cassert>
#include <cmath>
#include <algorithm>

void OglxMatrixStack::Init(float left, float right, float bottom, float top,
                            int32_t vpX, int32_t vpY, int32_t vpW, int32_t vpH) noexcept {
    orthoLeft_      = left;
    orthoRight_     = right;
    orthoBottom_    = bottom;
    orthoTop_       = top;
    viewportX_      = vpX;
    viewportY_      = vpY;
    viewportWidth_  = vpW;
    viewportHeight_ = vpH;
    stackSize_      = 0U;
    current_        = glm::ortho(left, right, bottom, top);
}

void OglxMatrixStack::ResetFull() noexcept {
    stackSize_ = 0U;
    current_   = glm::mat4{1.0f};
}

void OglxMatrixStack::ResetPerFrame() noexcept {
    // 每帧 sglReset()：清空矩阵栈，重载 Identity
    stackSize_ = 0U;
    LoadIdentity();
}

bool OglxMatrixStack::SetOrtho(float left, float right,
                                float bottom, float top) noexcept {
    if (stackSize_ != 0U) {
        return false; // 矩阵栈非空，禁止修改 ortho
    }
    if (std::abs(right - left)   < FLOAT_EPS ||
        std::abs(top   - bottom) < FLOAT_EPS) {
        return false;
    }
    orthoLeft_   = left;
    orthoRight_  = right;
    orthoBottom_ = bottom;
    orthoTop_    = top;
    LoadIdentity();
    return true;
}

bool OglxMatrixStack::SetViewport(int32_t x, int32_t y,
                                   int32_t width, int32_t height) noexcept {
    if (stackSize_ != 0U) {
        return false;
    }
    if (width < 1 || height < 1) {
        return false;
    }
    viewportX_      = x;
    viewportY_      = y;
    viewportWidth_  = width;
    viewportHeight_ = height;
    return true;
}

void OglxMatrixStack::LoadIdentity() noexcept {
    current_ = glm::ortho(orthoLeft_, orthoRight_, orthoBottom_, orthoTop_);
}

bool OglxMatrixStack::Push() noexcept {
    if (stackSize_ >= SGL_MAX_STACK) {
        assert(stackSize_ == SGL_MAX_STACK);
        return false; // 栈溢出
    }
    assert(stackSize_ < SGL_MAX_STACK);
    stack_[stackSize_++] = current_;
    assert(stackSize_ <= SGL_MAX_STACK);
    return true;
}

bool OglxMatrixStack::Pop() noexcept {
    if (stackSize_ == 0U) {
        return false; // 栈下溢
    }
    assert(stackSize_ > 0U && stackSize_ <= SGL_MAX_STACK);
    current_ = stack_[--stackSize_];
    assert(stackSize_ < SGL_MAX_STACK);
    return true;
}

bool OglxMatrixStack::PushAndTranslate(float x, float y) noexcept {
    if (!Push()) {
        return false;
    }
    Translatef(x, y);
    return true;
}

bool OglxMatrixStack::PopAndTranslate() noexcept {
    return Pop();
}

void OglxMatrixStack::Rotatef(float angleDeg) noexcept {
    current_ = glm::rotate(current_,
                            glm::radians(angleDeg),
                            glm::vec3(0.0f, 0.0f, 1.0f));
}

void OglxMatrixStack::Translatef(float x, float y) noexcept {
    current_ = glm::translate(current_, glm::vec3(x, y, 0.0f));
}

void OglxMatrixStack::Scalef(float x, float y) noexcept {
    current_ = glm::scale(current_, glm::vec3(x, y, 1.0f));
}

void OglxMatrixStack::LoadMatrix3x3(const float m[3][3]) noexcept {
    // 行主序 3x3 仿射矩阵提升为 mat4（嵌入左上角）
    glm::mat3 m3{
        m[0][0], m[1][0], m[2][0],
        m[0][1], m[1][1], m[2][1],
        m[0][2], m[1][2], m[2][2],
    };
    current_ = current_ * glm::mat4(m3);
}

void OglxMatrixStack::ConvertPointToPixel(float x, float y,
                                           float* outPx, float* outPy) const noexcept {
    if (outPx == nullptr || outPy == nullptr) { return; }
    glm::vec4 ndc = current_ * glm::vec4(x, y, 0.0f, 1.0f);
    const float w = (std::abs(ndc.w) < FLOAT_EPS) ? 1.0f : ndc.w;
    const float ndcX =  ndc.x / w;
    const float ndcY =  ndc.y / w;
    *outPx = (ndcX *  0.5f + 0.5f) * static_cast<float>(viewportWidth_)  + static_cast<float>(viewportX_);
    *outPy = (ndcY * -0.5f + 0.5f) * static_cast<float>(viewportHeight_) + static_cast<float>(viewportY_);
}

void OglxMatrixStack::ConvertPixelToPoint(float px, float py,
                                           float* outX, float* outY) const noexcept {
    if (outX == nullptr || outY == nullptr) { return; }
    const float vw  = static_cast<float>(viewportWidth_);
    const float vh  = static_cast<float>(viewportHeight_);
    const float vx  = static_cast<float>(viewportX_);
    const float vy  = static_cast<float>(viewportY_);
    const float ndcX = ((px - vx) / vw) * 2.0f - 1.0f;
    const float ndcY = -(((py - vy) / vh) * 2.0f - 1.0f);
    const glm::mat4 inv = glm::inverse(current_);
    const glm::vec4 user = inv * glm::vec4(ndcX, ndcY, 0.0f, 1.0f);
    const float w = (std::abs(user.w) < FLOAT_EPS) ? 1.0f : user.w;
    *outX = user.x / w;
    *outY = user.y / w;
}
