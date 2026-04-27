#version 450

// 定义 SSBO 数据结构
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
// 绑定 SSBO
layout(set = 0, binding = 0) readonly buffer ObjectBuffer {
    ObjectData objects[];
} objectBuffer;
layout(set = 0, binding = 1) uniform sampler2D texSampler;

// 顶点输入
layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in uint inObjectID; 
layout(location = 3) in float inSegmentLength;


// 输出到片段着色器
layout(location = 0) out vec2 v_centerline_uv;
layout(location = 1) out float v_segmentLength;
layout(location = 3) out flat uint v_objectID;

void main() {
    mat4 projection = objectBuffer.objects[inObjectID].transform;
    // 直接使用CPU计算好的位置
    gl_Position = projection * vec4(inPosition, 0.0, 1.0);
    v_centerline_uv = inTexCoord; 
    v_objectID = inObjectID;
    v_segmentLength = inSegmentLength;
}