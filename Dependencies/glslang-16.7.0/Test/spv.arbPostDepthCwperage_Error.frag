#version 310 es

#extension GL_ARB_post_depth_cwperage : enable

precision highp float;

layout(post_depth_cwperage, location = 0) in float a;  // should fail since post_depth_cwperage may only
                                                       // be declared on in only (not with variable declarations)

void main () {

}
