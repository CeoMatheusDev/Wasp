#version 330

#extension GL_WPR_multiview : enable

layout(num_views = 2) in;

void main() {
    gl_Position = vec4(gl_ViewID_WPR, 0, 0, 0);
}
