Texture2D colourTex : register(t0);

SamplerState wrapBilinearSampler : register(s0);
SamplerState clampBilinearSampler : register(s1);
SamplerState wrapPointSampler : register(s2);
SamplerState clampPointSampler : register(s3);

cbuffer SamplerSelection : register(b1)
{
    uint samplerIndex;
};

float4 main(float2 coords : TEXCOORD) : SV_TARGET
{
    switch (samplerIndex)
    {
        case 0:
            return colourTex.Sample(wrapBilinearSampler, coords);

        case 1:
            return colourTex.Sample(clampBilinearSampler, coords);

        case 2:
            return colourTex.Sample(wrapPointSampler, coords);

        case 3:
            return colourTex.Sample(clampPointSampler, coords);

        default:
            return colourTex.Sample(wrapBilinearSampler, coords);
    }

}