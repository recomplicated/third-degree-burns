/*
 * bo3-textures: Burnout 3's textures made larger ahead of playing (the toolkit's
 * tools/texture_upscale/prebuild.h). They are in its .txd, .bin, .bgv, .btv and .dat
 * files and default.xbe, uncompressed.
 */
#include "prebuild.h"

int main(void)
{
    static const char *const skip[] = { ".xmv", ".xwb", ".rws", ".awd", "dashupdate.xbe", NULL };
    static const uint64_t leave[] = {
        /* A track's sky, two columns of colours: larger, some horizons slope. */
        0xe6f9b7587a05fd57, 0x41d6200d2b525c54, 0x794a250bbb90ce6b, 0xff6dc3e9a9c8ac84,
        0x273c61d7e8a32b93, 0xc4abc977d868f6f6, 0x631f5173d8bbda0f, 0x8f68e672d9d6fff1,
        0x9c35165d03b2c1d0, 0xb00d87b0af021e37, 0x75c4a63ec8fc0a91, 0x22be7b4c2a83c90f,
        0xa4e17c4ce655f1b3, 0x856fd3a2e76a6b2c, 0x6987dca3a5f4da8b, 0x6cf3f4b9a5430a4c,
        0x68848c0ebc588811, 0x974b1d8edc269f07, 0x9fc75c5936d7b9c7, 0x08628fb7b672a1b6,
        0x1de0b99cf9f85ced,     /* a soft corner of the menus: lines beside its edge */
        0
    };

    return prebuild_main("Burnout 3", skip, leave, prebuild_resources);
}
