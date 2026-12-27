package com.android.support;

import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.drawable.GradientDrawable;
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
import android.widget.Switch;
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
    static final int GREEN = Color.parseColor("#30D158");
    static final int RED = Color.parseColor("#FF453A");
    static final int WHITE = Color.parseColor("#FFFFFF");
    static final int BG = Color.parseColor("#F20A0A10");
    static final int HEADER = Color.parseColor("#FF141422");
    static final int TEXT = Color.parseColor("#E8E8F0");
    static final int MUTED = Color.parseColor("#8E8E99");
    static final int BORDER = Color.parseColor("#28283A");

    static final int OPEN_SIZE = 46;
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
    private final Handler ui = new Handler();
    private final HandlerThread workerThread;
    private final Handler worker;
    private final TextView[] navButtons = new TextView[CATEGORIES.length];

    private FrameLayout rootFrame;
    private LinearLayout mExpandedContainer;
    private TextView openButton;
    private LinearLayout header;
    private TextView statusBadge;
    private LinearLayout contentColumn;
    private ScrollView mScrollView;
    private TextView shaderLabel;
    private int activeCategory = 0;
    private int panelWidth;
    private int scrollHeight;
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

    private final Runnable pollRunnable = new Runnable() {
        public void run() {
            if (stopped) return;
            final boolean connected;
            final boolean lib;
            try {
                connected = IsConnected();
                lib = IsGameLibLoaded();
            } catch (Throwable t) {
                worker.postDelayed(this, 1500);
                return;
            }
            if (connected && !wasConnected) {
                wasConnected = true;
                syncAll();
            } else if (!connected) {
                wasConnected = false;
            }
            ui.post(new Runnable() {
                public void run() { applyStatus(connected, lib); }
            });
            if (activeCategory == 2 && menuOpen) {
                final List<String> items = getGlShaderItems();
                ui.post(new Runnable() {
                    public void run() {
                        if (shaderLabel != null) {
                            int idx = glShaderIndex(items);
                            shaderLabel.setText(items.get(idx) + " (" + (items.size() - 1) + ")");
                        }
                    }
                });
            }
            worker.postDelayed(this, 1200);
        }
    };

    public Menu(Context context) {
        ctx = context;
        Preferences.context = context;
        Preferences.zc01 = context;
        prefs = context.getApplicationContext().getSharedPreferences(
                context.getPackageName() + "_preferences", Context.MODE_PRIVATE);
        applySize();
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
        worker.post(pollRunnable);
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

    private void applySize() {
        DisplayMetrics dm = ctx.getResources().getDisplayMetrics();
        panelWidth = Math.min((int) (dm.widthPixels * 0.24f), dp(250));
        panelWidth = Math.max(dp(170), Math.min(panelWidth, dm.widthPixels - dp(16)));
        int maxPanelH = Math.min((int) (dm.heightPixels * 0.42f), dp(300));
        maxPanelH = Math.min(maxPanelH, dm.heightPixels - dp(16));
        scrollHeight = Math.max(dp(56), maxPanelH - dp(82));
        if (mExpandedContainer != null) {
            ViewGroup.LayoutParams lp = mExpandedContainer.getLayoutParams();
            if (lp instanceof FrameLayout.LayoutParams) {
                ((FrameLayout.LayoutParams) lp).width = panelWidth;
            } else if (lp != null) {
                lp.width = panelWidth;
                mExpandedContainer.setLayoutParams(lp);
            }
        }
        if (mScrollView != null) {
            ViewGroup.LayoutParams lp = mScrollView.getLayoutParams();
            if (lp != null) {
                lp.height = scrollHeight;
                mScrollView.setLayoutParams(lp);
            }
        }
    }

    private GradientDrawable rounded(int fill, float radius, int strokeColor, int strokeWidth) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(dp(radius));
        if (strokeWidth > 0) d.setStroke(dp(strokeWidth), strokeColor);
        return d;
    }

    private TextView label(String text, float size, int color, boolean bold) {
        TextView tv = new TextView(ctx);
        tv.setText(text);
        tv.setTextColor(color);
        tv.setTextSize(size);
        tv.setSingleLine(true);
        if (bold) tv.setTypeface(tv.getTypeface(), android.graphics.Typeface.BOLD);
        return tv;
    }

    private View separator() {
        View v = new View(ctx);
        v.setBackgroundColor(BORDER);
        return v;
    }

    private void buildRoot() {
        rootFrame = new FrameLayout(ctx);

        openButton = label("◈", 18f, ACCENT, true);
        openButton.setGravity(Gravity.CENTER);
        openButton.setIncludeFontPadding(false);
        openButton.setBackground(rounded(BG, 23, BORDER, 1));
        FrameLayout.LayoutParams op = new FrameLayout.LayoutParams(dp(OPEN_SIZE), dp(OPEN_SIZE));
        op.gravity = Gravity.TOP | Gravity.START;
        rootFrame.addView(openButton, op);

        mExpandedContainer = new LinearLayout(ctx);
        mExpandedContainer.setOrientation(LinearLayout.VERTICAL);
        mExpandedContainer.setBackground(rounded(BG, 10, BORDER, 1));
        mExpandedContainer.setVisibility(View.GONE);
        FrameLayout.LayoutParams ep = new FrameLayout.LayoutParams(panelWidth, WRAP_CONTENT);
        ep.topMargin = dp(OPEN_SIZE + 6);
        rootFrame.addView(mExpandedContainer, ep);

        buildHeader();
        buildTabs();
        mScrollView = new ScrollView(ctx);
        mScrollView.setVerticalScrollBarEnabled(false);
        contentColumn = new LinearLayout(ctx);
        contentColumn.setOrientation(LinearLayout.VERTICAL);
        mScrollView.addView(contentColumn, new ViewGroup.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        mExpandedContainer.addView(mScrollView, new LinearLayout.LayoutParams(MATCH_PARENT, scrollHeight));
        mExpandedContainer.addView(separator(), new LinearLayout.LayoutParams(MATCH_PARENT, dp(1)));
        buildFooter();
        applySize();

        View.OnTouchListener drag = dragTouch();
        openButton.setOnTouchListener(drag);
        header.setOnTouchListener(drag);

        selectCategory(0);
    }

    private void buildHeader() {
        header = new LinearLayout(ctx);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setBackgroundColor(HEADER);
        header.setPadding(dp(9), dp(5), dp(7), dp(5));

        LinearLayout titles = new LinearLayout(ctx);
        titles.setOrientation(LinearLayout.VERTICAL);
        TextView title = label("OBSIDIAN", 13f, ACCENT, true);
        TextView sub = label("INJECTARM+ MOD MENU", 7.5f, MUTED, false);
        titles.addView(title);
        titles.addView(sub);
        header.addView(titles, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        statusBadge = label("WAIT", 9f, MUTED, true);
        statusBadge.setPadding(dp(6), dp(3), dp(6), dp(3));
        header.addView(statusBadge);

        TextView close = label("✕", 15f, MUTED, true);
        close.setPadding(dp(8), 0, dp(4), 0);
        close.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { collapseMenu(); }
        });
        header.addView(close);
        mExpandedContainer.addView(header);
        mExpandedContainer.addView(separator(), new LinearLayout.LayoutParams(MATCH_PARENT, dp(1)));

        try {
            Init(ctx, title, sub);
        } catch (Throwable t) {
            Log.e(TAG, "Init err", t);
        }
    }

    private void buildTabs() {
        LinearLayout tabs = new LinearLayout(ctx);
        tabs.setOrientation(LinearLayout.HORIZONTAL);
        tabs.setBackgroundColor(HEADER);
        for (int i = 0; i < CATEGORIES.length; i++) {
            final int idx = i;
            TextView tab = label(CATEGORIES[i], 8.5f, MUTED, true);
            tab.setGravity(Gravity.CENTER);
            tab.setPadding(dp(1), dp(5), dp(1), dp(5));
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f);
            tab.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) { selectCategory(idx); }
            });
            tabs.addView(tab, p);
            navButtons[i] = tab;
        }
        mExpandedContainer.addView(tabs);
        mExpandedContainer.addView(separator(), new LinearLayout.LayoutParams(MATCH_PARENT, dp(1)));
    }

    private void buildFooter() {
        LinearLayout footer = new LinearLayout(ctx);
        footer.setOrientation(LinearLayout.HORIZONTAL);
        footer.setBackgroundColor(HEADER);
        footer.setPadding(dp(4), dp(2), dp(4), dp(2));
        footer.addView(footerButton("SHADERS", -300), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        footer.addView(footerButton("LOGS", -302), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        mExpandedContainer.addView(footer);
    }

    private TextView footerButton(String text, final int action) {
        TextView tv = label(text, 9.5f, ACCENT, true);
        tv.setGravity(Gravity.CENTER);
        tv.setPadding(dp(4), dp(4), dp(4), dp(4));
        tv.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { handleButton(action); }
        });
        return tv;
    }

    private void selectCategory(int category) {
        activeCategory = category;
        for (int i = 0; i < navButtons.length; i++) {
            navButtons[i].setTextColor(i == category ? ACCENT : MUTED);
            navButtons[i].setBackgroundColor(i == category ? Color.parseColor("#1A2636") : Color.TRANSPARENT);
        }
        contentColumn.removeAllViews();
        shaderLabel = null;
        for (int id : CATEGORY_INDEXES[category]) {
            FeatureDef def = defs.get(id);
            if (def != null) renderFeature(def);
        }
        if (activeCategory == 2) {
            final List<String> items = getGlShaderItems();
            if (shaderLabel != null) {
                shaderLabel.setText(items.get(glShaderIndex(items)) + " (" + (items.size() - 1) + ")");
            }
        }
    }

    private void applyStatus(boolean connected, boolean lib) {
        String text = connected && lib ? "LIVE" : connected ? "LINK" : "WAIT";
        int color = connected && lib ? GREEN : connected ? ACCENT : MUTED;
        if (!text.contentEquals(statusBadge.getText())) {
            statusBadge.setText(text);
            statusBadge.setTextColor(color);
        }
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
            for (FeatureDef def : defs.values()) {
                Object val = state.get(def.id);
                if (val != null && !val.equals(sent.get(def.id))) {
                    syncFeature(def, val, order * 6L);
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
            contentColumn.addView(separator(), new LinearLayout.LayoutParams(MATCH_PARENT, 1));
        } catch (Throwable t) {
            Log.e(TAG, "render err " + def.id + " " + def.name, t);
        }
    }

    private LinearLayout row() {
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(9), dp(5), dp(9), dp(5));
        return row;
    }

    private void addSwitch(final FeatureDef def) {
        LinearLayout row = row();
        row.addView(label(def.name, 12.5f, TEXT, false), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        final Switch sw = new Switch(ctx);
        sw.setThumbTintList(new ColorStateList(
                new int[][]{{android.R.attr.state_checked}, {}},
                new int[]{ACCENT, MUTED}));
        sw.setTrackTintList(new ColorStateList(
                new int[][]{{android.R.attr.state_checked}, {}},
                new int[]{Color.parseColor("#164A5C"), Color.parseColor("#33334A")}));
        sw.setChecked((Boolean) currentValue(def.id));
        sw.setOnCheckedChangeListener(new android.widget.CompoundButton.OnCheckedChangeListener() {
            public void onCheckedChanged(android.widget.CompoundButton button, boolean on) {
                updateValue(def, on, 0);
            }
        });
        row.addView(sw);
        contentColumn.addView(row);
    }

    private void addSeekBar(final FeatureDef def) {
        int value = (Integer) currentValue(def.id);
        final int min = def.min;
        final int span = def.max - def.min;
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.VERTICAL);
        row.setPadding(dp(9), dp(5), dp(9), dp(4));

        LinearLayout top = new LinearLayout(ctx);
        top.setGravity(Gravity.CENTER_VERTICAL);
        top.addView(label(def.name, 12.5f, TEXT, false), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        final TextView val = label(String.valueOf(value), 12f, ACCENT, true);
        val.setTypeface(android.graphics.Typeface.MONOSPACE, android.graphics.Typeface.BOLD);
        top.addView(val);
        row.addView(top);

        SeekBar bar = new SeekBar(ctx);
        bar.setProgressTintList(ColorStateList.valueOf(ACCENT));
        bar.setThumbTintList(ColorStateList.valueOf(ACCENT));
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
                updateValue(def, v, 80);
            }
        });
        row.addView(bar, new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        contentColumn.addView(row);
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
        final LinearLayout row = row();
        row.addView(label(def.name, 12.5f, TEXT, false), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        final TextView val = label(options.get((Integer) currentValue(def.id)), 12f, ACCENT, false);
        val.setPadding(dp(6), 0, 0, 0);
        row.addView(val);
        row.addView(label("▾", 12f, MUTED, false));
        final int[] selected = {(Integer) currentValue(def.id)};
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                AlertDialog.Builder b = dialogBuilder();
                b.setTitle(def.name);
                b.setSingleChoiceItems(options.toArray(new String[0]), selected[0], new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int which) {
                        selected[0] = which;
                        val.setText(options.get(which));
                        updateValue(def, which, 0);
                        d.dismiss();
                    }
                });
                b.setNegativeButton("Cancel", null);
                showDialog(b.create());
            }
        });
        contentColumn.addView(row);
    }

    private int defaultColor(int id) {
        if (id == 76 || id == 81) return 0xFF0000;
        if (id == 86) return 0x000000;
        return 0x00FFFF;
    }

    private void addColorRow(final FeatureDef def) {
        int rgb = ((Integer) currentValue(def.id)) & 0xFFFFFF;
        final LinearLayout row = row();
        row.addView(label(def.name, 12.5f, TEXT, false), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        final TextView hex = label(String.format("#%02X%02X%02X", (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF),
                10f, MUTED, false);
        hex.setTypeface(android.graphics.Typeface.MONOSPACE);
        hex.setPadding(0, 0, dp(8), 0);
        row.addView(hex);
        final View swatch = new View(ctx);
        swatch.setBackground(rounded(0xFF000000 | rgb, 4, BORDER, 1));
        row.addView(swatch, new LinearLayout.LayoutParams(dp(24), dp(24)));
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { showColorDialog(def, swatch, hex); }
        });
        contentColumn.addView(row);
    }

    private void addButtonRow(final FeatureDef def) {
        if (def.id == 70) {
            addShaderSelector();
            return;
        }
        LinearLayout row = row();
        row.addView(label(def.name, 12.5f, ACCENT, true));
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { handleButton(def.id); }
        });
        contentColumn.addView(row);
    }

    private void addShaderSelector() {
        final LinearLayout row = row();
        row.addView(label("GL shader", 12.5f, TEXT, false), new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        shaderLabel = label("Auto", 11.5f, ACCENT, false);
        row.addView(shaderLabel);
        final List<String> items = getGlShaderItems();
        shaderLabel.setText(items.get(glShaderIndex(items)) + " (" + (items.size() - 1) + ")");
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                final List<String> current = getGlShaderItems();
                AlertDialog.Builder b = dialogBuilder();
                b.setTitle("GL shader (" + (current.size() - 1) + ")");
                b.setSingleChoiceItems(current.toArray(new String[0]), glShaderIndex(current),
                        new DialogInterface.OnClickListener() {
                            public void onClick(DialogInterface d, int which) {
                                updateValue(defs.get(70), which, 0);
                                shaderLabel.setText(current.get(which) + " (" + (current.size() - 1) + ")");
                                d.dismiss();
                            }
                        });
                b.setNegativeButton("Cancel", null);
                showDialog(b.create());
            }
        });
        contentColumn.addView(row);
    }

    private void handleButton(int id) {
        if (id == -300) showTextDialog("GL shader uniforms", getGlShaderItems().toString());
        else if (id == -301) {}
        else if (id == -302 || id == -4) showTextDialog("Diagnostics", getLogsSafe());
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

    private void showTextDialog(String title, String body) {
        TextView tv = label(body == null ? "" : body, 9.5f, TEXT, false);
        tv.setTypeface(android.graphics.Typeface.MONOSPACE);
        tv.setPadding(dp(10), dp(10), dp(10), dp(10));
        ScrollView sv = new ScrollView(ctx);
        sv.addView(tv);
        AlertDialog.Builder b = dialogBuilder();
        b.setTitle(title);
        b.setView(sv);
        b.setPositiveButton("Close", null);
        showDialog(b.create());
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

    private void showColorDialog(final FeatureDef def, final View swatch, final TextView hexLabel) {
        final int[] rgb = new int[3];
        int packed = (Integer) currentValue(def.id) & 0xFFFFFF;
        rgb[0] = (packed >> 16) & 0xFF;
        rgb[1] = (packed >> 8) & 0xFF;
        rgb[2] = packed & 0xFF;
        final boolean[] updating = {false};

        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(12), dp(10), dp(12), dp(10));

        final View preview = new View(ctx);
        preview.setBackground(rounded(0xFF000000 | packed, 6, BORDER, 1));
        card.addView(preview, new LinearLayout.LayoutParams(MATCH_PARENT, dp(36)));

        final EditText hexInput = new EditText(ctx);
        hexInput.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
        hexInput.setSingleLine(true);
        hexInput.setGravity(Gravity.CENTER);
        hexInput.setTextColor(TEXT);
        hexInput.setFilters(new InputFilter[]{new InputFilter.LengthFilter(7)});
        hexInput.setBackground(rounded(Color.parseColor("#1A1A28"), 6, BORDER, 1));
        card.addView(hexInput, new LinearLayout.LayoutParams(dp(120), WRAP_CONTENT, 1f));

        final TextView[] values = new TextView[3];
        final SeekBar[] bars = new SeekBar[3];
        String[] names = {"R", "G", "B"};
        for (int i = 0; i < 3; i++) {
            final int c = i;
            LinearLayout line = new LinearLayout(ctx);
            line.setGravity(Gravity.CENTER_VERTICAL);
            line.addView(label(names[i], 12f, TEXT, true), new LinearLayout.LayoutParams(dp(18), WRAP_CONTENT));
            SeekBar bar = new SeekBar(ctx);
            bar.setProgressTintList(ColorStateList.valueOf(ACCENT));
            bar.setThumbTintList(ColorStateList.valueOf(ACCENT));
            bar.setMax(255);
            bar.setProgress(rgb[i]);
            bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                public void onStartTrackingTouch(SeekBar s) {}
                public void onStopTrackingTouch(SeekBar s) {}
                public void onProgressChanged(SeekBar s, int v, boolean fromUser) {
                    if (!fromUser || updating[0]) return;
                    rgb[c] = v;
                    values[c].setText(String.valueOf(v));
                    setHexText(hexInput, rgb);
                    preview.setBackground(rounded(colorOf(rgb), 6, BORDER, 1));
                }
            });
            line.addView(bar, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
            values[i] = label(String.valueOf(rgb[i]), 11f, MUTED, false);
            line.addView(values[i], new LinearLayout.LayoutParams(dp(28), WRAP_CONTENT));
            bars[i] = bar;
            card.addView(line);
        }
        hexInput.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            public void onTextChanged(CharSequence s, int a, int b, int c) {}
            public void afterTextChanged(Editable s) {
                if (updating[0]) return;
                try {
                    String t = s.toString().trim();
                    if (!t.startsWith("#")) t = "#" + t;
                    if (t.length() != 7) return;
                    int p = Color.parseColor(t);
                    updating[0] = true;
                    rgb[0] = (p >> 16) & 0xFF;
                    rgb[1] = (p >> 8) & 0xFF;
                    rgb[2] = p & 0xFF;
                    for (int i = 0; i < 3; i++) {
                        bars[i].setProgress(rgb[i]);
                        values[i].setText(String.valueOf(rgb[i]));
                    }
                    preview.setBackground(rounded(p, 6, BORDER, 1));
                    updating[0] = false;
                } catch (Throwable ignored) {
                    updating[0] = false;
                }
            }
        });

        AlertDialog.Builder b = dialogBuilder();
        b.setTitle(def.name);
        b.setView(card);
        b.setPositiveButton("Apply", new DialogInterface.OnClickListener() {
            public void onClick(DialogInterface d, int which) {
                int p = colorOf(rgb);
                updateValue(def, 0x01000000 | p, 0);
                swatch.setBackground(rounded(0xFF000000 | p, 4, BORDER, 1));
                hexLabel.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
            }
        });
        b.setNegativeButton("Cancel", null);
        showDialog(b.create());
    }

    private int colorOf(int[] rgb) {
        return (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
    }

    private void setHexText(EditText input, int[] rgb) {
        String text = String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]);
        if (!text.contentEquals(input.getText())) input.setText(text);
    }

    private View.OnTouchListener dragTouch() {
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
                        if (isDragging) {
                            clampPosition();
                            try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
                        } else if (v == openButton) {
                            if (menuOpen) collapseMenu();
                            else expandMenu();
                        }
                        isDragging = false;
                        return true;
                    case MotionEvent.ACTION_CANCEL:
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
        int w = rootFrame.getWidth() > 0 ? rootFrame.getWidth() : panelWidth;
        int h = rootFrame.getHeight() > 0 ? rootFrame.getHeight() : dp(OPEN_SIZE + 10 + (menuOpen ? 400 : 0));
        vmParams.x = Math.max(0, Math.min(vmParams.x, dm.widthPixels - w));
        vmParams.y = Math.max(0, Math.min(vmParams.y, dm.heightPixels - h));
    }

    private void expandMenu() {
        applySize();
        menuOpen = true;
        mExpandedContainer.setVisibility(View.VISIBLE);
        openButton.setTextColor(RED);
        rootFrame.post(new Runnable() {
            public void run() {
                clampPosition();
                if (mWindowManager != null && vmParams != null) {
                    try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
                }
            }
        });
    }

    private void collapseMenu() {
        menuOpen = false;
        mExpandedContainer.setVisibility(View.GONE);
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
            applySize();
            mWindowManager = (WindowManager) ctx.getSystemService(Context.WINDOW_SERVICE);
            if (attached && vmParams != null) {
                vmParams.type = type;
                vmParams.width = panelWidth;
                clampPosition();
                mWindowManager.updateViewLayout(rootFrame, vmParams);
                return;
            }
            vmParams = new WindowManager.LayoutParams(
                    WindowManager.LayoutParams.WRAP_CONTENT,
                    WindowManager.LayoutParams.WRAP_CONTENT,
                    type,
                    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                            | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL,
                    PixelFormat.TRANSLUCENT
            );
            vmParams.gravity = Gravity.TOP | Gravity.START;
            vmParams.x = dp(8);
            vmParams.y = dp(12);
            mWindowManager.addView(rootFrame, vmParams);
            attached = true;
        } catch (Throwable t) {
            Log.e(TAG, "attach err", t);
        }
    }

    public void onDestroy() {
        stopped = true;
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
}
