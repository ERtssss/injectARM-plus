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
 * Container of the mod menu that draws snowflakes falling down over a dark night sky
 * gradient. The snow is the background of the menu, the menu content is added as a child.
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

    private float density = 1f;
    private long lastFrame = 0L;
    private float zoom = 1f;
    private float speedScale = 1f;
    private float glowRadius = 1f;
    private float cornerRadius = 18f;
    private RadialGradient glowShader;
    private final Path panelPath = new Path();
    private final RectF panelRect = new RectF();
    private final Paint borderPaint = new Paint(Paint.ANTI_ALIAS_FLAG);

    public SnowView(Context context) {
        super(context);
init(context);
    }

    public SnowView(Context context, AttributeSet attrs) {
        super(context, attrs);
init(context);
    }

    public SnowView(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
init(context);
    }

    private void init(Context context) {
density = context.getResources().getDisplayMetrics().density;
        auroraPaint.setStyle(Paint.Style.FILL);
        vignettePaint.setStyle(Paint.Style.FILL);
        flakePaint.setStyle(Paint.Style.FILL);
        glowPaint.setStyle(Paint.Style.FILL);
        for (int i = 0; i < FLAKE_COUNT; i++) {
            flakes[i] = new Flake();
        }
        //ViewGroup does not draw itself by default
        setWillNotDraw(false);

        //Clip the menu content to the rounded panel too, not just its own background
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            setOutlineProvider(new ViewOutlineProvider() {
                @Override
                public void getOutline(View view, Outline outline) {
outline.setRoundRect(0, 0, view.getWidth(), view.getHeight(), cornerRadius);
                }
            });
            setClipToOutline(true);
        }
    }

    /** Used by the opening animation to dive into the snow. */
    public void setZoom(float value) {
zoom = value;
        invalidate();
    }

    /** Used by the opening animation to speed the snowfall up. */
    public void setSpeedScale(float value) {
speedScale = value;
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
super.onSizeChanged(w, h, oldw, oldh);
        if (w <= 0 || h <= 0) return;
        backgroundPaint.setShader(new LinearGradient(0, 0, 0, h,
                new int[]{Color.parseColor("#F20A1620"), Color.parseColor("#F0060B12")},
                null, Shader.TileMode.CLAMP));

        auroraPaint.setShader(new RadialGradient(w * 0.18f, 0f, Math.max(w, h) * 0.75f,
                new int[]{Color.argb(60, 111, 227, 255), Color.argb(0, 111, 227, 255)},
                null, Shader.TileMode.CLAMP));

        vignettePaint.setShader(new RadialGradient(w / 2f, h / 2f, Math.max(w, h) * 0.78f,
                new int[]{Color.argb(0, 0, 0, 0), Color.argb(140, 4, 8, 14)},
                null, Shader.TileMode.CLAMP));

        cornerRadius = 18f * density;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            invalidateOutline();
        }
        panelRect.set(0, 0, w, h);
        panelPath.reset();
        panelPath.addRoundRect(panelRect, cornerRadius, cornerRadius, Path.Direction.CW);
        borderPaint.setStyle(Paint.Style.STROKE);
        borderPaint.setStrokeWidth(Math.max(1f, density));
        borderPaint.setColor(Color.parseColor("#55AEEBFF"));

        glowRadius = 9f * density;
        glowShader = new RadialGradient(0, 0, glowRadius,
                new int[]{Color.argb(180, 190, 240, 255), Color.argb(0, 190, 240, 255)},
                null, Shader.TileMode.CLAMP);
        glowPaint.setShader(glowShader);

        for (int i = 0; i < FLAKE_COUNT; i++) {
            if (flakes[i] == null) {
                flakes[i] = new Flake();
            }
            flakes[i].randomize(random, w, h, density);
        }
        lastFrame = 0L;
    }

    @Override
    protected void onDraw(Canvas canvas) {
super.onDraw(canvas);
        final int w = getWidth();
        final int h = getHeight();
        if (w <= 0 || h <= 0) return;

        long now = System.nanoTime();
        float dt = (lastFrame == 0L) ? 0.016f : (now - lastFrame) / 1000000000f;
        lastFrame = now;
        if (dt <= 0f) dt = 0.016f;
        if (dt > 0.05f) dt = 0.05f;

        //The panel is a rounded rectangle
        canvas.save();
        canvas.clipPath(panelPath);
        canvas.drawRect(0, 0, w, h, backgroundPaint);
        canvas.drawRect(0, 0, w, h, auroraPaint);

        canvas.save();
        if (zoom != 1f) {
            canvas.scale(zoom, zoom, w / 2f, h / 2f);
        }

        for (int i = 0; i < FLAKE_COUNT; i++) {
            Flake f = flakes[i];
            if (f == null) continue;
            f.update(dt, w, h, speedScale, random);

            int alpha = (int) (f.alpha * (0.78f + 0.22f * (float) (Math.sin(f.twinklePhase) * 0.5 + 0.5)));
            if (f.glow) {
                glowPaint.setAlpha(alpha);
                canvas.save();
                canvas.translate(f.x, f.y);
                float s = f.radius / glowRadius;
                canvas.scale(s, s);
                canvas.drawCircle(0, 0, glowRadius, glowPaint);
                canvas.restore();
            } else {
                flakePaint.setColor(Color.parseColor("#DDF2FFFF"));
                flakePaint.setAlpha(alpha);
                canvas.drawCircle(f.x, f.y, f.radius, flakePaint);
            }
        }
        canvas.restore();
        canvas.drawRect(0, 0, w, h, vignettePaint);
        canvas.restore();

        //Frame of the panel
        canvas.drawRoundRect(panelRect, cornerRadius, cornerRadius, borderPaint);

        postInvalidateOnAnimation();
    }

    private static class Flake {
        float x, y, radius, speed, drift, sway, phase, alpha;
        float twinklePhase, twinkleSpeed;
        boolean glow;

        void randomize(Random rnd, int w, int h, float density) {
boolean big = rnd.nextFloat() < 0.22f;
            if (big) {
                radius = (4.5f + rnd.nextFloat() * 3.5f) * density;
                speed = (26f + rnd.nextFloat() * 34f) * density;
                alpha = 90f + rnd.nextFloat() * 90f;
                glow = true;
            } else {
                radius = (1.2f + rnd.nextFloat() * 2.8f) * density;
                speed = (45f + rnd.nextFloat() * 90f) * density;
                alpha = 90f + rnd.nextFloat() * 140f;
                glow = false;
            }
            drift = (6f + rnd.nextFloat() * 22f) * density;
            sway = 0.5f + rnd.nextFloat() * 1.6f;
            phase = rnd.nextFloat() * 6.28318f;
            twinklePhase = rnd.nextFloat() * 6.28318f;
            twinkleSpeed = 1.2f + rnd.nextFloat() * 2.4f;
            x = rnd.nextFloat() * Math.max(w, 1);
            y = rnd.nextFloat() * Math.max(h, 1);
        }

        void update(float dt, int w, int h, float speedScale, Random rnd) {
phase += sway * dt;
            twinklePhase += twinkleSpeed * dt;
            x += (float) Math.sin(phase) * drift * dt;
            y += speed * speedScale * dt;

            if (y - radius > h) {
                y = -radius;
                x = rnd.nextFloat() * Math.max(w, 1);
            }
            if (x < -radius) {
                x = w + radius;
            } else if (x > w + radius) {
x = -radius;
            }
        }
    }
}
