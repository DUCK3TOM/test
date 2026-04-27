#pragma once

#include "oglx/api/sgl_types.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <array>

// ============================================================
// OglxMatrixStack
//
// 职责：管理 SGL 的 ModelView/Projection 矩阵栈。
// 对应 main.cpp 中的 currentTransformMatrix、matrixStack、
// orthoLeft/Right/Bottom/Top、viewportX/Y/Width/Height。
//
// DO-178C：
//  - 使用 std::array 固定容量（SGL_MAX_STACK = 32 层），
//    无动态分配，无异常。
//  - 所有操作返回 bool 表示成功/失败（错误码由外层 ErrorQueue 记录）。
// ============================================================
class OglxMatrixStack final {
public:
    // 初始化（传入 ortho 参数和视口参数）
    void Init(float left, float right, float bottom, float top,
              int32_t vpX, int32_t vpY, int32_t vpW, int32_t vpH) noexcept;

    // 完全重置（sglInit 时调用）
    void ResetFull() noexcept;

    // 每帧重置（sglReset 时调用，清空矩阵栈并重载 Identity）
    void ResetPerFrame() noexcept;

    // ------ 正交投影 ------

    // 对应 sglOrtho。仅允许在矩阵栈为空时调用。
    // 返回 false 表示参数错误或栈非空。
    bool SetOrtho(float left, float right, float bottom, float top) noexcept;

    // ------ 视口 ------

    // 对应 sglViewport。仅允许在矩阵栈为空时调用。
    bool SetViewport(int32_t x, int32_t y, int32_t width, int32_t height) noexcept;

    int32_t GetViewportX() const noexcept      { return viewportX_; }
    int32_t GetViewportY() const noexcept      { return viewportY_; }
    int32_t GetViewportWidth() const noexcept  { return viewportWidth_; }
    int32_t GetViewportHeight() const noexcept { return viewportHeight_; }

    // ------ 矩阵操作 ------

    // 对应 sglLoadIdentity
    void LoadIdentity() noexcept;

    // 对应 sglPushMatrix
    bool Push() noexcept;

    // 对应 sglPopMatrix
    bool Pop() noexcept;

    // 对应 sglPushMatrixAndTranslate
    bool PushAndTranslate(float x, float y) noexcept;

    // 对应 sglPopMatrixAndTranslate（等价于 Pop）
    bool PopAndTranslate() noexcept;

    // 对应 sglRotatef（旋转角度单位：度）
    void Rotatef(float angleDeg) noexcept;

    // 对应 sglTranslatef
    void Translatef(float x, float y) noexcept;

    // 对应 sglScalef
    void Scalef(float x, float y) noexcept;

    // 对应 sglMatrixtf（3x3 仿射矩阵，行主序传入）
    void LoadMatrix3x3(const float m[3][3]) noexcept;

    // ------ 坐标变换 ------

    // 逻辑坐标 -> 像素坐标（对应 sglConvertPointToPixel）
    void ConvertPointToPixel(float x, float y,
                              float* outPx, float* outPy) const noexcept;

    // 像素坐标 -> 逻辑坐标（对应 sglConvertPixelToPoint）
    void ConvertPixelToPoint(float px, float py,
                              float* outX, float* outY) const noexcept;

    // ------ 访问器 ------

    const glm::mat4& GetCurrent() const noexcept   { return current_; }
    glm::mat4&       GetCurrent() noexcept          { return current_; }

    bool IsStackEmpty() const noexcept             { return stackSize_ == 0U; }
    uint32_t GetStackDepth() const noexcept        { return stackSize_; }

    float GetOrthoLeft()   const noexcept { return orthoLeft_; }
    float GetOrthoRight()  const noexcept { return orthoRight_; }
    float GetOrthoBottom() const noexcept { return orthoBottom_; }
    float GetOrthoTop()    const noexcept { return orthoTop_; }

private:
    glm::mat4 current_{1.0f};
    std::array<glm::mat4, SGL_MAX_STACK> stack_{};
    uint32_t  stackSize_ = 0U;

    float   orthoLeft_   = 0.0f;
    float   orthoRight_  = 800.0f;
    float   orthoBottom_ = 600.0f;
    float   orthoTop_    = 0.0f;

    int32_t viewportX_      = 0;
    int32_t viewportY_      = 0;
    int32_t viewportWidth_  = 800;
    int32_t viewportHeight_ = 600;

    static constexpr float FLOAT_EPS = 1.0e-10f;
};
