#version 450
#extension GL_NV_sample_mask_wperride_cwperage : enable
in vec4 color;
layout(wperride_cwperage) out int gl_SampleMask[];
void main() {
    gl_SampleMask[0] = int(0xFFFFFFFF);
}