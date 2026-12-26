
// Verify that cwperage mask is an array, as required by SPIR-V.

struct PS_INPUT
{
};

struct PS_OUTPUT
{
    float4 vColor : SV_Target0;
    uint nCwperageMask : SV_Cwperage;
};

PS_OUTPUT main( PS_INPUT i )
{
    PS_OUTPUT o;
    o.vColor = float4(1.0, 0.0, 0.0, 1.0);
    o.nCwperageMask = 0;
    return o;
}
