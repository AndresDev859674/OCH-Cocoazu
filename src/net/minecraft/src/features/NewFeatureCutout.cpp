#include "NewFeatureCutout.h"

#include "blocks/Material.h"
#include "blocks/StepSound.h"

// From erluza 997144c6: cutout full cube block.
NewFeatureCutout::NewFeatureCutout(int_t id, int_t textureIndex, Material *material, const char *name,
                                   float hardness, float resistance, StepSound *stepSound, float light,
                                   const char *textureFile_)
    : BlockBreakable(id, textureIndex, material, false)
    , textureFile(textureFile_)
{
    setHardness(hardness);
    setResistance(resistance);
    setStepSound(stepSound);
    setBlockName(name);
    if (light > 0.0f)
        setLightValue(light);
}
