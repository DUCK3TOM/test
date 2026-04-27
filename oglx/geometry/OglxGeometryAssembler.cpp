#include "oglx/geometry/OglxGeometryAssembler.hpp"

#include <algorithm>
#include <cmath>
#include <array>

namespace {

constexpr float kEpsilon = 1.0e-6f;

} // namespace

OglxGeometryAssembler::OglxGeometryAssembler() noexcept {
    InitPathStorage();
}

void OglxGeometryAssembler::InitPathStorage() {
    pathSubPaths_.resize(OGLX_GEOM_MAX_PATH_SUBPATH_SLOTS);
    for (std::size_t i = 0U; i < OGLX_GEOM_MAX_PATH_SUBPATH_SLOTS; ++i) {
        pathSubPaths_[i].clear();
        pathSubPaths_[i].reserve(4096U);
    }
    pathSubPathCount_ = 0U;
}

void OglxGeometryAssembler::ClearTemp() noexcept {
    tempVertices_.clear();
}

void OglxGeometryAssembler::ReserveTemp(std::size_t capacity) {
    tempVertices_.reserve(capacity);
}

void OglxGeometryAssembler::SetArcSegmentRequest(bool clockwise, float angleDeg) noexcept {
    arcPending_   = true;
    arcClockwise_ = clockwise;
    arcAngleDeg_  = angleDeg;
}

void OglxGeometryAssembler::ClearArcSegmentRequest() noexcept {
    arcPending_ = false;
}

bool OglxGeometryAssembler::AppendTexVertex4f(float x, float y, float u, float v, std::size_t maxVertices) noexcept {
    if (tempVertices_.size() >= maxVertices || tempVertices_.size() == tempVertices_.max_size()) {
        return false;
    }
    OglxVertex vtx{};
    vtx.pos      = { x, y };
    vtx.texCoord = { u, v };
    tempVertices_.push_back(vtx);
    return true;
}

bool OglxGeometryAssembler::AppendArcSegmentVertices(float endX, float endY, std::size_t maxVertices) noexcept {
    if (tempVertices_.empty()) {
        return true;
    }
    const glm::vec2 start_pos = tempVertices_.back().pos;
    const glm::vec2 end_pos{ endX, endY };
    glm::vec2 chord_vec = end_pos - start_pos;
    const float chord_length = glm::length(chord_vec);

    if (chord_length <= kEpsilon) {
        return true;
    }

    const float half_angle_rad = glm::radians(arcAngleDeg_ * 0.5f);

    if (std::abs(half_angle_rad - kPi * 0.5f) < kEpsilon) {
        const glm::vec2 center = (start_pos + end_pos) * 0.5f;
        const float radius = chord_length * 0.5f;
        float start_angle_rad = std::atan2(start_pos.y - center.y, start_pos.x - center.x);
        float sweep_angle_rad = kPi;
        if (arcClockwise_) {
            sweep_angle_rad = -sweep_angle_rad;
        }

        for (int i = 1; i < kArcInterpSegments; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(kArcInterpSegments);
            const float current_angle = start_angle_rad + t * sweep_angle_rad;
            OglxVertex v{};
            v.pos = center + radius * glm::vec2(std::cos(current_angle), std::sin(current_angle));
            if (tempVertices_.size() >= maxVertices) {
                return false;
            }
            tempVertices_.push_back(v);
        }
        return true;
    }

    const float radius = (chord_length * 0.5f) / std::sin(half_angle_rad);
    const float h = radius * std::cos(half_angle_rad);
    const glm::vec2 midpoint = (start_pos + end_pos) * 0.5f;

    glm::vec2 perp_vec = glm::normalize(glm::vec2(-chord_vec.y, chord_vec.x));
    if (arcClockwise_) {
        perp_vec = -perp_vec;
    }

    const glm::vec2 center = midpoint + h * perp_vec;
    float start_angle_rad = std::atan2(start_pos.y - center.y, start_pos.x - center.x);
    float sweep_angle_rad = glm::radians(arcAngleDeg_);
    if (arcClockwise_) {
        sweep_angle_rad = -sweep_angle_rad;
    }

    for (int i = 1; i < kArcInterpSegments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kArcInterpSegments);
        const float current_angle = start_angle_rad + t * sweep_angle_rad;
        OglxVertex v{};
        v.pos = center + radius * glm::vec2(std::cos(current_angle), std::sin(current_angle));
        if (tempVertices_.size() >= maxVertices) {
            return false;
        }
        tempVertices_.push_back(v);
    }
    return true;
}

bool OglxGeometryAssembler::AppendVertex2f(float x, float y, std::size_t maxVertices) noexcept {
    if (tempVertices_.size() >= maxVertices) {
        return false;
    }

    if (arcPending_) {
        arcPending_ = false;
        if (!AppendArcSegmentVertices(x, y, maxVertices)) {
            return false;
        }
    }

    if (tempVertices_.size() >= maxVertices) {
        return false;
    }
    OglxVertex v{};
    v.pos = { x, y };
    tempVertices_.push_back(v);
    return true;
}

void OglxGeometryAssembler::ResetPathSubPaths() noexcept {
    for (std::size_t i = 0U; i < pathSubPathCount_; ++i) {
        pathSubPaths_[i].clear();
    }
    pathSubPathCount_ = 0U;
}

bool OglxGeometryAssembler::BeginNewPathSubPath(const OglxVertex& startVertex) noexcept {
    if (pathSubPathCount_ >= OGLX_GEOM_MAX_PATH_SUBPATH_SLOTS) {
        return false;
    }
    std::vector<OglxVertex>& subPath = pathSubPaths_[pathSubPathCount_];
    subPath.clear();
    subPath.push_back(startVertex);
    ++pathSubPathCount_;
    return true;
}

bool OglxGeometryAssembler::AppendPathVertex(const OglxVertex& v) noexcept {
    if (pathSubPathCount_ == 0U) {
        return false;
    }
    std::vector<OglxVertex>& subPath = pathSubPaths_[pathSubPathCount_ - 1U];
    if (subPath.size() >= OGLX_GEOM_MAX_VERTS_PER_SUBPATH) {
        return false;
    }
    subPath.push_back(v);
    return true;
}

float OglxGeometryAssembler::AngleBetween(const glm::vec2& v1, const glm::vec2& v2) noexcept {
    const float dot = glm::dot(v1, v2);
    const float det = v1.x * v2.y - v1.y * v2.x;
    return std::atan2(det, dot);
}

std::tuple<glm::vec2, float, float, float, float> OglxGeometryAssembler::ComputeEllipticalArcCenter(
    glm::vec2 p0,
    glm::vec2 p1,
    float rx,
    float ry,
    float phi_rad,
    bool fA,
    bool fS) noexcept {
    const float cos_phi = std::cos(phi_rad);
    const float sin_phi = std::sin(phi_rad);

    glm::vec2 p1_prime;
    p1_prime.x = cos_phi * (p0.x - p1.x) * 0.5f + sin_phi * (p0.y - p1.y) * 0.5f;
    p1_prime.y = -sin_phi * (p0.x - p1.x) * 0.5f + cos_phi * (p0.y - p1.y) * 0.5f;

    float rx_m = rx;
    float ry_m = ry;
    const float radii_check = (p1_prime.x * p1_prime.x) / (rx_m * rx_m) + (p1_prime.y * p1_prime.y) / (ry_m * ry_m);
    if (radii_check > 1.0f) {
        rx_m = std::sqrt(radii_check) * rx_m;
        ry_m = std::sqrt(radii_check) * ry_m;
    }

    float t1 = (rx_m * rx_m * ry_m * ry_m) - (rx_m * rx_m * p1_prime.y * p1_prime.y) - (ry_m * ry_m * p1_prime.x * p1_prime.x);
    const float t2 = (rx_m * rx_m * p1_prime.y * p1_prime.y) + (ry_m * ry_m * p1_prime.x * p1_prime.x);
    if (t1 < 0.0f) {
        t1 = 0.0f;
    }

    float c_scale = std::sqrt(t1 / t2);
    if (fA == fS) {
        c_scale = -c_scale;
    }

    glm::vec2 center_prime;
    center_prime.x = c_scale * (rx_m * p1_prime.y / ry_m);
    center_prime.y = c_scale * (-(ry_m * p1_prime.x / rx_m));

    const glm::vec2 mid_point = (p0 + p1) * 0.5f;
    glm::vec2 center;
    center.x = cos_phi * center_prime.x - sin_phi * center_prime.y + mid_point.x;
    center.y = sin_phi * center_prime.x + cos_phi * center_prime.y + mid_point.y;

    const glm::vec2 u = (p1_prime - center_prime) / glm::vec2(rx_m, ry_m);
    const glm::vec2 vv = (-p1_prime - center_prime) / glm::vec2(rx_m, ry_m);

    float start_angle = AngleBetween({ 1.0f, 0.0f }, u);
    float sweep_angle = AngleBetween(u, vv);

    if (!fS && sweep_angle > 0.0f) {
        sweep_angle -= 2.0f * kPi;
    } else if (fS && sweep_angle < 0.0f) {
        sweep_angle += 2.0f * kPi;
    }

    return std::make_tuple(center, start_angle, sweep_angle, rx_m, ry_m);
}
