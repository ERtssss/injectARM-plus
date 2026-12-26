package com.android.support;

import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.app.Service;
import android.content.Context;
import android.content.DialogInterface;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Handler;
import android.text.Editable;
import android.text.InputFilter;
import android.text.TextWatcher;
import android.util.Log;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.ArrayAdapter;
import android.widget.AdapterView;
import android.widget.TextView;
import android.widget.Toast;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;
import static android.view.ViewGroup.LayoutParams.WRAP_CONTENT;

public class Menu {
    public static final String TAG = "Mod_Menu";

    static final int ACCENT = Color.parseColor("#0A84FF");
    static final int GREEN = Color.parseColor("#30D158");
    static final int RED = Color.parseColor("#FF453A");
    static final int CARD = Color.parseColor("#F7FFFFFF");
    static final int CARD_SOLID = Color.parseColor("#FFFFFFFF");
    static final int CARD_ALT = Color.parseColor("#F4F4F6");
    static final int TEXT = Color.parseColor("#1C1C1E");
    static final int TEXT_2 = Color.parseColor("#3A3A3C");
    static final int MUTED = Color.parseColor("#8E8E93");
    static final int BORDER = Color.parseColor("#E5E5EA");
    static final int SHADOW = Color.parseColor("#22000000");
    static final int GLASS = Color.parseColor("#E6F2F2F7");

    static final int MENU_WIDTH = 372;
    static final int OPEN_SIZE = 62;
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
    private FrameLayout rootFrame;
    private RelativeLayout mRootContainer;
    private FrameLayout mExpandedContainer;
    private LinearLayout mExpanded;
    private TextView openButton;
    private TextView statusBadge;
    private LinearLayout tabBar;
    private ScrollView scrollView;
    private LinearLayout contentColumn;
    private final TextView[] navButtons = new TextView[CATEGORIES.length];
    private String[] allFeatures;
    private TextView glShaderValue;
    private final Handler handler = new Handler();
    private final Runnable shaderRefreshRunnable = new Runnable() {
        public void run() {
            if (activeCategory == 2) refreshGlShaderView();
            handler.postDelayed(this, 1500);
        }
    };
    private boolean shaderRefreshStarted = false;
    private int activeCategory = 0;
    private WindowManager mWindowManager;
    private WindowManager.LayoutParams vmParams;
    private float lastX, lastY;
    private int initialX, initialY;
    private boolean isDragging;
    private boolean menuOpen;
    private boolean overlayRequired;
    private boolean destroyed;

    public Menu(Context context) {
        ctx = context;
        Preferences.context = context;
        Preferences.zc01 = context;
        buildRoot();
    }

    public void connectServer() {
        if (android.os.Looper.myLooper() == android.os.Looper.getMainLooper()) {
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

    private GradientDrawable rounded(int fill, int radius, int strokeColor, int strokeWidth) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(dp(radius));
        if (strokeWidth > 0) d.setStroke(dp(strokeWidth), strokeColor);
        return d;
    }

    private GradientDrawable cardBg() {
        return rounded(CARD, 12, BORDER, 1);
    }

    private GradientDrawable tabBg(boolean active) {
        return rounded(active ? CARD_SOLID : 0x00000000, 10, active ? BORDER : 0x00000000, active ? 1 : 0);
    }

    private LinearLayout.LayoutParams rowParams() {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        p.bottomMargin = dp(6);
        return p;
    }

    private void buildRoot() {
        rootFrame = new FrameLayout(ctx);
        rootFrame.setOnTouchListener(touchListener());
        mRootContainer = new RelativeLayout(ctx);

        openButton = new TextView(ctx);
        openButton.setGravity(Gravity.CENTER);
        openButton.setText("◈\nMENU");
        openButton.setTextColor(ACCENT);
        openButton.setTextSize(10f);
        openButton.setTypeface(Typeface.DEFAULT_BOLD);
        openButton.setIncludeFontPadding(false);
        openButton.setBackground(rounded(CARD_SOLID, 31, BORDER, 1));
        openButton.setElevation(dp(6));
        RelativeLayout.LayoutParams op = new RelativeLayout.LayoutParams(dp(OPEN_SIZE), dp(OPEN_SIZE));
        op.addRule(RelativeLayout.ALIGN_PARENT_LEFT);
        openButton.setLayoutParams(op);
        openButton.setOnTouchListener(touchListener());

        mExpandedContainer = new FrameLayout(ctx);
        mExpandedContainer.setVisibility(View.GONE);
        mExpandedContainer.setLayoutParams(new RelativeLayout.LayoutParams(dp(MENU_WIDTH), WRAP_CONTENT));

        mExpanded = new LinearLayout(ctx);
        mExpanded.setOrientation(LinearLayout.VERTICAL);
        mExpanded.setBackground(rounded(GLASS, 20, BORDER, 1));
        mExpanded.setElevation(dp(12));
        mExpanded.setLayoutParams(new FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        mExpandedContainer.addView(mExpanded);

        buildHeader();
        buildTabs();

        scrollView = new ScrollView(ctx);
        scrollView.setVerticalScrollBarEnabled(false);
        contentColumn = new LinearLayout(ctx);
        contentColumn.setOrientation(LinearLayout.VERTICAL);
        contentColumn.setPadding(dp(12), dp(4), dp(12), dp(14));
        scrollView.addView(contentColumn, new ViewGroup.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        mExpanded.addView(scrollView, new LinearLayout.LayoutParams(MATCH_PARENT, dp(520)));

        mRootContainer.addView(mExpandedContainer);
        mRootContainer.addView(openButton);
        rootFrame.addView(mRootContainer);

        selectCategory(0);
    }

    private void buildHeader() {
        LinearLayout header = new LinearLayout(ctx);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setPadding(dp(16), dp(14), dp(14), dp(10));

        LinearLayout titles = new LinearLayout(ctx);
        titles.setOrientation(LinearLayout.VERTICAL);
        TextView title = new TextView(ctx);
        title.setText("OBSIDIAN");
        title.setTextColor(TEXT);
        title.setTextSize(20f);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        titles.addView(title);

        TextView sub = new TextView(ctx);
        sub.setText("INJECTARM  •  CLEAN UI");
        sub.setTextColor(MUTED);
        sub.setTextSize(9.5f);
        sub.setLetterSpacing(0.08f);
        titles.addView(sub);
        header.addView(titles, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        statusBadge = new TextView(ctx);
        statusBadge.setText("● WAIT");
        statusBadge.setTextColor(MUTED);
        statusBadge.setTextSize(10f);
        statusBadge.setTypeface(Typeface.DEFAULT_BOLD);
        statusBadge.setPadding(dp(9), dp(5), dp(9), dp(5));
        statusBadge.setBackground(rounded(0xFFE5E5EA, 9, 0, 0));
        header.addView(statusBadge);
        mExpanded.addView(header);

        View divider = new View(ctx);
        divider.setBackgroundColor(BORDER);
        mExpanded.addView(divider, new LinearLayout.LayoutParams(MATCH_PARENT, dp(1)));

        try {
            Init(ctx, title, sub);
        } catch (Throwable t) {
            Log.e(TAG, "Init err", t);
        }
    }

    private void buildTabs() {
        tabBar = new LinearLayout(ctx);
        tabBar.setOrientation(LinearLayout.HORIZONTAL);
        tabBar.setPadding(dp(12), dp(10), dp(12), dp(8));
        for (int i = 0; i < CATEGORIES.length; i++) {
            final int idx = i;
            TextView tab = new TextView(ctx);
            tab.setText(CATEGORIES[i]);
            tab.setGravity(Gravity.CENTER);
            tab.setTextSize(9f);
            tab.setTypeface(Typeface.DEFAULT_BOLD);
            tab.setPadding(dp(4), dp(8), dp(4), dp(8));
            tab.setBackground(tabBg(i == 0));
            tab.setTextColor(i == 0 ? ACCENT : MUTED);
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f);
            p.rightMargin = dp(2);
            tab.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) { selectCategory(idx); }
            });
            tabBar.addView(tab, p);
            navButtons[i] = tab;
        }
        mExpanded.addView(tabBar);
    }

    private void selectCategory(int category) {
        activeCategory = category;
        for (int i = 0; i < navButtons.length; i++) {
            navButtons[i].setBackground(tabBg(i == category));
            navButtons[i].setTextColor(i == category ? ACCENT : MUTED);
        }
        contentColumn.removeAllViews();
        try {
            allFeatures = GetFeatureList();
        } catch (Throwable t) {
            allFeatures = new String[0];
        }
        if (allFeatures == null) allFeatures = new String[0];
        int[] wanted = CATEGORY_INDEXES[category];
        boolean[] marked = new boolean[allFeatures.length];
        for (int id : wanted) {
            if (id >= 0 && id < allFeatures.length) {
                renderFeature(id, allFeatures[id]);
                marked[id] = true;
            }
        }
        for (int i = 0; i < allFeatures.length; i++) {
            String f = allFeatures[i];
            if (!marked[i] && (f.startsWith("Button") || f.contains("Settings"))) {
                renderFeature(i, f);
            }
        }
        if (category == 2 && !shaderRefreshStarted) {
            shaderRefreshStarted = true;
            handler.post(shaderRefreshRunnable);
        }
        updateStatus();
    }

    private void updateStatus() {
        try {
            boolean connected = IsConnected();
            boolean lib = IsGameLibLoaded();
            if (connected && lib) {
                statusBadge.setText("● LIVE");
                statusBadge.setTextColor(GREEN);
                statusBadge.setBackground(rounded(0xFFE6F9EA, 9, 0, 0));
            } else if (connected) {
                statusBadge.setText("● LINK");
                statusBadge.setTextColor(ACCENT);
                statusBadge.setBackground(rounded(0xFFE6F1FF, 9, 0, 0));
            } else {
                statusBadge.setText("● WAIT");
                statusBadge.setTextColor(MUTED);
                statusBadge.setBackground(rounded(0xFFE5E5EA, 9, 0, 0));
            }
        } catch (Throwable ignored) {}
    }

    private void renderFeature(int id, String raw) {
        String entry = raw;
        boolean defaultOn = false;
        if (entry.contains("_TRUE")) {
            defaultOn = true;
            entry = entry.replaceFirst("_TRUE", "");
        } else if (entry.contains("_True")) {
            defaultOn = true;
            entry = entry.replaceFirst("_True", "");
        }
        String[] parts = entry.split("_");
        if (parts.length < 2) return;
        String type = parts[0];
        String label = parts[1];
        try {
            if (type.equals("Toggle")) addSwitch(id, label, defaultOn);
            else if (type.equals("SeekBar")) addSeekBar(id, label, Integer.parseInt(parts[2]), Integer.parseInt(parts[3]));
            else if (type.equals("Spinner")) addSpinner(id, label, parts[2]);
            else if (type.equals("ColorPicker")) addColorRow(id, label);
            else if (type.equals("Button")) addButtonRow(id, label);
        } catch (Throwable t) {
            Log.e(TAG, "render err " + entry, t);
        }
    }

    private void addSwitch(final int id, final String name, boolean defaultOn) {
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(13), dp(10), dp(12), dp(10));
        row.setBackground(cardBg());

        TextView label = new TextView(ctx);
        label.setText(name);
        label.setTextColor(TEXT);
        label.setTextSize(13f);
        label.setSingleLine(true);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final boolean initial = Preferences.loadPrefBool(name, id, defaultOn);
        final IosSwitch sw = new IosSwitch(ctx);
        sw.setChecked(initial, false);
        Preferences.changeFeatureBool(name, id, initial);
        sw.setOnChangeListener(new IosSwitch.OnChange() {
            public void onChange(boolean on) { Preferences.changeFeatureBool(name, id, on); }
        });
        row.addView(sw, new LinearLayout.LayoutParams(dp(48), dp(28)));
        label.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { sw.toggle(); }
        });
        contentColumn.addView(row, rowParams());
    }

    private void addSeekBar(final int id, final String name, final int min, final int max) {
        int stored = Preferences.loadPrefInt(name, id);
        int def = defaultSeek(id, min, max);
        final int start = (stored == 0) ? def : Math.max(min, Math.min(max, stored));
        Preferences.changeFeatureInt(name, id, start);

        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.VERTICAL);
        row.setPadding(dp(13), dp(10), dp(13), dp(10));
        row.setBackground(cardBg());

        LinearLayout top = new LinearLayout(ctx);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        TextView label = new TextView(ctx);
        label.setText(name);
        label.setTextColor(TEXT);
        label.setTextSize(13f);
        top.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        final TextView val = new TextView(ctx);
        val.setText(String.valueOf(start));
        val.setTextColor(ACCENT);
        val.setTextSize(12f);
        val.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        top.addView(val);
        row.addView(top);

        SeekBar bar = new SeekBar(ctx);
        bar.setMax(max);
        if (Build.VERSION.SDK_INT >= 26) bar.setMin(min);
        bar.setProgress(start);
        styleSeekBar(bar);
        bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onStartTrackingTouch(SeekBar s) {}
            public void onStopTrackingTouch(SeekBar s) {}
            public void onProgressChanged(SeekBar s, int progress, boolean fromUser) {
                int v = Math.max(min, progress);
                Preferences.changeFeatureInt(name, id, v);
                val.setText(String.valueOf(v));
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

    private void addSpinner(final int id, final String name, final String optionsRaw) {
        final List<String> options = new ArrayList<>(Arrays.asList(optionsRaw.split(",")));
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(13), dp(10), dp(10), dp(10));
        row.setBackground(cardBg());

        TextView label = new TextView(ctx);
        label.setText(name);
        label.setTextColor(TEXT);
        label.setTextSize(13f);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final TextView value = new TextView(ctx);
        value.setTextColor(ACCENT);
        value.setTextSize(12f);
        value.setSingleLine(true);
        final TextView caret = new TextView(ctx);
        caret.setText("▾");
        caret.setTextColor(MUTED);
        caret.setTextSize(13f);
        caret.setPadding(dp(6), 0, 0, 0);
        LinearLayout right = new LinearLayout(ctx);
        right.setGravity(Gravity.CENTER_VERTICAL);
        right.addView(value);
        right.addView(caret);
        row.addView(right);

        final int[] selected = {Math.max(0, Math.min(options.size() - 1, Preferences.loadPrefInt(name, id)))};
        value.setText(options.get(selected[0]));
        Preferences.changeFeatureInt(name, id, selected[0]);
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                AlertDialog.Builder b = new AlertDialog.Builder(ctx);
                b.setTitle(name);
                b.setSingleChoiceItems(options.toArray(new String[0]), selected[0], new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int which) {
                        selected[0] = which;
                        value.setText(options.get(which));
                        Preferences.changeFeatureInt(name, id, which);
                        d.dismiss();
                    }
                });
                showDialog(b.create());
            }
        });
        contentColumn.addView(row, rowParams());
    }

    private int defaultColor(int id) {
        if (id == 76 || id == 81) return 0xFF0000;
        if (id == 86) return 0x000000;
        return 0x00FFFF;
    }

    private void addColorRow(final int id, final String name) {
        int stored = Preferences.with(ctx).readInt(id);
        int rgb = (stored & 0x01000000) != 0 ? (stored & 0xFFFFFF) : defaultColor(id);
        Preferences.changeFeatureInt(name, id, 0x01000000 | rgb);

        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(13), dp(10), dp(12), dp(10));
        row.setBackground(cardBg());

        TextView label = new TextView(ctx);
        label.setText(name);
        label.setTextColor(TEXT);
        label.setTextSize(13f);
        label.setSingleLine(true);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final TextView hex = new TextView(ctx);
        hex.setText(String.format("#%02X%02X%02X", (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF));
        hex.setTextColor(MUTED);
        hex.setTextSize(10f);
        hex.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hex.setPadding(0, 0, dp(8), 0);
        row.addView(hex);

        final View swatch = new View(ctx);
        swatch.setBackground(rounded(0xFF000000 | rgb, 8, BORDER, 1));
        row.addView(swatch, new LinearLayout.LayoutParams(dp(30), dp(30)));

        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                showColorDialog(id, name, swatch, hex);
            }
        });
        contentColumn.addView(row, rowParams());
    }

    private void addButtonRow(final int id, final String name) {
        if (id == 70) {
            addShaderSelector();
            return;
        }
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(13), dp(10), dp(12), dp(10));
        row.setBackground(cardBg());
        TextView label = new TextView(ctx);
        label.setText(name);
        label.setTextColor(ACCENT);
        label.setTextSize(13f);
        label.setTypeface(Typeface.DEFAULT_BOLD);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { handleButton(id); }
        });
        contentColumn.addView(row, rowParams());
    }

    private void handleButton(int id) {
        if (id == -300) showGlShadersDialog();
        else if (id == -301) refreshGlShaderView();
        else if (id == -302 || id == -4) showLogsDialog();
    }

    private void styleSeekBar(SeekBar bar) {
        if (Build.VERSION.SDK_INT >= 21) {
            bar.getProgressDrawable().setColorFilter(ACCENT, android.graphics.PorterDuff.Mode.SRC_IN);
            bar.getThumb().setColorFilter(CARD_SOLID, android.graphics.PorterDuff.Mode.SRC_IN);
        }
    }

    private void showDialog(AlertDialog dialog) {
        if (overlayRequired && dialog.getWindow() != null) {
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
        }
        dialog.show();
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
        int sel = Preferences.loadPrefInt("GL shader", 70);
        return (sel >= 0 && sel < items.size()) ? sel : 0;
    }

    private void refreshGlShaderView() {
        if (glShaderValue == null) return;
        List<String> items = getGlShaderItems();
        glShaderValue.setText(items.get(glShaderIndex(items)) + " (" + (items.size() - 1) + ")");
    }

    private void addShaderSelector() {
        LinearLayout row = new LinearLayout(ctx);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(13), dp(10), dp(12), dp(10));
        row.setBackground(cardBg());

        TextView label = new TextView(ctx);
        label.setText("GL shader");
        label.setTextColor(TEXT);
        label.setTextSize(13f);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        glShaderValue = new TextView(ctx);
        glShaderValue.setTextColor(ACCENT);
        glShaderValue.setTextSize(11.5f);
        glShaderValue.setSingleLine(true);
        row.addView(glShaderValue);
        refreshGlShaderView();

        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                final List<String> items = getGlShaderItems();
                AlertDialog.Builder b = new AlertDialog.Builder(ctx);
                b.setTitle("GL shader (" + (items.size() - 1) + ")");
                b.setSingleChoiceItems(items.toArray(new String[0]), glShaderIndex(items), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface d, int which) {
                        Preferences.changeFeatureInt("GL shader", 70, which);
                        refreshGlShaderView();
                        d.dismiss();
                    }
                });
                b.setNeutralButton("Refresh", null);
                b.setNegativeButton("Cancel", null);
                AlertDialog d = b.create();
                showDialog(d);
                d.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(new View.OnClickListener() {
                    public void onClick(View v) { refreshGlShaderView(); }
                });
            }
        });
        contentColumn.addView(row, rowParams());
    }

    private void showGlShadersDialog() {
        final TextView tv = new TextView(ctx);
        tv.setTextColor(TEXT_2);
        tv.setTextSize(10f);
        tv.setTypeface(Typeface.MONOSPACE);
        tv.setPadding(dp(12), dp(12), dp(12), dp(12));
        ScrollView sv = new ScrollView(ctx);
        sv.addView(tv);
        AlertDialog.Builder b = new AlertDialog.Builder(ctx);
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
        tv.setTextColor(TEXT_2);
        tv.setTextSize(9f);
        tv.setTypeface(Typeface.MONOSPACE);
        tv.setPadding(dp(10), dp(10), dp(10), dp(10));
        ScrollView sv = new ScrollView(ctx);
        sv.addView(tv);
        AlertDialog.Builder b = new AlertDialog.Builder(ctx);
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

    private void showColorDialog(final int featureId, final String name, final View swatch, final TextView hexLabel) {
        int stored = Preferences.with(ctx).readInt(featureId);
        int initial = ((stored & 0x01000000) != 0) ? (stored & 0xFFFFFF) : defaultColor(featureId);
        final float[] hsv = new float[3];
        Color.colorToHSV(Color.rgb((initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF), hsv);
        final int[] rgb = {(initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF};

        LinearLayout card = new LinearLayout(ctx);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(16), dp(14), dp(16), dp(14));

        final TextView preview = new TextView(ctx);
        preview.setGravity(Gravity.CENTER);
        preview.setTextColor(Color.WHITE);
        preview.setTextSize(15f);
        preview.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        card.addView(preview, new LinearLayout.LayoutParams(MATCH_PARENT, dp(54)));

        final ColorWheelView wheel = new ColorWheelView(ctx, dp(230));
        LinearLayout.LayoutParams wp = new LinearLayout.LayoutParams(dp(230), dp(230));
        wp.gravity = Gravity.CENTER_HORIZONTAL;
        wp.topMargin = dp(12);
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

        LinearLayout presets = new LinearLayout(ctx);
        presets.setGravity(Gravity.CENTER);
        presets.setPadding(0, dp(10), 0, dp(2));
        int[] palette = {0x0A84FF, 0x30D158, 0xFF9F0A, 0xFF453A, 0xBF5AF2, 0x64D2FF, 0x1C1C1E};
        for (int p : palette) {
            final int color = p;
            View chip = new View(ctx);
            chip.setBackground(rounded(color, 12, BORDER, 1));
            chip.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    setRgbFromPacked(color, rgb, hsv, wheel, hexInput, preview);
                }
            });
            LinearLayout.LayoutParams cp = new LinearLayout.LayoutParams(dp(28), dp(28));
            cp.rightMargin = dp(6);
            presets.addView(chip, cp);
        }
        card.addView(presets);

        final TextView[] values = new TextView[3];
        String[] channelNames = {"R", "G", "B"};
        for (int i = 0; i < 3; i++) {
            LinearLayout line = new LinearLayout(ctx);
            line.setOrientation(LinearLayout.HORIZONTAL);
            line.setGravity(Gravity.CENTER_VERTICAL);
            line.setPadding(0, dp(6), 0, 0);
            TextView ch = new TextView(ctx);
            ch.setText(channelNames[i]);
            ch.setTextColor(TEXT_2);
            ch.setTextSize(12f);
            ch.setTypeface(Typeface.DEFAULT_BOLD);
            line.addView(ch, new LinearLayout.LayoutParams(dp(22), WRAP_CONTENT));
            final SeekBar bar = new SeekBar(ctx);
            bar.setMax(255);
            bar.setProgress(rgb[i]);
            styleSeekBar(bar);
            final int c = i;
            bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                public void onStartTrackingTouch(SeekBar s) {}
                public void onStopTrackingTouch(SeekBar s) {}
                public void onProgressChanged(SeekBar s, int value, boolean fromUser) {
                    rgb[c] = value;
                    values[c].setText(String.valueOf(value));
                    Color.colorToHSV(Color.rgb(rgb[0], rgb[1], rgb[2]), hsv);
                    wheel.setHsv(hsv[0]);
                    wheel.setSatVal(hsv[1], hsv[2]);
                    hexInput.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
                    applyPreview(preview, rgb);
                }
            });
            line.addView(bar, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
            values[i] = new TextView(ctx);
            values[i].setText(String.valueOf(rgb[i]));
            values[i].setTextColor(MUTED);
            values[i].setTextSize(11f);
            values[i].setTypeface(Typeface.MONOSPACE);
            line.addView(values[i], new LinearLayout.LayoutParams(dp(32), WRAP_CONTENT));
            card.addView(line);
        }

        wheel.setOnChange(new ColorWheelView.OnChange() {
            public void onChange(float hue, float sat, float val) {
                hsv[0] = hue; hsv[1] = sat; hsv[2] = val;
                int packed = Color.HSVToColor(hsv);
                rgb[0] = Color.red(packed);
                rgb[1] = Color.green(packed);
                rgb[2] = Color.blue(packed);
                for (int i = 0; i < 3; i++) values[i].setText(String.valueOf(rgb[i]));
                hexInput.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
                applyPreview(preview, rgb);
            }
        });
        final boolean[] updatingHex = {false};
        hexInput.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            public void onTextChanged(CharSequence s, int a, int b, int c) {}
            public void afterTextChanged(Editable s) {
                if (updatingHex[0]) return;
                try {
                    String t = s.toString().trim();
                    if (!t.startsWith("#")) t = "#" + t;
                    if (t.length() != 7) return;
                    int packed = Color.parseColor(t);
                    updatingHex[0] = true;
                    setRgbFromPacked(packed, rgb, hsv, wheel, hexInput, preview);
                    for (int i = 0; i < 3; i++) values[i].setText(String.valueOf(rgb[i]));
                    updatingHex[0] = false;
                } catch (Throwable ignored) { updatingHex[0] = false; }
            }
        });

        wheel.setHsv(hsv[0]);
        wheel.setSatVal(hsv[1], hsv[2]);
        applyPreview(preview, rgb);

        AlertDialog.Builder b = new AlertDialog.Builder(ctx);
        b.setTitle(name);
        b.setView(card);
        b.setPositiveButton("Apply", new DialogInterface.OnClickListener() {
            public void onClick(DialogInterface d, int which) {
                int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
                Preferences.changeFeatureInt(name, featureId, 0x01000000 | packed);
                swatch.setBackground(rounded(0xFF000000 | packed, 8, BORDER, 1));
                hexLabel.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
            }
        });
        b.setNegativeButton("Cancel", null);
        showDialog(b.create());
    }

    private void setRgbFromPacked(int packed, int[] rgb, float[] hsv, ColorWheelView wheel,
                                  EditText hexInput, TextView preview) {
        rgb[0] = (packed >> 16) & 0xFF;
        rgb[1] = (packed >> 8) & 0xFF;
        rgb[2] = packed & 0xFF;
        Color.colorToHSV(Color.rgb(rgb[0], rgb[1], rgb[2]), hsv);
        wheel.setHsv(hsv[0]);
        wheel.setSatVal(hsv[1], hsv[2]);
        hexInput.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
        applyPreview(preview, rgb);
    }

    private void applyPreview(TextView preview, int[] rgb) {
        int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
        preview.setBackground(rounded(0xFF000000 | packed, 12, BORDER, 1));
        preview.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
        double lum = (0.299 * rgb[0] + 0.587 * rgb[1] + 0.114 * rgb[2]) / 255.0;
        preview.setTextColor(lum > 0.6 ? Color.parseColor("#1C1C1E") : Color.WHITE);
    }

    private View.OnTouchListener touchListener() {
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
                            try { mWindowManager.updateViewLayout(rootFrame, vmParams); } catch (Throwable ignored) {}
                        }
                        return true;
                    case MotionEvent.ACTION_UP:
                        if (!isDragging && menuOpen) collapseMenu();
                        else if (!isDragging) expandMenu();
                        isDragging = false;
                        return true;
                }
                return false;
            }
        };
    }

    private void expandMenu() {
        menuOpen = true;
        mExpandedContainer.setVisibility(View.VISIBLE);
        mExpandedContainer.setAlpha(0f);
        mExpandedContainer.setScaleX(0.9f);
        mExpandedContainer.setScaleY(0.9f);
        mExpandedContainer.animate().alpha(1f).scaleX(1f).scaleY(1f).setDuration(220).start();
        openButton.setTextColor(MUTED);
        updateStatus();
    }

    private void collapseMenu() {
        menuOpen = false;
        mExpandedContainer.animate().alpha(0f).scaleX(0.9f).scaleY(0.9f).setDuration(160).withEndAction(new Runnable() {
            public void run() { mExpandedContainer.setVisibility(View.GONE); }
        }).start();
        openButton.setTextColor(ACCENT);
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
        int type = Build.VERSION.SDK_INT >= 26 ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY : 2002;
        attach(type);
    }

    private void attach(int type) {
        try {
            mWindowManager = (WindowManager) ctx.getSystemService(Context.WINDOW_SERVICE);
            vmParams = new WindowManager.LayoutParams(
                    dp(MENU_WIDTH + 20),
                    WindowManager.LayoutParams.WRAP_CONTENT,
                    type,
                    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
                    PixelFormat.TRANSLUCENT
            );
            vmParams.gravity = Gravity.TOP | Gravity.START;
            vmParams.x = 8;
            vmParams.y = 90;
            mWindowManager.addView(rootFrame, vmParams);
        } catch (Throwable t) {
            Log.e(TAG, "attach err", t);
        }
    }

    public void onDestroy() {
        destroyed = true;
        handler.removeCallbacks(shaderRefreshRunnable);
        try { Stop(); } catch (Throwable ignored) {}
        if (mWindowManager != null && rootFrame != null) {
            try { mWindowManager.removeView(rootFrame); } catch (Throwable ignored) {}
        }
    }

    private static class IosSwitch extends View {
        interface OnChange { void onChange(boolean on); }
        private boolean checked;
        private float progress;
        private OnChange listener;
        private final Paint track = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint thumb = new Paint(Paint.ANTI_ALIAS_FLAG);

        IosSwitch(Context c) {
            super(c);
            setClickable(true);
        }

        void setOnChangeListener(OnChange l) { listener = l; }
        void setChecked(boolean on, boolean notify) {
            checked = on;
            progress = on ? 1f : 0f;
            invalidate();
            if (notify && listener != null) listener.onChange(on);
        }
        void toggle() { setChecked(!checked, true); }

        @Override
        protected void onDraw(Canvas canvas) {
            float w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            int trackColor = Color.parseColor("#E5E5EA");
            int activeColor = Color.parseColor("#30D158");
            int c = blend(trackColor, activeColor, progress);
            track.setColor(c);
            float r = h / 2f;
            canvas.drawRoundRect(0, 0, w, h, r, r, track);
            float cx = r + (w - 2 * r) * progress;
            float d = getResources().getDisplayMetrics().density;
            thumb.setShadowLayer(2 * d, 0, 1 * d, Color.parseColor("#33000000"));
            thumb.setColor(Color.WHITE);
            canvas.drawCircle(cx, r, r - 2 * getResources().getDisplayMetrics().density, thumb);
            thumb.setShadowLayer(0, 0, 0, 0);
        }

        private int blend(int a, int b, float t) {
            return Color.rgb(
                    (int) (Color.red(a) + (Color.red(b) - Color.red(a)) * t),
                    (int) (Color.green(a) + (Color.green(b) - Color.green(a)) * t),
                    (int) (Color.blue(a) + (Color.blue(b) - Color.blue(a)) * t)
            );
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            if (event.getAction() == MotionEvent.ACTION_UP) {
                toggle();
                return true;
            }
            return true;
        }
    }

    private static class ColorWheelView extends View {
        interface OnChange { void onChange(float hue, float sat, float val); }
        private float hue = 200f, sat = 1f, val = 1f;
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
            paint.setShader(new LinearGradient(boxInset, 0, boxInset + boxSize, 0, Color.WHITE, Color.TRANSPARENT, Shader.TileMode.CLAMP));
            canvas.drawRect(boxInset, boxInset, boxInset + boxSize, boxInset + boxSize, paint);
            paint.setShader(new LinearGradient(0, boxInset, 0, boxInset + boxSize, Color.TRANSPARENT, Color.BLACK, Shader.TileMode.CLAMP));
            canvas.drawRect(boxInset, boxInset, boxInset + boxSize, boxInset + boxSize, paint);
            paint.setShader(null);

            float bx = boxInset + sat * boxSize;
            float by = boxInset + (1f - val) * boxSize;
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(3f);
            paint.setColor(Color.WHITE);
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
            paint.setColor(Color.WHITE);
            canvas.drawCircle(hx, hy, w * 0.032f, paint);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(Color.HSVToColor(new float[]{hue, 1f, 1f}));
            canvas.drawCircle(hx, hy, w * 0.024f, paint);
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int w = getWidth();
            float x = event.getX(), y = event.getY();
            float cx = w / 2f, cy = w / 2f;
            float dist = (float) Math.hypot(x - cx, y - cy);
            float ringWidth = w * 0.13f;
            float boxInset = ringWidth + w * 0.04f;
            float boxSize = w - 2 * boxInset;
            if (event.getAction() == MotionEvent.ACTION_DOWN) {
                draggingRing = dist >= boxInset * 0.92f;
                draggingBox = !draggingRing;
            }
            if (draggingRing) {
                hue = ((float) Math.toDegrees(Math.atan2(y - cy, x - cx)) + 450f) % 360f;
            } else if (draggingBox) {
                sat = Math.max(0f, Math.min(1f, (x - boxInset) / boxSize));
                val = Math.max(0f, Math.min(1f, 1f - (y - boxInset) / boxSize));
            }
            invalidate();
            if (listener != null) listener.onChange(hue, sat, val);
            return true;
        }
    }
}
