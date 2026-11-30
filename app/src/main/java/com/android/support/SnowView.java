package com.android.support;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Outline;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.os.Build;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewOutlineProvider;
import android.widget.FrameLayout;

import java.util.Random;

/**
 * Container of the mod zc42 that draws snowflakes falling down over a dark night sky
 * gradient. The snow is the background of the zc42, the zc42 content is added as a zc74.
 */
public class SnowView extends FrameLayout {

    private static final int FLAKE_COUNT = 70;

    private final Paint backgroundPaint = new Paint();
    private final Paint auroraPaint = new Paint();
    private final Paint vignettePaint = new Paint();
    private final Paint flakePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint glowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Flake[] flakes = new Flake[FLAKE_COUNT];
    private final Random random = new Random();

    private float zc37 = 1f;
    private long lastFrame = 0L;
    private float zoom = 1f;
    private float zc80 = 1f;
    private float glowRadius = 1f;
    private float cornerRadius = 18f;
    private RadialGradient glowShader;
    private final Path panelPath = new Path();
    private final RectF panelRect = new RectF();
    private final Paint borderPaint = new Paint(Paint.ANTI_ALIAS_FLAG);

    public SnowView(Context zc01) {
        super(zc01);
        CodeGuard.q9();
        CodeGuard.touch();
        init(zc01);
    }

    public SnowView(Context zc01, AttributeSet attrs) {
        super(zc01, attrs);
        CodeGuard.q9();
        CodeGuard.touch();
        init(zc01);
    }

    public SnowView(Context zc01, AttributeSet attrs, int defStyleAttr) {
        super(zc01, attrs, defStyleAttr);
        CodeGuard.q9();
        CodeGuard.touch();
        init(zc01);
    }

    private void init(Context zc01) {
        CodeGuard.q9();
        CodeGuard.touch();
        zc37 = zc01.getResources().getDisplayMetrics().density;
        auroraPaint.setStyle(Paint.Style.FILL);
        vignettePaint.setStyle(Paint.Style.FILL);
        flakePaint.setStyle(Paint.Style.FILL);
        glowPaint.setStyle(Paint.Style.FILL);
        for (int i = 0; i < FLAKE_COUNT; i++) {
            flakes[i] = new Flake();
        }
        //ViewGroup does not draw itself by default
        setWillNotDraw(false);

        //Clip the zc42 content to the rounded panel too, not just its own background
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            setOutlineProvider(new ViewOutlineProvider() {
                @Override
                public void getOutline(View zc11, Outline outline) {
                    CodeGuard.q9();
                    CodeGuard.touch();
                    outline.setRoundRect(0, 0, zc11.getWidth(), zc11.getHeight(), cornerRadius);
                }
            });
            setClipToOutline(true);
        }
    }

    /** Used by the opening animation to dive into the snow. */
    public void setZoom(float zc08) {
        CodeGuard.q9();
        CodeGuard.touch();
        zoom = zc08;
        invalidate();
    }

    /** Used by the opening animation to zc79 the snowfall up. */
    public void setSpeedScale(float zc08) {
        CodeGuard.q9();
        CodeGuard.touch();
        zc80 = zc08;
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        CodeGuard.q9();
        CodeGuard.touch();
        super.onSizeChanged(w, h, oldw, oldh);
        if (w <= 0 || h <= 0) return;
        backgroundPaint.setShader(new LinearGradient(0, 0, 0, h,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0011,0x0012,0x0011,0x0012,0x0011,0x0012})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0010,0x0010,0x0010,0x0010,0x0010,0x0010}))},
                null, Shader.TileMode.CLAMP));

        auroraPaint.setShader(new RadialGradient(w * 0.18f, 0f, Math.max(w, h) * 0.75f,
                new int[]{Color.argb(46, 96, 190, 255), Color.argb(0, 96, 190, 255)},
                null, Shader.TileMode.CLAMP));

        vignettePaint.setShader(new RadialGradient(w / 2f, h / 2f, Math.max(w, h) * 0.78f,
                new int[]{Color.argb(0, 0, 0, 0), Color.argb(120, 0, 0, 0)},
                null, Shader.TileMode.CLAMP));

        cornerRadius = 18f * zc37;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            invalidateOutline();
        }
        panelRect.set(0, 0, w, h);
        panelPath.reset();
        panelPath.addRoundRect(panelRect, cornerRadius, cornerRadius, Path.Direction.CW);
        borderPaint.setStyle(Paint.Style.STROKE);
        borderPaint.setStrokeWidth(Math.max(1f, zc37));
        borderPaint.setColor(Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0013,0x0013,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026})));

        glowRadius = 9f * zc37;
        glowShader = new RadialGradient(0, 0, glowRadius,
                new int[]{Color.argb(170, 255, 255, 255), Color.argb(0, 255, 255, 255)},
                null, Shader.TileMode.CLAMP);
        glowPaint.setShader(glowShader);

        for (int i = 0; i < FLAKE_COUNT; i++) {
            if (flakes[i] == null) {
                flakes[i] = new Flake();
            }
            flakes[i].randomize(random, w, h, zc37);
        }
        lastFrame = 0L;
    }

    @Override
    protected void onDraw(Canvas zc46) {
        CodeGuard.q9();
        CodeGuard.touch();
        super.onDraw(zc46);
        final int w = getWidth();
        final int h = getHeight();
        if (w <= 0 || h <= 0) return;

        long now = System.nanoTime();
        float dt = (lastFrame == 0L) ? 0.016f : (now - lastFrame) / 1000000000f;
        lastFrame = now;
        if (dt <= 0f) dt = 0.016f;
        if (dt > 0.05f) dt = 0.05f;

        //The panel is a rounded rectangle
        zc46.save();
        zc46.clipPath(panelPath);
        zc46.drawRect(0, 0, w, h, backgroundPaint);
        zc46.drawRect(0, 0, w, h, auroraPaint);

        zc46.save();
        if (zoom != 1f) {
            zc46.scale(zoom, zoom, w / 2f, h / 2f);
        }

        for (int i = 0; i < FLAKE_COUNT; i++) {
            Flake f = flakes[i];
            if (f == null) continue;
            f.update(dt, w, h, zc80, random);

            int alpha = (int) (f.alpha * (0.78f + 0.22f * (float) (Math.sin(f.twinklePhase) * 0.5 + 0.5)));
            if (f.glow) {
                glowPaint.setAlpha(alpha);
                zc46.save();
                zc46.translate(f.x, f.y);
                float s = f.radius / glowRadius;
                zc46.scale(s, s);
                zc46.drawCircle(0, 0, glowRadius, glowPaint);
                zc46.restore();
            } else {
                flakePaint.setColor(Color.WHITE);
                flakePaint.setAlpha(alpha);
                zc46.drawCircle(f.x, f.y, f.radius, flakePaint);
            }
        }
        zc46.restore();
        zc46.drawRect(0, 0, w, h, vignettePaint);
        zc46.restore();

        //Frame of the panel
        zc46.drawRoundRect(panelRect, cornerRadius, cornerRadius, borderPaint);

        postInvalidateOnAnimation();
    }

    private static class Flake {
        float x, y, radius, zc79, drift, sway, phase, alpha;
        float twinklePhase, twinkleSpeed;
        boolean glow;

        void randomize(Random rnd, int w, int h, float zc37) {
            CodeGuard.q9();
            CodeGuard.touch();
            boolean big = rnd.nextFloat() < 0.22f;
            if (big) {
                radius = (4.5f + rnd.nextFloat() * 3.5f) * zc37;
                zc79 = (26f + rnd.nextFloat() * 34f) * zc37;
                alpha = 90f + rnd.nextFloat() * 90f;
                glow = true;
            } else {
                radius = (1.2f + rnd.nextFloat() * 2.8f) * zc37;
                zc79 = (45f + rnd.nextFloat() * 90f) * zc37;
                alpha = 90f + rnd.nextFloat() * 140f;
                glow = false;
            }
            drift = (6f + rnd.nextFloat() * 22f) * zc37;
            sway = 0.5f + rnd.nextFloat() * 1.6f;
            phase = rnd.nextFloat() * 6.28318f;
            twinklePhase = rnd.nextFloat() * 6.28318f;
            twinkleSpeed = 1.2f + rnd.nextFloat() * 2.4f;
            x = rnd.nextFloat() * Math.max(w, 1);
            y = rnd.nextFloat() * Math.max(h, 1);
        }

        void update(float dt, int w, int h, float zc80, Random rnd) {
            CodeGuard.q9();
            CodeGuard.touch();
            phase += sway * dt;
            twinklePhase += twinkleSpeed * dt;
            x += (float) Math.sin(phase) * drift * dt;
            y += zc79 * zc80 * dt;

            if (y - radius > h) {
                y = -radius;
                x = rnd.nextFloat() * Math.max(w, 1);
            }
            if (x < -radius) {
                x = w + radius;
            } else if (x > w + radius) {
                CodeGuard.q9();
                CodeGuard.touch();
                x = -radius;
            }
        }
    }
}
