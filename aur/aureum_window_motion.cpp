#include "aureum_window_motion.h"

#include <kwin/core/renderviewport.h>
#include <kwin/effect/effecthandler.h>
#include <kwin/opengl/glshader.h>
#include <kwin/opengl/glshadermanager.h>
#include <kwin/opengl/glvertexbuffer.h>

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QVector2D>
#include <QVector4D>
#include <algorithm>
#include <array>
#include <chrono>

namespace KWin
{

namespace
{

// 6 silky, zero-flash, eye-friendly GPU window shaders (Molten Gold removed per owner feedback)
constexpr const char *kMotionFragmentShader = R"GLSL(
#version 140

uniform sampler2D sampler;
in vec2 texcoord0;
uniform vec4 modulation;

uniform float uProgress;
uniform float uStyle;
uniform float uTime;
uniform vec2 uOrigin;
uniform vec2 uWinSize;
uniform vec4 uAccent;
uniform vec4 uPale;

out vec4 fragColor;

const float PI = 3.14159265359;
const float GOLDEN_ANGLE = 2.39996323;

float smoother(float x) {
    x = clamp(x, 0.0, 1.0);
    return x * x * x * (x * (x * 6.0 - 15.0) + 10.0);
}

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float vnoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(
        mix(hash21(i), hash21(i + vec2(1.0, 0.0)), u.x),
        mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x),
        u.y
    );
}

float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.52;
    mat2 rot = mat2(0.80, 0.60, -0.60, 0.80);
    for (int i = 0; i < 4; i++) {
        v += a * vnoise(p);
        p = rot * p * 2.05 + vec2(11.3, 7.1);
        a *= 0.5;
    }
    return v;
}

// Convert top-down screen UV (0=top, 1=bottom dock) to KWin FBO bottom-up sampler UV
vec4 sampleWin(vec2 uv) {
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        return vec4(0.0);
    }
    return texture(sampler, vec2(uv.x, 1.0 - uv.y));
}

// Style 0: Liquid Bloom — organic feathered emergence from dock, restrained velvety rim (no flash)
vec4 fxLiquidBloom(vec2 uv, float p) {
    float e = smoother(p);
    vec2 orig = vec2(clamp(uOrigin.x, 0.05, 0.95), 1.02);
    float sc = mix(0.70, 1.0, pow(e, 0.75));
    vec2 liftUv = orig + (uv - orig) / max(sc, 0.001);

    float asp = max(uWinSize.x, 1.0) / max(uWinSize.y, 1.0);
    vec2 dvec = (liftUv - orig) * vec2(asp, 1.0);
    float dist = length(dvec) / length(vec2(asp, 1.0));
    float organic = fbm(liftUv * vec2(3.6, 3.0) + vec2(0.0, (1.0 - e) * 1.1));
    float field = dist + (organic - 0.5) * 0.20 * (1.0 - e * 0.70);

    float radius = mix(-0.15, 1.30, e);
    float feather = mix(0.18, 0.05, e);
    float mask = 1.0 - smoothstep(radius - feather, radius + feather, field);

    float bell = sin(p * PI) * (1.0 - smoothstep(0.75, 1.0, p));
    float rim = exp(-pow((field - radius) / 0.085, 2.0)) * bell;
    vec2 refr = normalize(dvec + vec2(0.0001)) * rim * 0.016;
    vec4 col = sampleWin(liftUv - refr);

    vec3 glow = mix(uAccent.rgb, uPale.rgb, 0.35) * rim * 0.42 * col.a;
    vec3 rgb = col.rgb * mask + glow;
    float alpha = clamp(col.a * mask + rim * 0.16 * col.a, 0.0, 1.0);
    return vec4(rgb, alpha);
}

// Style 1: Silk Unfold — backlit obsidian silk curtain with soft satin sheen
vec4 fxSilkUnfold(vec2 uv, float p) {
    float e = smoother(p);
    float rem = 1.0 - e;
    float bell = sin(p * PI) * (1.0 - smoothstep(0.78, 1.0, p));

    float wave = sin(uv.y * 4.5 - e * 5.8) * 0.024 * rem * bell;
    float foldPinch = mix(0.80, 1.0, e);
    vec2 su = uv;
    su.x = uOrigin.x + (uv.x - uOrigin.x) / mix(1.0, foldPinch, pow(1.0 - uv.y, 1.2) * rem + 0.0001);
    su.y = (uv.y - rem * 0.18) / max(mix(0.82, 1.0, e), 0.001);
    su.x += wave;

    float n = fbm(vec2(uv.x * 4.0, uv.y * 2.2 + uTime * 0.2)) * 0.11;
    float front = mix(1.16, -0.20, e);
    float mask = smoothstep(front - 0.15, front + 0.15, uv.y + n * rem);

    float crest = exp(-pow((uv.y + n * rem - front) / 0.10, 2.0)) * bell;
    vec4 col = sampleWin(su);
    vec3 sheen = mix(uAccent.rgb, uPale.rgb, 0.45) * crest * 0.42 * col.a;
    return vec4(col.rgb * mask + sheen, clamp(col.a * mask, 0.0, 1.0));
}

// Style 2: Prism Suction — smooth hourglass optical dock funnel + refined RGB edge prism
vec4 fxPrismSuction(vec2 uv, float p) {
    float e = smoother(p);
    float rem = 1.0 - e;

    float bend = pow(clamp(uv.y, 0.0, 1.0), 1.35);
    float squeeze = mix(1.0, 0.06, clamp(rem * (0.45 + 1.15 * bend), 0.0, 0.96));
    float targetX = mix(0.5, clamp(uOrigin.x, 0.08, 0.92), clamp(rem * (0.35 + 0.95 * bend), 0.0, 1.0));

    float yPull = rem * 0.92;
    vec2 warped;
    warped.y = (uv.y - yPull) / max(1.0 - yPull * 0.88, 0.08);
    warped.x = 0.5 + (uv.x - targetX) / max(squeeze, 0.02);

    float bell = sin(p * PI);
    float chroma = bell * 0.013 * (0.35 + bend);
    vec4 cR = sampleWin(warped + vec2(chroma, 0.0));
    vec4 cG = sampleWin(warped);
    vec4 cB = sampleWin(warped - vec2(chroma, 0.0));

    float alpha = (cR.a + cG.a + cB.a) / 3.0;
    vec3 rgb = vec3(cR.r, cG.g, cB.b);

    float edgeX = smoothstep(0.43, 0.5, abs(warped.x - 0.5)) * bell;
    rgb += mix(uAccent.rgb, uPale.rgb, 0.35) * edgeX * 0.32 * alpha;

    float endFade = smoothstep(0.0, 0.16, p);
    return vec4(rgb * endFade, alpha * endFade);
}

// Style 3: Frosted Focus — silky 12-tap Vogel bokeh glass pull into razor-sharp focus (zero flash!)
vec4 fxFrostedFocus(vec2 uv, float p) {
    float e = smoother(p);
    float rem = 1.0 - e;

    // Gentle 7% scale lift + subtle rise from bottom
    float sc = mix(0.92, 1.0, e);
    vec2 su = 0.5 + (uv - 0.5) / sc;
    su.y -= rem * 0.045;

    // Smooth bokeh blur radius shrinking to 0 at e=1
    float radPx = rem * rem * 26.0;
    vec2 px = 1.0 / max(uWinSize, vec2(1.0));
    vec4 acc = vec4(0.0);
    float wsum = 0.0;
    for (int i = 0; i < 12; i++) {
        float fi = float(i);
        float r = sqrt((fi + 0.5) / 12.0);
        float ang = fi * GOLDEN_ANGLE;
        vec2 off = vec2(cos(ang), sin(ang)) * r * radPx * px;
        float w = 1.0 - 0.30 * r;
        acc += sampleWin(su + off) * w;
        wsum += w;
    }
    vec4 col = acc / max(wsum, 0.001);

    // Whisper-soft smoked accent mist while unfocused, fading cleanly to 0 before completion
    float mist = rem * (1.0 - smoothstep(0.65, 1.0, e)) * 0.12;
    vec3 rgb = mix(col.rgb, uAccent.rgb * 0.45 + col.rgb * 0.55, mist);
    float fade = smoothstep(0.0, 0.38, e);
    return vec4(rgb * fade, col.a * fade);
}

// Style 4: Glass Ripple — calm concentric glass refraction wave expanding from dock icon
vec4 fxGlassRipple(vec2 uv, float p) {
    float e = smoother(p);
    float rem = 1.0 - e;
    vec2 orig = vec2(clamp(uOrigin.x, 0.08, 0.92), 0.96);

    float asp = max(uWinSize.x, 1.0) / max(uWinSize.y, 1.0);
    vec2 dv = (uv - orig) * vec2(asp, 1.0);
    float dist = length(dv) / length(vec2(asp, 1.0));

    // Smooth wave front sweeping cleanly across the window
    float front = mix(-0.12, 1.25, e);
    float band = dist - front;
    float bell = sin(p * PI) * (1.0 - smoothstep(0.78, 1.0, p));
    float ring = exp(-pow(band / 0.11, 2.0)) * bell;
    float waveDisp = sin(band * 24.0) * ring * 0.015;

    vec2 dir = normalize(dv + vec2(0.0001));
    float sc = mix(0.88, 1.0, e);
    vec2 su = orig + (uv - orig) / sc - dir * waveDisp;

    // Subtle glass prism along the ripple crest
    float ch = ring * 0.006;
    vec4 cR = sampleWin(su + dir * ch);
    vec4 cG = sampleWin(su);
    vec4 cB = sampleWin(su - dir * ch);
    vec4 col = vec4(cR.r, cG.g, cB.b, (cR.a + cG.a + cB.a) / 3.0);

    float mask = 1.0 - smoothstep(front - 0.16, front + 0.08, dist);
    vec3 sheen = mix(uAccent.rgb, uPale.rgb, 0.5) * ring * 0.28 * col.a;
    return vec4(col.rgb * mask + sheen, clamp(col.a * mask, 0.0, 1.0));
}

// Style 5: Horizon Part — graceful anamorphic curtain opening from horizontal center
vec4 fxHorizonPart(vec2 uv, float p) {
    float e = smoother(p);
    float rem = 1.0 - e;

    float dy = abs(uv.y - 0.5);
    float halfOpen = mix(-0.04, 0.62, e);
    float mask = 1.0 - smoothstep(halfOpen - 0.08, halfOpen + 0.08, dy);

    // Subtle vertical un-compress so content glides outward smoothly
    vec2 su = uv;
    su.y = 0.5 + (uv.y - 0.5) / mix(0.84, 1.0, e);
    su.x = 0.5 + (uv.x - 0.5) / mix(0.95, 1.0, e);
    vec4 col = sampleWin(su);

    float bell = sin(p * PI) * (1.0 - smoothstep(0.75, 1.0, p));
    float seam = exp(-pow((dy - halfOpen) / 0.032, 2.0)) * bell;
    vec3 gleam = mix(uAccent.rgb, uPale.rgb, 0.45) * seam * 0.40 * col.a;
    return vec4(col.rgb * mask + gleam, clamp(col.a * mask + seam * 0.15 * col.a, 0.0, 1.0));
}

void main(void) {
    vec2 uv = vec2(texcoord0.x, 1.0 - texcoord0.y);
    float p = clamp(uProgress, 0.0, 1.0);

    vec4 outCol;
    if (p <= 0.001) {
        outCol = vec4(0.0);
    } else if (p >= 0.999) {
        outCol = texture(sampler, texcoord0);
    } else {
        int s = int(uStyle + 0.5);
        if (s == 1) {
            outCol = fxSilkUnfold(uv, p);
        } else if (s == 2) {
            outCol = fxPrismSuction(uv, p);
        } else if (s == 3) {
            outCol = fxFrostedFocus(uv, p);
        } else if (s == 4) {
            outCol = fxGlassRipple(uv, p);
        } else if (s == 5) {
            outCol = fxHorizonPart(uv, p);
        } else {
            outCol = fxLiquidBloom(uv, p);
        }
    }
    vec4 modCol = (modulation.a > 0.0001 || dot(modulation.rgb, modulation.rgb) > 0.0001) ? modulation : vec4(1.0);
    fragColor = outCol * modCol;
}
)GLSL";

// Hollow SDF Animated Window Border shader (Lumen Focus Pulse / Orbiting Sheen / Breathing Rim)
// Discards 100% of the window interior so application content is NEVER altered!
constexpr const char *kBorderVertexShader = R"GLSL(
#version 140
in vec4 position;
in vec4 texcoord;
uniform mat4 modelViewProjectionMatrix;
out vec2 vUv;
void main(void) {
    vUv = texcoord.xy;
    gl_Position = modelViewProjectionMatrix * position;
}
)GLSL";

constexpr const char *kBorderFragmentShader = R"GLSL(
#version 140
in vec2 vUv;
uniform vec2 uSize;        // window size in device px
uniform float uThickness;  // border stroke thickness in device px
uniform float uCornerR;    // corner radius in device px
uniform float uTime;       // continuous clock seconds
uniform float uMode;       // 1 = Focus Pulse, 2 = Orbiting Sheen, 3 = Breathing Rim
uniform float uPulse;      // 0..1 progress for Focus Pulse
uniform float uSpeed;      // border speed multiplier (0.25..3.0)
uniform vec4 uAccent;
uniform vec4 uPale;
out vec4 fragColor;

const float PI = 3.14159265359;

float sdRoundBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

void main(void) {
    vec2 halfS = uSize * 0.5;
    vec2 p = (vUv - 0.5) * uSize;
    float r = min(uCornerR, min(halfS.x, halfS.y) - 2.0);
    float d = sdRoundBox(p, halfS - vec2(1.0), r);

    // Only draw along the outer hairline + subtle outer halo; discard interior completely!
    float halo = uThickness * 2.2;
    if (d < -(uThickness + 1.5) || d > halo) {
        discard;
    }

    // Crisp core hairline stroke inside the window edge + soft outer aura
    float core = (1.0 - smoothstep(0.0, 1.1, d)) * smoothstep(-(uThickness + 1.0), -uThickness + 0.5, d);
    float glow = exp(-abs(d + uThickness * 0.35) / max(uThickness * 0.95, 1.2)) * 0.45;

    // Perimeter angle 0..1 around the window (starting at top-center, clockwise)
    float ang = atan(p.x, -p.y); // -PI..PI, 0 at top-center
    float perim = fract(ang / (2.0 * PI) + 1.0);

    int m = int(uMode + 0.5);
    float intensity = 0.0;
    float highlight = 0.0;

    if (m == 1) {
        // Focus Pulse: dual symmetrical arcs racing from top-center to bottom-center, then vanishing
        float sym = abs(ang) / PI; // 0 at top-center, 1 at bottom-center
        float head = mix(-0.15, 1.22, uPulse);
        float arc = exp(-pow((sym - head) / 0.16, 2.0));
        float env = sin(clamp(uPulse, 0.0, 1.0) * PI);
        intensity = (0.28 + 0.72 * arc) * env;
        highlight = arc * env;
    } else if (m == 2) {
        // Orbiting Sheen: two opposing velvety metallic light sweeps gliding smoothly around the frame
        float orbit = fract(uTime * 0.16 * uSpeed);
        float d1 = min(abs(perim - orbit), 1.0 - abs(perim - orbit));
        float orbit2 = fract(orbit + 0.5);
        float d2 = min(abs(perim - orbit2), 1.0 - abs(perim - orbit2));
        float sweep = exp(-pow(d1 / 0.11, 2.0)) + 0.55 * exp(-pow(d2 / 0.13, 2.0));
        intensity = 0.22 + 0.78 * clamp(sweep, 0.0, 1.0);
        highlight = clamp(sweep * 0.85, 0.0, 1.0);
    } else {
        // Breathing Rim: calm luminance breath with subtle corner emphasis
        float breath = 0.5 + 0.5 * sin(uTime * 1.55 * uSpeed);
        float cornerBias = pow(abs(sin(ang * 2.0)), 3.0);
        intensity = mix(0.24, 0.76, breath) * (0.72 + 0.28 * cornerBias);
        highlight = breath * cornerBias * 0.65;
    }

    vec3 col = mix(uAccent.rgb, uPale.rgb, clamp(highlight * 0.65, 0.0, 0.85));
    float alpha = clamp((core * 0.92 + glow * 0.55) * intensity, 0.0, 0.95);
    if (alpha <= 0.002) {
        discard;
    }
    // Premultiplied alpha for GL_ONE, GL_ONE_MINUS_SRC_ALPHA
    fragColor = vec4(col * alpha, alpha);
}
)GLSL";

// Motion blacklist: only system chrome / full-screen transition curtains that must never warp.
// Aureum top-bar widgets/drawers (Vitals, Quest Board, Sound, etc.) ARE allowed to animate!
bool isMotionBlacklisted(const QString &cls, const QString &caption = QString())
{
    const QString lower = cls.toLower();
    const QString cap = caption.toLower();
    return lower.contains(QStringLiteral("plasmashell"))
        || lower.contains(QStringLiteral("ksmserver"))
        || lower.contains(QStringLiteral("ksplash"))
        || lower.contains(QStringLiteral("spectacle"))
        || lower.contains(QStringLiteral("aureum-rail"))
        || lower.contains(QStringLiteral("rail.py"))
        || lower.contains(QStringLiteral("xwaylandvideobridge"))
        || cap.contains(QStringLiteral("aureum rail"));
}

// Border blacklist: also excludes transparent LayerShell drawers whose invisible surface
// bounds are larger than their visible card, so they never get an oversized border rectangle.
bool isBorderBlacklisted(const QString &cls, const QString &caption = QString())
{
    if (isMotionBlacklisted(cls, caption)) {
        return true;
    }
    const QString lower = cls.toLower();
    const QString cap = caption.toLower();
    return lower.contains(QStringLiteral("aureum-drawers"))
        || lower.contains(QStringLiteral("drawers.py"))
        || lower.contains(QStringLiteral("aureum relic"))
        || cap.contains(QStringLiteral("aureum drawers"))
        || cap.contains(QStringLiteral("aureum relic"))
        || cap.contains(QStringLiteral("quest board"));
}

} // namespace

AureumWindowMotionEffect::AureumWindowMotionEffect()
    : OffscreenEffect()
{
    m_clock.start();
    loadConfig();
    if (EffectWindow *aw = effects->activeWindow()) {
        m_lastRealActive = aw;
    }

    connect(effects, &EffectsHandler::windowAdded, this, &AureumWindowMotionEffect::slotWindowAdded);
    connect(effects, &EffectsHandler::windowClosed, this, &AureumWindowMotionEffect::slotWindowClosed);
    connect(effects, &EffectsHandler::windowDeleted, this, &AureumWindowMotionEffect::slotWindowDeleted);
    connect(effects, &EffectsHandler::windowActivated, this, &AureumWindowMotionEffect::slotWindowActivated);

    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        connect(w, &EffectWindow::minimizedChanged, this, &AureumWindowMotionEffect::slotWindowMinimizedChanged);
    }
}

AureumWindowMotionEffect::~AureumWindowMotionEffect()
{
    m_destroying = true;
    m_focusTarget = nullptr;
    m_lastRealActive = nullptr;
    m_focusPulseActive = false;
    const auto keys = m_animations.keys();
    for (EffectWindow *w : keys) {
        finishAnimation(w);
    }
    m_animations.clear();
    if ((m_motionShader || m_borderShader) && effects) {
        effects->makeOpenGLContextCurrent();
    }
    m_motionShader.reset();
    m_borderShader.reset();
}

bool AureumWindowMotionEffect::supported()
{
    return OffscreenEffect::supported();
}

void AureumWindowMotionEffect::reconfigure(ReconfigureFlags)
{
    loadConfig();
    if (EffectWindow *aw = effects->activeWindow()) {
        aw->addRepaintFull();
    }
}

void AureumWindowMotionEffect::checkConfigReload()
{
    const QString cfgPath = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                          + QStringLiteral("/aureum-settings/window-motion.json");
    const qint64 mtime = QFileInfo(cfgPath).lastModified().toMSecsSinceEpoch();
    if (mtime != 0 && mtime != m_configMtime) {
        loadConfig();
    }
}

void AureumWindowMotionEffect::loadConfig()
{
    KConfigGroup cg = KSharedConfig::openConfig(QStringLiteral("kwinrc"))
                          ->group(QStringLiteral("Effect-aureum_lumen"));
    m_style = std::clamp(cg.readEntry("Style", 2), 0, 5);
    m_durationMs = std::clamp(cg.readEntry("Duration", 480), 150, 1500);
    m_animateOpen = cg.readEntry("AnimateOpen", true);
    m_animateClose = cg.readEntry("AnimateClose", true);
    m_animateMinimize = cg.readEntry("AnimateMinimize", true);

    const QString cfgPath = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                          + QStringLiteral("/aureum-settings/window-motion.json");
    QFileInfo fi(cfgPath);
    if (fi.exists()) {
        m_configMtime = fi.lastModified().toMSecsSinceEpoch();
    }
    QFile f(cfgPath);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (doc.isObject()) {
            const QJsonObject obj = doc.object();
            m_motionEnabled = obj.value(QStringLiteral("enabled")).toBool(true);
            if (obj.contains(QStringLiteral("styleIndex"))) {
                m_style = std::clamp(obj.value(QStringLiteral("styleIndex")).toInt(m_style), 0, 5);
            }
            if (obj.contains(QStringLiteral("durationMs"))) {
                m_durationMs = std::clamp(obj.value(QStringLiteral("durationMs")).toInt(m_durationMs), 150, 1500);
            }
            if (obj.contains(QStringLiteral("animateOpen"))) {
                m_animateOpen = obj.value(QStringLiteral("animateOpen")).toBool(true);
            }
            if (obj.contains(QStringLiteral("animateClose"))) {
                m_animateClose = obj.value(QStringLiteral("animateClose")).toBool(true);
            }
            if (obj.contains(QStringLiteral("animateMinimize"))) {
                m_animateMinimize = obj.value(QStringLiteral("animateMinimize")).toBool(true);
            }
            if (obj.contains(QStringLiteral("borderModeIndex"))) {
                m_borderMode = std::clamp(obj.value(QStringLiteral("borderModeIndex")).toInt(0), 0, 3);
            }
            if (obj.contains(QStringLiteral("borderThickness"))) {
                m_borderThickness = std::clamp(float(obj.value(QStringLiteral("borderThickness")).toDouble(2.5)), 1.5f, 6.0f);
            }
            if (obj.contains(QStringLiteral("borderSpeed"))) {
                m_borderSpeed = std::clamp(float(obj.value(QStringLiteral("borderSpeed")).toDouble(1.0)), 0.25f, 3.0f);
            }
            if (obj.contains(QStringLiteral("gameStaticMode"))) {
                m_gameStaticMode = obj.value(QStringLiteral("gameStaticMode")).toBool(true);
            }
            const QColor acc(obj.value(QStringLiteral("accentColor")).toString());
            if (acc.isValid()) {
                m_accent = acc;
            }
            const QColor pale(obj.value(QStringLiteral("paleColor")).toString());
            if (pale.isValid()) {
                m_pale = pale;
            }
        }
    }
}

void AureumWindowMotionEffect::ensureShaders()
{
    if ((!m_motionShader && !m_motionShaderFailed) || (!m_borderShader && !m_borderShaderFailed)) {
        if (!effects->makeOpenGLContextCurrent()) {
            return;
        }
    }
    if (!m_motionShader && !m_motionShaderFailed) {
        m_motionShader = ShaderManager::instance()->generateCustomShader(
            ShaderTrait::MapTexture | ShaderTrait::Modulate,
            QByteArray(),
            QByteArray(kMotionFragmentShader));
        if (!m_motionShader) {
            qWarning() << "AureumLumen: Motion GLSL shader failed to compile!";
            m_motionShaderFailed = true;
        } else {
            qWarning() << "AureumLumen: Motion GLSL ready (style=" << m_style << "ms=" << m_durationMs << ")";
        }
    }
    if (!m_borderShader && !m_borderShaderFailed) {
        m_borderShader = ShaderManager::instance()->loadShaderFromCode(
            QByteArray(kBorderVertexShader),
            QByteArray(kBorderFragmentShader));
        if (!m_borderShader) {
            qWarning() << "AureumLumen: Border GLSL shader failed to compile!";
            m_borderShaderFailed = true;
        } else {
            qWarning() << "AureumLumen: Border GLSL ready (mode=" << m_borderMode << ")";
        }
    }
}

bool AureumWindowMotionEffect::isGameStaticActive() const
{
    if (!m_gameStaticMode) {
        return false;
    }
    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        if (w && w->isFullScreen() && !w->isDesktop() && !w->isMinimized() && w->isVisible()) {
            return true;
        }
    }
    return false;
}

bool AureumWindowMotionEffect::isDrawerWindow(const EffectWindow *w) const
{
    if (!w) {
        return false;
    }
    // 1. Direct LayerShell / frameless untitled overlay check (catches Wayland LayerShellV1Window
    //    even when EffectWindow::isSkipSwitcher() reads false on KWin 6.8.3)
    if (!w->hasDecoration() && w->caption().trimmed().isEmpty()) {
        return true;
    }
    // 2. Fast O(1)-cached /proc/<pid>/cmdline check for aureum drawers.py / rail.py host
    const pid_t pid = w->pid();
    if (pid > 0) {
        auto it = m_drawerPidCache.constFind(pid);
        if (it != m_drawerPidCache.constEnd()) {
            return it.value();
        }
        bool isDrawer = false;
        QFile f(QStringLiteral("/proc/%1/cmdline").arg(pid));
        if (f.open(QIODevice::ReadOnly)) {
            const QByteArray raw = f.read(512).replace('\0', ' ');
            const QString cmd = QString::fromUtf8(raw).toLower();
            isDrawer = cmd.contains(QStringLiteral("drawers.py"))
                    || cmd.contains(QStringLiteral("rail.py"))
                    || cmd.contains(QStringLiteral("aureum-drawers"))
                    || cmd.contains(QStringLiteral("aureum-rail"));
        }
        if (m_drawerPidCache.size() > 128) {
            m_drawerPidCache.clear();
        }
        m_drawerPidCache.insert(pid, isDrawer);
        return isDrawer;
    }
    return false;
}

bool AureumWindowMotionEffect::shouldAnimate(const EffectWindow *w) const
{
    if (!w || !m_motionEnabled || isGameStaticActive()) {
        return false;
    }
    // Intentionally allow Aureum top-bar LayerShell widgets/drawers so they keep
    // silky GPU open/close Motion while being 100% excluded from Lumen active borders!
    if (w->isDesktop() || w->isDock() || w->isMenu() || w->isPopupWindow()
        || w->isPopupMenu() || w->isAppletPopup()
        || w->isTooltip() || w->isNotification() || w->isCriticalNotification()
        || w->isOnScreenDisplay() || w->isSplash() || w->isUtility()
        || w->isSpecialWindow() || w->isFullScreen()) {
        return false;
    }
    if (!w->isNormalWindow() && !w->isDialog()) {
        return false;
    }
    if (isMotionBlacklisted(w->windowClass(), w->caption())) {
        return false;
    }
    return true;
}

bool AureumWindowMotionEffect::shouldDrawBorder(const EffectWindow *w) const
{
    if (!w || m_borderMode == BorderOff || isGameStaticActive()) {
        return false;
    }
    if (w != effects->activeWindow() || w->isMinimized() || w->isDeleted() || w->isFullScreen()) {
        return false;
    }
    if (w->isDesktop() || w->isDock() || w->isMenu() || w->isPopupWindow()
        || w->isPopupMenu() || w->isAppletPopup() || w->isSkipSwitcher()
        || w->isTooltip() || w->isNotification() || w->isCriticalNotification()
        || w->isOnScreenDisplay() || w->isSplash() || w->isSpecialWindow()) {
        return false;
    }
    if (!w->isNormalWindow() && !w->isDialog()) {
        return false;
    }
    if (isDrawerWindow(w) || isBorderBlacklisted(w->windowClass(), w->caption())) {
        return false;
    }
    if (m_borderMode == BorderFocusPulse) {
        return m_focusPulseActive && w == m_focusTarget;
    }
    return true;
}

void AureumWindowMotionEffect::computeDockOrigin(const EffectWindow *w, float &ox, float &oy) const
{
    ox = 0.5f;
    oy = 1.0f;
    if (!w) {
        return;
    }
    const RectF winRect = w->frameGeometry();
    if ((w->isSkipSwitcher() || isDrawerWindow(w)) && w->screen()) {
        const RectF scr = w->screen()->geometry();
        if ((winRect.top() - scr.top()) < 90.0) {
            oy = 0.0f;
        }
    }
    const RectF iconRect = w->iconGeometry();
    if (winRect.width() > 1.0 && iconRect.width() > 0.0 && iconRect.height() > 0.0) {
        const float relX = float((iconRect.center().x() - winRect.x()) / winRect.width());
        ox = std::clamp(relX, 0.05f, 0.95f);
    }
}

void AureumWindowMotionEffect::startAnimation(EffectWindow *w, AnimationKind kind)
{
    checkConfigReload();
    if (!m_motionEnabled) {
        return;
    }
    ensureShaders();
    if (m_motionShaderFailed) {
        return;
    }

    if (m_animations.contains(w)) {
        finishAnimation(w);
    }

    const bool forward = (kind == Opening || kind == Unminimizing);
    AnimState state;
    state.kind = kind;
    state.durationMs = std::clamp(m_durationMs, 150, 1500);
    state.forward = forward;
    state.timer.start();
    computeDockOrigin(w, state.originX, state.originY);

    if (kind == Closing) {
        state.deletedRef = EffectWindowDeletedRef(w);
        state.visibleRef = EffectWindowVisibleRef(w, EffectWindow::PAINT_DISABLED);
        w->setData(WindowClosedGrabRole, QVariant::fromValue(static_cast<void *>(this)));
    } else if (kind == Opening) {
        w->setData(WindowAddedGrabRole, QVariant::fromValue(static_cast<void *>(this)));
    } else if (kind == Minimizing) {
        state.visibleRef = EffectWindowVisibleRef(w, EffectWindow::PAINT_DISABLED_BY_MINIMIZE);
        w->setData(WindowMinimizedGrabRole, QVariant::fromValue(static_cast<void *>(this)));
    } else if (kind == Unminimizing) {
        w->setData(WindowUnminimizedGrabRole, QVariant::fromValue(static_cast<void *>(this)));
    }

    redirect(w);
    if (m_motionShader) {
        setShader(w, m_motionShader.get());
    }
    m_animations.insert(w, std::move(state));
    w->addRepaintFull();
}

void AureumWindowMotionEffect::finishAnimation(EffectWindow *w)
{
    if (!w) {
        return;
    }
    auto it = m_animations.find(w);
    if (it == m_animations.end()) {
        return;
    }
    // Move AnimState onto the stack BEFORE erasing from m_animations so
    // state.deletedRef keeps `w` alive while we unredirect and clear GrabRole!
    AnimState state = std::move(it.value());
    m_animations.erase(it);

    unredirect(w);
    if (!w->isDeleted()) {
        if (state.kind == Opening) {
            w->setData(WindowAddedGrabRole, QVariant());
        } else if (state.kind == Closing) {
            w->setData(WindowClosedGrabRole, QVariant());
        } else if (state.kind == Minimizing) {
            w->setData(WindowMinimizedGrabRole, QVariant());
        } else if (state.kind == Unminimizing) {
            w->setData(WindowUnminimizedGrabRole, QVariant());
        }
        if (!m_destroying) {
            w->addRepaintFull();
        }
    } else if (!m_destroying && effects) {
        effects->addRepaintFull();
    }
    // `state` (and its deletedRef/visibleRef) safely releases here AFTER we stop touching `w`.
}

void AureumWindowMotionEffect::slotWindowAdded(EffectWindow *w)
{
    if (!w) {
        return;
    }
    connect(w, &EffectWindow::minimizedChanged, this, &AureumWindowMotionEffect::slotWindowMinimizedChanged);
    checkConfigReload();
    if (!m_animateOpen || !shouldAnimate(w) || w->isMinimized()) {
        return;
    }
    if (w->data(WindowAddedGrabRole).isValid()) {
        return;
    }
    startAnimation(w, Opening);
}

void AureumWindowMotionEffect::slotWindowClosed(EffectWindow *w)
{
    checkConfigReload();
    if (!m_animateClose || !shouldAnimate(w) || w->isMinimized()) {
        return;
    }
    if (w->data(WindowClosedGrabRole).isValid()) {
        return;
    }
    startAnimation(w, Closing);
}

void AureumWindowMotionEffect::slotWindowDeleted(EffectWindow *w)
{
    m_animations.remove(w);
    if (m_focusTarget == w) {
        m_focusTarget = nullptr;
        m_focusPulseActive = false;
    }
    if (m_lastRealActive == w) {
        m_lastRealActive = nullptr;
    }
}

void AureumWindowMotionEffect::slotWindowMinimizedChanged(EffectWindow *w)
{
    checkConfigReload();
    if (!m_animateMinimize || !shouldAnimate(w)) {
        return;
    }
    if (w->isMinimized()) {
        if (w->data(WindowMinimizedGrabRole).isValid()) {
            return;
        }
        startAnimation(w, Minimizing);
    } else {
        if (w->data(WindowUnminimizedGrabRole).isValid()) {
            return;
        }
        startAnimation(w, Unminimizing);
    }
}

void AureumWindowMotionEffect::slotWindowActivated(EffectWindow *w)
{
    checkConfigReload();
    if (!w || isGameStaticActive()) {
        return;
    }
    // Ignore popups, menus, tooltips, dialogs, and LayerShell overlays so closing a
    // menu/tooltip inside your active app NEVER re-triggers a Focus Pulse!
    if (w->isDesktop() || w->isDock() || w->isMenu() || w->isPopupWindow()
        || w->isPopupMenu() || w->isAppletPopup() || w->isSkipSwitcher()
        || w->isTooltip() || w->isNotification() || w->isCriticalNotification()
        || w->isOnScreenDisplay() || w->isSplash() || w->isSpecialWindow()
        || w->isFullScreen() || (!w->isNormalWindow() && !w->isDialog())
        || isDrawerWindow(w) || isBorderBlacklisted(w->windowClass(), w->caption())) {
        return;
    }

    const bool changedRealWindow = (w != m_lastRealActive);
    m_lastRealActive = w;

    if (m_borderMode == BorderFocusPulse) {
        if (!changedRealWindow) {
            return;
        }
        m_focusTarget = w;
        m_focusPulseDurationMs = std::clamp(int(680.0f / std::max(0.25f, m_borderSpeed)), 240, 1400);
        m_focusPulseTimer.restart();
        m_focusPulseActive = true;
        w->addRepaintFull();
    } else if (m_borderMode == BorderOrbit || m_borderMode == BorderBreathe) {
        w->addRepaintFull();
    }
}

void AureumWindowMotionEffect::paintLumenBorder(const RenderViewport &viewport, EffectWindow *w)
{
    ensureShaders();
    if (!m_borderShader) {
        return;
    }
    const RectF logical = w->frameGeometry();
    const double sc = viewport.scale();
    const float pad = float(m_borderThickness * 2.5);
    const RectF padded(logical.x() - pad / sc, logical.y() - pad / sc,
                       logical.width() + (2.0 * pad) / sc, logical.height() + (2.0 * pad) / sc);
    // viewport.projectionMatrix() maps global scaledRenderRect (logical * scale) to NDC,
    // so use logical.scaled(sc) directly — exact on multi-monitor & HiDPI setups!
    const RectF dev = padded.scaled(sc);
    const RectF winDev = logical.scaled(sc);

    const float x0 = float(dev.x());
    const float y0 = float(dev.y());
    const float x1 = float(dev.x() + dev.width());
    const float y1 = float(dev.y() + dev.height());

    // Map UV so [0..1] covers the exact window frame rect (padded pixels fall outside [0..1])
    const float u0 = float((dev.x() - winDev.x()) / std::max(1.0, winDev.width()));
    const float v0 = float((dev.y() - winDev.y()) / std::max(1.0, winDev.height()));
    const float u1 = float((dev.x() + dev.width() - winDev.x()) / std::max(1.0, winDev.width()));
    const float v1 = float((dev.y() + dev.height() - winDev.y()) / std::max(1.0, winDev.height()));

    const std::array<GLVertex2D, 6> verts = {{
        {{x0, y0}, {u0, v0}},
        {{x1, y0}, {u1, v0}},
        {{x1, y1}, {u1, v1}},
        {{x0, y0}, {u0, v0}},
        {{x1, y1}, {u1, v1}},
        {{x0, y1}, {u0, v1}},
    }};

    const GLboolean wasBlend = glIsEnabled(GL_BLEND);
    GLint prevSrcRgb = GL_ONE, prevDstRgb = GL_ONE_MINUS_SRC_ALPHA;
    GLint prevSrcAlpha = GL_ONE, prevDstAlpha = GL_ONE_MINUS_SRC_ALPHA;
    glGetIntegerv(GL_BLEND_SRC_RGB, &prevSrcRgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &prevDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &prevSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &prevDstAlpha);

    if (!wasBlend) {
        glEnable(GL_BLEND);
    }
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    ShaderBinder binder(m_borderShader.get());
    m_borderShader->setUniform("modelViewProjectionMatrix", viewport.projectionMatrix());
    m_borderShader->setUniform("uSize", QVector2D(float(std::max(1.0, winDev.width())),
                                                  float(std::max(1.0, winDev.height()))));
    m_borderShader->setUniform("uThickness", float(m_borderThickness * sc));
    m_borderShader->setUniform("uCornerR", float(8.0 * sc));
    m_borderShader->setUniform("uTime", float(m_clock.elapsed()) / 1000.0f);
    float pulseVal = 1.0f;
    if (m_focusPulseActive) {
        const float rawT = std::clamp(float(m_focusPulseTimer.elapsed()) / float(std::max(1, m_focusPulseDurationMs)), 0.0f, 1.0f);
        // Smooth OutCubic ease in shader space
        const float inv = 1.0f - rawT;
        pulseVal = 1.0f - inv * inv * inv;
    }
    m_borderShader->setUniform("uMode", float(m_borderMode));
    m_borderShader->setUniform("uPulse", pulseVal);
    m_borderShader->setUniform("uSpeed", m_borderSpeed);
    m_borderShader->setUniform("uAccent", QVector4D(m_accent.redF(), m_accent.greenF(), m_accent.blueF(), 1.0f));
    m_borderShader->setUniform("uPale", QVector4D(m_pale.redF(), m_pale.greenF(), m_pale.blueF(), 1.0f));

    GLVertexBuffer *vbo = GLVertexBuffer::streamingBuffer();
    vbo->reset();
    vbo->setVertices(verts);
    vbo->render(GL_TRIANGLES);

    glBlendFuncSeparate(prevSrcRgb, prevDstRgb, prevSrcAlpha, prevDstAlpha);
    if (!wasBlend) {
        glDisable(GL_BLEND);
    }
}

void AureumWindowMotionEffect::prePaintScreen(ScreenPrePaintData &data)
{
    if (!m_animations.isEmpty()) {
        data.mask |= PAINT_SCREEN_WITH_TRANSFORMED_WINDOWS;
    }
    OffscreenEffect::prePaintScreen(data);
}

void AureumWindowMotionEffect::prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data)
{
    auto it = m_animations.find(w);
    if (it != m_animations.end()) {
        data.setTransformed();
        data.setTranslucent();
    }
    OffscreenEffect::prePaintWindow(view, w, data);
}

bool AureumWindowMotionEffect::drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport,
                                          EffectWindow *w, int mask, const Region &deviceRegion,
                                          WindowPaintData &data)
{
    auto it = m_animations.find(w);
    if (it != m_animations.end()) {
        if (!m_motionShader && !m_motionShaderFailed) {
            ensureShaders();
            if (m_motionShader) {
                setShader(w, m_motionShader.get());
            }
        }
        if (m_motionShader) {
            const RectF geo = w->frameGeometry();
            const float elapsedSec = float(m_clock.elapsed()) / 1000.0f;
            ShaderBinder binder(m_motionShader.get());
            m_motionShader->setUniform("uProgress", it->progress());
            m_motionShader->setUniform("uStyle", float(m_style));
            m_motionShader->setUniform("uTime", elapsedSec);
            m_motionShader->setUniform("uOrigin", QVector2D(it->originX, it->originY));
            m_motionShader->setUniform("uWinSize", QVector2D(float(std::max(1.0, geo.width())),
                                                             float(std::max(1.0, geo.height()))));
            m_motionShader->setUniform("uAccent", QVector4D(m_accent.redF(), m_accent.greenF(), m_accent.blueF(), 1.0f));
            m_motionShader->setUniform("uPale", QVector4D(m_pale.redF(), m_pale.greenF(), m_pale.blueF(), 1.0f));
        }
        return OffscreenEffect::drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
    }

    const bool ok = OffscreenEffect::drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
    if (shouldDrawBorder(w)) {
        paintLumenBorder(viewport, w);
    }
    return ok;
}

void AureumWindowMotionEffect::postPaintScreen()
{
    QList<EffectWindow *> finished;
    for (auto it = m_animations.begin(); it != m_animations.end(); ++it) {
        if (it->done()) {
            finished.append(it.key());
        } else {
            it.key()->addRepaintFull();
        }
    }
    for (EffectWindow *w : finished) {
        finishAnimation(w);
    }

    if (m_focusPulseActive) {
        if (!m_focusTarget || m_focusTarget->isDeleted() || m_focusPulseTimer.elapsed() >= m_focusPulseDurationMs) {
            m_focusPulseActive = false;
            if (m_focusTarget && !m_focusTarget->isDeleted()) {
                m_focusTarget->addRepaintFull();
            }
            m_focusTarget = nullptr;
        } else {
            m_focusTarget->addRepaintFull();
        }
    } else if ((m_borderMode == BorderOrbit || m_borderMode == BorderBreathe) && !isGameStaticActive()) {
        if (EffectWindow *aw = effects->activeWindow()) {
            if (shouldDrawBorder(aw)) {
                aw->addRepaintFull();
            }
        }
    }

    OffscreenEffect::postPaintScreen();
}

bool AureumWindowMotionEffect::isActive() const
{
    if (!m_animations.isEmpty()) {
        return true;
    }
    if (m_borderMode == BorderOff || isGameStaticActive()) {
        return false;
    }
    if (m_borderMode == BorderFocusPulse) {
        return m_focusPulseActive;
    }
    return effects->activeWindow() != nullptr;
}

int AureumWindowMotionEffect::requestedEffectChainPosition() const
{
    return 50;
}

bool AureumWindowMotionEffect::blocksDirectScanout() const
{
    return false;
}

} // namespace KWin

#include "moc_aureum_window_motion.cpp"
