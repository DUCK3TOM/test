#version 450

struct ObjectData {
    mat4 transform;
    vec4 color;
    vec4 haloColor;
    float lineWidth;
    uint stipplePattern;
    float stippleFactor;
    uint hasHalo;
    uint hasRoundCaps;
    float totalLineLength;
    float padding1;
    float padding2;
};

layout(set = 0, binding = 0) readonly buffer ObjectBuffer {
    ObjectData objects[];
} objectBuffer;
layout(set = 0, binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 v_centerline_uv;      
layout(location = 1) in float v_segmentLength;
layout(location = 3) in flat uint v_objectID;     

layout(location = 0) out vec4 outColor;

const float haloSize = 10.0;

void main() {
    ObjectData push = objectBuffer.objects[v_objectID];

    // --- 1. 圆形端点逻辑 (使用像素/世界单位) ---
    if (push.hasRoundCaps == 1) {
        float totalWidth = push.lineWidth + (push.hasHalo == 1 ? haloSize * 2.0 : 0.0);
        float r = totalWidth * 0.5; // 半径
        float dist_from_center_sq = v_centerline_uv.y * v_centerline_uv.y;
        float dist_along_line = v_centerline_uv.x;
        float length_to_use = v_segmentLength;

        if (dist_along_line < 0.0) {
            if ( (dist_along_line * dist_along_line + dist_from_center_sq) > (r * r) ) {
                discard;
            }
        } else if (dist_along_line > length_to_use) {
            float dx = dist_along_line - length_to_use;
            if ( (dx * dx + dist_from_center_sq) > (r * r) ) {
                discard;
            }
        }
    }

    // --- 2. 光晕逻辑 (使用像素/世界单位) ---
    vec4 baseColor = push.color;
    float alpha = push.color.a;
    if (push.hasHalo == 1) {
        float coreRadius = push.lineWidth * 0.5;
        float totalRadius = (push.lineWidth + haloSize * 2.0) * 0.5;
        
        float dist_from_center = abs(v_centerline_uv.y);
        
        if (dist_from_center <= coreRadius) {
            baseColor = push.color;
            alpha = push.color.a;
        } else if (dist_from_center <= totalRadius) {
            baseColor = push.haloColor;
            float halo_falloff = (dist_from_center - coreRadius) / (totalRadius - coreRadius);
            alpha = (1.0 - clamp(halo_falloff, 0.0, 1.0)) * baseColor.a;
        } else {
            discard;
        }
    }

    // --- 3. 线型逻辑 (保持不变) ---
    if (push.stipplePattern != 0xFFFF) {
        float stipple_coord = v_centerline_uv.x;
        if (push.stippleFactor > 0.001) {
            float scaled_coord = stipple_coord / push.stippleFactor;
            uint bit_index = uint(scaled_coord * 16.0) % 16;
            
            if ((push.stipplePattern & (1 << bit_index)) == 0) {
                alpha = 0.0;
            }
        }
    }
    
    outColor = vec4(baseColor.rgb, alpha);
}