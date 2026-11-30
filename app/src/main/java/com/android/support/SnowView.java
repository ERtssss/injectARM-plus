package com.android.support;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.widget.FrameLayout;

import java.util.Random;

public class SnowView extends FrameLayout {

    private static final int FLAKE_COUNT = 42;

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Random random = new Random();
    private final float[] x = new float[FLAKE_COUNT];
    private final float[] y = new float[FLAKE_COUNT];
    private final float[] radius = new float[FLAKE_COUNT];
    private final float[] speed = new float[FLAKE_COUNT];
    private final float[] drift = new float[FLAKE_COUNT];
    private final Runnable tick = new Runnable() {
        @Override
        public void run() {
            step();
            invalidate();
            if (running) {
                postDelayed(this, 40);
            }
        }
    };

    private float zoom = 1f;
    private float speedFactor = 1f;
    private boolean running;

    public SnowView(Context context) {
        super(context);
        setWillNotDraw(false);
        paint.setColor(Color.WHITE);
        resetFlakes();
    }

    public void setZoom(float value) {
        zoom = value <= 0f ? 0.01f : value;
    }

    public float getZoom() {
        return zoom;
    }

    public void setSpeed(float value) {
        speedFactor = value <= 0f ? 0.01f : value;
    }

    public float getSpeed() {
        return speedFactor;
    }

    @Override
    protected void onSizeChanged(int width, int height, int oldWidth, int oldHeight) {
        super.onSizeChanged(width, height, oldWidth, oldHeight);
        resetFlakes();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        int width = getWidth();
        int height = getHeight();
        if (width <= 0 || height <= 0) {
            return;
        }
        for (int i = 0; i < FLAKE_COUNT; i++) {
            paint.setAlpha(i % 3 == 0 ? 210 : 140);
            canvas.drawCircle(x[i] * width, y[i] * height, radius[i] * zoom, paint);
        }
    }

    @Override
    protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        if (!running) {
            running = true;
            postDelayed(tick, 40);
        }
    }

    @Override
    protected void onDetachedFromWindow() {
        running = false;
        removeCallbacks(tick);
        super.onDetachedFromWindow();
    }

    private void resetFlakes() {
        for (int i = 0; i < FLAKE_COUNT; i++) {
            x[i] = random.nextFloat();
            y[i] = random.nextFloat();
            radius[i] = 1f + random.nextFloat() * 2.2f;
            speed[i] = 0.0015f + random.nextFloat() * 0.0035f;
            drift[i] = (random.nextFloat() - 0.5f) * 0.0012f;
        }
    }

    private void step() {
        for (int i = 0; i < FLAKE_COUNT; i++) {
            y[i] += speed[i] * speedFactor;
            x[i] += drift[i] * speedFactor;
            if (y[i] > 1f) {
                y[i] -= 1f;
                x[i] = random.nextFloat();
            }
            if (x[i] > 1f) {
                x[i] -= 1f;
            } else if (x[i] < 0f) {
                x[i] += 1f;
            }
        }
    }
}
