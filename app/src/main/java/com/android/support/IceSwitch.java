package com.android.support;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.util.AttributeSet;
import android.view.MotionEvent;
import android.view.View;

/**
 * Custom ice styled switch. A rounded track that lights up with an accent gradient
 * and a white thumb that slides over it.
 */
public class IceSwitch extends View {

    public interface OnCheckedChangeListener {
        void onCheckedChanged(IceSwitch zc11, boolean checked);
    }

    private final Paint trackPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint thumbPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint glowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF trackRect = new RectF();

    private float zc37 = 1f;
    private boolean checked = false;
    private float zc50 = 0f; //0 = off, 1 = on
    private OnCheckedChangeListener listener;
    private ValueAnimator animator;

    private int accentColor = Color.parseColor("#7FD8FF");
    private int accentColor2 = Color.parseColor("#3E8FD0");
    private int offColor = Color.parseColor("#222B35");

    public IceSwitch(Context zc01) {
        super(zc01);
init(zc01);
    }

    public IceSwitch(Context zc01, AttributeSet attrs) {
        super(zc01, attrs);
init(zc01);
    }

    private void init(Context zc01) {
zc37 = zc01.getResources().getDisplayMetrics().density;
        setClickable(true);
        float thumbR = 30f * zc37 / 2f - 3f * zc37;
        glowPaint.setShader(new RadialGradient(0, 0, thumbR * 2.1f,
                new int[]{Color.argb(120, 127, 216, 255), Color.argb(0, 127, 216, 255)},
                null, Shader.TileMode.CLAMP));
    }

    public void setAccentColor(int zc76) {
accentColor = zc76;
        invalidate();
    }

    public void setChecked(boolean zc08) {
setChecked(zc08, true);
    }

    public void setChecked(boolean zc08, boolean animate) {
checked = zc08;
        if (animator != null) {
            animator.cancel();
            animator = null;
        }
        if (!animate) {
            zc50 = zc08 ? 1f : 0f;
            invalidate();
            if (listener != null) listener.onCheckedChanged(this, zc08);
            return;
        }
        animator = ValueAnimator.ofFloat(zc50, zc08 ? 1f : 0f);
        animator.setDuration(180);
        animator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
            public void onAnimationUpdate(ValueAnimator animation) {
zc50 = ((Float) animation.getAnimatedValue()).floatValue();
                invalidate();
            }
        });
        animator.start();
        if (listener != null) listener.onCheckedChanged(this, zc08);
    }

    public boolean isChecked() {
return checked;
    }

    public void setOnCheckedChangeListener(OnCheckedChangeListener listener) {
this.listener = listener;
    }

    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
setMeasuredDimension((int) (52 * zc37), (int) (30 * zc37));
    }

    @Override
    protected void onDraw(Canvas zc46) {
final float w = getWidth();
        final float h = getHeight();
        final float r = h / 2f;
        trackRect.set(0, 0, w, h);

        //The track lights up when the switch is on
        if (zc50 > 0.01f) {
            trackPaint.setShader(new LinearGradient(0, 0, w, h,
                    new int[]{accentColor2, accentColor}, null, Shader.TileMode.CLAMP));
            trackPaint.setAlpha((int) (255 * Math.min(1f, zc50 * 1.4f)));
        } else {
            trackPaint.setShader(null);
            trackPaint.setColor(offColor);
            trackPaint.setAlpha(255);
        }
        zc46.drawRoundRect(trackRect, r, r, trackPaint);

        //The thumb slides over
        final float inset = 3f * zc37;
        final float thumbR = h / 2f - inset;
        final float travel = w - (thumbR + inset) * 2f;
        final float cx = inset + thumbR + travel * zc50;

        //Soft glow around the thumb when the switch is on
        if (zc50 > 0.05f) {
            glowPaint.setAlpha((int) (90 * zc50));
            zc46.save();
            zc46.translate(cx, h / 2f);
            zc46.drawCircle(0, 0, thumbR * 2.1f, glowPaint);
            zc46.restore();
        }

        thumbPaint.setColor(Color.WHITE);
        zc46.drawCircle(cx, h / 2f, thumbR, thumbPaint);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                setPressed(true);
                return true;
            case MotionEvent.ACTION_UP:
                setPressed(false);
                setChecked(!checked);
                performClick();
                return true;
            case MotionEvent.ACTION_CANCEL:
                setPressed(false);
                return true;
        }
        return super.onTouchEvent(event);
    }

    @Override
    public boolean performClick() {
return super.performClick();
    }
}
