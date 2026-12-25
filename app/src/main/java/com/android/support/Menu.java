//Please don't replace listeners with lambda!

package com.android.support;

import android.annotation.SuppressLint;
import android.animation.ObjectAnimator;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.Service;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.Shader;
import android.graphics.PorterDuff;
import android.graphics.Typeface;
import android.graphics.LinearGradient;
import android.graphics.drawable.ClipDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.LayerDrawable;
import android.graphics.drawable.StateListDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.text.Html;
import android.text.InputFilter;
import android.text.InputType;
import android.text.SpannableString;
import android.text.Spanned;
import android.text.TextUtils;
import android.text.method.DigitsKeyListener;
import android.text.style.ForegroundColorSpan;
import android.text.style.RelativeSizeSpan;
import android.text.style.StyleSpan;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.view.ViewTreeObserver;
import android.view.animation.DecelerateInterpolator;
import android.view.animation.OvershootInterpolator;
import android.view.inputmethod.InputMethodManager;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.CheckBox;
import android.widget.CompoundButton;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.TextView;

import java.util.Arrays;
import java.util.LinkedList;
import java.util.List;

import static android.view.ViewGroup.LayoutParams.WRAP_CONTENT;
import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;
import static android.view.WindowManager.LayoutParams.FLAG_TRANSLUCENT_STATUS;
import static android.widget.RelativeLayout.ALIGN_PARENT_LEFT;

import org.xml.sax.ErrorHandler;

public class Menu {
    //********** Here you can easly change the zc42 appearance **********//

    //region Variable
    public static final String TAG = "Mod_Menu"; //Tag for logcat

    int TEXT_COLOR = Color.parseColor("#D7D5E2");
    int TEXT_COLOR_2 = Color.parseColor("#F2F1F7");
    int TEXT_MUTED = Color.parseColor("#8A8799");
    int MENU_BG_COLOR = Color.parseColor("#F014141C");
    int MENU_FEATURE_BG_COLOR = Color.parseColor("#00000000");
    int MENU_WIDTH = 392;
    int MENU_HEIGHT = 235;
    int POS_X = 8;
    int POS_Y = 100;

    int MENU_CORNER = 10;
    int ICON_SIZE = 45;
    float ICON_ALPHA = 1f;
    int OPEN_BTN_SIZE = 68;
    int OPEN_BTN_COLOR = Color.parseColor("#CC0A0A0F");
    int OPEN_BTN_BORDER = Color.parseColor("#557B6DFF");
    int OPEN_BTN_TEXT = Color.parseColor("#FFECEAF5");
    int ACCENT = Color.parseColor("#7B6DFF");
    int ACCENT_2 = Color.parseColor("#59D6C4");
    int ACCENT_DIM = Color.parseColor("#337B6DFF");
    int ROW_BG = Color.parseColor("#1C1D29");
    int ROW_BG_PRESSED = Color.parseColor("#282A3A");
    int ROW_BORDER = Color.parseColor("#313346");
    int PANEL_BORDER = Color.parseColor("#3A3D52");
    String MENU_TITLE = "OBSIDIAN";
    String MENU_SUBTITLE = "premium • <b>mod menu</b>";
    int BtnON = Color.parseColor("#7B6DFF");
    int BtnOFF = Color.parseColor("#1C1D29");
    int CheckBoxColor = Color.parseColor("#59D6C4");
    int RadioColor = Color.parseColor("#7B6DFF");
    //********************************************************************//

    RelativeLayout mCollapsed, mRootContainer;
    LinearLayout mExpanded, mods, mCollapse;
    LinearLayout sideNav, contentColumn;
    LinearLayout[] categoryViews = new LinearLayout[6];
    private TextView glShaderValue;
    private final Handler shaderRefreshHandler = new Handler();
    private boolean shaderRefreshStarted = false;
    private final Runnable shaderRefreshRunnable = new Runnable() {
        public void run() {
            if (activeCategory == 2) refreshGlShaderView();
            shaderRefreshHandler.postDelayed(this, 1500);
        }
    };
    TextView[] navButtons = new TextView[6];
    String[] allFeatures;
    final String[] CATEGORIES = {"COMBAT", "VISUALS", "CHAMS", "WEAPONS", "MOVE", "PLAYER"};
    final int[][] CATEGORY_INDEXES = {
            {11, 21, 23, 24, 27, 30, 31, 32, 33, 34, 48, 49, 8},
            {10, 22, 28, 29, 35, 36, 37, 38, 39, 40, 41, 44, 45, 46, 47, 50, 51, 52, 53, 54, 55, 56, 57, 58, 64, 65},
            {42, 59, 60, 61, 62, 63, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90},
            {1, 2, 3, 4, 12, 13, 9},
            {7, 25, 6, 15, 17, 16, 5, 20, 26},
            {0, 14, 18, 19, 43}
    };
    int activeCategory = 0;
    LinearLayout.LayoutParams scrlLLExpanded, scrlLL;
    WindowManager mWindowManager;
    WindowManager.LayoutParams vmParams;
    FrameLayout rootFrame;
    SnowView mExpandedContainer; //Menu container that draws the falling snow in the background
    TextView openButton; //Button that opens the mod zc42
    TextView zc61; //Title of the zc42
    View scrollIndicator; //Thin scroll bar of the zc48 zc22
    ObjectAnimator pulseAnimator; //Soft breathing animation of the OPEN zc19
    ScrollView scrollView;
    boolean stopChecking, overlayRequired;
    boolean animating; //True while an open/close animation is running
    boolean menuOpen; //True while the expanded zc42 is visible
    Context getContext;

    //initialize methods from the native library
    native void Init(Context zc01, TextView zc61, TextView subTitle);

    native String Icon();

    native String IconWebViewData();

    native String[] GetFeatureList();


    native boolean IsGameLibLoaded();

    native void InitServer();

    native String Diag();

    native String[] SettingsList();

    native boolean IsConnected();

    native void Stop();

    public void connectServer() {
        if (android.os.Looper.myLooper() == android.os.Looper.getMainLooper()) {
            new Thread(new Runnable() {
                public void run() {
                    try {
                        InitServer();
                    } catch (Throwable ignored) {
                    }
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
            return "log err:" + t;
        }
    }

    private java.util.List<String> getGlShaderItems() {
        java.util.List<String> items = new java.util.ArrayList<>();
        items.add("Auto");
        try {
            String raw = null;
            try {
                raw = top.niunaijun.blackbox.core.NativeCore.getGlShaders();
            } catch (Throwable t) {
                Log.e(TAG, "getGlShaderItems native err", t);
            }
            if (raw == null || raw.isEmpty()) {
                raw = readGlShaderFile();
            }
            if (raw != null && !raw.isEmpty()) {
                for (String line : raw.split("\n")) {
                    String n = line.trim();
                    if (!n.isEmpty()) items.add(n);
                }
            }
        } catch (Throwable t) {
            Log.e(TAG, "getGlShaderItems err", t);
        }
        return items;
    }

    private String readGlShaderFile() {
        try {
            java.io.File[] candidates = new java.io.File[] {
                new java.io.File(getContext.getCacheDir(), "gl_shaders.txt"),
                new java.io.File("/data/data/com.onebitmonochrome.blacksbbox/cache/gl_shaders.txt"),
                new java.io.File("/storage/emulated/0/Android/data/com.onebitmonochrome.blacksbbox/cache/gl_shaders.txt"),
                new java.io.File("/storage/emulated/0/Download/injectarm_gl_shaders.txt")
            };
            for (java.io.File c : candidates) {
                if (c == null || !c.exists()) continue;
                java.io.BufferedReader br = new java.io.BufferedReader(new java.io.FileReader(c));
                StringBuilder sb = new StringBuilder();
                String line;
                while ((line = br.readLine()) != null) {
                    String n = line.trim();
                    if (!n.isEmpty()) sb.append(n).append("\n");
                }
                br.close();
                if (sb.length() > 0) return sb.toString();
            }
        } catch (Throwable ignored) {
        }
        return "";
    }

    private int glShaderIndex(java.util.List<String> items) {
        int selected = Preferences.loadPrefInt("GL shader", 70);
        if (selected < 0 || selected >= items.size()) return 0;
        return selected;
    }

    private void refreshGlShaderView() {
        if (glShaderValue == null) return;
        java.util.List<String> items = getGlShaderItems();
        int selected = glShaderIndex(items);
        glShaderValue.setText(items.get(selected) + " (" + (items.size() - 1) + ")");
    }

    private void ShaderSelector(LinearLayout zc20) {
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(9), dp(9), dp(9));
        zc10.setBackground(cardBackground());
        zc10.addView(accentStripe());

        TextView label = new TextView(getContext);
        label.setText("GL shader");
        label.setTextColor(TEXT_COLOR_2);
        label.setTextSize(13.5f);
        label.setSingleLine(true);
        zc10.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        glShaderValue = new TextView(getContext);
        glShaderValue.setTextColor(Color.parseColor("#00D9FF"));
        glShaderValue.setTextSize(12.5f);
        glShaderValue.setSingleLine(true);
        glShaderValue.setEllipsize(TextUtils.TruncateAt.END);
        zc10.addView(glShaderValue, new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        zc20.addView(zc10, rowParams());
        refreshGlShaderView();

        zc10.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                final java.util.List<String> items = getGlShaderItems();
                final String[] options = items.toArray(new String[0]);
                AlertDialog.Builder builder = new AlertDialog.Builder(getContext);
                builder.setTitle("GL shader (" + (items.size() - 1) + ")");
                builder.setSingleChoiceItems(options, glShaderIndex(items), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int which) {
                        Preferences.changeFeatureInt("GL shader", 70, which);
                        refreshGlShaderView();
                        dialog.dismiss();
                    }
                });
                builder.setNeutralButton("Refresh", null);
                builder.setNegativeButton("Cancel", null);
                AlertDialog dialog = builder.create();
                dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                dialog.show();
                dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(new View.OnClickListener() {
                    public void onClick(View v) {
                        dialog.dismiss();
                        refreshGlShaderView();
                    }
                });
            }
        });
    }

    private void showGlShadersDialog() {
        try {
            String shaders = top.niunaijun.blackbox.core.NativeCore.getGlShaders();
            if (shaders == null || shaders.isEmpty()) {
                shaders = "(no shaders captured — enable GL dump shaders and open a game)";
            }
            TextView tv = new TextView(getContext);
            tv.setText(shaders);
            tv.setTextColor(TEXT_COLOR_2);
            tv.setTextSize(11f);
            tv.setPadding(dp(12), dp(12), dp(12), dp(12));
            tv.setTypeface(Typeface.MONOSPACE);
            android.widget.ScrollView sv = new android.widget.ScrollView(getContext);
            sv.addView(tv);
            AlertDialog dialog = new AlertDialog.Builder(getContext)
                    .setTitle("GL shader uniforms")
                    .setView(sv)
                    .setPositiveButton("Refresh", null)
                    .setNegativeButton("Close", null)
                    .create();
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
            dialog.show();
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    try {
                        tv.setText(top.niunaijun.blackbox.core.NativeCore.getGlShaders());
                    } catch (Throwable ignored) {
                    }
                }
            });
        } catch (Throwable t) {
            android.widget.Toast.makeText(getContext, "shader dump err: " + t, android.widget.Toast.LENGTH_SHORT).show();
        }
    }

    //Here we write the code for our Menu
    // Reference: https://www.androidhive.info/2016/11/android-floating-widget-like-facebook-chat-head/
    public Menu(Context zc01) {
getContext = zc01;
Preferences.zc01 = zc01;
        Preferences.context = zc01;
        rootFrame = new FrameLayout(zc01); // Global markup
        rootFrame.setOnTouchListener(onTouchListener());
        mRootContainer = new RelativeLayout(zc01); // Markup on which two markups of the icon and the zc42 itself will be placed
        mCollapsed = new RelativeLayout(zc01); // Markup of the icon (when the zc42 is minimized)
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setAlpha(ICON_ALPHA);

        //********** The zc56 of the mod zc42 **********
        mExpandedContainer = new SnowView(zc01); //Draws the falling snow and holds the zc42 content
        mExpandedContainer.setVisibility(View.GONE);
        mExpandedContainer.setLayoutParams(new RelativeLayout.LayoutParams(dp(MENU_WIDTH), WRAP_CONTENT));

        mExpanded = new LinearLayout(zc01); // Menu markup (when the zc42 is expanded)
        mExpanded.setVisibility(View.VISIBLE);
        mExpanded.setBackground(roundedScrim());
        mExpanded.setOrientation(LinearLayout.VERTICAL);
        mExpanded.setLayoutParams(new FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));

        //********** The OPEN zc19 to open mod zc42 **********
        openButton = new TextView(zc01);
        openButton.setGravity(Gravity.CENTER);
        openButton.setTypeface(Typeface.DEFAULT_BOLD);
        openButton.setIncludeFontPadding(false);
        openButton.setLineSpacing(0f, 0.9f);
        openButton.setLetterSpacing(0.1f);
        SpannableString openText = new SpannableString("◈\nMENU");
        openText.setSpan(new ForegroundColorSpan(ACCENT), 0, 1, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new RelativeSizeSpan(1.6f), 0, 1, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new ForegroundColorSpan(OPEN_BTN_TEXT), 2, 6, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new RelativeSizeSpan(0.85f), 2, 6, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new StyleSpan(Typeface.BOLD), 2, 6, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openButton.setText(openText);
        GradientDrawable openOuter = new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{ACCENT, ACCENT_2, Color.parseColor("#408B5CF6")});
        openOuter.setCornerRadius(dp(22));
        openOuter.setStroke(dp(1), OPEN_BTN_BORDER);
        GradientDrawable openInner = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor("#E612121A"), Color.parseColor("#F008080C")});
        openInner.setCornerRadius(dp(21));
        LayerDrawable gdOpenBtn = new LayerDrawable(new Drawable[]{openOuter, openInner});
        gdOpenBtn.setLayerInset(1, dp(1), dp(1), dp(1), dp(1));
        openButton.setBackground(gdOpenBtn);
        RelativeLayout.LayoutParams rlOpenBtn = new RelativeLayout.LayoutParams(dp(OPEN_BTN_SIZE), dp(OPEN_BTN_SIZE));
        rlOpenBtn.addRule(ALIGN_PARENT_LEFT);
        openButton.setLayoutParams(rlOpenBtn);
        openButton.setOnTouchListener(onTouchListener());

        //The webview icon is not used anymore, the OPEN zc19 replaced it

        //********** Title **********
        //Custom header: badge with a snowflake, name, version chip and an accent line
        LinearLayout titleText = new LinearLayout(zc01);
        titleText.setOrientation(LinearLayout.VERTICAL);
        titleText.setPadding(dp(12), dp(12), dp(12), dp(2));
        GradientDrawable headerBg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor("#1A12121A"), Color.parseColor("#000A0A0F")});
        headerBg.setCornerRadii(new float[]{
                0f, 0f,
                dp(MENU_CORNER), dp(MENU_CORNER),
                0f, 0f, 0f, 0f
        });
        titleText.setBackground(headerBg);

        LinearLayout titleRow = new LinearLayout(zc01);
        titleRow.setOrientation(LinearLayout.HORIZONTAL);
        titleRow.setGravity(Gravity.CENTER_VERTICAL);

        TextView logo = new TextView(zc01);
        logo.setText("◆");
        logo.setTextColor(Color.parseColor("#FF0A0A0F"));
        logo.setTextSize(17f);
        logo.setGravity(Gravity.CENTER);
        GradientDrawable badge = new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{ACCENT, ACCENT_2});
        badge.setCornerRadius(dp(10));
        logo.setBackground(badge);
        LinearLayout.LayoutParams badgeParams = new LinearLayout.LayoutParams(dp(30), dp(30));
        badgeParams.rightMargin = dp(9);
        logo.setLayoutParams(badgeParams);
        titleRow.addView(logo);

        zc61 = new TextView(zc01);
        zc61.setTextColor(Color.WHITE);
        zc61.setTextSize(15.5f);
        zc61.setTypeface(null, Typeface.BOLD);
        zc61.setLetterSpacing(0.08f);
        zc61.setGravity(Gravity.CENTER_VERTICAL);
        titleRow.addView(zc61, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        TextView chip = new TextView(zc01);
        chip.setText("v4.0");
        chip.setTextColor(ACCENT);
        chip.setTextSize(9.5f);
        chip.setGravity(Gravity.CENTER);
        chip.setLetterSpacing(0.06f);
        chip.setPadding(dp(8), dp(4), dp(8), dp(4));
        chip.setBackground(rounded(ACCENT_DIM, 9, ACCENT_DIM, 0));
        titleRow.addView(chip);

        //Compact close control in the header instead of a bottom bar
        TextView closeBtn = new TextView(zc01);
        closeBtn.setText("✕");
        closeBtn.setTextColor(ACCENT);
        closeBtn.setTextSize(12f);
        closeBtn.setTypeface(Typeface.DEFAULT_BOLD);
        closeBtn.setGravity(Gravity.CENTER);
        GradientDrawable closeBg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor("#6612121A"), Color.parseColor("#990A0A0F")});
        closeBg.setCornerRadius(dp(13));
        closeBg.setStroke(dp(1), ACCENT_DIM);
        closeBtn.setBackground(closeBg);
        LinearLayout.LayoutParams closeParams = new LinearLayout.LayoutParams(dp(26), dp(26));
        closeParams.leftMargin = dp(8);
        closeBtn.setLayoutParams(closeParams);
        closeBtn.setOnClickListener(new View.OnClickListener() {
            public void onClick(View zc11) {
closeMenu();
            }
        });
        titleRow.addView(closeBtn);

        titleText.addView(titleRow);

        //Accent line under the zc61
        View accentLine = new View(zc01);
        LinearLayout.LayoutParams lineParams = new LinearLayout.LayoutParams(MATCH_PARENT, dp(2));
        lineParams.topMargin = dp(10);
        accentLine.setLayoutParams(lineParams);
        GradientDrawable lineBg = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{ACCENT, ACCENT_2, Color.TRANSPARENT});
        lineBg.setCornerRadius(dp(1));
        accentLine.setBackground(lineBg);
        titleText.addView(accentLine);

        //********** Sub zc61 **********
        TextView subTitle = new TextView(zc01);
        subTitle.setEllipsize(TextUtils.TruncateAt.MARQUEE);
        subTitle.setMarqueeRepeatLimit(-1);
        subTitle.setSingleLine(true);
        subTitle.setSelected(true);
        subTitle.setTextColor(TEXT_MUTED);
        subTitle.setTextSize(9.5f);
        subTitle.setGravity(Gravity.LEFT);
        subTitle.setPadding(dp(14), dp(5), dp(14), dp(2));

        //********** Mod zc42 zc48 zc22 **********
        scrollView = new ScrollView(zc01);
        //Auto zc70. To set zc70 manually, change the zc77 and zc78 example 500, 500
        scrlLL = new LinearLayout.LayoutParams(MATCH_PARENT, dp(MENU_HEIGHT));
        scrlLLExpanded = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        scrollView.setLayoutParams(Preferences.isExpanded ? scrlLLExpanded : scrlLL);
        scrollView.setBackgroundColor(MENU_FEATURE_BG_COLOR);
        scrollView.setPadding(0, 0, 0, dp(8));
        scrollView.setClipToPadding(true);
        mods = new LinearLayout(zc01);
        mods.setOrientation(LinearLayout.VERTICAL);

        LinearLayout menuBody = new LinearLayout(zc01);
        menuBody.setOrientation(LinearLayout.HORIZONTAL);
        menuBody.setMinimumHeight(dp(MENU_HEIGHT + 84));
        menuBody.setLayoutParams(new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));

        sideNav = new LinearLayout(zc01);
        sideNav.setOrientation(LinearLayout.VERTICAL);
        sideNav.setPadding(dp(6), dp(8), dp(6), dp(8));
        sideNav.setBackgroundColor(Color.parseColor("#0A0A10"));

        for (int i = 0; i < CATEGORIES.length; i++) {
            final int categoryIndex = i;
            TextView zc19 = new TextView(zc01);
            zc19.setText(CATEGORIES[i]);
            zc19.setTextSize(10f);
            zc19.setGravity(Gravity.CENTER);
            zc19.setPadding(dp(2), dp(11), dp(2), dp(11));
            zc19.setAllCaps(true);
            zc19.setTypeface(Typeface.DEFAULT_BOLD);
            zc19.setOnClickListener(new View.OnClickListener() {
                public void onClick(View zc11) {
selectCategory(categoryIndex);
                }
            });
            LinearLayout.LayoutParams buttonParams = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
            buttonParams.bottomMargin = dp(6);
            navButtons[i] = zc19;
            sideNav.addView(zc19, buttonParams);
        }

        View navDivider = new View(zc01);
        navDivider.setBackgroundColor(Color.parseColor("#2A2A3D"));

        contentColumn = new LinearLayout(zc01);
        contentColumn.setOrientation(LinearLayout.VERTICAL);

        //********** Adding zc11 components **********
        //The zc19 is added last, so it is drawn on top of the zc42 while it morphs into it
        mRootContainer.addView(mExpandedContainer);
        mRootContainer.addView(mCollapsed);
        mExpandedContainer.addView(mExpanded);
        mCollapsed.addView(openButton);
        setupScrollIndicator();

        scrollView.addView(mods);
        contentColumn.addView(titleText, new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        contentColumn.addView(subTitle, new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        contentColumn.addView(scrollView);

        menuBody.addView(sideNav, new LinearLayout.LayoutParams(dp(84), MATCH_PARENT));
        menuBody.addView(navDivider, new LinearLayout.LayoutParams(dp(1), MATCH_PARENT));
        menuBody.addView(contentColumn, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        mExpanded.addView(menuBody);
        updateNavButtons();

        Init(zc01, zc61, subTitle);

        //Our own zc61, the native code sets the default LGL one
        zc61.setText(MENU_TITLE);
        zc61.setTextColor(Color.WHITE);
        subTitle.setText(Html.fromHtml(MENU_SUBTITLE));
        final Handler diagHandler = new Handler();
        diagHandler.postDelayed(new Runnable() {
            public void run() {
                try {
                    subTitle.setText(Html.fromHtml(MENU_SUBTITLE + "<br><small>" + Diag() + "</small>"));
                } catch (Throwable ignored) {
                }
                diagHandler.postDelayed(this, 2000);
            }
        }, 2000);
        subTitle.setTextColor(TEXT_MUTED);

        //Soft breathing effect of the OPEN zc19
        startPulse();
    }

    public void ShowMenu() {
rootFrame.addView(mRootContainer);

        final Handler handler = new Handler();
        handler.postDelayed(new Runnable() {
            boolean viewLoaded = false;

            @Override
            public void run() {
//If the save preferences is enabled, it will check if game lib is loaded before starting zc42
                //Comment the if-else code zc68 except startService if you want to run the app and test preferences
                if (Preferences.loadPref && !IsGameLibLoaded() && !stopChecking) {
                    if (!viewLoaded) {
                        mods = new LinearLayout(getContext);
                        mods.setOrientation(LinearLayout.VERTICAL);
                        Category(mods, "Save preferences was been enabled. Waiting for game lib to be loaded...**Force load menu may not apply mods instantly. You would need to reactivate them again");
                        Button(mods, -100, "Force load menu");
                        Button(mods, -200, "Logs");
                        Button(mods, -300, "GL shaders");
                        Button(mods, -301, "Refresh shaders");
                        showFeatureView(mods);
                        viewLoaded = true;
                        if (!shaderRefreshStarted) {
                            shaderRefreshStarted = true;
                            shaderRefreshHandler.post(shaderRefreshRunnable);
                        }
                    }
                    handler.postDelayed(this, 600);
                } else {
                    allFeatures = GetFeatureList();
                    buildCategoryViews();
                    selectCategory(activeCategory);
                }
            }
        }, 500);
    }

    @SuppressLint("WrongConstant")
    public void SetWindowManagerWindowService() {
//Variable to check later if the phone supports Draw over other apps permission
        int iparams = Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.O ? 2038 : 2002;
        vmParams = new WindowManager.LayoutParams(
                WRAP_CONTENT,
                WRAP_CONTENT,
                iparams,
                8 | FLAG_TRANSLUCENT_STATUS,
                -3);
        //zc51 = new WindowManager.LayoutParams(WindowManager.LayoutParams.LAST_APPLICATION_WINDOW, 8, -3);
        vmParams.gravity = 51;
        vmParams.x = POS_X;
        vmParams.y = POS_Y;

        mWindowManager = (WindowManager) getContext.getSystemService(getContext.WINDOW_SERVICE);
        mWindowManager.addView(rootFrame, vmParams);

        overlayRequired = true;
    }

    @SuppressLint("WrongConstant")
    public void SetWindowManagerActivity() {
vmParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                POS_X,//initialX
                POS_Y,//initialy
                WindowManager.LayoutParams.TYPE_APPLICATION,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE |
                        WindowManager.LayoutParams.FLAG_LAYOUT_IN_OVERSCAN |
                        WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN |
                        WindowManager.LayoutParams.FLAG_SPLIT_TOUCH,
                PixelFormat.TRANSPARENT
        );
        vmParams.gravity = 51;
        vmParams.x = POS_X;
        vmParams.y = POS_Y;

        mWindowManager = ((Activity) getContext).getWindowManager();
        mWindowManager.addView(rootFrame, vmParams);
    }

    private View.OnTouchListener onTouchListener() {
return new View.OnTouchListener() {
            final View collapsedView = mCollapsed;
            final View expandedView = mExpanded;
            private float initialTouchX, initialTouchY;
            private int initialX, initialY;

            public boolean onTouch(View zc11, MotionEvent motionEvent) {
switch (motionEvent.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        initialX = vmParams.x;
                        initialY = vmParams.y;
                        initialTouchX = motionEvent.getRawX();
                        initialTouchY = motionEvent.getRawY();
                        return true;
                    case MotionEvent.ACTION_UP:
                        int rawX = (int) (motionEvent.getRawX() - initialTouchX);
                        int rawY = (int) (motionEvent.getRawY() - initialTouchY);
                        if (!animating) {
                            mExpanded.setAlpha(1f);
                            mCollapsed.setAlpha(ICON_ALPHA);
                        }
                        //The check for Xdiff <10 && YDiff< 10 because sometime elements moves a little while clicking.
                        //So that is click event.
                        if (Math.abs(rawX) < 10 && Math.abs(rawY) < 10 && isViewCollapsed()) {
                            //When user clicks on the OPEN zc19 of the collapsed layout,
                            //the zc42 opens with an animation.
                            openMenu();
                        }
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        mExpanded.setAlpha(0.5f);
                        mCollapsed.setAlpha(0.5f);
                        //Calculate the X and Y coordinates of the zc11.
                        vmParams.x = initialX + ((int) (motionEvent.getRawX() - initialTouchX));
                        vmParams.y = initialY + ((int) (motionEvent.getRawY() - initialTouchY));
                        //Update the layout with new X & Y coordinate
                        mWindowManager.updateViewLayout(rootFrame, vmParams);
                        return true;
                    default:
                        return false;
                }
            }
        };
    }

    //********** Opening animation of the mod zc42 **********
    private void openMenu() {
if (animating) return;
        animating = true;
        menuOpen = true;
        stopPulse();
        animateRows(mods);

        //The zc42 is measured, but stays invisible until the zc19 is gone
        openButton.setAlpha(1f);
        openButton.setTextColor(OPEN_BTN_TEXT);
        mExpandedContainer.setVisibility(View.VISIBLE);
        mExpandedContainer.setAlpha(0f);
        mExpandedContainer.setScaleX(0.86f);
        mExpandedContainer.setScaleY(0.86f);
        mExpandedContainer.setTranslationY(dp(12));
        mExpandedContainer.setPivotX(0f);
        mExpandedContainer.setPivotY(0f);
        mExpanded.setAlpha(1f);

        //Step 1: the OPEN zc19 sinks into the zc42
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setAlpha(1f);
        mCollapsed.setScaleX(1f);
        mCollapsed.setScaleY(1f);
        mCollapsed.animate()
                .alpha(0f)
                .scaleX(0.45f)
                .scaleY(0.45f)
                .setDuration(180)
                .setInterpolator(new DecelerateInterpolator(1.4f))
                .withEndAction(new Runnable() {
                    @Override
                    public void run() {
mCollapsed.setVisibility(View.GONE);
                        mCollapsed.setAlpha(ICON_ALPHA);
                        mCollapsed.setScaleX(1f);
                        mCollapsed.setScaleY(1f);
                    }
                })
                .start();

        //Step 2: the zc42 pops up
        mExpandedContainer.animate()
                .alpha(1f)
                .scaleX(1f)
                .scaleY(1f)
                .translationY(0f)
                .setDuration(320)
                .setStartDelay(140)
                .setInterpolator(new OvershootInterpolator(1.1f))
                .withEndAction(new Runnable() {
                    @Override
                    public void run() {
animating = false;
                    }
                })
                .start();

        //Dive into the snow while the zc42 appears
        mExpandedContainer.postDelayed(new Runnable() {
            @Override
            public void run() {
animateSnow(1f, 1.45f, 1f, 520);
            }
        }, 140);
    }

    //********** Closing animation of the mod zc42 **********
    private void closeMenu() {
if (animating) return;
        animating = true;
        menuOpen = false;

        //The content disappears first
        mExpanded.animate()
                .alpha(0f)
                .setDuration(150)
                .start();

        final float menuW = mExpandedContainer.getWidth() > 0 ? mExpandedContainer.getWidth() : 1f;
        final float menuH = mExpandedContainer.getHeight() > 0 ? mExpandedContainer.getHeight() : 1f;
        final float btnW = dp(OPEN_BTN_SIZE);
        final float btnH = dp(OPEN_BTN_SIZE);

        //The zc19 stays invisible while the zc42 shrinks into it
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setScaleX(1f);
        mCollapsed.setScaleY(1f);
        mCollapsed.setPivotX(0f);
        mCollapsed.setPivotY(0f);
        mCollapsed.setAlpha(0f);

        //Step 1: the zc42 shrinks into the OPEN zc19
        mExpandedContainer.setPivotX(0f);
        mExpandedContainer.setPivotY(0f);
        mExpandedContainer.animate()
                .scaleX(btnW / menuW)
                .scaleY(btnH / menuH)
                .alpha(0f)
                .setDuration(320)
                .setStartDelay(120)
                .setInterpolator(new DecelerateInterpolator(1.2f))
                .withEndAction(new Runnable() {
                    @Override
                    public void run() {
mExpandedContainer.setVisibility(View.GONE);
                        mExpandedContainer.setAlpha(1f);
                        mExpandedContainer.setScaleX(1f);
                        mExpandedContainer.setScaleY(1f);
                        mExpanded.setAlpha(1f);
                        resetRows(mods);

                        //Step 2: only now the OPEN zc19 appears
                        openButton.setTextColor(OPEN_BTN_TEXT);
                        mCollapsed.setAlpha(0f);
                        mCollapsed.animate()
                                .alpha(ICON_ALPHA)
                                .setDuration(180)
                                .withEndAction(new Runnable() {
                                    @Override
                                    public void run() {
animating = false;
                                        startPulse();
                                    }
                                })
                                .start();
                    }
                })
                .start();

        animateSnow(1f, 1.25f, 1f, 320);
    }

    //Snow falls faster and closer while the zc42 opens
    private void animateSnow(float from, float peak, float to, long duration) {
if (mExpandedContainer == null) return;

        ObjectAnimator zoom = ObjectAnimator.ofFloat(mExpandedContainer, "zoom", from, peak, to);
        zoom.setDuration(duration);
        zoom.setInterpolator(new DecelerateInterpolator());
        zoom.start();

        ObjectAnimator zc79 = ObjectAnimator.ofFloat(mExpandedContainer, "speedScale", 1f, 3.5f, 1f);
        zc79.setDuration(duration);
        zc79.setInterpolator(new DecelerateInterpolator());
        zc79.start();
    }

    //Soft breathing effect of the OPEN zc19
    private void startPulse() {
stopPulse();
        if (openButton == null) return;
        pulseAnimator = ObjectAnimator.ofFloat(openButton, "alpha", 0.6f, 1f);
        pulseAnimator.setDuration(1100);
        pulseAnimator.setRepeatMode(ObjectAnimator.REVERSE);
        pulseAnimator.setRepeatCount(ObjectAnimator.INFINITE);
        pulseAnimator.start();
    }

    private void stopPulse() {
if (pulseAnimator != null) {
            pulseAnimator.cancel();
            pulseAnimator = null;
        }
    }

    private void featureList(String[] listFT, LinearLayout linearLayout) {
//Currently looks messy right now. Let me know if you have improvements
        int zc02, subFeat = 0;
        LinearLayout llBak = linearLayout;
for (int i = 0; i < listFT.length; i++) {
            boolean zc36 = false;
            //Log.i("featureList", listFT[i]);
            String zc48 = listFT[i];
            if (zc48.contains("_TRUE")) {
                zc36 = true;
                zc48 = zc48.replaceFirst("_TRUE", "");
            } else if (zc48.contains("_True")) {
                zc36 = true;
                zc48 = zc48.replaceFirst("_True", "");
            }

            linearLayout = llBak;
            if (zc48.contains("CollapseAdd_")) {
                //if (collapse != null)
                linearLayout = mCollapse;
                zc48 = zc48.replaceFirst("CollapseAdd_", "");
            }
            String[] zc72 = zc48.split("_");

            //Assign zc48 number
            if (TextUtils.isDigitsOnly(zc72[0]) || zc72[0].matches("-[0-9]*")) {
                zc02 = Integer.parseInt(zc72[0]);
                zc48 = zc48.replaceFirst(zc72[0] + "_", "");
                subFeat++;
            } else {
                //Subtract zc48 number. We don't want to zc13 ButtonLink, Category, RichTextView and RichWebView
                zc02 = i - subFeat;
            }
            String[] strSplit = zc48.split("_");
            switch (strSplit[0]) {
                case "Toggle":
                    Switch(linearLayout, zc02, strSplit[1], zc36);
                    break;
                case "SeekBar":
                    SeekBar(linearLayout, zc02, strSplit[1], Integer.parseInt(strSplit[2]), Integer.parseInt(strSplit[3]));
                    break;
                case "Button":
                    Button(linearLayout, zc02, strSplit[1]);
                    break;
                case "ButtonOnOff":
                    ButtonOnOff(linearLayout, zc02, strSplit[1], zc36);
                    break;
                case "Spinner":
                    TextView(linearLayout, strSplit[1]);
                    Spinner(linearLayout, zc02, strSplit[1], strSplit[2]);
                    break;
                case "ColorPicker":
                    ColorPicker(linearLayout, zc02, strSplit[1]);
                    break;
                case "InputText":
                    InputText(linearLayout, zc02, strSplit[1]);
                    break;
                case "InputValue":
                    if (strSplit.length == 3)
                        InputNum(linearLayout, zc02, strSplit[2], Integer.parseInt(strSplit[1]));
                    if (strSplit.length == 2)
                        InputNum(linearLayout, zc02, strSplit[1], 0);
						break;
                case "InputLValue":
                    if (strSplit.length == 3)
                        InputLNum(linearLayout, zc02, strSplit[2], Long.parseLong(strSplit[1]));
                    if (strSplit.length == 2)
                        InputLNum(linearLayout, zc02, strSplit[1], 0);
                    break;
                case "CheckBox":
                    CheckBox(linearLayout, zc02, strSplit[1], zc36);
                    break;
                case "RadioButton":
                    RadioButton(linearLayout, zc02, strSplit[1], strSplit[2]);
                    break;
                case "Collapse":
                    Collapse(linearLayout, strSplit[1], zc36);
                    subFeat++;
                    break;
                case "ButtonLink":
                    subFeat++;
                    ButtonLink(linearLayout, strSplit[1], strSplit[2]);
                    break;
                case "Category":
                    subFeat++;
                    Category(linearLayout, strSplit[1]);
                    break;
                case "RichTextView":
                    subFeat++;
                    TextView(linearLayout, strSplit[1]);
                    break;
                case "RichWebView":
                    subFeat++;
                    WebTextView(linearLayout, strSplit[1]);
                    break;
            }
        }
    }

    private void Switch(LinearLayout zc20, final int zc02, final String zc03, boolean swiOn) {
//Custom zc10: name on the left, ice switch on the right
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(9), dp(9), dp(9));
        zc10.setBackground(cardBackground());

        TextView zc18 = new TextView(getContext);
        zc18.setText(zc03);
        zc18.setTextColor(TEXT_COLOR_2);
        zc18.setTextSize(13.5f);
        zc18.setSingleLine(true);
        zc18.setEllipsize(TextUtils.TruncateAt.END);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final IceSwitch switchR = new IceSwitch(getContext);
        switchR.setAccentColor(ACCENT);
        boolean initial = Preferences.loadPrefBool(zc03, zc02, swiOn);
        switchR.setChecked(initial, false);
        Preferences.changeFeatureBool(zc03, zc02, initial);
        switchR.setOnCheckedChangeListener(new IceSwitch.OnCheckedChangeListener() {
            public void onCheckedChanged(IceSwitch zc11, boolean zc33) {
Preferences.changeFeatureBool(zc03, zc02, zc33);
                switch (zc02) {
                    case -1: //Save perferences
                        Preferences.with(getContext).writeBoolean(-1, zc33);
                        if (zc33 == false)
                            Preferences.with(getContext).clear(); //Clear perferences if switched off
                        break;
                    case -3:
                        Preferences.isExpanded = zc33;
                        scrollView.setLayoutParams(zc33 ? scrlLLExpanded : scrlLL);
                        break;
                }
            }
        });
        zc10.addView(switchR, new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));

        zc20.addView(zc10, rowParams());
    }

    private void SeekBar(LinearLayout zc20, final int zc02, final String zc03, final int min, int max) {
int loadedProg = Preferences.loadPrefInt(zc03, zc02);
        int defaultProg = min;
        if (zc02 == 77 || zc02 == 85 || zc02 == 89 || zc02 == 90) defaultProg = 100;
        else if (zc02 == 87) defaultProg = 8;
        int startProg = (loadedProg == 0) ? defaultProg : Math.max(min, Math.min(max, loadedProg));
        Preferences.changeFeatureInt(zc03, zc02, startProg);
        LinearLayout linearLayout = new LinearLayout(getContext);
        linearLayout.setPadding(dp(12), dp(9), dp(12), dp(9));
        linearLayout.setOrientation(LinearLayout.VERTICAL);
        linearLayout.setGravity(Gravity.CENTER_VERTICAL);
        linearLayout.setBackground(cardBackground());

        final TextView zc21 = new TextView(getContext);
        zc21.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + startProg + "</font>"));
        zc21.setTextColor(TEXT_COLOR_2);
        zc21.setTextSize(13f);

        SeekBar seekBar = new SeekBar(getContext);
        seekBar.setPadding(0, dp(6), 0, dp(4));
        seekBar.setMax(max);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
            seekBar.setMin(min); //setMin for Oreo and above
        seekBar.setProgress(startProg);
        styleSeekBar(seekBar);
        seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onStartTrackingTouch(SeekBar seekBar) {
}

            public void onStopTrackingTouch(SeekBar seekBar) {
}

            public void onProgressChanged(SeekBar seekBar, int i, boolean z) {
//if progress is greater than minimum, don't go below. Else, set progress
                seekBar.setProgress(i < min ? min : i);
                Preferences.changeFeatureInt(zc03, zc02, i < min ? min : i);
                zc21.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + (i < min ? min : i) + "</font>"));
            }
        });
        linearLayout.addView(zc21);
        linearLayout.addView(seekBar);

        zc20.addView(linearLayout, rowParams());
    }

    private void ColorPicker(LinearLayout zc20, final int zc02, final String zc03) {
        int stored = Preferences.with(getContext).readInt(zc02);
        int defColor = (zc02 == 76 || zc02 == 81) ? 0xFF0000 : (zc02 == 86 ? 0x000000 : 0x00FFFF);
        final int initial = (stored != 0) ? (stored & 0xFFFFFF) : defColor;
        if (stored != 0) {
            Preferences.changeFeatureInt(zc03, zc02, stored);
        }

        LinearLayout row = new LinearLayout(getContext);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(12), dp(9), dp(12), dp(9));
        row.setBackground(cardBackground());

        TextView label = new TextView(getContext);
        label.setText(zc03);
        label.setTextColor(TEXT_COLOR_2);
        label.setTextSize(13.5f);
        label.setSingleLine(true);
        label.setEllipsize(TextUtils.TruncateAt.END);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final TextView hexLabel = new TextView(getContext);
        hexLabel.setText(String.format("#%02X%02X%02X", (initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF));
        hexLabel.setTextColor(TEXT_MUTED);
        hexLabel.setTextSize(10f);
        hexLabel.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        LinearLayout.LayoutParams hexParams = new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT);
        hexParams.rightMargin = dp(8);
        row.addView(hexLabel, hexParams);

        final View swatch = new View(getContext);
        swatch.setBackground(colorSwatch(initial));
        row.addView(swatch, new LinearLayout.LayoutParams(dp(30), dp(30)));

        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                showColorDialog(zc02, zc03, swatch, hexLabel);
            }
        });

        zc20.addView(row, rowParams());
    }

    private GradientDrawable colorSwatch(int rgb) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(0xFF000000 | (rgb & 0xFFFFFF));
        drawable.setCornerRadius(dp(6));
        drawable.setStroke(dp(1), ACCENT);
        return drawable;
    }

    private void applyColorPreview(TextView preview, TextView hex, int[] rgb) {
        if (rgb == null) return;
        int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
        if (preview != null) {
            GradientDrawable drawable = new GradientDrawable();
            drawable.setColor(0xFF000000 | packed);
            drawable.setCornerRadius(dp(10));
            drawable.setStroke(dp(1), Color.parseColor("#3A3D52"));
            preview.setBackground(drawable);
        }
        if (hex != null) {
            hex.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
        }
    }

    private void showColorDialog(final int featureId, final String featureName, final View swatch, final TextView hexLabel) {
        int stored = Preferences.with(getContext).readInt(featureId);
        int defColor = (featureId == 76 || featureId == 81) ? 0xFF0000 : (featureId == 86 ? 0x000000 : 0x00FFFF);
        int initial = (stored != 0) ? (stored & 0xFFFFFF) : defColor;
        final int[] rgb = {(initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF};
        final float[] hsv = new float[3];
        Color.colorToHSV(Color.rgb(rgb[0], rgb[1], rgb[2]), hsv);

        LinearLayout content = new LinearLayout(getContext);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setPadding(dp(16), dp(16), dp(16), dp(16));

        final TextView preview = new TextView(getContext);
        preview.setGravity(Gravity.CENTER);
        preview.setTextColor(Color.WHITE);
        preview.setTextSize(13f);
        preview.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        content.addView(preview, new LinearLayout.LayoutParams(MATCH_PARENT, dp(56)));

        final SvPickerView svView = new SvPickerView(getContext, dp(170));
        LinearLayout.LayoutParams svParams = new LinearLayout.LayoutParams(MATCH_PARENT, dp(170));
        svParams.topMargin = dp(12);
        content.addView(svView, svParams);

        final HuePickerView hueView = new HuePickerView(getContext, dp(22));
        LinearLayout.LayoutParams hueParams = new LinearLayout.LayoutParams(MATCH_PARENT, dp(22));
        hueParams.topMargin = dp(10);
        content.addView(hueView, hueParams);

        final TextView hex = new TextView(getContext);
        hex.setTextColor(ACCENT_2);
        hex.setTextSize(12f);
        hex.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hex.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams hexTextParams = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        hexTextParams.topMargin = dp(8);
        content.addView(hex, hexTextParams);

        final TextView[] values = new TextView[3];
        LinearLayout presets = new LinearLayout(getContext);
        presets.setOrientation(LinearLayout.HORIZONTAL);
        presets.setGravity(Gravity.CENTER);
        presets.setPadding(0, dp(10), 0, dp(2));
        int[] palette = {0xFF4B6FFF, 0xFF00D9FF, 0xFF59D6C4, 0xFFFFD84B, 0xFFFF6B6B, 0xFFFF4BA6, 0xFFA77BFF};
        for (int p : palette) {
            final int preset = p;
            View chip = new View(getContext);
            chip.setBackground(colorSwatch(preset & 0xFFFFFF));
            chip.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    rgb[0] = (preset >> 16) & 0xFF;
                    rgb[1] = (preset >> 8) & 0xFF;
                    rgb[2] = preset & 0xFF;
                    Color.colorToHSV(Color.rgb(rgb[0], rgb[1], rgb[2]), hsv);
                    svView.setHsv(hsv[0]);
                    svView.setSatVal(hsv[1], hsv[2]);
                    hueView.setHue(hsv[0]);
                    for (int i = 0; i < 3; i++) values[i].setText(String.valueOf(rgb[i]));
                    applyColorPreview(preview, hex, rgb);
                }
            });
            LinearLayout.LayoutParams chipParams = new LinearLayout.LayoutParams(dp(26), dp(26));
            chipParams.rightMargin = dp(6);
            presets.addView(chip, chipParams);
        }
        content.addView(presets);

        String[] names = {"RED", "GREEN", "BLUE"};
        for (int i = 0; i < 3; i++) {
            LinearLayout line = new LinearLayout(getContext);
            line.setOrientation(LinearLayout.HORIZONTAL);
            line.setGravity(Gravity.CENTER_VERTICAL);
            line.setPadding(0, dp(8), 0, 0);

            TextView name = new TextView(getContext);
            name.setText(names[i]);
            name.setTextColor(TEXT_COLOR_2);
            name.setTextSize(12f);
            name.setTypeface(Typeface.DEFAULT_BOLD);
            line.addView(name, new LinearLayout.LayoutParams(dp(52), WRAP_CONTENT));

            SeekBar bar = new SeekBar(getContext);
            bar.setMax(255);
            bar.setProgress(rgb[i]);
            styleSeekBar(bar);
            final int channel = i;
            bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                public void onStartTrackingTouch(SeekBar seekBar) {
                }
                public void onStopTrackingTouch(SeekBar seekBar) {
                }
                public void onProgressChanged(SeekBar seekBar, int value, boolean fromUser) {
                    rgb[channel] = value;
                    values[channel].setText(String.valueOf(value));
                    Color.colorToHSV(Color.rgb(rgb[0], rgb[1], rgb[2]), hsv);
                    svView.setHsv(hsv[0]);
                    svView.setSatVal(hsv[1], hsv[2]);
                    hueView.setHue(hsv[0]);
                    applyColorPreview(preview, hex, rgb);
                }
            });
            line.addView(bar, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

            values[i] = new TextView(getContext);
            values[i].setText(String.valueOf(rgb[i]));
            values[i].setTextColor(TEXT_MUTED);
            values[i].setTextSize(11f);
            values[i].setGravity(Gravity.CENTER);
            line.addView(values[i], new LinearLayout.LayoutParams(dp(32), WRAP_CONTENT));
            content.addView(line);
        }

        svView.setOnColorChange(new SvPickerView.OnColorChange() {
            public void onChange(float sat, float val) {
                hsv[1] = sat;
                hsv[2] = val;
                int c = Color.HSVToColor(hsv);
                rgb[0] = Color.red(c);
                rgb[1] = Color.green(c);
                rgb[2] = Color.blue(c);
                for (int i = 0; i < 3; i++) values[i].setText(String.valueOf(rgb[i]));
                applyColorPreview(preview, hex, rgb);
            }
        });
        hueView.setOnHueChange(new HuePickerView.OnHueChange() {
            public void onChange(float newHue) {
                hsv[0] = newHue;
                svView.setHsv(newHue);
                int c = Color.HSVToColor(hsv);
                rgb[0] = Color.red(c);
                rgb[1] = Color.green(c);
                rgb[2] = Color.blue(c);
                for (int i = 0; i < 3; i++) values[i].setText(String.valueOf(rgb[i]));
                applyColorPreview(preview, hex, rgb);
            }
        });
        svView.setHsv(hsv[0]);
        svView.setSatVal(hsv[1], hsv[2]);
        hueView.setHue(hsv[0]);
        applyColorPreview(preview, hex, rgb);

        AlertDialog.Builder builder = new AlertDialog.Builder(getContext);
        builder.setTitle(featureName);
        builder.setView(content);
        builder.setPositiveButton("Apply", new DialogInterface.OnClickListener() {
            public void onClick(DialogInterface dialog, int which) {
                int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
                Preferences.changeFeatureInt(featureName, featureId, 0x01000000 | packed);
                if (swatch != null) {
                    swatch.setBackground(colorSwatch(packed));
                }
                if (hexLabel != null) {
                    hexLabel.setText(String.format("#%02X%02X%02X", rgb[0], rgb[1], rgb[2]));
                }
            }
        });
        builder.setNegativeButton("Cancel", null);
        if (overlayRequired) {
            AlertDialog dialog = builder.create();
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
            dialog.show();
        } else {
            builder.show();
        }
    }

    private static class SvPickerView extends View {
        interface OnColorChange { void onChange(float sat, float val); }
        private float hue, sat = 1f, val = 1f;
        private final int handleRadius;
        private OnColorChange listener;

        SvPickerView(Context context, int sizePx) {
            super(context);
            handleRadius = Math.max(6, sizePx / 20);
        }

        void setOnColorChange(OnColorChange l) { listener = l; }
        void setHsv(float h) { hue = h; invalidate(); }
        void setSatVal(float s, float v) { sat = s; val = v; invalidate(); }

        @Override
        protected void onDraw(Canvas canvas) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            float[] base = {hue, 1f, 1f};
            canvas.drawColor(Color.HSVToColor(base));
            p.setShader(new LinearGradient(0, 0, w, 0, Color.WHITE, Color.TRANSPARENT, Shader.TileMode.CLAMP));
            canvas.drawRect(0, 0, w, h, p);
            p.setShader(new LinearGradient(0, 0, 0, h, Color.TRANSPARENT, Color.BLACK, Shader.TileMode.CLAMP));
            canvas.drawRect(0, 0, w, h, p);
            float cx = sat * w, cy = (1f - val) * h;
            p.setShader(null);
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(3f);
            p.setColor(Color.BLACK);
            canvas.drawCircle(cx, cy, handleRadius + 2f, p);
            p.setColor(Color.WHITE);
            p.setStrokeWidth(2f);
            canvas.drawCircle(cx, cy, handleRadius, p);
            p.setStyle(Paint.Style.FILL);
            p.setColor(Color.HSVToColor(new float[]{hue, sat, val}));
            canvas.drawCircle(cx, cy, handleRadius - 2f, p);
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return false;
            sat = Math.max(0f, Math.min(1f, event.getX() / w));
            val = Math.max(0f, Math.min(1f, 1f - event.getY() / h));
            invalidate();
            if (listener != null) listener.onChange(sat, val);
            return true;
        }
    }

    private static class HuePickerView extends View {
        interface OnHueChange { void onChange(float hue); }
        private float hue;
        private final int handleRadius;
        private OnHueChange listener;

        HuePickerView(Context context, int sizePx) {
            super(context);
            handleRadius = Math.max(8, sizePx / 2);
        }

        void setOnHueChange(OnHueChange l) { listener = l; }
        void setHue(float h) { hue = h; invalidate(); }

        @Override
        protected void onDraw(Canvas canvas) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            int[] colors = {0xFFFF0000, 0xFFFFFF00, 0xFF00FF00, 0xFF00FFFF, 0xFF0000FF, 0xFFFF00FF, 0xFFFF0000};
            float[] stops = {0f, 1f / 6f, 2f / 6f, 3f / 6f, 4f / 6f, 5f / 6f, 1f};
            p.setShader(new LinearGradient(0, 0, w, 0, colors, stops, Shader.TileMode.CLAMP));
            canvas.drawRect(0, 0, w, h, p);
            p.setShader(null);
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(3f);
            p.setColor(Color.WHITE);
            canvas.drawCircle((hue / 360f) * w, h / 2f, handleRadius, p);
            p.setStyle(Paint.Style.FILL);
            p.setColor(Color.HSVToColor(new float[]{hue, 1f, 1f}));
            canvas.drawCircle((hue / 360f) * w, h / 2f, handleRadius - 2f, p);
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int w = getWidth();
            if (w <= 0) return false;
            hue = Math.max(0f, Math.min(360f, (event.getX() / w) * 360f));
            invalidate();
            if (listener != null) listener.onChange(hue);
            return true;
        }
    }

    private void Button(LinearLayout zc20, final int zc02, final String zc03) {
if (zc02 == 70) {
        ShaderSelector(zc20);
        return;
    }
LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc10.setBackground(cardBackground());

        zc10.addView(accentStripe());

        TextView zc18 = new TextView(getContext);
        zc18.setText(Html.fromHtml(zc03));
        zc18.setTextColor(TEXT_COLOR_2);
        zc18.setTextSize(13.5f);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        zc10.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
switch (zc02) {
                    case -5:
                        selectCategory(3);
                        break;
                    case -6:
                        selectCategory(0);
                        break;
                    case -100:
                        stopChecking = true;
                        break;
                    case -200:
                        showLogsDialog();
                        return;
                    case -300:
                        showGlShadersDialog();
                        return;
                    case -301:
                        refreshGlShaderView();
                        java.util.List<String> items = getGlShaderItems();
                        android.widget.Toast.makeText(getContext, "GL shaders: " + (items.size() - 1), android.widget.Toast.LENGTH_SHORT).show();
                        return;
                }
                Preferences.changeFeatureInt(zc03, zc02, 0);
            }
        });

        zc20.addView(zc10, rowParams());
    }

    //Accent stripe on the left side of a zc10
    private View accentStripe() {
View stripe = new View(getContext);
        GradientDrawable bg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{ACCENT, ACCENT_2});
        bg.setCornerRadius(dp(2));
        stripe.setBackground(bg);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(dp(3), MATCH_PARENT);
        p.rightMargin = dp(11);
        stripe.setLayoutParams(p);
        return stripe;
    }

    private void ButtonLink(LinearLayout zc20, final String zc03, final String url) {
LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc10.setBackground(cardBackground());

        zc10.addView(accentStripe());

        TextView zc18 = new TextView(getContext);
        zc18.setText(Html.fromHtml(zc03));
        zc18.setTextColor(TEXT_COLOR_2);
        zc18.setTextSize(13.5f);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        TextView arrow = new TextView(getContext);
        arrow.setText("›");
        arrow.setTextColor(TEXT_MUTED);
        arrow.setTextSize(18f);
        zc10.addView(arrow);

        zc10.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
Intent zc39 = new Intent(Intent.ACTION_VIEW);
                zc39.setFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                zc39.setData(Uri.parse(url));
                getContext.startActivity(zc39);
            }
        });
        zc20.addView(zc10, rowParams());
    }

    private void ButtonOnOff(LinearLayout zc20, final int zc02, String zc03, boolean zc36) {
final LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(11), dp(12), dp(11));

        final TextView zc18 = new TextView(getContext);
        zc18.setTextSize(13.5f);
        zc18.setTextColor(TEXT_COLOR_2);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final String zc60 = zc03.replace("OnOff_", "");
        boolean zc34 = Preferences.loadPrefBool(zc03, zc02, zc36);
        if (zc34) {
            zc18.setText(Html.fromHtml(zc60 + ": <font color='#00D9FF'>ON</font>"));
            zc10.setBackground(onOffBackground(BtnON));
            zc34 = false;
        } else {
            zc18.setText(Html.fromHtml(zc60 + ": <font color='#6B7280'>OFF</font>"));
            zc10.setBackground(onOffBackground(BtnOFF));
            zc34 = true;
        }
        final boolean finalIsOn = zc34;
        zc10.setOnClickListener(new View.OnClickListener() {
            boolean zc34 = finalIsOn;

            public void onClick(View v) {
Preferences.changeFeatureBool(zc60, zc02, zc34);
                if (zc34) {
                    zc18.setText(Html.fromHtml(zc60 + ": <font color='#00D9FF'>ON</font>"));
                    zc10.setBackground(onOffBackground(BtnON));
                    zc34 = false;
                } else {
                    zc18.setText(Html.fromHtml(zc60 + ": <font color='#6B7280'>OFF</font>"));
                    zc10.setBackground(onOffBackground(BtnOFF));
                    zc34 = true;
                }
            }
        });
        zc20.addView(zc10, rowParams());
    }

    private void Spinner(LinearLayout zc20, final int zc02, final String zc03, final String zc22) {
Log.d(TAG, "spinner " + zc02 + " " + zc03 + " " + zc22);
        final List<String> lists = new LinkedList<>(Arrays.asList(zc22.split(",")));

        // Create another LinearLayout as a workaround to use it as a background
        // to keep the down arrow symbol. No arrow symbol if setBackgroundColor set
        LinearLayout linearLayout2 = new LinearLayout(getContext);
        LinearLayout.LayoutParams layoutParams2 = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        linearLayout2.setOrientation(LinearLayout.HORIZONTAL);
        linearLayout2.setGravity(Gravity.CENTER_VERTICAL);
        linearLayout2.setPadding(dp(12), 0, dp(8), 0);
        linearLayout2.setBackground(cardBackground());

        TextView spinnerLabel = new TextView(getContext);
        spinnerLabel.setText(zc03);
        spinnerLabel.setTextColor(TEXT_COLOR_2);
        spinnerLabel.setTextSize(13.5f);
        linearLayout2.addView(spinnerLabel, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final Spinner spinner = new Spinner(getContext, Spinner.MODE_DROPDOWN);
        spinner.setLayoutParams(new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        spinner.getBackground().setColorFilter(1, PorterDuff.Mode.SRC_ATOP); //trick to show white down arrow zc76
        //Creating the ArrayAdapter instance having the zc22
        ArrayAdapter aa = new ArrayAdapter(getContext, android.R.layout.simple_spinner_dropdown_item, lists);
        aa.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        //Setting the ArrayAdapter zc71 on the Spinner'
        spinner.setAdapter(aa);
        spinner.setSelection(Preferences.loadPrefInt(zc03, zc02));
        AdapterView.OnItemSelectedListener listener = new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parentView, View selectedItemView, int zc50, long id) {
                if (spinner.getSelectedItem() != null) {
                    Preferences.changeFeatureInt(spinner.getSelectedItem().toString(), zc02, zc50);
                }
                View child = parentView.getChildAt(0);
                if (child instanceof TextView) {
                    ((TextView) child).setTextColor(TEXT_COLOR_2);
                }
            }

            @Override
            public void onNothingSelected(AdapterView<?> zc75) {
}
        };
        spinner.setOnItemSelectedListener(listener);
        linearLayout2.addView(spinner);
        zc20.addView(linearLayout2, rowParams());
    }

    private void InputNum(LinearLayout zc20, final int zc02, final String zc03, final int maxValue) {
final TextView zc19 = new TextView(getContext);
        int zc14 = Preferences.loadPrefInt(zc03, zc02);
        zc19.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + zc14 + "</font>"));
        zc19.setTextSize(13.5f);
        zc19.setGravity(Gravity.CENTER_VERTICAL);
        zc19.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc19.setBackground(cardBackground());
        zc19.setTextColor(TEXT_COLOR_2);
        zc19.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View zc11) {
AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);
                final EditText editText = new EditText(getContext);
                if (maxValue != 0)
                    editText.setHint("Max value: " + maxValue);
                editText.setInputType(InputType.TYPE_CLASS_NUMBER);
                editText.setKeyListener(DigitsKeyListener.getInstance("0123456789-"));
                InputFilter[] FilterArray = new InputFilter[1];
                FilterArray[0] = new InputFilter.LengthFilter(10);
                editText.setFilters(FilterArray);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle("Input number");
                alertName.setView(editText);
                LinearLayout zc23 = new LinearLayout(getContext);
                zc23.setOrientation(LinearLayout.VERTICAL);
                zc23.addView(editText); // displays the user input bar
                alertName.setView(zc23);

                alertName.setPositiveButton("OK", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
int zc14;
                        try {
                            String inp = editText.getText().toString();
                            zc14 = Integer.parseInt(inp.isEmpty() ? "0" : inp);
                            if (maxValue != 0 && zc14 >= maxValue)
                                zc14 = maxValue;
                        } catch (NumberFormatException ex) {
if (maxValue != 0)
                                zc14 = maxValue;
                            else
                                zc14 = Integer.MAX_VALUE;
                        }

                        zc19.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + zc14 + "</font>"));
                        Preferences.changeFeatureInt(zc03, zc02, zc14);
editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton("Cancel", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
// dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });

                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        zc20.addView(zc19, rowParams());
    }

    private void InputLNum(LinearLayout zc20, final int zc02, final String zc03, final long maxValue) {
final TextView zc19 = new TextView(getContext);
        long zc14 = Preferences.loadPrefLong(zc03, zc02);
        zc19.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + zc14 + "</font>"));
        zc19.setTextSize(13.5f);
        zc19.setGravity(Gravity.CENTER_VERTICAL);
        zc19.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc19.setBackground(cardBackground());
        zc19.setTextColor(TEXT_COLOR_2);
        zc19.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View zc11) {
AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);
                final EditText editText = new EditText(getContext);
                if (maxValue != 0)
                    editText.setHint("Max value: " + maxValue);
                editText.setInputType(InputType.TYPE_CLASS_NUMBER);
                editText.setKeyListener(DigitsKeyListener.getInstance("0123456789-"));
                InputFilter[] FilterArray = new InputFilter[1];
                FilterArray[0] = new InputFilter.LengthFilter(20);
                editText.setFilters(FilterArray);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle("Input number");
                alertName.setView(editText);
                LinearLayout zc23 = new LinearLayout(getContext);
                zc23.setOrientation(LinearLayout.VERTICAL);
                zc23.addView(editText); // displays the user input bar
                alertName.setView(zc23);

                alertName.setPositiveButton("OK", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
long zc14;
                        try {
                            String inp = editText.getText().toString();
                            zc14 = Long.parseLong(inp.isEmpty() ? "0" : inp);
                            if (maxValue != 0 && zc14 >= maxValue)
                                zc14 = maxValue;
                        } catch (NumberFormatException ex) {
if (maxValue != 0)
                                zc14 = maxValue;
                            else
                                zc14 = Long.MAX_VALUE;
                        }

                        zc19.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + zc14 + "</font>"));
                        Preferences.changeFeatureLong(zc03, zc02, zc14);

                        editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton("Cancel", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
// dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });

                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        zc20.addView(zc19, rowParams());
    }

    private void InputText(LinearLayout zc20, final int zc02, final String zc03) {
final TextView zc19 = new TextView(getContext);

        String string = Preferences.loadPrefString(zc03, zc02);
        zc19.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + string + "</font>"));

        zc19.setTextSize(13.5f);
        zc19.setGravity(Gravity.CENTER_VERTICAL);
        zc19.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc19.setBackground(cardBackground());
        zc19.setTextColor(TEXT_COLOR_2);
        zc19.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View zc11) {
AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);

                final EditText editText = new EditText(getContext);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle("Input text");
                alertName.setView(editText);
                LinearLayout zc23 = new LinearLayout(getContext);
                zc23.setOrientation(LinearLayout.VERTICAL);
                zc23.addView(editText); // displays the user input bar
                alertName.setView(zc23);

                alertName.setPositiveButton("OK", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
String zc72 = editText.getText().toString();
                        zc19.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + zc72 + "</font>"));
                        Preferences.changeFeatureString(zc03, zc02, zc72);
                        editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton("Cancel", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
//dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });


                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        zc20.addView(zc19, rowParams());
    }

    private void CheckBox(LinearLayout zc20, final int zc02, final String zc03, boolean zc36) {
LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(4), dp(12), dp(4));
        zc10.setBackground(cardBackground());

        final CheckBox checkBox = new CheckBox(getContext);
        checkBox.setText(zc03);
        checkBox.setTextColor(TEXT_COLOR_2);
        checkBox.setTextSize(13.5f);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
            checkBox.setButtonTintList(ColorStateList.valueOf(CheckBoxColor));
        checkBox.setChecked(Preferences.loadPrefBool(zc03, zc02, zc36));
        checkBox.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton buttonView, boolean isChecked) {
Preferences.changeFeatureBool(zc03, zc02, isChecked);
            }
        });
        zc10.addView(checkBox, new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        zc20.addView(zc10, rowParams());
    }

    private void RadioButton(LinearLayout zc20, final int zc02, String zc03, final String zc22) {
//Credit: LoraZalora
        final List<String> lists = new LinkedList<>(Arrays.asList(zc22.split(",")));

        LinearLayout card = new LinearLayout(getContext);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(12), dp(8), dp(12), dp(8));
        card.setBackground(cardBackground());

        final TextView zc21 = new TextView(getContext);
        zc21.setText(zc03 + ":");
        zc21.setTextColor(TEXT_COLOR_2);
        zc21.setTextSize(13.5f);
        zc21.setPadding(0, 0, 0, dp(4));

        final RadioGroup radioGroup = new RadioGroup(getContext);
        radioGroup.setOrientation(LinearLayout.VERTICAL);
        radioGroup.addView(zc21);

        for (int i = 0; i < lists.size(); i++) {
            final RadioButton Radioo = new RadioButton(getContext);
            final String zc60 = zc03, radioName = lists.get(i);
            View.OnClickListener first_radio_listener = new View.OnClickListener() {
                public void onClick(View v) {
zc21.setText(Html.fromHtml(zc60 + ": <font color='#00D9FF'>" + radioName + "</font>"));
                    Preferences.changeFeatureInt(zc60, zc02, radioGroup.indexOfChild(Radioo));
                }
            };
            System.out.println(lists.get(i));
            Radioo.setText(lists.get(i));
            Radioo.setTextColor(TEXT_MUTED);
            Radioo.setTextSize(13f);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                Radioo.setButtonTintList(ColorStateList.valueOf(RadioColor));
            Radioo.setOnClickListener(first_radio_listener);
            radioGroup.addView(Radioo);
        }

        int zc12 = Preferences.loadPrefInt(zc03, zc02);
        if (zc12 > 0 && zc12 <= lists.size()) {
            zc21.setText(Html.fromHtml(zc03 + ": <font color='#00D9FF'>" + lists.get(zc12 - 1) + "</font>"));
            ((RadioButton) radioGroup.getChildAt(zc12)).setChecked(true);
        }
        card.addView(radioGroup);
        zc20.addView(card, rowParams());
    }

    private void Collapse(LinearLayout zc20, final String zc09, final boolean expanded) {
LinearLayout.LayoutParams layoutParamsLL = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        layoutParamsLL.setMargins(dp(6), dp(8), dp(6), 0);

        LinearLayout collapse = new LinearLayout(getContext);
        collapse.setLayoutParams(layoutParamsLL);
        collapse.setVerticalGravity(16);
        collapse.setOrientation(LinearLayout.VERTICAL);

        final LinearLayout collapseSub = new LinearLayout(getContext);
        collapseSub.setVerticalGravity(16);
        collapseSub.setPadding(dp(6), dp(6), dp(6), dp(2));
        collapseSub.setOrientation(LinearLayout.VERTICAL);
        collapseSub.setVisibility(View.GONE);
        mCollapse = collapseSub;

        final TextView zc21 = new TextView(getContext);
        zc21.setBackground(cardBackground());
        zc21.setText("▾  " + zc09 + "  ▾");
        zc21.setGravity(Gravity.CENTER_VERTICAL);
        zc21.setTextColor(TEXT_COLOR_2);
        zc21.setTextSize(13.5f);
        zc21.setTypeface(null, Typeface.BOLD);
        zc21.setLetterSpacing(0.04f);
        zc21.setPadding(dp(12), dp(13), dp(12), dp(13));

        if (expanded) {
            collapseSub.setVisibility(View.VISIBLE);
            zc21.setText("▴  " + zc09 + "  ▴");
        }

        zc21.setOnClickListener(new View.OnClickListener() {
            boolean isChecked = expanded;

            @Override
            public void onClick(View v) {
boolean z = !isChecked;
                isChecked = z;
                if (z) {
                    collapseSub.setVisibility(View.VISIBLE);
                    zc21.setText("▴  " + zc09 + "  ▴");
                    return;
                }
                collapseSub.setVisibility(View.GONE);
                zc21.setText("▾  " + zc09 + "  ▾");
            }
        });
        collapse.addView(zc21);
        collapse.addView(collapseSub);
        zc20.addView(collapse);
    }

    private void Category(LinearLayout zc20, String zc09) {
LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(8), dp(14), dp(8), dp(5));

        View bar = new View(getContext);
        LinearLayout.LayoutParams barParams = new LinearLayout.LayoutParams(dp(3), dp(13));
        barParams.rightMargin = dp(8);
        bar.setLayoutParams(barParams);
        GradientDrawable barBg = new GradientDrawable();
        barBg.setCornerRadius(dp(2));
        barBg.setColor(ACCENT);
        bar.setBackground(barBg);
        zc10.addView(bar);

        TextView zc21 = new TextView(getContext);
        zc21.setText(Html.fromHtml(zc09).toString().toUpperCase());
        zc21.setTextColor(TEXT_MUTED);
        zc21.setTextSize(10.5f);
        zc21.setTypeface(null, Typeface.BOLD);
        zc21.setLetterSpacing(0.16f);
        zc10.addView(zc21);

        zc20.addView(zc10);
    }

    private void TextView(LinearLayout zc20, String zc09) {
TextView zc21 = new TextView(getContext);
        zc21.setText(Html.fromHtml(zc09));
        zc21.setTextColor(TEXT_MUTED);
        zc21.setTextSize(12f);
        zc21.setPadding(dp(12), dp(6), dp(12), dp(6));
        zc20.addView(zc21);
    }

    private void WebTextView(LinearLayout zc20, String zc09) {
WebView wView = new WebView(getContext);
        wView.loadData(zc09, "text/html", "utf-8");
        wView.setBackgroundColor(0x00000000); //Transparent
        wView.setPadding(0, 5, 0, 5);
        wView.getSettings().setCacheMode(WebSettings.LOAD_NO_CACHE);
        zc20.addView(wView);
    }

    private boolean isViewCollapsed() {
return rootFrame == null || mCollapsed.getVisibility() == View.VISIBLE;
    }

    //********** Custom look and feel **********

    //Rounded rectangle
    private GradientDrawable rounded(int zc76, int radiusDp, int strokeColor, int strokeDp) {
GradientDrawable gd = new GradientDrawable();
        gd.setCornerRadius(dp(radiusDp));
        gd.setColor(zc76);
        if (strokeDp > 0) gd.setStroke(dp(strokeDp), strokeColor);
        return gd;
    }

    //Liquid glass panel over the animated background
    private GradientDrawable roundedScrim() {
        GradientDrawable gd = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor("#5C0C1A26"), Color.parseColor("#CC081018")});
        gd.setCornerRadius(dp(MENU_CORNER));
        gd.setStroke(dp(1), PANEL_BORDER);
        return gd;
    }

    //Liquid glass card with a pressed state
    private Drawable cardBackground() {
        GradientDrawable normal = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor("#47182836"), Color.parseColor("#33101A24")});
        normal.setCornerRadius(dp(14));
        normal.setStroke(dp(1), ROW_BORDER);

        GradientDrawable pressed = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor("#7A254056"), Color.parseColor("#641A2E40")});
        pressed.setCornerRadius(dp(14));
        pressed.setStroke(dp(1), ACCENT_DIM);

        StateListDrawable sl = new StateListDrawable();
        sl.addState(new int[]{android.R.attr.state_pressed}, pressed);
        sl.addState(new int[]{}, normal);
        return sl;
    }

    //Card for the on/off buttons
    private Drawable onOffBackground(int zc76) {
GradientDrawable tint = new GradientDrawable();
        tint.setCornerRadius(dp(12));
        tint.setColor((zc76 & 0x00FFFFFF) | 0x40000000); //soft tint of the zc38 zc76
        GradientDrawable card = rounded(ROW_BG, 8, ROW_BORDER, 1);
        return new LayerDrawable(new Drawable[]{tint, card});
    }

    private void showLogsDialog() {
try {
            String logs = getLogsSafe();
            TextView tv = new TextView(getContext);
            tv.setText(logs);
            tv.setTextColor(TEXT_COLOR_2);
            tv.setTextSize(11f);
            tv.setPadding(dp(12), dp(12), dp(12), dp(12));
            tv.setTypeface(Typeface.MONOSPACE);
            android.widget.ScrollView sv = new android.widget.ScrollView(getContext);
            sv.addView(tv);
            AlertDialog dialog = new AlertDialog.Builder(getContext)
                    .setTitle("Logs")
                    .setView(sv)
                    .setPositiveButton("Refresh", null)
                    .setNegativeButton("Close", null)
                    .create();
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
            dialog.show();
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    try {
                        tv.setText(getLogsSafe());
                    } catch (Throwable ignored) {
                    }
                }
            });
        } catch (Throwable ignored) {
        }
    }

    private void buildCategoryViews() {
if (allFeatures == null) return;
        for (int c = 0; c < CATEGORIES.length; c++) {
            int[] indexes = CATEGORY_INDEXES[c];
            String[] grouped = new String[indexes.length];
            int zc13 = 0;
            for (int i = 0; i < indexes.length; i++) {
                int featureIndex = indexes[i];
                if (featureIndex >= 0 && featureIndex < allFeatures.length) {
                    grouped[zc13] = featureIndex + "_" + allFeatures[featureIndex];
                    zc13++;
                }
            }
            LinearLayout zc22 = new LinearLayout(getContext);
            zc22.setOrientation(LinearLayout.VERTICAL);
            featureList(Arrays.copyOf(grouped, zc13), zc22);
            categoryViews[c] = zc22;
        }
    }

    private void selectCategory(int zc12) {
if (zc12 < 0 || zc12 >= CATEGORIES.length) return;
activeCategory = zc12;
        updateNavButtons();
        LinearLayout target = categoryViews[zc12];
        if (target == null) {
            target = new LinearLayout(getContext);
            target.setOrientation(LinearLayout.VERTICAL);
            categoryViews[zc12] = target;
        }
        mods = target;
        showFeatureView(mods);
        if (zc12 == 2) refreshGlShaderView();
    }

    private void updateNavButtons() {
for (int i = 0; i < navButtons.length; i++) {
            TextView zc19 = navButtons[i];
            if (zc19 == null) continue;
            boolean selected = i == activeCategory;
            GradientDrawable bg = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                    new int[]{selected ? ACCENT : Color.parseColor("#1B1C27"),
                            selected ? ACCENT_2 : Color.parseColor("#161722")});
            bg.setCornerRadius(dp(8));
            bg.setStroke(dp(1), selected ? ACCENT_2 : Color.parseColor("#2C2E3D"));
            zc19.setBackground(bg);
            zc19.setTextColor(selected ? Color.WHITE : TEXT_MUTED);
            zc19.setTypeface(null, selected ? Typeface.BOLD : Typeface.NORMAL);
            zc19.setAlpha(selected ? 1f : 0.88f);
        }
    }

    //Swap the zc48 zc22 without ever adding an attached zc11 twice
    private void showFeatureView(LinearLayout target) {
if (scrollView == null || target == null) return;
        View current = scrollView.getChildAt(0);
        if (current == target) return;
        scrollView.removeAllViews();
        scrollView.addView(target);
        animateRows(target);
    }

    private void animateRows(LinearLayout zc22) {
if (zc22 == null) return;
        int zc13 = zc22.getChildCount();
        for (int i = 0; i < zc13; i++) {
            View zc74 = zc22.getChildAt(i);
            zc74.animate().cancel();
            zc74.setAlpha(0f);
            zc74.setTranslationY(dp(7));
            zc74.animate()
                    .alpha(1f)
                    .translationY(0f)
                    .setDuration(220)
                    .setStartDelay(Math.min(160 + i * 16, 520))
                    .setInterpolator(new DecelerateInterpolator())
                    .start();
        }
    }

    private void resetRows(LinearLayout zc22) {
if (zc22 == null) return;
        for (int i = 0; i < zc22.getChildCount(); i++) {
            View zc74 = zc22.getChildAt(i);
            zc74.animate().cancel();
            zc74.setAlpha(1f);
            zc74.setTranslationY(0f);
        }
    }

    //Margins for every zc10 of the zc48 zc22
    private LinearLayout.LayoutParams rowParams() {
LinearLayout.LayoutParams zc52 = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        zc52.setMargins(dp(7), dp(3), dp(7), dp(3));
        return zc52;
    }

    //Thin scroll bar on the right side of the zc48 zc22
    private void setupScrollIndicator() {
scrollIndicator = new View(getContext);
        GradientDrawable gd = new GradientDrawable();
        gd.setCornerRadius(dp(2));
        gd.setColor(ACCENT);
        scrollIndicator.setBackground(gd);
        FrameLayout.LayoutParams zc52 = new FrameLayout.LayoutParams(dp(3), dp(36), Gravity.END | Gravity.TOP);
        zc52.rightMargin = dp(4);
        scrollIndicator.setLayoutParams(zc52);
        scrollIndicator.setAlpha(0f);
        mExpandedContainer.addView(scrollIndicator);

        mExpandedContainer.getViewTreeObserver().addOnScrollChangedListener(new ViewTreeObserver.OnScrollChangedListener() {
            public void onScrollChanged() {
updateScrollIndicator();
            }
        });
    }

    private final Runnable hideScrollIndicator = new Runnable() {
        public void run() {
if (scrollIndicator != null) {
                scrollIndicator.animate().alpha(0f).setDuration(500).start();
            }
        }
    };

    private void updateScrollIndicator() {
if (scrollIndicator == null || scrollView == null) return;
        try {
            View content = scrollView.getChildAt(0);
            if (content == null || content.getHeight() <= 0 || scrollView.getHeight() <= 0) {
                scrollIndicator.setAlpha(0f);
                return;
            }
            int range = content.getHeight() - scrollView.getHeight();
            if (range <= 0) {
                scrollIndicator.setAlpha(0f);
                return;
            }
            float ratio = (float) scrollView.getHeight() / content.getHeight();
            int barHeight = Math.max(dp(26), (int) (scrollView.getHeight() * ratio));
            float progress = scrollView.getScrollY() / (float) range;
            if (progress < 0f) progress = 0f;
            if (progress > 1f) progress = 1f;
            int top = scrollView.getTop() + (int) (progress * (scrollView.getHeight() - barHeight));

            FrameLayout.LayoutParams zc52 = (FrameLayout.LayoutParams) scrollIndicator.getLayoutParams();
            if (zc52.height != barHeight) {
                zc52.height = barHeight;
                scrollIndicator.setLayoutParams(zc52);
            }
            scrollIndicator.setTranslationY(top);
            scrollIndicator.animate().alpha(0.8f).setDuration(120).start();

            final Handler handler = new Handler();
            handler.removeCallbacks(hideScrollIndicator);
            handler.postDelayed(hideScrollIndicator, 900);
        } catch (Exception e) {
Log.d(TAG, "scroll indicator: " + e.getMessage());
        }
    }

    //Rounded track with a gradient and a round thumb
    private void styleSeekBar(SeekBar seekBar) {
try {
            GradientDrawable track = rounded(Color.parseColor("#1E2731"), 4, Color.TRANSPARENT, 0);
            GradientDrawable progress = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                    new int[]{ACCENT_2, ACCENT});
            progress.setCornerRadius(dp(4));
            ClipDrawable clip = new ClipDrawable(progress, Gravity.LEFT, ClipDrawable.HORIZONTAL);

            LayerDrawable layers = new LayerDrawable(new Drawable[]{track, clip});
            layers.setId(0, android.R.id.background);
            layers.setId(1, android.R.id.progress);
            seekBar.setProgressDrawable(layers);

            GradientDrawable thumb = new GradientDrawable();
            thumb.setShape(GradientDrawable.OVAL);
            thumb.setColor(Color.WHITE);
            thumb.setStroke(dp(2), ACCENT);
            thumb.setSize(dp(22), dp(22));
            seekBar.setThumb(thumb);
            seekBar.setSplitTrack(false);
        } catch (Exception e) {
Log.d(TAG, "seekbar style: " + e.getMessage());
        }
    }

    //For our image a little converter
    private int convertDipToPixels(int i) {
return (int) ((((float) i) * getContext.getResources().getDisplayMetrics().density) + 0.5f);
    }

    private int dp(int i) {
return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, (float) i, getContext.getResources().getDisplayMetrics());
    }

    public void setVisibility(int zc11) {
if (rootFrame != null) {
            rootFrame.setVisibility(zc11);
        }
    }

    public void onDestroy() {
if (rootFrame != null) {
            mWindowManager.removeView(rootFrame);
        }
    }
}
