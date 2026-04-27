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

layout(location = 3) in flat uint v_objectID; 

layout(location = 0) out vec4 outColor;

void main() {
    outColor = objectBuffer.objects[v_objectID].color;
}