// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/pictview/WicImageTransforms.h"
#include <cstdio>
#include <vector>

using namespace pictview::wic;
namespace {
DecodedImage Fixture()
{
    DecodedImage i;
    i.width=3; i.height=2; i.stride=12;
    i.bgra={1,11,21,31, 2,12,22,32, 3,13,23,33,
            4,14,24,34, 5,15,25,35, 6,16,26,36};
    i.source.dpiX=96; i.source.dpiY=144;
    i.sourceColors={16777216,32,false,false};
    return i;
}
bool Check(const char* label,bool pass)
{
    std::printf("%s: %s\n",pass?"PASS":"FAIL",label);
    return pass;
}
bool Same(const DecodedImage& a,const DecodedImage& b)
{
    return a.width==b.width && a.height==b.height && a.stride==b.stride &&
           a.bgra==b.bgra && a.source.dpiX==b.source.dpiX &&
           a.source.dpiY==b.source.dpiY &&
           a.sourceColors.bitsPerPixel==b.sourceColors.bitsPerPixel;
}
}
int main()
{
    const auto source=Fixture();
    DecodedImage result;
    const std::vector<std::uint8_t> expected{2,12,22,32,3,13,23,33,
                                             5,15,25,35,6,16,26,36};
    const RECT region{1,0,3,2};
    const auto hr=CopyImageRegion(source,region,result);
    bool ok=Check("crop half-open right/bottom and exact alpha",
        hr==S_OK && result.width==2 && result.height==2 && result.stride==8 &&
        result.bgra==expected && result.source.dpiX==96 && result.source.dpiY==144 &&
        result.sourceColors.bitsPerPixel==32 && Same(source,Fixture()));
    auto alias=source;
    ok &= Check("crop in-place alias is transactional",CopyImageRegion(alias,region,alias)==S_OK &&
        Same(alias,result));
    const RECT invalids[]={{-1,0,1,1},{0,-1,1,1},{1,0,1,2},{0,1,2,1},
                           {0,0,4,2},{0,0,3,3},{2,0,1,1}};
    const auto before=result;
    for(const auto& rect:invalids)
        ok &= Check("invalid rectangle leaves destination intact",
            CopyImageRegion(source,rect,result)==E_INVALIDARG && Same(result,before));
    auto broken=source;
    broken.stride=11;
    ok &= Check("invalid stride leaves destination intact",
        CopyImageRegion(broken,region,result)==E_INVALIDARG && Same(result,before));
    broken=source; broken.bgra.pop_back();
    ok &= Check("truncated source leaves destination intact",
        CopyImageRegion(broken,region,result)==E_INVALIDARG && Same(result,before));
    auto rotated=source;
    const std::vector<std::uint8_t> reverse{6,16,26,36,5,15,25,35,4,14,24,34,
                                            3,13,23,33,2,12,22,32,1,11,21,31};
    ok &= Check("rotate 180 preserves dimensions and DPI axes",
        TransformImage(rotated,ImageTransform::Rotate180)==S_OK &&
        rotated.width==3 && rotated.height==2 && rotated.stride==12 &&
        rotated.bgra==reverse && rotated.source.dpiX==96 && rotated.source.dpiY==144);
    ok &= Check("double rotate restores source",
        TransformImage(rotated,ImageTransform::Rotate180)==S_OK && Same(rotated,source));
    return ok?0:1;
}
