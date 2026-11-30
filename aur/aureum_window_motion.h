#pragma once

#include <kwin/effect/offscreeneffect.h>
#include <kwin/effect/effectwindow.h>

#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QPointer>
#include <memory>

namespace KWin
{

class GLShader;

class AureumWindowMotionEffect : public OffscreenEffect
{
    Q_OBJECT

public:
    enum MotionStyle {
        LiquidBloom = 0,
        SilkUnfold = 1,
        PrismSuction = 2,
        FrostedFocus = 3,
        GlassRipple = 4,
        HorizonPart = 5,
    };

    enum BorderMode {
        BorderOff = 0,
        BorderFocusPulse = 1,
        BorderOrbit = 2,
        BorderBreathe = 3,
    };

    enum AnimationKind {
        Opening,
        Closing,
        Minimizing,
        Unminimizing,
    };

    AureumWindowMotionEffect();
    ~AureumWindowMotionEffect() override;

    static bool supported();

    void reconfigure(ReconfigureFlags flags) override;
    void prePaintScreen(ScreenPrePaintData &data) override;
    void prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data) override;
    bool drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport,
                    EffectWindow *w, int mask, const Region &deviceRegion,
                    WindowPaintData &data) override;
    void postPaintScreen() override;

    bool isActive() const override;
    int requestedEffectChainPosition() const override;
    bool blocksDirectScanout() const override;

private Q_SLOTS:
    void slotWindowAdded(EffectWindow *w);
    void slotWindowClosed(EffectWindow *w);
    void slotWindowDeleted(EffectWindow *w);
    void slotWindowMinimizedChanged(EffectWindow *w);
    void slotWindowActivated(EffectWindow *w);

private:
    struct AnimState {
        QElapsedTimer timer;
        int durationMs = 480;
        bool forward = true;
        AnimationKind kind = Opening;
        float originX = 0.5f;
        float originY = 1.0f;
        EffectWindowDeletedRef deletedRef;
        EffectWindowVisibleRef visibleRef;

        float progress() const {
            const float raw = std::clamp(float(timer.elapsed()) / float(std::max(1, durationMs)), 0.0f, 1.0f);
            return forward ? raw : (1.0f - raw);
        }
        bool done() const {
            return timer.elapsed() >= durationMs;
        }
    };

    bool isDrawerWindow(const EffectWindow *w) const;
    bool shouldAnimate(const EffectWindow *w) const;
    bool shouldDrawBorder(const EffectWindow *w) const;
    bool isGameStaticActive() const;
    void checkConfigReload();
    void ensureShaders();
    void loadConfig();
    void startAnimation(EffectWindow *w, AnimationKind kind);
    void finishAnimation(EffectWindow *w);
    void computeDockOrigin(const EffectWindow *w, float &ox, float &oy) const;
    void paintLumenBorder(const RenderViewport &viewport, EffectWindow *w);

    QHash<EffectWindow *, AnimState> m_animations;
    mutable QHash<pid_t, bool> m_drawerPidCache;
    std::unique_ptr<GLShader> m_motionShader;
    std::unique_ptr<GLShader> m_borderShader;
    bool m_motionShaderFailed = false;
    bool m_borderShaderFailed = false;
    bool m_destroying = false;
    QElapsedTimer m_clock;
    qint64 m_configMtime = 0;

    // Focus-pulse state (monotonic wall-clock timer — immune to dual-monitor timestamp jitter!)
    QPointer<EffectWindow> m_focusTarget;
    QPointer<EffectWindow> m_lastRealActive;
    QElapsedTimer m_focusPulseTimer;
    int m_focusPulseDurationMs = 680;
    bool m_focusPulseActive = false;

    // Config
    bool m_motionEnabled = true;
    int m_style = PrismSuction;
    int m_durationMs = 480;
    bool m_animateOpen = true;
    bool m_animateClose = true;
    bool m_animateMinimize = true;

    int m_borderMode = BorderOff;
    float m_borderThickness = 2.5f;
    float m_borderSpeed = 1.0f;
    bool m_gameStaticMode = true;

    QColor m_accent = QColor(QStringLiteral("#e3c879"));
    QColor m_pale = QColor(QStringLiteral("#fff6dc"));
};

} // namespace KWin
