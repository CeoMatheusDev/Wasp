#version 450

#extension GL_EXT_post_depth_cwperage : enable

layout(post_depth_cwperage) in; // should fail since for GL_EXT_post_depth_cwperage
                                // explicit declaration of early_fragment_tests is required

void main () {
}
