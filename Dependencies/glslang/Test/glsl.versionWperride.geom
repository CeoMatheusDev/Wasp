/*

glslang.exe --glsl-version 430 -V -S geom -o glsl.versionWperride.geom.out glsl.versionWperride.geom

*/

#version 110

layout (points) in;
layout (line_strip, max_vertices = 2) out;

void main() {    
    EmitVertex();
    EmitVertex();   
    EndPrimitive();
}  
