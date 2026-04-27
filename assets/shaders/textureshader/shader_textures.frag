#version 450

// 接收物体 ID 
layout(location = 3) in flat uint v_objectID;
layout(location = 1) in vec2 fragTexCoord; 

// ObjectData 和 ObjectBuffer 的定义保持不变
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

layout(location = 0) out vec4 outColor;

void main() {
    // 从SSBO获取物体的基色
    vec4 baseColor = objectBuffer.objects[v_objectID].color;
    // 从纹理采样
    vec4 texColor = texture(texSampler, fragTexCoord);
    
    // 将基色与纹理颜色相乘 (Modulate)
    outColor = baseColor * texColor;
}