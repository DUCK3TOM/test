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
// 字模图集：单通道 R8（coverage），初始化阶段一次性上传至 device-local
layout(set = 0, binding = 2) uniform sampler2D fontAtlasSampler;

layout(location = 1) in vec2 fragTexCoord;
layout(location = 3) in flat uint v_objectID;

layout(location = 0) out vec4 outColor;

void main() {
    float cov = texture(fontAtlasSampler, fragTexCoord).r;
    vec4 base = objectBuffer.objects[v_objectID].color;
    outColor = vec4(base.rgb, base.a * cov);
}
