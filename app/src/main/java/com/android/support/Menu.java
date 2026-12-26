package com.android.support;

import android.animation.ValueAnimator;
import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.ClipDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.LayerDrawable;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.Looper;
import android.os.SystemClock;
import android.text.Editable;
import android.text.InputFilter;
import android.text.TextWatcher;
import android.util.DisplayMetrics;
import android.util.Log;
import android.view.ContextThemeWrapper;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;
import static android.view.ViewGroup.LayoutParams.WRAP_CONTENT;

public class Menu {
    public static final String TAG = "Mod_Menu";

    static final int ACCENT = Color.parseColor("#00D9FF");
    static final int ACCENT_2 = Color.parseColor("#8B5CF6");
    static final int GREEN = Color.parseColor("#30D158");
    static final int RED = Color.parseColor("#FF453A");
    static final int WHITE = Color.parseColor("#FFFFFFFF");
    static final int CARD = Color.parseColor("#F2131320");
    static final int CARD_PRESSED = Color.parseColor("#FA242436");
    static final int CARD_ALT = Color.parseColor("#F21A1A28");
    static final int PANEL = Color.parseColor("#F20A0A10");
    static final int TEXT = Color.parseColor("#E8E8F0");
    static final int MUTED = Color.parseColor("#8E8E99");
    static final int BORDER = Color.parseColor("#2A2A3D");

    static final int MENU_WIDTH = 340;
    static final int OPEN_SIZE = 52;
    static final String[] CATEGORIES = {"COMBAT", "VISUALS", "CHAMS", "WEAPONS", "MOVE", "PLAYER"};
    static final int[][] CATEGORY_INDEXES = {
            {11, 21, 23, 24, 27, 30, 31, 32, 33, 34, 48, 49, 8},
            {10, 22, 28, 29, 35, 36, 37, 38, 39, 40, 41, 44, 45, 46, 47, 50, 51, 52, 53, 54, 55, 56, 57, 58, 64, 65},
            {42, 59, 60, 61, 62, 63, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90},
            {1, 2, 3, 4, 12, 13, 9},
            {7, 25, 6, 15, 17, 16, 5, 20, 26},
            {0, 14, 18, 19, 43}
    };

    native void Init(Context context, TextView title, TextView subtitle);
    native String Icon();
    native String IconWebViewData();
    native String[] GetFeatureList();
    native boolean IsGameLibLoaded();
    native void InitServer();
    native String Diag();
    native String[] SettingsList();
    native boolean IsConnected();
    native void Stop();

    private final Context ctx;
    private final SharedPreferences prefs;
    private final Map<Integer, FeatureDef> defs = new LinkedHashMap<>();
    private final Map<Integer, Object> state = new LinkedHashMap<>();
    private final Map<Integer, Object> sent = new LinkedHashMap<>();
    private final Object stateLock = new Object();
    private final Handler handler = new Handler();
    private final TextView[] navButtons = new TextView[CATEGORIES.length];
    private final HandlerThread workerThread;
    private final Handler worker;

    private FrameLayout rootFrame;
    private FrameLayout mExpandedContainer;
    private LinearLayout mExpanded;
    private LinearLayout mExpandedHeader;
    private TextView openButton;
    private TextView statusBadge;
    private LinearLayout tabBar;
    private LinearLayout contentColumn;
    private TextView glShaderValue;
    private int activeCategory = 0;
    private WindowManager mWindowManager;
    private WindowManager.LayoutParams vmParams;
    private float lastX, lastY;
    private int initialX, initialY;
    private boolean isDragging;
    private boolean menuOpen;
    private boolean attached;
    private boolean overlayRequired;
    private boolean wasConnected;
    private volatile boolean stopped;

    private final Runnable statusRunnable = new Runnable() {
        public void run() {
            if (stopped) return;
            if (attached) updateStatus();
            handler.postDelayed(this, 1200);
        }
    };

    public Menu(Context context) {
        ctx = context;
        Preferences.context = context;
        Preferences.zc01 = context;
        prefs = context.getApplicationContext().getSharedPreferences(
                context.getPackageName() + "_preferences", Context.MODE_PRIVATE);
        String[] list;
        try {
            list = GetFeatureList();
        } catch (Throwable t) {
            Log.e(TAG, "GetFeatureList err", t);
            list = new String[0];
        }
        if (list == null) list = new String[0];
        for (int i = 0; i < list.length; i++) {
            FeatureDef def = parseFeature(i, list[i]);
            if (def != null) {
                defs.put(i, def);
                state.put(i, loadState(def));
            }
        }
        workerThread = new HandlerThread("injectarmplus-sync");
        workerThread.start();
        worker = new Handler(workerThread.getLooper());
        buildRoot();
        handler.post(statusRunnable);
    }

    public void connectServer() {
        if (stopped) return;
        if (Looper.myLooper() == Looper.getMainLooper()) {
            new Thread(new Runnable() {
                public void run() {
                    try { InitServer(); } catch (Throwable ignored) {}
                }
            }, "injectarmplus-connect").start();
            return;
        }
        InitServer();
    }

    public String getLogsSafe() {
        try {
            return top.niunaijun.blackbox.core.NativeCore.getLogs();
        } catch (Throwable t) {
            return "log err: " + t;
        }
    }

    private int dp(float v) {
        return Math.round(v * ctx.getResources().getDisplayMetrics().density);
    }

    private GradientDrawable rounded(int fill, float radius, int strokeColor, int strokeWidth) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(dp(radius));
        if (strokeWidth > 0) d.setStroke(dp(strokeWidth), strokeColor);
        return d;
    }

    private GradientDrawable cardBg() {
        return rounded(CARD, 12, BORDER, 1);
    }

    private View accentBar(int heightDp) {
        View bar = new View(ctx);
        GradientDrawable d = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{ACCENT, ACCENT_2});
        d.setCornerRadius(dp(2));
        bar.setBackground(d);
        bar.setLayoutParams(new LinearLayout.LayoutParams(MATCH_PARENT, dp(heightDp)));
        return bar;
    }

    private LinearLayout.LayoutParams rowParams() {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        p.bottomMargin = dp(6);
        return p;
    }

    private LinearLayout createRow() {
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(12), dp(10), dp(12), dp(10));
        row.setBackground(cardBg());
        return row;
    }

    private TextView createLabel(String text, float size) {
        TextView tv = new TextView(ctx);
        tv.setText(text);
        tv.setTextColor(TEXT);
        tv.setTextSize(size);
        tv.setSingleLine(true);
        return tv;
    }

    private void buildRoot() {
        rootFrame = new FrameLayout(ctx);
        mExpandedContainer = new FrameLayout(ctx);
        mExpandedContainer.setVisibility(View.GONE);
        mExpandedContainer.setLayoutParams(new FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));

        mExpanded = new LinearLayout(ctx);
        mExpanded.setOrientation(LinearLayout.VERTICAL);
        mExpanded.setBackground(rounded(PANEL, 18, BORDER, 1));
        mExpanded.setElevation(dp(10));
        mExpandedContainer.addView(mExpanded, new FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));

        buildHeader();
        buildTabs();

        ScrollView scrollView = new ScrollView(ctx);
        scrollView.setVerticalScrollBarEnabled(false);
        contentColumn = new LinearLayout(ctx);
        contentColumn.setOrientation(LinearLayout.VERTICAL);
        contentColumn.setPadding(dp(10), dp(4), dp(10), dp(10));
        scrollView.addView(contentColumn, new ViewGroup.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        mExpanded.addView(scrollView, new LinearLayout.LayoutParams(MATCH_PARENT, dp(460)));

        buildFooter();

        FrameLayout.LayoutParams ep = new FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        ep.topMargin = dp(OPEN_SIZE + 8);
        mExpandedContainer.setLayoutParams(ep);
        rootFrame.addView(mExpandedContainer);

        openButton = new TextView(ctx);
        openButton.setGravity(Gravity.CENTER);
        openButton.setText("◈");
        openButton.setTextColor(ACCENT);
        openButton.setTextSize(20f);
        openButton.setIncludeFontPadding(false);
        openButton.setBackground(rounded(CARD, 26, BORDER, 1));
        openButton.setElevation(dp(6));
        FrameLayout.LayoutParams op = new FrameLayout.LayoutParams(dp(OPEN_SIZE), dp(OPEN_SIZE));
        op.gravity = Gravity.TOP | Gravity.START;
        rootFrame.addView(openButton, op);

        View.OnTouchListener handle = handleTouch();
        openButton.setOnTouchListener(handle);
        mExpandedHeader.setOnTouchListener(handle);
        mExpandedContainer.setClickable(false);

        selectCategory(0);
    }

    private void buildHeader() {
        mExpandedHeader = new LinearLayout(ctx);
        mExpandedHeader.setOrientation(LinearLayout.HORIZONTAL);
        mExpandedHeader.setGravity(Gravity.CENTER_VERTICAL);
        mExpandedHeader.setPadding(dp(14), dp(12), dp(12), dp(10));

        LinearLayout titles = new LinearLayout(ctx);
        titles.setOrientation(LinearLayout.VERTICAL);
        TextView title = createLabel("OBSIDIAN", 18f);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setLetterSpacing(0.04f);
        titles.addView(title);

        TextView sub = createLabel("INJECTARM+  •  MOD MENU", 9f);
        sub.setTextColor(MUTED);
        sub.setLetterSpacing(0.06f);
        titles.addView(sub);
        mExpandedHeader.addView(titles, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        statusBadge = new TextView(ctx);
        statusBadge.setText("● WAIT");
        statusBadge.setTextColor(MUTED);
        statusBadge.setTextSize(9.5f);
        statusBadge.setTypeface(Typeface.DEFAULT_BOLD);
        statusBadge.setPadding(dp(8), dp(4), dp(8), dp(4));
        statusBadge.setBackground(rounded(BORDER, 8, 0, 0));
        mExpandedHeader.addView(statusBadge);
        mExpanded.addView(mExpandedHeader);

        mExpanded.addView(accentBar(2));

        try {
            Init(ctx, title, sub);
        } catch (Throwable t) {
            Log.e(TAG, "Init err", t);
        }
    }

    private void buildTabs() {
        tabBar = new LinearLayout(ctx);
        tabBar.setOrientation(LinearLayout.HORIZONTAL);
        tabBar.setPadding(dp(8), dp(8), dp(8), dp(8));
        for (int i = 0; i < CATEGORIES.length; i++) {
            final int idx = i;
            TextView tab = new TextView(ctx);
            tab.setText(CATEGORIES[i]);
            tab.setGravity(Gravity.CENTER);
            tab.setTextSize(8.5f);
            tab.setTypeface(Typeface.DEFAULT_BOLD);
            tab.setSingleLine(true);
            tab.setPadding(dp(2), dp(7), dp(2), dp(7));
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f);
            p.rightMargin = dp(2);
            tab.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) { selectCategory(idx); }
            });
            tabBar.addView(tab, p);
            navButtons[i] = tab;
        }
        mExpanded.addView(tabBar);
        mExpanded.addView(accentBar(1));
    }

    private void buildFooter() {
        LinearLayout footer = new LinearLayout(ctx);
        footer.setOrientation(LinearLayout.HORIZONTAL);
        footer.setPadding(dp(10), dp(8), dp(10), dp(10));
        footer.addView(footerButton("SHADERS", -300), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        footer.addView(footerButton("LOGS", -302), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        footer.addView(footerButton("CLOSE", -999), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        mExpanded.addView(footer);
    }

    private TextView footerButton(String text, final int action) {
        TextView tv = new TextView(ctx);
        tv.setText(text);
        tv.setTextColor(ACCENT);
        tv.setTextSize(9.5f);
        tv.setTypeface(Typeface.DEFAULT_BOLD);
        tv.setGravity(Gravity.CENTER);
        tv.setSingleLine(true);
        tv.setPadding(dp(4), dp(8), dp(4), dp(8));
        tv.setBackground(rounded(CARD_ALT, 9, BORDER, 1));
        tv.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (action == -999) collapseMenu();
                else handleButton(action);
            }
        });
        return tv;
    }

    private void selectCategory(int category) {
        activeCategory = category;
        for (int i = 0; i < navButtons.length; i++) {
            boolean active = i == category;
            navButtons[i].setBackground(active ? rounded(CARD, 9, ACCENT, 1) : rounded(0x00000000, 9, 0, 0));
            navButtons[i].setTextColor(active ? ACCENT : MUTED);
        }
        contentColumn.removeAllViews();
        glShaderValue = null;
        int[] wanted = CATEGORY_INDEXES[category];
        for (int id : wanted) {
            FeatureDef def = defs.get(id);
            if (def != null) renderFeature(def);
        }
        if (activeCategory == 2) refreshGlShaderView();
        updateStatus();
    }

    private void updateStatus() {
        boolean connected = false;
        boolean lib = false;
        try {
            connected = IsConnected();
            lib = IsGameLibLoaded();
        } catch (Throwable ignored) {}
        if (connected && !wasConnected) {
            wasConnected = true;
            syncAll();
        } else if (!connected) {
            wasConnected = false;
        }
        String label;
        int color;
        int bg;
        if (connected && lib) {
            label = "● LIVE";
            color = GREEN;
            bg = Color.parseColor("#1A3A26");
        } else if (connected) {
            label = "● LINK";
            color = ACCENT;
            bg = Color.parseColor("#12313C");
        } else {
            label = "● WAIT";
            color = MUTED;
            bg = BORDER;
        }
        if (!label.contentEquals(statusBadge.getText())) {
            statusBadge.setText(label);
            statusBadge.setTextColor(color);
            statusBadge.setBackground(rounded(bg, 8, 0, 0));
        }
        if (activeCategory == 2 && menuOpen) refreshGlShaderView();
    }

    private static FeatureDef parseFeature(int id, String raw) {
        String entry = raw;
        boolean defaultOn = false;
        if (entry.endsWith("_TRUE") || entry.endsWith("_True")) {
            defaultOn = true;
            entry = entry.substring(0, entry.length() - 5);
        }
        String[] parts = entry.split("_", -1);
        if (parts.length < 2) return null;
        FeatureDef def = new FeatureDef();
        def.id = id;
        def.type = parts[0];
        def.name = parts[1];
        def.defaultOn = defaultOn;
        def.min = 0;
        def.max = 100;
        def.options = new String[0];
        if (def.type.equals("SeekBar")) {
            if (parts.length < 4) return null;
            try {
                def.min = Integer.parseInt(parts[2]);
                def.max = Integer.parseInt(parts[3]);
            } catch (NumberFormatException e) {
                return null;
            }
            if (def.max < def.min) return null;
        } else if (def.type.equals("Spinner")) {
            if (parts.length < 3) return null;
            def.options = parts[2].split(",", -1);
        }
        return def;
    }

    private Object loadState(FeatureDef def) {
        String key = String.valueOf(def.id);
        if (def.type.equals("Toggle")) {
            return prefs.contains(key) ? prefs.getBoolean(key, def.defaultOn) : def.defaultOn;
        }
        if (def.type.equals("SeekBar")) {
            int defVal = defaultSeek(def.id, def.min, def.max);
            int stored = prefs.contains(key) ? prefs.getInt(key, defVal) : defVal;
            return Math.max(def.min, Math.min(def.max, stored));
        }
        if (def.type.equals("Spinner")) {
            int stored = prefs.getInt(key, 0);
            return Math.max(0, Math.min(def.options.length - 1, stored));
        }
        if (def.type.equals("ColorPicker")) {
            int stored = prefs.getInt(key, 0);
            int rgb = (stored & 0x01000000) != 0 ? (stored & 0xFFFFFF) : defaultColor(def.id);
            return 0x01000000 | rgb;
        }
        return 0;
    }

    private Object currentValue(int id) {
        synchronized (stateLock) {
            Object v = state.get(id);
            return v != null ? v : 0;
        }
    }

    private void updateValue(FeatureDef def, Object value, long delay) {
        synchronized (stateLock) {
            state.put(def.id, value);
        }
        String key = String.valueOf(def.id);
        if (def.type.equals("Toggle")) {
            Preferences.with(ctx).writeBoolean(def.id, (Boolean) value);
        } else {
            Preferences.with(ctx).writeInt(def.id, (Integer) value);
        }
        syncFeature(def, value, delay);
    }

    private void syncAll() {
        int order = 0;
        synchronized (stateLock) {
            for (Map.Entry<Integer, FeatureDef> e : defs.entrySet()) {
                FeatureDef def = e.getValue();
                Object val = state.get(def.id);
                Object last = sent.get(def.id);
                if (val != null && !val.equals(last)) {
                    syncFeature(def, val, order * 8L);
                }
                order++;
            }
        }
    }

    private void syncFeature(final FeatureDef def, final Object value, long delay) {
        final int intVal;
        final boolean boolVal;
        if (def.type.equals("Toggle")) {
            intVal = 0;
            boolVal = (Boolean) value;
        } else {
            intVal = (Integer) value;
            boolVal = false;
        }
        worker.removeCallbacksAndMessages(Integer.valueOf(def.id));
        Runnable task = new Runnable() {
            public void run() {
                if (stopped) return;
                try {
                    Preferences.Changes(ctx, def.id, def.name, intVal, boolVal, null);
                    synchronized (stateLock) {
                        sent.put(def.id, value);
                    }
                } catch (Throwable t) {
                    Log.e(TAG, "sync err " + def.id, t);
                }
            }
        };
        worker.postAtTime(task, Integer.valueOf(def.id), SystemClock.uptimeMillis() + delay);
    }

    private void renderFeature(FeatureDef def) {
        try {
            if (def.type.equals("Toggle")) addSwitch(def);
            else if (def.type.equals("SeekBar")) addSeekBar(def);
            else if (def.type.equals("Spinner")) addSpinner(def);
            else if (def.type.equals("ColorPicker")) addColorRow(def);
            else if (def.type.equals("Button")) addButtonRow(def);
        } catch (Throwable t) {
            Log.e(TAG, "render err " + def.id + " " + def.name, t);
        }
    }

    private void addSwitch(final FeatureDef def) {
        final LinearLayout row = createRow();
        final TextView label = createLabel(def.name, 13f);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final ObsidianSwitch sw = new ObsidianSwitch(ctx);
        boolean initial = (Boolean) currentValue(def.id);
        sw.setChecked(initial, false, false);
        row.addView(sw, new LinearLayout.LayoutParams(dp(46), dp(26)));

        View.OnClickListener toggle = new View.OnClickListener() {
            public void onClick(View v) { sw.toggle(); }
        };
        row.setOnClickListener(toggle);
        label.setOnClickListener(toggle);
        sw.setOnChangeListener(new ObsidianSwitch.OnChange() {
            public void onChange(boolean on) { updateValue(def, on, 0); }
        });
        row.setOnTouchListener(rowPress());
        contentColumn.addView(row, rowParams());
    }

    private void addSeekBar(final FeatureDef def) {
        int value = (Integer) currentValue(def.id);
        final int min = def.min;
        final int span = def.max - def.min;

        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.VERTICAL);
        row.setPadding(dp(12), dp(9), dp(12), dp(7));
        row.setBackground(cardBg());

        LinearLayout top = new LinearLayout(ctx);
        top.setGravity(Gravity.CENTER_VERTICAL);
        top.addView(createLabel(def.name, 13f), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        final TextView val = new TextView(ctx);
        val.setText(String.valueOf(value));
        val.setTextColor(ACCENT);
        val.setTextSize(12f);
        val.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        top.addView(val);
        row.addView(top);

        SeekBar bar = new SeekBar(ctx);
        styleSeekBar(bar);
        bar.setMax(span);
        bar.setProgress(value - min);
        bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onStartTrackingTouch(SeekBar s) {}
            public void onStopTrackingTouch(SeekBar s) {
                updateValue(def, min + s.getProgress(), 0);
            }
            public void onProgressChanged(SeekBar s, int progress, boolean fromUser) {
                if (!fromUser) return;
                int v = min + progress;
                val.setText(String.valueOf(v));
                updateValue(def, v, 100);
            }
        });
        row.addView(bar, new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        contentColumn.addView(row, rowParams());
    }

    private int defaultSeek(int id, int min, int max) {
        switch (id) {
            case 7: case 8: case 9:
                return Math.min(max, 10);
            case 17: case 24: case 49: case 53: case 58: case 84:
                return min;
            case 22: case 23: case 26: case 33: case 61: case 77: case 85:
                return max;
            case 25:
                return Math.min(max, 3);
            case 34: case 41:
                return Math.min(max, 150);
            case 65:
                return Math.min(max, 3);
            case 69:
                return Math.min(max, 2);
            case 87:
                return Math.min(max, 8);
            case 89: case 90:
                return Math.min(max, 10);
            default:
                return min;
        }
    }

    private void addSpinner(final FeatureDef def) {
        final List<String> options = new ArrayList<>();
        for (String o : def.options) options.add(o);
        final LinearLayout row = createRow();
        row.addView(createLabel(def.name, 13f), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final TextView value = new TextView(ctx);
        value.setTextColor(ACCENT);
        value.setTextSize(12f);
        value.setSingleLine(true);
        TextView caret = new TextView(ctx);
        caret.setText("▾");
        caret.setTextColor(MUTED);
        caret.setTextSize(13f);
        caret.setPadding(dp(6), 0, 0, 0);
        LinearLayout right = new LinearLayout(ctx);
        right.setGravity(Gravity.CENTER_VERTICAL);
        right.addView(value);
        right.addView(caret);
        row.addView(right);

        final int[] selected = {(Integer) currentValue(def.id)};
        value.setText(options.get(selected[0]));
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                AlertDialog.Builder b = dialogBuilder();
                b.setTitle(def.name);
                b.setSingleChoiceItems(options.toArray(new String[0]), selected[0], new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int which) {
                        selected[0] = which;
                        value.setText(options.get(which));
                        updateValue(def, which, 0);
                        d.dismiss();
                    }
                });
                b.setNegativeButton("Cancel", null);
                showDialog(b.create());
            }
        });
        row.setOnTouchListener(rowPress());
        contentColumn.addView(row, rowParams());
    }

    private int defaultColor(int id) {
        if (id == 76 || id == 81) return 0xFF0000;
        if (id == 86) return 0x000000;
        return 0x00FFFF;
    }

    private void addColorRow(final FeatureDef def) {
        int packed = (Integer) currentValue(def.id);
        int rgb = packed & 0xFFFFFF;
        final LinearLayout row = createRow();
        row.addView(createLabel(def.name, 13f), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final TextView hex = new TextView(ctx);
        hex.setText(String.format("#%02X%02X%02X", (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF));
        hex.setTextColor(MUTED);
        hex.setTextSize(10f);
        hex.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hex.setPadding(0, 0, dp(8), 0);
        row.addView(hex);

        final View swatch = new View(ctx);
        swatch.setBackground(rounded(0xFF000000 | rgb, 8, BORDER, 1));
        row.addView(swatch, new LinearLayout.LayoutParams(dp(28), dp(28)));

        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { showColorDialog(def, swatch, hex); }
        });
        row.setOnTouchListener(rowPress());
        contentColumn.addView(row, rowParams());
    }

    private void addButtonRow(final FeatureDef def) {
        if (def.id == 70) {
            addShaderSelector();
            return;
        }
        LinearLayout row = createRow();
        TextView label = createLabel(def.name, 13f);
        label.setTextColor(ACCENT);
        label.setTypeface(Typeface.DEFAULT_BOLD);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { handleButton(def.id); }
        });
        row.setOnTouchListener(rowPress());
        contentColumn.addView(row, rowParams());
    }

    private void handleButton(int id) {
        if (id == -300) showGlShadersDialog();
        else if (id == -301) refreshGlShaderView();
        else if (id == -302 || id == -4) showLogsDialog();
    }

    private void styleSeekBar(SeekBar bar) {
        if (Build.VERSION.SDK_INT < 21) return;
        GradientDrawable track = new GradientDrawable();
        track.setShape(GradientDrawable.RECTANGLE);
        track.setCornerRadius(dp(3));
        track.setColor(BORDER);
        GradientDrawable fill = rounded(ACCENT, 3, 0, 0);
        ClipDrawable clip = new ClipDrawable(fill, Gravity.START, ClipDrawable.HORIZONTAL);
        LayerDrawable ld = new LayerDrawable(new Drawable[]{track, clip});
        ld.setId(0, android.R.id.background);
        ld.setId(1, android.R.id.progress);
        bar.setProgressDrawable(ld);
        GradientDrawable thumb = rounded(WHITE, 9, ACCENT, 2);
        thumb.setSize(dp(18), dp(18));
        bar.setThumb(thumb);
        bar.setThumbOffset(dp(2));
    }

    private AlertDialog.Builder dialogBuilder() {
        return new AlertDialog.Builder(new ContextThemeWrapper(ctx, android.R.style.Theme_Material_Dialog_Alert));
    }

    private void showDialog(AlertDialog dialog) {
        if (overlayRequired && dialog.getWindow() != null) {
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26
                    ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY : 2002);
        }
        try {
            dialog.show();
        } catch (Throwable t) {
            Log.e(TAG, "dialog err", t);
        }
    }

    private List<String> getGlShaderItems() {
        List<String> items = new ArrayList<>();
        items.add("Auto");
        String raw = "";
        try { raw = top.niunaijun.blackbox.core.NativeCore.getGlShaders(); } catch (Throwable ignored) {}
        if (raw == null || raw.isEmpty()) raw = readGlShaderFile();
        if (raw != null) {
            for (String line : raw.split("\n")) {
                String n = line.trim();
                if (!n.isEmpty()) items.add(n);
            }
        }
        return items;
    }

    private String readGlShaderFile() {
        java.io.File[] candidates = {
                new java.io.File(ctx.getCacheDir(), "gl_shaders.txt"),
                new java.io.File("/data/data/com.onebitmonochrome.blacksbbox/cache/gl_shaders.txt"),
                new java.io.File("/storage/emulated/0/Android/data/com.onebitmonochrome.blacksbbox/cache/gl_shaders.txt"),
                new java.io.File("/storage/emulated/0/Download/injectarm_gl_shaders.txt")
        };
        for (java.io.File c : candidates) {
            if (!c.exists()) continue;
            try {
                java.io.BufferedReader br = new java.io.BufferedReader(new java.io.FileReader(c));
                StringBuilder sb = new StringBuilder();
                String line;
                while ((line = br.readLine()) != null) {
                    String n = line.trim();
                    if (!n.isEmpty()) sb.append(n).append("\n");
                }
                br.close();
                if (sb.length() > 0) return sb.toString();
            } catch (Throwable ignored) {}
        }
        return "";
    }

    private int glShaderIndex(List<String> items) {
        int sel = (Integer) currentValue(70);
        return (sel >= 0 && sel < items.size()) ? sel : 0;
    }

    private void refreshGlShaderView() {
        if (glShaderValue == null) return;
        List<String> items = getGlShaderItems();
        glShaderValue.setText(items.get(glShaderIndex(items)) + " (" + (items.size() - 1) + ")");
    }

    private void addShaderSelector() {
        defs.get(70).options = new String[]{"Auto"};
        final LinearLayout row = createRow();
        row.addView(createLabel("GL shader", 13f), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        glShaderValue = new TextView(ctx);
        glShaderValue.setTextColor(ACCENT);
        glShaderValue.setTextSize(11.5f);
        glShaderValue.setSingleLine(true);
        row.addView(glShaderValue);
        refreshGlShaderView();
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                final List<String> items = getGlShaderItems();
                AlertDialog.Builder b = dialogBuilder();
                b.setTitle("GL shader (" + (items.size() - 1) + ")");
                b.setSingleChoiceItems(items.toArray(new String[0]), glShaderIndex(items), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int which) {
                        updateValue(defs.get(70), which, 0);
                        refreshGlShaderView();
                        d.dismiss();
                    }
                });
                b.setNeutralButton("Refresh", null);
                b.setNegativeButton("Cancel", null);
                final AlertDialog d = b.create();
                showDialog(d);
                d.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(new View.OnClickListener() {
                    public void onClick(View v) { refreshGlShaderView(); }
                });
            }
        });
        row.setOnTouchListener(rowPress());
        contentColumn.addView(row, rowParams());
    }

    private void showGlShadersDialog() {
        final TextView tv = new TextView(ctx);
        tv.setTextColor(TEXT);
        tv.setTextSize(10f);
        tv.setTypeface(Typeface.MONOSPACE);
        tv.setPadding(dp(12), dp(12), dp(12), dp(12));
        ScrollView sv = new ScrollView(ctx);
        sv.addView(tv);
        AlertDialog.Builder b = dialogBuilder();
        b.setTitle("GL shader uniforms");
        b.setView(sv);
        b.setPositiveButton("Refresh", null);
        b.setNegativeButton("Close", null);
        final AlertDialog d = b.create();
        d.setOnShowListener(new DialogInterface.OnShowListener() {
            public void onShow(DialogInterface ignored) { reloadShaders(tv); }
        });
        d.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { reloadShaders(tv); }
        });
        showDialog(d);
    }

    private void reloadShaders(TextView tv) {
        try {
            String s = top.niunaijun.blackbox.core.NativeCore.getGlShaders();
            tv.setText((s == null || s.isEmpty()) ? "(no shaders captured yet)" : s);
        } catch (Throwable t) {
            tv.setText(String.valueOf(t));
        }
    }

    private void showLogsDialog() {
        final TextView tv = new TextView(ctx);
        tv.setTextColor(TEXT);
        tv.setTextSize(9f);
        tv.setTypeface(Typeface.MONOSPACE);
        tv.setPadding(dp(10), dp(10), dp(10), dp(10));
        ScrollView sv = new ScrollView(ctx);
        sv.addView(tv);
        AlertDialog.Builder b = dialogBuilder();
        b.setTitle("Diagnostics");
        b.setView(sv);
        b.setPositiveButton("Refresh", null);
        b.setNegativeButton("Close", null);
        final AlertDialog d = b.create();
        d.setOnShowListener(new DialogInterface.OnShowListener() {
            public void onShow(DialogInterface ignored) { tv.setText(getLogsSafe()); }
        });
        d.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { tv.setText(getLogsSafe()); }
        });
        showDialog(d);
    }

    private void showColorDialog(final FeatureDef def, final View swatch, final TextView hexLabel) {
        int initial = (Integer) currentValue(def.id) & 0xFFFFFF;
        final float[] hsv = new float[3];
        Color.colorToHSV(Color.rgb((initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF), hsv);
        final int[] rgb = {(initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF};
        final boolean[] updating = {false};

        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(14), dp(12), dp(14), dp(12));

        final TextView preview = new TextView(ctx);
        preview.setGravity(Gravity.CENTER);
        preview.setTextSize(14f);
        preview.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        card.addView(preview, new LinearLayout.LayoutParams(MATCH_PARENT, dp(48)));

        final ColorWheelView wheel = new ColorWheelView(ctx, dp(210));
        LinearLayout.LayoutParams wp = new LinearLayout.LayoutParams(dp(210), dp(210));
        wp.gravity = Gravity.CENTER_HORIZONTAL;
        wp.topMargin = dp(10);
        card.addView(wheel, wp);

        final EditText hexInput = new EditText(ctx);
        hexInput.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
        hexInput.setSingleLine(true);
        hexInput.setGravity(Gravity.CENTER);
        hexInput.setTextColor(TEXT);
        hexInput.setTextSize(13f);
        hexInput.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hexInput.setFilters(new InputFilter[]{new InputFilter.LengthFilter(7)});
        hexInput.setBackground(rounded(CARD_ALT, 9, BORDER, 1));
        LinearLayout.LayoutParams hp = new LinearLayout.LayoutParams(dp(120), WRAP_CONTENT);
        hp.gravity = Gravity.CENTER_HORIZONTAL;
        hp.topMargin = dp(10);
        card.addView(hexInput, hp);

        final TextView[] values = new TextView[3];
        final SeekBar[] bars = new SeekBar[3];
        String[] channelNames = {"R", "G", "B"};
        for (int i = 0; i < 3; i++) {
            final int c = i;
            LinearLayout line = new LinearLayout(ctx);
            line.setGravity(Gravity.CENTER_VERTICAL);
            line.setPadding(0, dp(6), 0, 0);
            TextView ch = new TextView(ctx);
            ch.setText(channelNames[i]);
            ch.setTextColor(TEXT);
            ch.setTextSize(12f);
            ch.setTypeface(Typeface.DEFAULT_BOLD);
            line.addView(ch, new LinearLayout.LayoutParams(dp(20), WRAP_CONTENT));
            SeekBar bar = new SeekBar(ctx);
            styleSeekBar(bar);
            bar.setMax(255);
            bar.setProgress(rgb[i]);
            bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                public void onStartTrackingTouch(SeekBar s) {}
                public void onStopTrackingTouch(SeekBar s) {}
                public void onProgressChanged(SeekBar s, int v, boolean fromUser) {
                    if (!fromUser || updating[0]) return;
                    rgb[c] = v;
                    values[c].setText(String.valueOf(v));
                    Color.colorToHSV(Color.rgb(rgb[0], rgb[1], rgb[2]), hsv);
                    wheel.setHsv(hsv[0]);
                    wheel.setSatVal(hsv[1], hsv[2]);
                    setHexText(hexInput, rgb);
                    applyPreview(preview, rgb);
                }
            });
            line.addView(bar, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
            values[i] = new TextView(ctx);
            values[i].setText(String.valueOf(rgb[i]));
            values[i].setTextColor(MUTED);
            values[i].setTextSize(11f);
            values[i].setTypeface(Typeface.MONOSPACE);
            line.addView(values[i], new LinearLayout.LayoutParams(dp(30), WRAP_CONTENT));
            bars[i] = bar;
            card.addView(line);
        }

        wheel.setOnChange(new ColorWheelView.OnChange() {
            public void onChange(float hue, float sat, float val) {
                hsv[0] = hue; hsv[1] = sat; hsv[2] = val;
                int packed = Color.HSVToColor(hsv);
                syncRgb(packed, rgb, values, bars, hexInput, preview, updating);
            }
        });
        hexInput.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            public void onTextChanged(CharSequence s, int a, int b, int c) {}
            public void afterTextChanged(Editable s) {
                if (updating[0]) return;
                try {
                    String t = s.toString().trim();
                    if (!t.startsWith("#")) t = "#" + t;
                    if (t.length() != 7) return;
                    int packed = Color.parseColor(t);
                    syncRgb(packed & 0xFFFFFF, rgb, values, bars, hexInput, preview, updating);
                } catch (Throwable ignored) {}
            }
        });

        LinearLayout presets = new LinearLayout(ctx);
        presets.setGravity(Gravity.CENTER);
        presets.setPadding(0, dp(10), 0, dp(2));
        int[] palette = {ACCENT, ACCENT_2, GREEN, 0xFF9F0A, RED, 0x64D2FF, 0xE8E8F0};
        for (int p : palette) {
            final int color = p;
            View chip = new View(ctx);
            chip.setBackground(rounded(color, 12, BORDER, 1));
            chip.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    int r = (color >> 16) & 0xFF;
                    int g = (color >> 8) & 0xFF;
                    int b = color & 0xFF;
                    Color.colorToHSV(Color.rgb(r, g, b), hsv);
                    wheel.setHsv(hsv[0]);
                    wheel.setSatVal(hsv[1], hsv[2]);
                    syncRgb(color, rgb, values, bars, hexInput, preview, updating);
                }
            });
            LinearLayout.LayoutParams cp = new LinearLayout.LayoutParams(dp(26), dp(26));
            cp.rightMargin = dp(6);
            presets.addView(chip, cp);
        }
        card.addView(presets);

        wheel.setHsv(hsv[0]);
        wheel.setSatVal(hsv[1], hsv[2]);
        applyPreview(preview, rgb);

        AlertDialog.Builder b = dialogBuilder();
        b.setTitle(def.name);
        b.setView(card);
        b.setPositiveButton("Apply", new DialogInterface.OnClickListener() {
            public void onClick(DialogInterface d, int which) {
                int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
                updateValue(def, 0x01000000 | packed, 0);
                swatch.setBackground(rounded(0xFF000000 | packed, 8, BORDER, 1));
                hexLabel.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
            }
        });
        b.setNegativeButton("Cancel", null);
        showDialog(b.create());
    }

    private void syncRgb(int packed, int[] rgb, TextView[] values, SeekBar[] bars,
                         EditText hexInput, TextView preview, boolean[] updating) {
        updating[0] = true;
        rgb[0] = (packed >> 16) & 0xFF;
        rgb[1] = (packed >> 8) & 0xFF;
        rgb[2] = packed & 0xFF;
        for (int i = 0; i < 3; i++) {
            values[i].setText(String.valueOf(rgb[i]));
            bars[i].setProgress(rgb[i]);
        }
        setHexText(hexInput, rgb);
        applyPreview(preview, rgb);
        updating[0] = false;
    }

    private void setHexText(EditText input, int[] rgb) {
        String text = String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]);
        if (!text.contentEquals(input.getText())) input.setText(text);
    }

    private void applyPreview(TextView preview, int[] rgb) {
        int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
        preview.setBackground(rounded(0xFF000000 | packed, 10, BORDER, 1));
        preview.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
        double lum = (0.299 * rgb[0] + 0.587 * rgb[1] + 0.114 * rgb[2]) / 255.0;
        preview.setTextColor(lum > 0.6 ? Color.parseColor("#1C1C1E") : WHITE);
    }

    private View.OnTouchListener rowPress() {
        return new View.OnTouchListener() {
            @SuppressLint("ClickableViewAccessibility")
            public boolean onTouch(View v, MotionEvent e) {
                if (v instanceof LinearLayout) {
                    v.setBackground(e.getAction() == MotionEvent.ACTION_DOWN ? rounded(CARD_PRESSED, 12, ACCENT, 1) : cardBg());
                }
                return false;
            }
        };
    }

    private View.OnTouchListener handleTouch() {
        return new View.OnTouchListener() {
            @SuppressLint("ClickableViewAccessibility")
            public boolean onTouch(View v, MotionEvent event) {
                if (vmParams == null || mWindowManager == null) return false;
                switch (event.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        lastX = event.getRawX();
                        lastY = event.getRawY();
                        initialX = vmParams.x;
                        initialY = vmParams.y;
                        isDragging = false;
                        v.setPressed(true);
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        float dx = event.getRawX() - lastX;
                        float dy = event.getRawY() - lastY;
                        if (Math.abs(dx) > 4 || Math.abs(dy) > 4) isDragging = true;
                        if (isDragging) {
                            vmParams.x = initialX + (int) dx;
                            vmParams.y = initialY + (int) dy;
                            clampPosition();
                            try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
                        }
                        return true;
                    case MotionEvent.ACTION_UP:
                        v.setPressed(false);
                        if (!isDragging) {
                            if (v == openButton) {
                                if (menuOpen) collapseMenu();
                                else expandMenu();
                            } else {
                                collapseMenu();
                            }
                        } else {
                            clampPosition();
                            try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
                        }
                        isDragging = false;
                        return true;
                    case MotionEvent.ACTION_CANCEL:
                        v.setPressed(false);
                        isDragging = false;
                        return true;
                }
                return false;
            }
        };
    }

    private void clampPosition() {
        if (vmParams == null) return;
        DisplayMetrics dm = ctx.getResources().getDisplayMetrics();
        int w = rootFrame.getWidth() > 0 ? rootFrame.getWidth() : dp(MENU_WIDTH);
        int h = rootFrame.getHeight() > 0 ? rootFrame.getHeight() : dp(OPEN_SIZE + 8 + (menuOpen ? 600 : 0));
        vmParams.x = Math.max(0, Math.min(vmParams.x, dm.widthPixels - w));
        vmParams.y = Math.max(0, Math.min(vmParams.y, dm.heightPixels - h));
    }

    private void expandMenu() {
        menuOpen = true;
        mExpandedContainer.setVisibility(View.VISIBLE);
        mExpandedContainer.setAlpha(0f);
        mExpandedContainer.setScaleX(0.94f);
        mExpandedContainer.setScaleY(0.94f);
        mExpandedContainer.animate().alpha(1f).scaleX(1f).scaleY(1f).setDuration(180).start();
        openButton.setTextColor(ACCENT_2);
        rootFrame.post(new Runnable() {
            public void run() {
                clampPosition();
                if (mWindowManager != null && vmParams != null) {
                    try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
                }
            }
        });
        updateStatus();
    }

    private void collapseMenu() {
        menuOpen = false;
        mExpandedContainer.animate().alpha(0f).scaleX(0.94f).scaleY(0.94f).setDuration(140).withEndAction(new Runnable() {
            public void run() {
                if (!menuOpen) mExpandedContainer.setVisibility(View.GONE);
            }
        }).start();
        openButton.setTextColor(ACCENT);
        clampPosition();
        if (mWindowManager != null && vmParams != null) {
            try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
        }
    }

    public void ShowMenu() {
        if (!menuOpen) expandMenu();
    }

    public void SetWindowManagerActivity() {
        overlayRequired = false;
        attach(WindowManager.LayoutParams.TYPE_APPLICATION);
    }

    public void SetWindowManagerWindowService() {
        overlayRequired = true;
        attach(Build.VERSION.SDK_INT >= 26
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY : 2002);
    }

    private void attach(int type) {
        try {
            mWindowManager = (WindowManager) ctx.getSystemService(Context.WINDOW_SERVICE);
            if (attached && vmParams != null) {
                vmParams.type = type;
                mWindowManager.updateViewLayout(rootFrame, vmParams);
                return;
            }
            vmParams = new WindowManager.LayoutParams(
                    dp(MENU_WIDTH),
                    WindowManager.LayoutParams.WRAP_CONTENT,
                    type,
                    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                            | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL,
                    PixelFormat.TRANSLUCENT
            );
            vmParams.gravity = Gravity.TOP | Gravity.START;
            vmParams.x = 8;
            vmParams.y = dp(72);
            mWindowManager.addView(rootFrame, vmParams);
            attached = true;
            updateStatus();
        } catch (Throwable t) {
            Log.e(TAG, "attach err", t);
        }
    }

    public void onDestroy() {
        stopped = true;
        handler.removeCallbacks(statusRunnable);
        worker.removeCallbacksAndMessages(null);
        worker.post(new Runnable() {
            public void run() {
                try { Stop(); } catch (Throwable ignored) {}
            }
        });
        workerThread.quitSafely();
        if (mWindowManager != null && rootFrame != null && attached) {
            try { mWindowManager.removeView(rootFrame); } catch (Throwable ignored) {}
            attached = false;
        }
    }

    private static class FeatureDef {
        int id;
        String type;
        String name;
        int min;
        int max;
        String[] options;
        boolean defaultOn;
    }

    private static class ObsidianSwitch extends View {
        interface OnChange { void onChange(boolean on); }
        private boolean checked;
        private float progress;
        private ValueAnimator animator;
        private OnChange listener;
        private final Paint track = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint thumb = new Paint(Paint.ANTI_ALIAS_FLAG);

        ObsidianSwitch(Context c) {
            super(c);
            setClickable(true);
        }

        void setOnChangeListener(OnChange l) { listener = l; }

        void setChecked(boolean on, boolean notify, boolean animate) {
            checked = on;
            if (animator != null) animator.cancel();
            if (animate) {
                animator = ValueAnimator.ofFloat(progress, on ? 1f : 0f);
                animator.setDuration(200);
                animator.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                    public void onAnimationUpdate(ValueAnimator a) {
                        progress = (Float) a.getAnimatedValue();
                        invalidate();
                    }
                });
                animator.start();
            } else {
                progress = on ? 1f : 0f;
                invalidate();
            }
            if (notify && listener != null) listener.onChange(on);
        }

        void toggle() { setChecked(!checked, true, true); }

        @Override
        protected void onDraw(Canvas canvas) {
            float w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            int off = Color.parseColor("#33334A");
            int c = Color.rgb(
                    (int) (Color.red(off) + (Color.red(ACCENT) - Color.red(off)) * progress),
                    (int) (Color.green(off) + (Color.green(ACCENT) - Color.green(off)) * progress),
                    (int) (Color.blue(off) + (Color.blue(ACCENT) - Color.blue(off)) * progress));
            track.setColor(c);
            float r = h / 2f;
            canvas.drawRoundRect(0, 0, w, h, r, r, track);
            float cx = r + (w - 2 * r) * progress;
            float d = getResources().getDisplayMetrics().density;
            thumb.setShadowLayer(2 * d, 0, 1 * d, Color.parseColor("#55000000"));
            thumb.setColor(WHITE);
            canvas.drawCircle(cx, r, Math.max(1f, r - 2 * d), thumb);
            thumb.setShadowLayer(0, 0, 0, 0);
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            if (event.getAction() == MotionEvent.ACTION_UP) {
                toggle();
                return true;
            }
            return event.getAction() == MotionEvent.ACTION_DOWN;
        }
    }

    private static class ColorWheelView extends View {
        interface OnChange { void onChange(float hue, float sat, float val); }
        private float hue = 190f, sat = 1f, val = 1f;
        private OnChange listener;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final int sizePx;
        private boolean draggingRing;
        private boolean draggingBox;

        ColorWheelView(Context c, int sizePx) {
            super(c);
            this.sizePx = sizePx;
        }

        void setOnChange(OnChange l) { listener = l; }
        void setHsv(float h) { hue = h; invalidate(); }
        void setSatVal(float s, float v) { sat = s; val = v; invalidate(); }

        @Override
        protected void onMeasure(int wSpec, int hSpec) {
            setMeasuredDimension(sizePx, sizePx);
        }

        @Override
        protected void onDraw(Canvas canvas) {
            int w = getWidth();
            if (w <= 0) return;
            float r = w / 2f;
            float ringWidth = w * 0.13f;
            float boxInset = ringWidth + w * 0.04f;
            float boxSize = w - 2 * boxInset;
            int pure = Color.HSVToColor(new float[]{hue, 1f, 1f});

            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(ringWidth);
            for (int i = 0; i < 360; i += 2) {
                paint.setColor(Color.HSVToColor(new float[]{i, 1f, 1f}));
                canvas.drawArc(ringWidth / 2, ringWidth / 2, w - ringWidth / 2, w - ringWidth / 2, i, 2.5f, false, paint);
            }
            paint.setStyle(Paint.Style.FILL);
            paint.setShader(null);
            paint.setColor(pure);
            canvas.drawRect(boxInset, boxInset, boxInset + boxSize, boxInset + boxSize, paint);
            paint.setShader(new LinearGradient(boxInset, 0, boxInset + boxSize, 0, WHITE, Color.TRANSPARENT, Shader.TileMode.CLAMP));
            canvas.drawRect(boxInset, boxInset, boxInset + boxSize, boxInset + boxSize, paint);
            paint.setShader(new LinearGradient(0, boxInset, 0, boxInset + boxSize, Color.TRANSPARENT, Color.BLACK, Shader.TileMode.CLAMP));
            canvas.drawRect(boxInset, boxInset, boxInset + boxSize, boxInset + boxSize, paint);
            paint.setShader(null);

            float bx = boxInset + sat * boxSize;
            float by = boxInset + (1f - val) * boxSize;
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(3f);
            paint.setColor(WHITE);
            canvas.drawCircle(bx, by, w * 0.035f, paint);
            paint.setStrokeWidth(2f);
            paint.setColor(Color.BLACK);
            canvas.drawCircle(bx, by, w * 0.035f + 2f, paint);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(Color.HSVToColor(new float[]{hue, sat, val}));
            canvas.drawCircle(bx, by, w * 0.028f, paint);

            double rad = Math.toRadians(hue - 90);
            float hx = r + (float) Math.cos(rad) * (r - ringWidth / 2);
            float hy = r + (float) Math.sin(rad) * (r - ringWidth / 2);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(3f);
            paint.setColor(WHITE);
            canvas.drawCircle(hx, hy, w * 0.032f, paint);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(Color.HSVToColor(new float[]{hue, 1f, 1f}));
            canvas.drawCircle(hx, hy, w * 0.024f, paint);
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int w = getWidth();
            if (w <= 0) return true;
            float x = event.getX(), y = event.getY();
            float cx = w / 2f, cy = w / 2f;
            float dist = (float) Math.hypot(x - cx, y - cy);
            float ringWidth = w * 0.13f;
            float boxInset = ringWidth + w * 0.04f;
            float boxSize = w - 2 * boxInset;
            int action = event.getAction();
            if (action == MotionEvent.ACTION_DOWN) {
                draggingRing = dist >= boxInset * 0.92f;
                draggingBox = !draggingRing;
            }
            if (action == MotionEvent.ACTION_CANCEL) {
                draggingRing = false;
                draggingBox = false;
                return true;
            }
            if (draggingRing) {
                hue = ((float) Math.toDegrees(Math.atan2(y - cy, x - cx)) + 450f) % 360f;
            } else if (draggingBox) {
                sat = Math.max(0f, Math.min(1f, (x - boxInset) / boxSize));
                val = Math.max(0f, Math.min(1f, 1f - (y - boxInset) / boxSize));
            }
            if (action == MotionEvent.ACTION_UP) {
                draggingRing = false;
                draggingBox = false;
            }
            invalidate();
            if (listener != null) listener.onChange(hue, sat, val);
            return true;
        }
    }
}
