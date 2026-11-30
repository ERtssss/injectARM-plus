package com.android.support;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.TypedValue;
import android.view.View;

public class IceSwitch extends View {

    public interface OnCheckedChangeListener {
        void onCheckedChanged(IceSwitch zc11, boolean zc33);
    }

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF track = new RectF();
    private int accentColor = Color.WHITE;
    private boolean checked;
    private float progress;
    private OnCheckedChangeListener listener;
    private ValueAnimator animator;

    public IceSwitch(Context context) {
        super(context);
        setClickable(true);
    }

    public void setAccentColor(int color) {
        accentColor = color;
        invalidate();
    }

    public void setOnCheckedChangeListener(OnCheckedChangeListener value) {
        listener = value;
    }

    public void setChecked(boolean value, boolean animate) {
        if (animator != null) {
            animator.cancel();
            animator = null;
        }
        checked = value;
        if (!animate) {
            progress = checked ? 1f : 0f;
            invalidate();
            return;
        }
        animator = ValueAnimator.ofFloat(progress, checked ? 1f : 0f);
        animator.setDuration(180);
        animator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
            @Override
            public void onAnimationUpdate(ValueAnimator animation) {
                progress = (Float) animation.getAnimatedValue();
                invalidate();
            }
        });
        animator.start();
    }

    public boolean isChecked() {
        return checked;
    }

    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        int width = dp(46);
        int height = dp(26);
        setMeasuredDimension(resolveSize(width, widthMeasureSpec), resolveSize(height, heightMeasureSpec));
    }

    @Override
    protected void onDraw(Canvas canvas) {
        float width = getWidth();
        float height = getHeight();
        float radius = height / 2f;
        track.set(0f, 0f, width, height);
        paint.setAlpha(255);
        paint.setColor(Color.parseColor("#34444D"));
        canvas.drawRoundRect(track, radius, radius, paint);
        paint.setColor(accentColor);
        paint.setAlpha(150);
        canvas.drawRoundRect(0f, 0f, width * Math.max(0.2f, progress), height, radius, radius, paint);
        paint.setAlpha(255);
        paint.setColor(Color.WHITE);
        float thumbX = radius + (width - radius * 2f) * progress;
        canvas.drawCircle(thumbX, radius, radius - dp(3), paint);
    }

    @Override
    public boolean performClick() {
        setChecked(!checked, true);
        if (listener != null) {
            listener.onCheckedChanged(this, checked);
        }
        return super.performClick();
    }

    private int dp(int value) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value,
                getResources().getDisplayMetrics());
    }
}
