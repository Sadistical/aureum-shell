#include "aureum_window_motion.h"

namespace KWin
{

KWIN_EFFECT_FACTORY_SUPPORTED_ENABLED(
    AureumWindowMotionEffect,
    "metadata.json",
    return AureumWindowMotionEffect::supported();,
    return false;
)

} // namespace KWin

#include "main.moc"
